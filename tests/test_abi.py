"""ABI, PE64 layout, export surface, and portability checks for dist/."""
import ctypes
import os
from pathlib import Path
import struct
import unittest

from sfm_game import DIST, ROOT


def read_pe_info(path: Path) -> tuple[int, list[str]]:
    data = path.read_bytes()
    if data[:2] != b"MZ":
        raise AssertionError(f"Not an MZ binary: {path}")
    pe_off = struct.unpack_from("<I", data, 0x3C)[0]
    sig, machine = struct.unpack_from("<4sH", data, pe_off)
    if sig != b"PE\0\0":
        raise AssertionError(f"Invalid PE signature in {path}")

    opt_magic = struct.unpack_from("<H", data, pe_off + 24)[0]
    if opt_magic != 0x20B:
        return machine, []

    num_sections = struct.unpack_from("<H", data, pe_off + 6)[0]
    opt_size = struct.unpack_from("<H", data, pe_off + 20)[0]
    export_rva, export_size = struct.unpack_from("<II", data, pe_off + 24 + 112)
    if export_rva == 0 or export_size == 0:
        return machine, []

    sec_off = pe_off + 24 + opt_size
    sections = []
    for i in range(num_sections):
        s_off = sec_off + i * 40
        vsize, vrva, raw_size, raw_ptr = struct.unpack_from("<IIII", data, s_off + 8)
        sections.append((vrva, max(vsize, raw_size), raw_ptr))

    def rva_to_off(rva: int) -> int:
        for vrva, span, raw_ptr in sections:
            if vrva <= rva < vrva + span:
                return raw_ptr + (rva - vrva)
        raise AssertionError(f"RVA 0x{rva:x} out of sections in {path}")

    exp_off = rva_to_off(export_rva)
    num_names = struct.unpack_from("<I", data, exp_off + 24)[0]
    names_rva = struct.unpack_from("<I", data, exp_off + 32)[0]
    names_off = rva_to_off(names_rva)
    exports: list[str] = []
    for i in range(num_names):
        name_rva = struct.unpack_from("<I", data, names_off + i * 4)[0]
        off = rva_to_off(name_rva)
        end = data.index(b"\0", off)
        exports.append(data[off:end].decode("ascii", errors="replace"))
    return machine, exports


def read_pe_imports(path: Path) -> list[str]:
    data = path.read_bytes()
    if data[:2] != b"MZ":
        raise AssertionError(f"Not an MZ binary: {path}")
    pe_off = struct.unpack_from("<I", data, 0x3C)[0]
    sig, _ = struct.unpack_from("<4sH", data, pe_off)
    if sig != b"PE\0\0":
        raise AssertionError(f"Invalid PE signature in {path}")
    opt_magic = struct.unpack_from("<H", data, pe_off + 24)[0]
    if opt_magic != 0x20B:
        return []
    num_sections = struct.unpack_from("<H", data, pe_off + 6)[0]
    opt_size = struct.unpack_from("<H", data, pe_off + 20)[0]
    import_rva, import_size = struct.unpack_from("<II", data, pe_off + 24 + 120)
    if import_rva == 0 or import_size == 0:
        return []
    sec_off = pe_off + 24 + opt_size
    sections = []
    for i in range(num_sections):
        s_off = sec_off + i * 40
        vsize, vrva, raw_size, raw_ptr = struct.unpack_from("<IIII", data, s_off + 8)
        sections.append((vrva, max(vsize, raw_size), raw_ptr))

    def rva_to_off(rva: int) -> int:
        for vrva, span, raw_ptr in sections:
            if vrva <= rva < vrva + span:
                return raw_ptr + (rva - vrva)
        raise AssertionError(f"RVA 0x{rva:x} out of sections in {path}")

    imports: list[str] = []
    off = rva_to_off(import_rva)
    while True:
        ilt, ts, fwd, name_rva, iat = struct.unpack_from("<IIIII", data, off)
        if ilt == 0 and ts == 0 and fwd == 0 and name_rva == 0 and iat == 0:
            break
        noff = rva_to_off(name_rva)
        end = data.index(b"\0", noff)
        imports.append(data[noff:end].decode("ascii", errors="replace"))
        off += 20
    return imports


