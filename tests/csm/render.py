"""Export identical CS:GO views with CSM off/on and compute absolute RGB diff.

    python tests/csm/render.py de_mirage [--dx11]
Requires scripts/mount_csgo.py, memory_stress.py deps, and Pillow.
"""
from __future__ import annotations

import argparse
from datetime import datetime
import json
import math
import os
from pathlib import Path
import re
import struct
import subprocess
import sys

from PIL import Image, ImageChops, ImageStat

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import desktop
from memory_stress import Dmx
import sfm_game as sg


def map_camera(bsp: Path) -> tuple[float, ...]:
    """Use the map author's main street view or an outdoor player spawn."""
    with bsp.open("rb") as f:
        sig, version, offset, length = struct.unpack("<4s3i", f.read(16))
        if (sig, version) != (b"VBSP", 21) or not 0 < length <= 32 << 20:
            raise ValueError(f"Expected a CS:GO BSP with an entity lump: {bsp}")
        f.seek(offset)
        lump = f.read(length).decode("latin1")
    entities = [dict(re.findall(r'"([^"]*)"\s*"([^"]*)"', block))
                for block in re.findall(r"\{([^{}]*)\}", lump)]
    if not any(e.get("classname") == "light_environment" for e in entities):
        raise ValueError(f"No light_environment in {bsp}")
    if bsp.stem == "de_mirage":
        entity = next(e for e in entities if e.get("targetname") == "camera.mainstreet")
        rise = 0
    else:
        side = "counterterrorist" if bsp.stem == "ar_shoots" else "terrorist"
        entity = next(e for e in entities if e.get("classname") == "info_player_" + side)
        rise = 64
    x, y, z = map(float, entity["origin"].split())
    return x, y, z + rise, 14.0, float(entity["angles"].split()[1])


def session(path: Path, map_name: str, camera: tuple[float, ...], models: list[list[str]],
            lighting_origin: list[float] | None = None):
    d = Dmx()
    root = d.add("DmElement", "session")
    settings = d.add("DmElement", "ProgressiveRefinementSettings", on=("bool", False))
    render = d.add("DmElement", "renderSettings", frameRate=("float", 24.0),
                   ProgressiveRefinement=("element", settings))
    d.set(root, "settings", "element", d.add("DmElement", "sessionSettings",
                                            renderSettings=("element", render)))

    def transform(xyz, quat=(0, 0, 0, 1)):
        return d.add("DmeTransform", "transform", position=("vec3", xyz), orientation=("quat", quat))

    # MatrixAngles on the movie camera expects Source axes, forward along X.
    p, y = (math.radians(angle) / 2 for angle in camera[3:])
    sp, cp, sy, cy = math.sin(p), math.cos(p), math.sin(y), math.cos(y)
    pose = transform(camera[:3], (-sp * sy, sp * cy, cp * sy, cp * cy))
    cam = d.add("DmeCamera", "camera1", transform=("element", pose), visible=("bool", True),
                children=("element[]", []), fieldOfView=("float", 80.0), znear=("float", 4.0),
                zfar=("float", 28000.0), focalDistance=("float", 300.0),
                toneMapScale=("float", 1.0), bloomScale=("float", 0.0))
    children = [cam]
    for model, *xyz in models:
        children.append(d.add("DmeGameModel", Path(model).stem,
                              transform=("element", transform(tuple(map(float, xyz)))),
                              modelName=("string", model), visible=("bool", True),
                              skin=("int", 0), body=("int", 0), children=("element[]", []),
                              bones=("element[]", []), globalFlexControllers=("element[]", [])))
        if lighting_origin is not None:
            # A world-space reference lets us move the lighting probe without
            # touching the model, its shadow or the camera.
            ref = d.add("DmeDag", "illum", transform=("element", transform(tuple(lighting_origin))),
                        visible=("bool", True), children=("element[]", []))
            d.set(children[-1], "illumPositionDag", "element", ref)
    scene = d.add("DmeDag", "scene", transform=("element", transform((0, 0, 0))),
                  visible=("bool", True), children=("element[]", children))

    def clip(name, level, **attrs):
        frame = d.add("DmeTimeFrame", "timeFrame", start=("time", 0), duration=("time", 10000),
                      offset=("time", 0), scale=("float", 1.0))
        return d.add("DmeFilmClip", name, timeFrame=("element", frame), mapname=("string", level),
                     mute=("bool", False), trackGroups=("element[]", []),
                     animationSets=("element[]", []), bookmarkSets=("element[]", []), **attrs)

    shot = clip("shot1", "", camera=("element", cam), scene=("element", scene),
                activeBookmarkSet=("int", 0))
    track = d.add("DmeTrack", "Film", children=("element[]", [shot]), clipType=("int", 3),
                  synched=("bool", True), mute=("bool", False), volume=("float", 1.0))
    group = d.add("DmeTrackGroup", "subClipTrackGroup", tracks=("element[]", [track]),
                  visible=("bool", True), mute=("bool", False), volume=("float", 1.0))
    film = clip("CSM", map_name, subClipTrackGroup=("element", group))
    d.set(root, "activeClip", "element", film)
    d.set(root, "clipBin", "element[]", [film])
    d.set(root, "miscBin", "element[]", [])
    d.set(root, "cameraBin", "element[]", [])
    d.write(path)


