"""Stage a truly portable AMD64 Source Filmmaker build into dist/."""
import argparse
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
DEPS = ROOT / "build" / "deps"
# Ship each binary's PDB beside it so crashes on testers' machines resolve
# to functions and lines. --no-symbols stages binaries only.
STAGE_SYMBOLS = True


def is_amd64_pe(path: Path) -> bool:
    with path.open("rb") as f:
        if f.read(2) != b"MZ":
            return False
        f.seek(60)
        pe_off = struct.unpack("<I", f.read(4))[0]
        f.seek(pe_off)
        sig, machine = struct.unpack("<4sH", f.read(6))
        return sig == b"PE\0\0" and machine == 0x8664


def copy_pe(src: Path, dst: Path):
    if not src.is_file():
        raise FileNotFoundError(f"Missing build artifact: {src}")
    if not is_amd64_pe(src):
        raise ValueError(f"Expected AMD64 PE binary: {src}")
    dst.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(src, dst)
    src_pdb, dst_pdb = src.with_suffix(".pdb"), dst.with_suffix(".pdb")
    if STAGE_SYMBOLS and src_pdb.is_file():
        shutil.copy2(src_pdb, dst_pdb)
    elif dst_pdb.is_file() and dst_pdb.resolve() != src_pdb.resolve():
        dst_pdb.unlink()  # never leave symbols from an older build beside a new binary


def find_msvc_redist_dir() -> Path | None:
    if os.environ.get("VCToolsRedistDir"):
        for crt in sorted((Path(os.environ["VCToolsRedistDir"]) / "x64").glob("Microsoft.VC*.CRT"), reverse=True):
            if (crt / "vcruntime140.dll").is_file():
                return crt
    vswhere = Path(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)")) / "Microsoft Visual Studio/Installer/vswhere.exe"
    if vswhere.is_file():
        try:
            install = subprocess.check_output(
                [str(vswhere), "-latest", "-products", "*", "-requires", "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath"],
                text=True, errors="replace"
            ).strip()
            if install:
                base = Path(install) / "VC/Redist/MSVC"
                if base.is_dir():
                    for ver in sorted(base.iterdir(), reverse=True):
                        for crt in sorted((ver / "x64").glob("Microsoft.VC*.CRT"), reverse=True):
                            if (crt / "vcruntime140.dll").is_file():
                                return crt
        except subprocess.SubprocessError:
            pass
    return None


# Game mods lost their sfm_ prefix. A dist/ staged before that keeps its settings, sessions and maps.
RENAMED_MODS = {"sfm_portal2": "portal2", "sfm_hl2": "hl2"}


def migrate_mods(dist_dir: Path):
    for old, new in RENAMED_MODS.items():
        src, dst = dist_dir / old, dist_dir / new
        if not src.is_dir():
            continue
        if dst.exists():
            print(f"Kept {src}: {dst} already exists. Merge anything you need, then delete the old folder.")
            continue
        src.rename(dst)
        print(f"Renamed {src} to {dst}")
    # Folders the user told usermod not to ask about.
    skipped = dist_dir / "usermod/skipped_mods.dat"
    if skipped.is_file():
        before = skipped.read_text("utf-8", errors="surrogateescape")
        after = "\n".join(RENAMED_MODS.get(line.strip(), line) for line in before.split("\n"))
        if after != before:
            skipped.write_text(after, "utf-8", errors="surrogateescape", newline="")
    # TF2 loadouts are stored per mod; start the tf mod with the ones saved in usermod.
    loadouts, tf_loadouts = dist_dir / "usermod/cfg/sfm_tf", dist_dir / "tf/cfg/sfm_tf"
    if loadouts.is_dir() and not (dist_dir / "tf/gameinfo.txt").exists() and not tf_loadouts.exists():
        shutil.copytree(loadouts, tf_loadouts)


