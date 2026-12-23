"""Static and live startup smoke tests for the Modern VGUI2 frontend (sfm_vgui.dll)."""
import subprocess
import time
import unittest

import sfm_game
from sfm_game import DIST
from test_abi import read_pe_imports
from test_qt_editor import find_retail_sfm_game, terminate_tree


class TestVguiModernStatic(unittest.TestCase):
    def test_vgui_modern_binaries_staged(self):
        self.assertTrue((DIST / "bin/sfm_vgui.dll").is_file(), "dist/bin/sfm_vgui.dll missing")
        self.assertTrue((DIST / "bin/tools/ifm.dll").is_file(), "dist/bin/tools/ifm.dll missing")

    def test_vgui_modern_has_zero_qt_imports(self):
        for rel in ("bin/sfm_vgui.dll", "bin/tools/ifm.dll"):
            imports = [name.lower() for name in read_pe_imports(DIST / rel)]
            forbidden = [name for name in imports if name.startswith("qt6") or name == "sfm_widgets.dll"]
            self.assertEqual(forbidden, [], f"Forbidden Qt/widgets imports in {rel}: {forbidden}")


@sfm_game.per_profile
class TestVguiModernStartup(unittest.TestCase):
    def _check_vgui_modern_boots_cleanly(self, profile):
        """Modern VGUI2 editor binds sfm_vgui.dll and stays alive cleanly."""
        retail = find_retail_sfm_game()
        if retail is None:
            self.skipTest("Retail Source Filmmaker content not found (set SFM_RETAIL_GAME to enable startup test).")

        log_paths = [DIST / "sfm-movie.log", DIST / "bin/sfm-movie.log"]
        for lp in log_paths:
            if lp.exists():
                lp.unlink()

        def read_logs() -> str:
            parts = []
            for lp in log_paths:
                if lp.is_file():
                    parts.append(lp.read_text(encoding="utf-8", errors="ignore"))
            return "\n".join(parts)

        env = sfm_game.launch_env(profile)
        proc = subprocess.Popen(
            [
                str(DIST / "sfm.exe"),
                *sfm_game.game_args(profile),
                "-sfm_vgui_modern",
                "-sfm_home",
                "-nosteam",
                "-novid",
                "-nohltv",
                "-noreplay",
                "-nopreloadmodels",
                "-norebuildaudiocache",
                "-nosound",
                "-nomouse",
                "-windowed",
                "-w", "1280",
                "-h", "720",
                "+fps_max", "60",
            ],
            cwd=str(DIST),
            env=env,
        )
        try:
            deadline = time.monotonic() + 25.0
            bound = False
            ready = False
            while time.monotonic() < deadline:
                rc = proc.poll()
                if rc is not None:
                    self.fail(f"sfm.exe (Modern VGUI) exited prematurely with code {rc}\nLog:\n{read_logs()}")
                text = read_logs()
                if "[SFM ABI] Bound sfm_vgui.dll" in text:
                    bound = True
                if "[SFM startup] Modern VGUI editor ready" in text:
                    ready = True
                if bound and ready:
                    break
                time.sleep(0.25)
            self.assertTrue(bound, f"sfm.exe did not log '[SFM ABI] Bound sfm_vgui.dll' within 25s\nLog:\n{read_logs()}")
            self.assertTrue(ready, f"sfm.exe did not log '[SFM startup] Modern VGUI editor ready' within 25s\nLog:\n{read_logs()}")
            # Keep alive for 1s to verify VGui_PreSimulate / PerformLayout / Paint do not crash.
            time.sleep(1.0)
            rc = proc.poll()
            if rc is not None:
                self.fail(f"sfm.exe (Modern VGUI) crashed after ready with code {rc}\nLog:\n{read_logs()}")
        finally:
            terminate_tree(proc)


if __name__ == "__main__":
    unittest.main()
