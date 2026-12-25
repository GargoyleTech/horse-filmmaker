"""Live checks of editor rendering fixes (vignette, vrad-lit props, movie lights, mat_fullbright).

    python tests/picture_faults.py [check...]
Requires Windows, OpenCV, psutil and pywin32.
"""
from __future__ import annotations

import re
import struct
import subprocess
import sys
import tempfile
import time
from pathlib import Path

import cv2

import live_game as lg
import memory_stress as ms
import sandbox
import sfm_game as sg
from test_qt_editor import find_retail_sfm_game

GAME = find_retail_sfm_game()
VIGNETTE = b"effects\\vignette_01.vmt"
LEFT_OUT = "overlay left out of the picture"
LIT, UNLIT = "d1_eli_02", "sfm_test_unlit"
LIGHT_LUMPS = 8, 53, 15, 54  # LIGHTING and WORLDLIGHTS, and their HDR versions


def export(session: Path, frame: int, folder: Path, profile: sg.Profile = sg.TF_MOVIES):
    """One frame as a 1280x720 picture, and the editor's log."""
    movie = folder / f"{session.stem}.png"
    sfm = lg.LiveSfm(profile, folder, ("-sfm_frame", str(frame)),
                     dict(SFM_QT_MOVIE=str(movie), SFM_QT_COUNT="1",
                          SFM_QT_OUTPUT_WIDTH="1280", SFM_QT_OUTPUT_HEIGHT="720"))
    sfm.args[sfm.args.index("-sfm_loadsession") + 1] = str(session)
    with lg.prepared(profile), sfm:
        sfm.proc.wait(180)
        log = sfm.read()
    picture = movie.with_name(f"{session.stem}{frame:06}.png")
    if not picture.is_file():
        raise RuntimeError(f"{session.name} exported nothing: {re.findall('SFM (?:overlay|export).*', log)[-2:]}")
    return cv2.imread(str(picture)), log


def stock(name: str) -> Path:
    return GAME / "tf_movies/elements/sessions" / name


def vignette(name: str, frame: int):
    def check(folder: Path) -> None:
        image, log = export(stock(name), frame, folder)
        assert image.max() > 60, "the picture is black"
        assert LEFT_OUT not in log, re.findall("SFM overlay.*", log)
        data = stock(name).read_bytes()
        assert data.count(VIGNETTE) == 1
        session = folder / "missing.dmx"
        session.write_bytes(data.replace(VIGNETTE, VIGNETTE.replace(b"01", b"zz")))
        plain, log = export(session, frame, folder)
        assert log.count(LEFT_OUT) == 1, f"the missing overlay was reported {log.count(LEFT_OUT)} times"
        # It darkens the edge of the picture and not the middle.
        edge, middle = (image[y].mean() / plain[y].mean() for y in (slice(690, 720), slice(330, 390)))
        print(f"     edge {edge:.2f}, middle {middle:.2f} of the brightness without the vignette")
        assert edge < 0.75 * middle, "the vignette is not drawn"
    return check


def props(folder: Path) -> None:
    # The plant on the right in cp_mountainlab. Its left part is black without its vhv file.
    image, _ = export(stock("tutorials/05_time_selection.dmx"), 20, folder)
    plant = image[240:380, 1130:1175].mean()
    print(f"     plant {plant:.1f}")
    assert plant > 25, "the plant is black"  # 17 without its lighting, 33 with it


def lights(folder: Path) -> None:
    # Only a movie light makes the logo's text readable at this frame.
    image, _ = export(stock("logo/sfm_logo.dmx"), 160, folder)
    text = image[296:336, 557:784].mean()
    print(f"     logo text {text:.1f}")
    assert text > 75, "the logo is not lit"  # 32 without the light, 119 with it
    for profile in filter(sg.content_available, sg.selected()):
        _, log = export(lg.SESSION, 160, folder, profile)
        used = [int(n) for n in re.findall(r"^Receiver \S*scout\.mdl .* uses=(\d+)", log, re.M)]
        print(f"     {profile.key}: the Scout uses {max(used, default=0)} movie light(s)")
        assert used and max(used) == 1, f"{profile.key}: the session's light does not reach the Scout"