class TestAbiAndLayout(unittest.TestCase):
    def test_top_level_cmd_shortcut_only(self):
        cmds = sorted(p.name for p in ROOT.glob("*.cmd"))
        self.assertEqual(cmds, ["Launch SFM.cmd"])
        text = (ROOT / "Launch SFM.cmd").read_text(encoding="utf-8")
        self.assertIn("SFM Launcher.exe", text)

    def test_portable_dist_structure_and_pe64(self):
        self.assertTrue((DIST / "SFM Launcher.exe").is_file())
        self.assertTrue((DIST / "sfm.exe").is_file())
        self.assertFalse((DIST / "platform").exists(), "dist/platform must remain absent for SfmRetailContent")

        for item in DIST.rglob("*"):
            self.assertFalse(item.is_symlink(), f"Unexpected symlink in dist/: {item}")
            if hasattr(item, "is_junction"):
                self.assertFalse(item.is_junction(), f"Unexpected junction in dist/: {item}")

        bins = list(DIST.rglob("*.exe")) + list(DIST.rglob("*.dll")) + list(DIST.rglob("*.pyd"))
        self.assertGreater(len(bins), 20)
        for p in bins:
            machine, _ = read_pe_info(p)
            self.assertEqual(machine, 0x8664, f"Non-AMD64 PE binary: {p}")

    def test_required_exports(self):
        expected = {
            DIST / "bin/sfm_launcher_ui.dll": {"SfmLauncherMain"},
            DIST / "bin/launcher.dll": {"LauncherMain"},
            DIST / "bin/tools/ifm.dll": {"CreateInterface"},
            DIST / "bin/tools/ifm_vgui.dll": {
                "CreateInterface",
                "IFM_LoadSession",
                "IFM_LoadCommandLineSession",
                "IFM_BeginCommandLineLayoff",
            },
            DIST / "bin/sdk-games/tf2/client.dll": {"CreateInterface"},
            DIST / "bin/sdk-games/tf2/server.dll": {"CreateInterface"},
            DIST / "tf/bin/client.dll": {"CreateInterface", "SfmGameMouse", "SfmCloseTfLoadout"},
            DIST / "tf/bin/server.dll": {"CreateInterface"},
            DIST / "tf_movies/bin/client.dll": {"CreateInterface", "SfmGameMouse"},
            DIST / "tf_movies/bin/server.dll": {"CreateInterface"},
            DIST / "bin/sdk-games/portal2/client.dll": {"CreateInterface"},
            DIST / "bin/sdk-games/portal2/server.dll": {"CreateInterface"},
            DIST / "bin/sdk-games/hl2/client.dll": {"CreateInterface"},
            DIST / "bin/sdk-games/hl2/server.dll": {"CreateInterface"},
        }
        for path, req in expected.items():
            self.assertTrue(path.is_file(), f"Missing staged binary: {path}")
            machine, exports = read_pe_info(path)
            self.assertEqual(machine, 0x8664)
            self.assertTrue(req.issubset(set(exports)), f"{path} missing exports {req - set(exports)}")

        # The host looks these up by name and quietly takes a slower path without them.
        for client in DIST.rglob("client.dll"):
            missing = {"SFMFilmPrepV1", "SFMFilmWorldPass", "SFMFilmOpaque", "SFMFilmView"} - set(read_pe_info(client)[1])
            self.assertFalse(missing, f"{client} missing exports {missing}")

        _, ifm_exports = read_pe_info(DIST / "bin/tools/ifm.dll")
        self.assertIn("CreateInterface", ifm_exports)
        self.assertFalse(any(sym.startswith("?Qt") for sym in ifm_exports), "ifm.dll must not export legacy ?Qt* symbols")
        _, widgets_exports = read_pe_info(DIST / "bin/sfm_widgets.dll")
        self.assertIn("SfmFrontendBind", widgets_exports, "sfm_widgets.dll missing SfmFrontendBind export")
        _, vgui_exports = read_pe_info(DIST / "bin/sfm_vgui.dll")
        self.assertIn("SfmFrontendBind", vgui_exports, "sfm_vgui.dll missing SfmFrontendBind export")

    def test_tf_inventory_isolation(self):
        self.assertTrue((DIST / "bin/sfm_tf_inventory.dll").is_file())
        for side in ("client.dll", "server.dll"):
            modern = DIST / "tf/bin" / side
            legacy = DIST / "tf_movies/bin" / side
            self.assertEqual(modern.read_bytes(), (DIST / "bin/sdk-games/tf2" / side).read_bytes())
            self.assertIn("sfm_tf_inventory.dll", [name.lower() for name in read_pe_imports(modern)])
            self.assertNotIn("sfm_tf_inventory.dll", [name.lower() for name in read_pe_imports(legacy)])
        self.assertNotIn("SfmCloseTfLoadout", read_pe_info(DIST / "tf_movies/bin/client.dll")[1])

    def test_no_qt_or_widget_imports_in_host_and_vgui(self):
        for rel in ("bin/tools/ifm.dll", "bin/tools/ifm_vgui.dll", "bin/sfm_vgui.dll"):
            path = DIST / rel
            self.assertTrue(path.is_file(), f"Missing staged binary: {path}")
            imports = [name.lower() for name in read_pe_imports(path)]
            self.assertNotIn("sfm_widgets.dll", imports, f"{rel} must not statically import sfm_widgets.dll")
            qt_imports = [name for name in imports if name.startswith("qt")]
            self.assertEqual(qt_imports, [], f"{rel} must not import Qt6 DLLs: {qt_imports}")

    def test_embedded_python27_imports(self):
        bin_dir = (DIST / "bin").resolve()
        py_home = (bin_dir / "python27").resolve()
        old_path = os.environ.get("PATH", "")
        saved = {k: os.environ.get(k) for k in ("PYTHONHOME", "PYTHONPATH")}
        cookie = os.add_dll_directory(str(bin_dir))
        try:
            os.environ["PATH"] = f"{bin_dir};{py_home / 'DLLs'};{old_path}"
            os.environ["PYTHONHOME"] = str(py_home)
            os.environ["PYTHONPATH"] = f"{py_home / 'Lib'};{py_home / 'DLLs'}"
            py = ctypes.CDLL(str(bin_dir / "python27.dll"))
            py.Py_SetPythonHome(str(py_home).encode("mbcs"))
            py.Py_Initialize()
            rc = py.PyRun_SimpleString(
                b"import __main__; __main__.gLoadDataModel = False\n"
                b"import sys, ctypes, vs, vp\n"
                b"assert hasattr(vs, 'valve_pyd') and hasattr(vp, 'Msg')\n"
            )
            py.Py_Finalize()
            self.assertEqual(rc, 0)
        finally:
            cookie.close()
            os.environ["PATH"] = old_path
            for k, v in saved.items():
                if v is None:
                    os.environ.pop(k, None)
                else:
                    os.environ[k] = v


if __name__ == "__main__":
    unittest.main()
