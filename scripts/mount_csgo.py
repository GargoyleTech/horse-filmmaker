"""Stage CS:GO BSP files into dist/csm with the read-only pak01 mount (never modifies Steam).

    python scripts/mount_csgo.py [map] [--launch]
"""
from __future__ import annotations

import argparse
import filecmp
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[1]
DIST = ROOT / "dist"
MOD = DIST / "csm"
DEFAULT_GAME = Path(r"G:\SteamLibrary\steamapps\common\csgo legacy")
SAMPLES = ("de_mirage", "de_dust2", "ar_shoots")


def stage_map(source: Path) -> None:
    with source.open("rb") as stream:
        if stream.read(8) != b"VBSP\x15\x00\x00\x00":
            raise ValueError(f"Expected a VBSP version 21 map: {source}")
    dest = MOD / "maps" / source.name
    if dest.exists():
        if filecmp.cmp(source, dest, shallow=False):
            print(f"Already staged {dest.name}")
            return
        raise FileExistsError(f"Existing map differs. Move it aside before updating: {dest}")
    with tempfile.TemporaryDirectory(dir=dest.parent) as temp:
        tmp = Path(temp) / source.name
        shutil.copyfile(source, tmp)
        tmp.rename(dest)
    print(f"Staged {dest.name}")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--game-dir", type=Path,
                        default=os.environ.get("SFM_CSGO_CONTENT") or DEFAULT_GAME,
                        help="CS:GO Legacy install or its csgo subfolder")
    parser.add_argument("--all", action="store_true", help="Copy all top-level BSPs")
    parser.add_argument("maps", nargs="*", help="Map names (default: de_mirage de_dust2 ar_shoots)")
    parser.add_argument("--launch", nargs=argparse.REMAINDER, metavar="SFM_ARGS",
                        help="Launch the csm mod in DX11, passing subsequent arguments to sfm.exe")
    args = parser.parse_args()
    if args.maps and args.all:
        parser.error("Choose --all or supply specific map names")
    content = args.game_dir.resolve()
    if (content / "csgo").is_dir():
        content /= "csgo"
    try:
        with (content / "pak01_dir.vpk").open("rb") as stream:
            if stream.read(8) != struct.pack("<II", 0x55AA1234, 2):
                raise ValueError(f"Expected a CS:GO Legacy VPK2 in {content}")
        if not (content / "pak01_000.vpk").is_file():
            raise ValueError(f"Missing pak01_000.vpk in {content}")
        names = args.maps or SAMPLES
        if args.all:
            names = sorted(p.name for p in (content / "maps").glob("*.bsp"))
            if not names:
                raise ValueError(f"No maps found under {content}")
        for directory in (MOD, MOD / "maps", MOD / "elements" / "sessions"):
            if directory.resolve() != directory:
                raise ValueError(f"Refusing to write through a link: {directory}")
            directory.mkdir(parents=True, exist_ok=True)
        gameinfo = MOD / "gameinfo.txt"
        if not gameinfo.exists():
            with gameinfo.open("xb") as new:
                new.write((ROOT / "assets/usermod/gameinfo.txt").read_bytes())
        for name in names:
            if not re.fullmatch(r"[\w-]+(?:\.bsp)?", name, re.ASCII | re.IGNORECASE):
                raise ValueError(f"Expected a top-level CS:GO map name: {name!r}")
            stage_map(content / "maps" / Path(name).with_suffix(".bsp"))
        with tempfile.TemporaryDirectory(dir=MOD) as temp:
            config = Path(temp) / "csgo_content.txt"
            config.write_text(str(content) + "\n", encoding="utf-8")
            config.replace(MOD / config.name)
        shortcut = DIST / "Launch CSM.cmd"
        if not shortcut.exists():
            shutil.copyfile(ROOT / "assets" / shortcut.name, shortcut)
        if args.launch is None:
            print("Run sfm.exe -game csm -dx11 from dist, or run this script with --launch.")
            return 0
        env = dict(os.environ, SFM_CSGO_CONTENT=str(content))
        return subprocess.call([str(DIST / "sfm.exe"), "-game", "csm", "-dx11", *args.launch], cwd=DIST, env=env)
    except (OSError, ValueError) as exc:
        parser.error(str(exc))


if __name__ == "__main__":
    raise SystemExit(main())
