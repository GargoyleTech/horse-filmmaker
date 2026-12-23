"""Regression: loading the retail 'Meet the Heavy' session must not crash the engine."""
import os
from pathlib import Path
import subprocess
import time
import unittest

import sfm_game
from sfm_game import DIST
from test_qt_editor import find_retail_sfm_game, terminate_tree

SESSION_REL = "tf_movies/elements/sessions/mtt_heavy/mtt_heavy.dmx"
SURVIVE_SECONDS = 30.0


@sfm_game.per_profile
class TestMeetTheHeavy(unittest.TestCase):
    def _check_meet_the_heavy_loads_without_crash(self, profile):
        """Retail mtt_heavy.dmx loads afd_warehouse and survives 30s with no crash dump"""
        retail = find_retail_sfm_game()
        session = retail / SESSION_REL if retail else None
        if session is None or not session.is_file():
            self.skipTest("Retail mtt_heavy.dmx not found (set SFM_RETAIL_GAME).")

        movie_log = DIST / "sfm-movie.log"
        if movie_log.exists():
            movie_log.unlink()
        before = {p.name for p in DIST.glob("sfm_crash_*.mdmp")}

        env = sfm_game.launch_env(profile)
        proc = subprocess.Popen(
            [str(DIST / "sfm.exe"), *sfm_game.game_args(profile), "-nosteam", "-novid",
             "-nohltv", "-noreplay", "-nopreloadmodels", "-norebuildaudiocache",
             "-sfm_home", "-sfm_externalcursor", "-sfmclientparticles",
             "-sfm_skip_hidden_present", "-nomouse", "-windowed", "-w", "1280", "-h", "720",
             "+mat_hdr_level", "3", "+mat_focus_sleep", "0", "+fps_max", "60",
             "-sfm_loadsession", str(session)],
            cwd=str(DIST), env=env)
        try:
            loaded_at = None
            deadline = time.monotonic() + 120.0
            while time.monotonic() < deadline:
                rc = proc.poll()
                if rc is not None:
                    self.fail(f"sfm.exe exited with code {rc} while loading/after loading Meet the Heavy")
                text = movie_log.read_text(errors="ignore") if movie_log.is_file() else ""
                if loaded_at is None and ("loading 'afd_warehouse'" in text):
                    loaded_at = loaded_at or time.monotonic()
                if loaded_at and time.monotonic() - loaded_at >= SURVIVE_SECONDS:
                    break
                time.sleep(0.5)
            else:
                self.fail("Meet the Heavy session never started loading")
        finally:
            terminate_tree(proc)
        new = {p.name for p in DIST.glob("sfm_crash_*.mdmp")} - before
        self.assertFalse(new, f"crash dump(s) written: {sorted(new)}")


if __name__ == "__main__":
    unittest.main()
