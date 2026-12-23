"""Smoke test for booting the Qt 6 x64 Source Filmmaker editor."""
import os
from pathlib import Path
import subprocess
import time
import unittest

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
        proc.wait(timeout=10)


@sfm_game.per_profile
class TestQtEditor(unittest.TestCase):
    def _check_qt6_editor_boots_cleanly(self, profile):
        """Qt 6 editor boots to '[SFM startup] Qt editor ready'"""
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
            deadline = time.monotonic() + 25.0
            ready = False
            while time.monotonic() < deadline:
                rc = proc.poll()
                if rc is not None:
                    self.fail(f"sfm.exe (Qt6) exited prematurely with code {rc}")
                if any(lp.is_file() and "[SFM startup] Qt editor ready" in lp.read_text(errors="ignore") for lp in log_paths):
                    ready = True
                    break
                time.sleep(0.25)
            self.assertTrue(ready, f"sfm.exe did not log '[SFM startup] Qt editor ready' within 25s")
        finally:
            terminate_tree(proc)


if __name__ == "__main__":
    unittest.main()