def export(args, dmx: Path, mode: str) -> Image.Image:
    out = dmx.parent / mode
    out.mkdir()
    mod = "tf" if args.tf2 else "csm"
    env = sg.launch_env(sg.TF2 if args.tf2 else sg.Profile("csm", "csm", "tf/bin"))
    for key in ("SFM_HL2_CONTENT", "SFM_TF2_CONTENT", "SFM_PORTAL2_CONTENT"):
        env.pop(key, None)
    env.update(SFM_QT_SILENT="1", SFM_QT_PYTHON=sys.executable, SFM_TRACE_FAULTS="1",
               SFM_QT_MOVIE=str(out / "frame.png"), SFM_QT_COUNT="1",
               SFM_QT_OUTPUT_WIDTH=str(args.width), SFM_QT_OUTPUT_HEIGHT=str(args.width * 9 // 16),
               SFM_RENDER_PROFILE=str(out / "profile.csv"), VPROJECT=str(sg.DIST / mod))
    if args.tf2:
        env.pop("SFM_CSGO_CONTENT", None)
        env["SFM_TF2_CONTENT"] = str(args.tf2.resolve())
    else:
        env["SFM_CSGO_CONTENT"] = str(args.content.resolve())
    cmd = [str(sg.DIST / "sfm.exe"), "-game", mod, "-allowmultiple", "-windowed", "-w", "1280",
           "-h", "720", "-novid", "-nohltv", "-noreplay", "-condebug", "-nosteam", "-nosound",
           "-nopreloadmodels", "-norebuildaudiocache", "+mat_hdr_level", "3", "-sfm_loadsession",
           str(dmx), "-nomouse", "-sfm_externalcursor", "+mat_focus_sleep", "0", "+fps_max", "60",
           "-sfm_skip_hidden_present", "-sfm_frame", "1", "+sfm_csm", str(int(mode == "on")),
           "+sfm_csm_debug", str(args.debug), *args.extra]
    cmd.append("-dx11")
    if args.tf2:
        cmd.extend(["-sfm_tf_profile", "tf"])
    (out / "command.txt").write_text(subprocess.list2cmdline(cmd), encoding="utf-8")
    logs = [sg.DIST / name for name in ("sfm-movie.log", "sfm-fault.log", "sfm-dx11.log",
                                         "sfm-launcher.log", f"{mod}/console.log")]
    offsets = {p: p.stat().st_size if p.exists() else 0 for p in logs}
    console_path = sg.DIST / mod / "console.log"
    old_header = b""
    if offsets[console_path]:
        with console_path.open("rb") as f:
            f.seek(max(0, offsets[console_path] - 128))
            old_header = f.read(128)
    si = subprocess.STARTUPINFO()
    si.dwFlags |= subprocess.STARTF_USESHOWWINDOW
    si.wShowWindow = 0
    proc = subprocess.Popen(cmd, cwd=sg.DIST, env=env, startupinfo=si)
    print(mode, "pid", proc.pid, flush=True)
    try:
        proc.wait(args.timeout)
    except subprocess.TimeoutExpired:
        proc.terminate()
        proc.wait(10)
        raise
    finally:
        for log, offset in offsets.items():
            if log.exists():
                with log.open("rb") as f:
                    if log == console_path and old_header:
                        f.seek(offset - len(old_header))
                        if f.read(len(old_header)) != old_header:
                            offset = 0
                    f.seek(offset if log.stat().st_size >= offset else 0)
                    (out / log.name).write_bytes(f.read())
    files = list(out.rglob("*.png"))
    if proc.returncode or len(files) != 1:
        raise RuntimeError(f"Exit {proc.returncode:#x}, {len(files)} frames. See {out}")
    movie_log = (out / "sfm-movie.log").read_text(encoding="utf-8", errors="replace")
    if f"map '{args.map}', frame 1" not in movie_log:
        raise RuntimeError(f"Requested map not confirmed in {out / 'sfm-movie.log'}")
    with Image.open(files[0]) as src:
        frame = src.convert("RGB")
    if frame.size != (args.width, args.width * 9 // 16) or max(ImageStat.Stat(frame).stddev) < 1:
        raise RuntimeError(f"Blank frame or unexpected dimensions in {files[0]}")
    print(files[0], flush=True)
    return frame


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("map", nargs="?", default="de_mirage")
    parser.add_argument("--camera", type=float, nargs=5, metavar=("X", "Y", "Z", "PITCH", "YAW"))
    parser.add_argument("--model", nargs=4, action="append", default=[], metavar=("MDL", "X", "Y", "Z"))
    parser.add_argument("--lighting-origin", type=float, nargs=3, metavar=("X", "Y", "Z"),
                        help="Override the world-space lighting origin for all session models.")
    parser.add_argument("--content", type=Path, default=os.getenv("SFM_CSGO_CONTENT",
                        r"G:\SteamLibrary\steamapps\common\csgo legacy\csgo"))
    parser.add_argument("--tf2", type=Path, metavar="TF_DIRECTORY",
                        help="Load an installed TF2 map for a BSP limits check. Requires --camera.")
    parser.add_argument("--dx11", action="store_true", help=argparse.SUPPRESS)
    parser.add_argument("--debug", type=int, choices=[1, 2, 3, 4], default=1,
                        help="1 = shaded, 2 = cascade coverage, 3 = sun visibility, 4 = baked weights")
    parser.add_argument("--only", choices=("off", "on"))
    parser.add_argument("--width", type=int, default=640)
    parser.add_argument("--timeout", type=int, default=600)
    parser.add_argument("--session-only", action="store_true")
    parser.add_argument("--extra", nargs=argparse.REMAINDER, default=[])
    args = parser.parse_args()
    if not re.fullmatch(r"[A-Za-z0-9_]+", args.map):
        parser.error("Expected a map basename")
    if (args.content / "csgo").is_dir():
        args.content /= "csgo"
    bsp = sg.DIST / "csm/maps" / f"{args.map}.bsp"
    if args.session_only and not bsp.exists():
        bsp = args.content / "maps" / bsp.name
    if not args.tf2 and not bsp.is_file():
        parser.error(f"Missing {bsp}. Stage the map with scripts/mount_csgo.py first.")
    if args.tf2:
        if not args.camera:
            parser.error("Supply --camera X Y Z PITCH YAW for the TF2 limit check")
        args.only = "off"
        # The asset provider mounts the original packs, but BSPs need a loose path.
        bsp = sg.DIST / "tf/maps" / f"{args.map}.bsp"
        source = args.tf2 / "maps" / bsp.name
        import filecmp
        import shutil
        if not source.is_file():
            parser.error(f"Map missing: {source}")
        bsp.parent.mkdir(exist_ok=True)
        if not bsp.exists():
            with source.open("rb") as src, bsp.open("xb") as dst:
                shutil.copyfileobj(src, dst)
        elif not filecmp.cmp(source,bsp,shallow=False):
            parser.error(f"Different map already exists in {bsp}")
    camera = args.camera or map_camera(bsp)
    folder = sg.ROOT / "build/csm" / f"{args.map}-{datetime.now():%Y%m%d-%H%M%S-%f}"
    folder.mkdir(parents=True)
    dmx = folder / "shot.dmx"
    session(dmx, args.map, camera, args.model, args.lighting_origin)
    print(dmx, "camera", camera, flush=True)
    if args.session_only:
        return
    if args.only:
        export(args, dmx, args.only)
        return
    off = export(args, dmx, "off")
    on = export(args, dmx, "on")
    diff = ImageChops.difference(off, on)
    diff.save(folder / "difference.png")
    report = {"camera": camera, "mean_absolute_rgb": ImageStat.Stat(diff).mean,
              "pixels_darker_by_3": sum(ImageChops.subtract(off, on).convert("L").histogram()[3:]),
              "pixels_brighter_by_3": sum(ImageChops.subtract(on, off).convert("L").histogram()[3:])}
    print(report)
    (folder / "comparison.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
    for mode in ("off", "on"):
        path = folder / mode
        console = (path / "console.log").read_text(errors="replace")
        gpu = (path / "sfm-dx11.log").read_text(errors="replace")
        if "CSM: loaded " not in console:
            raise SystemExit(f"No CS:GO sunlight data reported in {path}")
        if ("CSM: binding three " in gpu) != (mode == "on"):
            raise SystemExit(f"Unexpected cascade binding state in {path}")
        if "rejected=0" not in gpu:
            raise SystemExit(f"Check DX11 draw failures in {path}")
    if not report["pixels_darker_by_3"]:
        raise SystemExit("No significant darkening. Check camera coverage, CSM state and receiver shaders.")


if __name__ == "__main__":
    # Uses the staged csm mod with its maps, so only the desktop is private.
    if desktop.wanted() and not desktop.on_test_desktop():
        sys.exit(desktop.run([sys.executable, *sys.orig_argv[1:]]))
    main()
