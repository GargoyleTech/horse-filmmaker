"""Provision external binary dependencies into build/deps/ for 64-final."""
import argparse
import hashlib
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
from urllib.request import urlopen
import winreg

ROOT = Path(__file__).resolve().parents[1]
DEPS = ROOT / "build" / "deps"

QT6_PACKAGES = {
    "qtbase": "41688269fac0565db956c66d9eecae777d16197e0c02cd81b88640c1f5d73d3f",
    "qt5compat": "415103bfb3d23e057f4c99062a7985ccedf76d23705d6c580ffd76e363d24439",
    "qtsvg": "48d1d798894cbf8696a0010fcfdeafea652b35159c56ea2060ee85ce3d0048f7",
}
QT6_BASE = "https://download.qt.io/online/qtsdkrepository/windows_x86/desktop/qt6_683/qt6_683/"
QT6_SUFFIX = "-Windows-Windows_11_23H2-MSVC2022-Windows-Windows_11_23H2-X86_64.7z"


def find_vc_env() -> dict:
    if os.environ.get("VSCMD_ARG_TGT_ARCH") == "x64" and shutil.which("dumpbin") and shutil.which("lib"):
        return dict(os.environ)
    candidates = []
    if os.environ.get("VC64"):
        candidates.append(Path(os.environ["VC64"]))
    vswhere = Path(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)")) / "Microsoft Visual Studio/Installer/vswhere.exe"
    if vswhere.is_file():
        try:
            install = subprocess.check_output(
                [str(vswhere), "-latest", "-products", "*", "-requires", "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath"],
                text=True, errors="replace"
            ).strip()
            if install:
                candidates.append(Path(install) / "VC/Auxiliary/Build/vcvars64.bat")
        except subprocess.SubprocessError:
            pass
    for c in candidates:
        if c and c.is_file():
            out = subprocess.check_output(f'call "{c}" >nul && set', shell=True, text=True, errors="replace")
            env = dict(os.environ)
            for line in out.splitlines():
                if "=" in line and not line.startswith("="):
                    k, v = line.split("=", 1)
                    env[k] = v
            return env
    raise SystemExit("Visual Studio x64 Build Tools (vcvars64.bat) not found.")


def find_steam_tf2_bin() -> Path | None:
    if os.environ.get("SFM_TF2_BIN"):
        p = Path(os.environ["SFM_TF2_BIN"])
        if (p / "steam_api64.dll").is_file() and (p / "vphysics.dll").is_file():
            return p

    roots: list[Path] = []
    for hive, key, val in [
        (winreg.HKEY_CURRENT_USER, r"Software\Valve\Steam", "SteamPath"),
        (winreg.HKEY_LOCAL_MACHINE, r"SOFTWARE\WOW6432Node\Valve\Steam", "InstallPath"),
        (winreg.HKEY_LOCAL_MACHINE, r"SOFTWARE\Valve\Steam", "InstallPath"),
    ]:
        try:
            with winreg.OpenKey(hive, key) as h:
                roots.append(Path(winreg.QueryValueEx(h, val)[0]))
        except OSError:
            pass
    for var in ("ProgramFiles(x86)", "ProgramW6432", "ProgramFiles"):
        if os.environ.get(var):
            roots.append(Path(os.environ[var]) / "Steam")

    libs: list[Path] = []
    for r in roots:
        if r not in libs and (r / "steamapps").is_dir():
            libs.append(r / "steamapps")
            vdf = r / "steamapps/libraryfolders.vdf"
            if vdf.is_file():
                txt = vdf.read_text(encoding="utf-8", errors="ignore")
                for m in re.finditer(r'(?m)^[ \t]*"([^"]+)"[ \t]+"((?:\\.|[^"\\])*)"', txt):
                    k, v = m.group(1).lower(), m.group(2).replace("\\\\", "\\")
                    if (k == "path" or k.isdecimal()) and Path(v).is_absolute():
                        sa = Path(v) / "steamapps"
                        if sa not in libs and sa.is_dir():
                            libs.append(sa)

    for sa in libs:
        acf = sa / "appmanifest_440.acf"
        if not acf.is_file():
            continue
        txt = acf.read_text(encoding="utf-8", errors="ignore")
        m = re.search(r'(?im)^[ \t]*"installdir"[ \t]+"([^"]+)"', txt)
        if m:
            candidate = sa / "common" / m.group(1) / "bin/x64"
            if (candidate / "steam_api64.dll").is_file() and (candidate / "vphysics.dll").is_file():
                return candidate
    return None


