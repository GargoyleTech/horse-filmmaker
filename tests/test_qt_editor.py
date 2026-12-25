"""Smoke test for the Qt 6 editor's start screen. The UI rounds and the Game Mode check start the
editor with a session, in every game."""
import os
from pathlib import Path
import subprocess
import time
import unittest

import sandbox
import sfm_game
from sfm_game import DIST, ROOT


def find_retail_sfm_game() -> Path | None:
    env = os.environ.get("SFM_RETAIL_GAME")
    if env and (Path(env) / "platform").is_dir():
        return Path(env)
    candidates: list[Path] = []
    try:
        import re
        import winreg
        with winreg.OpenKey(winreg.HKEY_CURRENT_USER, r"Software\Valve\Steam") as k:
            steam = Path(winreg.QueryValueEx(k, "SteamPath")[0])
            candidates.append(steam)
            vdf = steam / "steamapps/libraryfolders.vdf"
            if vdf.is_file():
                for m in re.finditer(r'"path"\s+"([^"]+)"', vdf.read_text("utf-8", errors="ignore")):
                    candidates.append(Path(m.group(1).replace("\\\\", "\\")))
    except OSError:
        pass
    for lib in candidates:
        c = lib / "steamapps/common/SourceFilmmaker/game"
        if (c / "platform").is_dir():
            return c
    return None


def terminate_tree(proc: subprocess.Popen):
    if proc.poll() is None:
        subprocess.run(
            ["taskkill", "/PID", str(proc.pid), "/T", "/F"],
            capture_output=True,
            check=False,
        )
        proc.wait(timeout=90)  # a busy PC needs half a minute to free its 2 GB


@sfm_game.per_profile
class TestQtEditor(unittest.TestCase):
    games = (sfm_game.TF2,)

    def _check_qt6_editor_boots_cleanly(self, profile):
        """The Qt 6 editor starts without a session, on the real sound device, and keeps running"""
        retail = find_retail_sfm_game()
        if retail is None:
            self.skipTest("Retail Source Filmmaker content not found (set SFM_RETAIL_GAME to enable startup test).")

        log_paths = [DIST / "sfm-movie.log", DIST / "bin/sfm-movie.log"]
        for lp in log_paths:
            if lp.exists():
                lp.unlink()

        env = sfm_game.launch_env(profile)

        proc = subprocess.Popen(
            [
                str(DIST / "sfm.exe"),
                *sfm_game.game_args(profile),
                "-nosteam",
                "-novid",
                "-nohltv",
                "-noreplay",
                "-nopreloadmodels",
                "-norebuildaudiocache",
                "-sfm_home",
                "-sfm_externalcursor",
                "-sfmclientparticles",
                "-sfm_skip_hidden_present",
                "-nomouse",
                "-windowed",
                "-w", "1280",
                "-h", "720",
                "+mat_hdr_level", "3",
                "+mat_focus_sleep", "0",
                "+fps_max", "60",
            ],
            cwd=str(DIST),
            env=env,
        )
        try:
            deadline = time.monotonic() + 90.0
            ready = False
            while time.monotonic() < deadline:
                rc = proc.poll()
                if rc is not None:
                    self.fail(f"sfm.exe (Qt6) exited prematurely with code {rc}")
                if any(lp.is_file() and "[SFM startup] Qt editor ready: home" in lp.read_text(errors="ignore") for lp in log_paths):
                    ready = True
                    break
                time.sleep(0.25)
            self.assertTrue(ready, "sfm.exe did not log '[SFM startup] Qt editor ready: home' within 90 s")
            time.sleep(3.0)
            self.assertIsNone(proc.poll(), "sfm.exe did not survive its first seconds on the start screen")
        finally:
            terminate_tree(proc)


if __name__ == "__main__":
    sandbox.ensure()
    unittest.main()
