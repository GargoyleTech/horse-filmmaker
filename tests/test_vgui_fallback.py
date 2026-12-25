"""Live startup smoke test for the legacy VGUI editor (-sfm_vgui). test_abi.py checks its imports."""
import subprocess
import time
import unittest

import sandbox
import sfm_game
from sfm_game import DIST
from test_qt_editor import find_retail_sfm_game, terminate_tree


@sfm_game.per_profile
class TestVguiFallbackStartup(unittest.TestCase):
    games = (sfm_game.TF2,)

    def _check_vgui_fallback_startup(self, profile):
        """Legacy -sfm_vgui editor shows its window and stays up"""
        try:
            import live_game
            import win32gui
            import win32process
        except ImportError as e:
            self.skipTest(f"Needs Windows and pywin32 ({e}).")
        retail = find_retail_sfm_game()
        if retail is None:
            self.skipTest("Retail Source Filmmaker content not found (set SFM_RETAIL_GAME to enable startup test).")

        env = sfm_game.launch_env(profile)
        env.setdefault("SFM_RETAIL_GAME", str(retail))
        proc = subprocess.Popen(
            [str(DIST / "sfm.exe"), *sfm_game.game_args(profile), "-nosteam", "-novid", "-nohltv", "-noreplay",
             "-nopreloadmodels", "-norebuildaudiocache", "-nosound", "-sfm_vgui", "-windowed", "-w", "1024", "-h", "768"],
            cwd=str(DIST), env=env)

        def ready() -> bool:
            shown = []
            win32gui.EnumWindows(lambda hwnd, _: shown.append(hwnd) if win32gui.IsWindowVisible(hwnd) and
                                 win32gui.GetClassName(hwnd) == "Valve001" and
                                 win32process.GetWindowThreadProcessId(hwnd)[1] == proc.pid else None, None)
            return bool(shown) and (DIST / "bin/tools/ifm_vgui.dll").resolve() in live_game.modules(proc.pid)

        try:
            deadline = time.monotonic() + 90.0
            while not ready():
                self.assertIsNone(proc.poll(), f"sfm.exe (-sfm_vgui) exited with code {proc.returncode}")
                self.assertLess(time.monotonic(), deadline, "the legacy editor showed no window within 90 s")
                time.sleep(0.25)
            time.sleep(5.0)
            self.assertIsNone(proc.poll(), f"sfm.exe (-sfm_vgui) exited with code {proc.returncode} after it had started")
        finally:
            terminate_tree(proc)


if __name__ == "__main__":
    sandbox.ensure()
    unittest.main()