def fullbright(folder: Path) -> None:
    if not sg.content_available(sg.HL2):
        raise RuntimeError("Half-Life 2 is not installed")
    mod = sg.DIST / sg.HL2.mod
    step, rc, made = mod / "cfg/sfm_test_step.cfg", mod / "cfg/valve.rc", mod / f"maps/{UNLIT}.bsp"
    lit = next(row / f"maps/{LIT}.bsp" for row in sg._content_rows("hl2") if (row / f"maps/{LIT}.bsp").is_file())
    unlit = bytearray(lit.read_bytes())
    for lump in LIGHT_LUMPS:
        struct.pack_into("<ii", unlit, 8 + lump * 16, 0, 0)
    session = folder / "lit.dmx"
    ms.write_session(session, [], 0, 0)
    session.write_bytes(session.read_bytes().replace(b"\0stage\0", b"\0" + LIT.encode() + b"\0"))
    sfm = lg.LiveSfm(sg.HL2, folder, ("-condebug", "-sfm_noautosave"))
    sfm.args[sfm.args.index("-sfm_loadsession") + 1] = str(session)
    console = mod / "console.log"

    def play() -> int:
        """Enters Game Mode; F11 again if the first one came while the level was still settling."""
        for _ in range(4):
            at = len(sfm.read())
            sfm.f11(sfm.editor())
            try:
                sfm.wait("Game mode active", 8, at)
            except TimeoutError:
                continue
            time.sleep(0.8)
            return sfm.window(True)
        raise RuntimeError("Game Mode did not start")

    def value(window: int, *commands: str) -> str:
        """mat_fullbright after these console commands."""
        for _ in range(3):
            step.write_text("\n".join((*commands, "mat_fullbright")) + "\n")
            at = console.stat().st_size
            sfm.key(window, ord("J"))
            for _ in range(50):
                time.sleep(0.1)
                sfm.alive()
                if said := re.search(rb'"mat_fullbright" = "(\d+)"', console.read_bytes()[at:]):
                    return said[1].decode()
        raise RuntimeError("the game did not take the test's key")

    def go(name: str) -> int:
        at = len(sfm.read())
        step.write_text(f"map {name}\n")
        sfm.key(window, ord("J"))
        sfm.wait("Client map initialized", 90, at)
        time.sleep(2)
        return play()

    graph = mod / f"maps/graphs/{UNLIT}.ain"  # written by the engine
    with lg.restored(step, rc, made, graph, mod / "cfg/config.cfg"), lg.prepared(sg.HL2):
        for path in (step, made):
            path.parent.mkdir(parents=True, exist_ok=True)
        made.write_bytes(unlit)
        old = rc.read_text("utf-8", errors="replace") if rc.is_file() else ""
        rc.write_text(old + '\nvolume 0\nsv_cheats 1\nbind "j" "exec sfm_test_step"\n', "utf-8")
        with sfm:
            sfm.wait("Qt editor ready: session", 120)
            time.sleep(0.6)
            window = play()
            got = [("lit map, set to 2 by hand", value(window, "mat_fullbright 2"), "2")]
            window = go(UNLIT)
            got.append(("map without lighting", value(window), "1"))
            window = go(LIT)
            got.append(("lit map after it", value(window), "2"))
            window = go(UNLIT)
            got.append(("map without lighting, set to 0 by hand", value(window, "mat_fullbright 0"), "0"))
            window = go(LIT)
            got.append(("lit map after that", value(window), "0"))
    for where, is_, expected in got:
        print(f"     {where}: {is_}")
        assert is_ == expected, f"{where}: mat_fullbright is {is_}, not {expected}"


CHECKS = {
    "logo": vignette("logo/sfm_logo.dmx", 120),
    "lighting": vignette("tutorials/11_lighting.dmx", 20),
    "tutorial": vignette("tutorials/completed_tutorial.dmx", 90),
    "props": props,
    "lights": lights,
    "fullbright": fullbright,
}


def main() -> int:
    if GAME is None:
        sys.exit("Retail Source Filmmaker content not found (set SFM_RETAIL_GAME).")
    failed = 0
    for name in sys.argv[1:] or CHECKS:
        with tempfile.TemporaryDirectory(prefix="sfm-picture-") as folder:
            try:
                CHECKS[name](Path(folder))
                print(f"PASS {name}", flush=True)
            except (AssertionError, RuntimeError, OSError, subprocess.TimeoutExpired) as e:
                failed += 1
                print(f"FAIL {name}: {e}", flush=True)
    return failed


if __name__ == "__main__":
    sandbox.ensure()
    sys.exit(main())