def setup_qt6(qt6_from: Path | None, force: bool):
    target = DEPS / "qt6"
    if target.exists() and not force and any((target / "include/QtCore").glob("6.*/QtCore/private/qzipwriter_p.h")):
        print("Qt6 already provisioned at", target)
        return
    if qt6_from:
        if not qt6_from.is_dir():
            raise SystemExit(f"Invalid --qt6-from directory: {qt6_from}")
        if target.exists():
            shutil.rmtree(target)
        print(f"Copying Qt6 from {qt6_from} -> {target} ...")
        shutil.copytree(qt6_from, target)
        return

    extract = Path(r"C:\Program Files\7-Zip\7z.exe")
    if not extract.exists():
        found = shutil.which("7z")
        extract = Path(found) if found else extract
    if not extract.exists():
        raise SystemExit("7-Zip is required to extract Qt6 archives (or pass --qt6-from <dir>).")

    target.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=target.parent) as tmp:
        kit = Path(tmp) / "kit"
        for name, digest in QT6_PACKAGES.items():
            group = "addons.qt5compat." if name == "qt5compat" else ""
            url = QT6_BASE + f"qt.qt6.683.{group}win64_msvc2022_64/6.8.3-0-202503201308{name}{QT6_SUFFIX}"
            archive = Path(tmp) / f"{name}.7z"
            print("Downloading", name, flush=True)
            with urlopen(url, timeout=120) as resp, archive.open("wb") as out:
                shutil.copyfileobj(resp, out)
            if hashlib.sha256(archive.read_bytes()).hexdigest() != digest:
                raise SystemExit(f"Checksum mismatch for {name}")
            subprocess.run([str(extract), "x", "-y", f"-o{kit}", str(archive)], check=True)
        if target.exists():
            shutil.rmtree(target)
        kit.rename(target)
    print("Provisioned Qt6 at", target)


def setup_speech(speech_from: Path | None, force: bool):
    target = DEPS / "speech"
    if target.exists() and not force and (target / "pocketsphinx").is_dir():
        print("Speech (pocketsphinx) already provisioned at", target)
        return
    if speech_from:
        if not speech_from.is_dir():
            raise SystemExit(f"Invalid --speech-from directory: {speech_from}")
        if target.exists():
            shutil.rmtree(target)
        print(f"Copying speech from {speech_from} -> {target} ...")
        shutil.copytree(speech_from, target)
        return
    target.mkdir(parents=True, exist_ok=True)
    subprocess.run(
        [sys.executable, "-m", "pip", "install", "--only-binary=:all:", "--no-deps",
         "--target", str(target), "--upgrade", "pocketsphinx==5.1.1"],
        check=True,
    )
    print("Provisioned speech at", target)


def generate_import_lib(dll_path: Path, lib_path: Path, env: dict):
    dumpbin = shutil.which("dumpbin", path=env["PATH"])
    libtool = shutil.which("lib", path=env["PATH"])
    if not dumpbin or not libtool:
        raise SystemExit("dumpbin.exe / lib.exe not found in VS x64 PATH.")
    out = subprocess.check_output([dumpbin, "/exports", str(dll_path)], env=env, text=True, errors="replace")
    exports = []
    in_table = False
    for line in out.splitlines():
        if re.match(r"^\s*ordinal\s+hint\s+RVA\s+name", line):
            in_table = True
            continue
        if in_table:
            if line.strip().startswith("Summary"):
                break
            m = re.match(r"^\s*\d+\s+[0-9A-Fa-f]+\s+[0-9A-Fa-f]+\s+(\S+)", line)
            if m:
                sym = m.group(1)
                if sym != "[NONAME]":
                    exports.append(f"  {sym}")
    if not exports:
        raise SystemExit(f"Failed to parse exports from {dll_path}")
    def_path = lib_path.with_suffix(".def")
    def_path.write_text(f"LIBRARY {dll_path.name}\nEXPORTS\n" + "\n".join(exports) + "\n", encoding="ascii")
    subprocess.run([libtool, "/nologo", "/machine:x64", f"/def:{def_path}", f"/out:{lib_path}"], env=env, check=True)


def setup_steam(steam_from: Path | None, force: bool):
    target = DEPS / "steam"
    target.mkdir(parents=True, exist_ok=True)
    steam_dll = target / "steam_api64.dll"
    steam_lib = target / "steam_api64.lib"
    vphys_dll = target / "vphysics_tf.dll"

    if not force and steam_dll.is_file() and steam_lib.is_file() and vphys_dll.is_file():
        print("Steam runtime deps already provisioned at", target)
        return

    src_dir = steam_from or find_steam_tf2_bin()
    if not src_dir:
        raise SystemExit("Could not locate Team Fortress 2 bin/x64 (steam_api64.dll + vphysics.dll). Pass --steam-from <dir> or set SFM_TF2_BIN.")

    src_steam = src_dir / "steam_api64.dll"
    src_vphys = src_dir / "vphysics_tf.dll" if (src_dir / "vphysics_tf.dll").is_file() else src_dir / "vphysics.dll"
    if not src_steam.is_file() or not src_vphys.is_file():
        raise SystemExit(f"Missing steam_api64.dll or vphysics*.dll in {src_dir}")

    shutil.copy2(src_steam, steam_dll)
    shutil.copy2(src_vphys, vphys_dll)
    env = find_vc_env()
    generate_import_lib(steam_dll, steam_lib, env)
    print("Provisioned Steam runtime deps at", target)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--qt6-from", type=Path, help="Copy Qt 6.8.3 x64 from an existing local directory")
    p.add_argument("--speech-from", type=Path, help="Copy pocketsphinx package from an existing directory")
    p.add_argument("--steam-from", type=Path, help="Copy steam_api64.dll & vphysics*.dll from a TF2 x64 bin folder")
    p.add_argument("--force", action="store_true", help="Re-provision even if already present")
    args = p.parse_args()

    setup_qt6(args.qt6_from, args.force)
    setup_speech(args.speech_from, args.force)
    setup_steam(args.steam_from, args.force)
    print("All build dependencies ready in", DEPS)


if __name__ == "__main__":
    main()