def stage(build_dir: Path, dist_dir: Path):
    bin_out = build_dir / "bin"
    if not bin_out.is_dir():
        raise SystemExit(f"Build output directory not found: {bin_out}")

    dist_bin = dist_dir / "bin"
    dist_bin.mkdir(parents=True, exist_ok=True)

    # Root executables & appid
    copy_pe(bin_out / "SFM Launcher.exe", dist_dir / "SFM Launcher.exe")
    shutil.copy2(ROOT / "assets/Launch TF2.cmd", dist_dir / "Launch TF2.cmd")
    copy_pe(bin_out / "sfm.exe", dist_dir / "sfm.exe")
    shutil.copy2(ROOT / "assets/steam_appid.txt", dist_dir / "steam_appid.txt")

    # Core + engine + render + physics + ui + qt binaries in dist/bin/
    core_bins = [
        "sfm_launcher_ui.dll",
        "sfm_tf_inventory.dll",
        "tier0.dll",
        "vstdlib.dll",
        "launcher.dll",
        "engine.dll",
        "filesystem_stdio.dll",
        "datacache.dll",
        "scenefilecache.dll",
        "studiorender.dll",
        "materialsystem.dll",
        "shaderapidx9.dll",
        "stdshader_dx9.dll",
        "stdshader_dbg.dll",
        "vgui2.dll",
        "vguimatsurface.dll",
        "inputsystem.dll",
        "localize.dll",
        "networksystem.dll",
        "soundemittersystem.dll",
        "valve_avi.dll",
        "video_services.dll",
        "vphysics.dll",
        "vscript.dll",
        "python27.dll",
        "sfm_widgets.dll",
        "sfm_vgui.dll",
        "sfm_session_convert.exe",
    ]
    for name in core_bins:
        copy_pe(bin_out / name, dist_bin / name)

    # Steam runtime deps
    steam_deps = DEPS / "steam"
    for name in ["steam_api64.dll", "vphysics_tf.dll"]:
        copy_pe(steam_deps / name, dist_bin / name)

    # Tools
    tools_dir = dist_bin / "tools"
    copy_pe(bin_out / "ifm.dll", tools_dir / "ifm.dll")
    copy_pe(bin_out / "pet.dll", tools_dir / "pet.dll")
    vgui_ifm = bin_out / "ifm_vgui.dll"
    has_vgui = vgui_ifm.is_file()
    if has_vgui:
        copy_pe(vgui_ifm, tools_dir / "ifm_vgui.dll")

    # Game DLLs (sdk-games + default tf/bin fallback)
    for game in ("tf2", "tf_movies", "portal2", "hl2"):
        g_out = bin_out / "games" / game
        if game in ("portal2", "hl2") and not g_out.is_dir():
            continue
        dst_game = dist_dir / "tf_movies/bin" if game == "tf_movies" else dist_bin / "sdk-games" / game
        for dll in ["client.dll", "server.dll"]:
            copy_pe(g_out / dll, dst_game / dll)
        copy_pe(bin_out / "gameui.dll", dst_game / "gameui.dll")
        if game == "tf2":
            for dll in ["client.dll", "server.dll"]:
                copy_pe(g_out / dll, dist_dir / "tf/bin" / dll)
            copy_pe(bin_out / "gameui.dll", dist_dir / "tf/bin/gameui.dll")

    # Qt6 runtime DLLs & plugins
    qt6 = DEPS / "qt6"
    for lib in ["Qt6Core", "Qt6Gui", "Qt6Widgets", "Qt6Svg", "Qt6Core5Compat"]:
        copy_pe(qt6 / "bin" / f"{lib}.dll", dist_bin / f"{lib}.dll")
    for plugin in [
        "platforms/qwindows.dll",
        "imageformats/qjpeg.dll",
        "imageformats/qgif.dll",
        "imageformats/qico.dll",
        "imageformats/qsvg.dll",
        "iconengines/qsvgicon.dll",
    ]:
        copy_pe(qt6 / "plugins" / plugin, dist_dir / plugin)

    # MSVC x64 CRT redistributables for portable execution
    crt_dir = find_msvc_redist_dir()
    if crt_dir:
        for dll in ["vcruntime140.dll", "vcruntime140_1.dll", "msvcp140.dll", "msvcp140_1.dll", "msvcp140_2.dll"]:
            src = crt_dir / dll
            if src.is_file():
                copy_pe(src, dist_bin / dll)

    # Python 2.7 home (dist/bin/python27)
    py_home = dist_bin / "python27"
    py_src = ROOT / "thirdparty/python27"
    shutil.copytree(py_src / "Lib", py_home / "Lib", dirs_exist_ok=True)
    shutil.copy2(py_src / "LICENSE", py_home / "LICENSE")
    copy_pe(bin_out / "_ctypes.pyd", py_home / "DLLs/_ctypes.pyd")
    copy_pe(bin_out / "vp.pyd", py_home / "DLLs/vp.pyd")
    copy_pe(bin_out / "valve_pyd.pyd", py_home / "Lib/vs/valve_pyd.pyd")
    shutil.copy2(ROOT / "src/editor/python_ext/vs/__init__.py", py_home / "Lib/vs/__init__.py")

    # Speech (PocketSphinx) & workshop scripts
    speech_src = DEPS / "speech"
    if speech_src.is_dir():
        shutil.copytree(speech_src, dist_dir / "speech", dirs_exist_ok=True)
        align = ROOT / "src/editor/qt/align_speech.py"
        if align.is_file():
            shutil.copy2(align, dist_dir / "speech/align_speech.py")

    scripts_dst = dist_bin / "scripts"
    scripts_dst.mkdir(parents=True, exist_ok=True)
    for py in (ROOT / "src/editor/qt").glob("workshop_*.py"):
        shutil.copy2(py, scripts_dst / py.name)

    # Portable game configs (never overwrite user-modified gameinfo.txt if already present? Stage clean if absent)
    migrate_mods(dist_dir)
    for mod in ["usermod", "tf", "portal2", "hl2"]:
        mod_dst = dist_dir / mod
        (mod_dst / "elements/sessions").mkdir(parents=True, exist_ok=True)
        gi = mod_dst / "gameinfo.txt"
        if not gi.is_file():
            shutil.copy2(ROOT / "assets" / mod / "gameinfo.txt", gi)
        # Mod files we own are always refreshed; users do not edit them. scripts/: e.g.
        # ChapterBackgrounds.txt (the profile's startup background). materials/: e.g. hl2's
        # materials/dev post-process .vmts, which must outrank retail HL2's (the mod folder is the
        # first Game row).
        for sub in ("scripts", "materials"):
            src = ROOT / "assets" / mod / sub
            if src.is_dir():
                shutil.copytree(src, mod_dst / sub, dirs_exist_ok=True)

    # Launcher assets live under dist/bin/assets/ so dist/platform/ stays absent for SfmRetailContent
    l_assets = ROOT / "assets/launcher_tools"
    if l_assets.is_dir():
        shutil.copytree(l_assets, dist_bin / "assets", dirs_exist_ok=True)

    # Verify zero junctions/symlinks inside dist/
    for p in dist_dir.rglob("*"):
        if p.is_symlink() or (hasattr(p, "is_junction") and p.is_junction()):
            raise RuntimeError(f"Non-portable link/junction inside dist/: {p}")

    print("Portable build staged cleanly in", dist_dir)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--build-dir", type=Path, default=ROOT / "build/release")
    p.add_argument("--dist-dir", type=Path, default=ROOT / "dist")
    p.add_argument("--no-symbols", action="store_true", help="do not copy PDB files into the staged build")
    args = p.parse_args()
    global STAGE_SYMBOLS
    STAGE_SYMBOLS = not args.no_symbols
    stage(args.build_dir.resolve(), args.dist_dir.resolve())


if __name__ == "__main__":
    main()
