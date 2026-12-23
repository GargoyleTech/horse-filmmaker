"""Verification for legacy VGUI x64 editor fallback mode (-sfm_vgui)."""
import os
from pathlib import Path
import subprocess
import time
import unittest

import sfm_game
from sfm_game import DIST, ROOT
from test_qt_editor import find_retail_sfm_game, terminate_tree


class TestVguiFallback(unittest.TestCase):
    def test_vgui_fallback_binaries_staged(self):
        self.assertTrue((DIST / "bin/tools/ifm_vgui.dll").is_file())

    def test_vgui_fallback_imports_no_qt(self):
        import pefile
        pe = pefile.PE(str(DIST / "bin/tools/ifm_vgui.dll"), fast_load=True)
        pe.parse_data_directories([pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]])
        qt = [e.dll.decode() for e in getattr(pe, "DIRECTORY_ENTRY_IMPORT", []) if e.dll.lower().startswith(b"qt")]
        self.assertEqual(qt, [], "The VGUI editor must not load Qt")


@sfm_game.per_profile
class TestVguiFallbackStartup(unittest.TestCase):
    def _check_vgui_fallback_startup(self, profile):
        """Legacy -sfm_vgui editor stays up past ifm_vgui.dll init"""
        retail = find_retail_sfm_game()
        if retail is None:
            self.skipTest("Retail Source Filmmaker content not found (set SFM_RETAIL_GAME to enable startup test).")

        env = sfm_game.launch_env(profile)
        env.setdefault("SFM_RETAIL_GAME", str(retail))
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
                "-nosound",
                "-sfm_vgui",
                "-windowed",
                "-w", "1024",
                "-h", "768",
            ],
            cwd=str(DIST),
            env=env,
        )
        try:
            # Verify sfm.exe stays alive cleanly past VGUI/ifm_vgui.dll initialization
            time.sleep(8.0)
            rc = proc.poll()
            self.assertIsNone(rc, f"sfm.exe (-sfm_vgui) exited prematurely with code {rc}")
        finally:
            terminate_tree(proc)


if __name__ == "__main__":
    unittest.main()
