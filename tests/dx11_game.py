"""Opt-in F11 round trip on each staged client. Requires Windows and pywin32."""
from pathlib import Path
import re
import time

import win32gui

import sandbox
import live_game as lg
import sfm_game as sg


def check(profile: sg.Profile, output: Path) -> None:
    with lg.prepared(profile):
        run_profile(profile, output)


def run_profile(profile: sg.Profile, output: Path) -> None:
    with lg.LiveSfm(profile, output) as sfm:
        sfm.wait("Qt editor ready: session", 90)
        time.sleep(0.6)
        sfm.check_modules()
        sfm.f11(sfm.editor())
        sfm.wait("Game mode active")
        game = sfm.window(True)
        offset = len(sfm.read(lg.DX11))
        until = time.monotonic() + 6
        while time.monotonic() < until:
            frames = re.findall(r"DXGI present \d+ hwnd=(\w+) draws=(\d+)", sfm.read(lg.DX11)[offset:])
            draws = [int(n) for hwnd, n in frames if int(hwnd, 16) == game]
            if len(draws) >= 2 and draws[-1] > draws[0]:
                break
            time.sleep(0.1)
        else:
            raise RuntimeError("No successive drawn frames presented to the Game Mode window")
        if not win32gui.IsWindowVisible(game):
            raise RuntimeError("Game window did not stay visible")
        time.sleep(0.5)
        sfm.f11(game)
        sfm.wait("Game mode ended")
        time.sleep(0.4)
        evidence = sfm.read(lg.DX11)
        if "First D3D11 draw submitted" not in evidence or sfm.proc.poll() is not None:
            raise RuntimeError("Missing D3D11 draw or unexpected exit")
        errors = [s for s in evidence.splitlines() if s.startswith(("D3D11 [0/", "D3D11 [1/", "D3D11 [2/",
                  "Rejected draw", "Unsupported texture")) or " failed" in s.lower()]
        if errors:
            raise RuntimeError(errors[0])
        print(f"{profile.key} {profile.game_bin} entered and left DX11 Game Mode", flush=True)


if __name__ == "__main__":
    sandbox.ensure()
    for profile in sg.selected():
        check(profile, sg.ROOT / "build/dx11/game")
