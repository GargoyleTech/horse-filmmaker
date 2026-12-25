"""Run sound_info_checks.exe (tests/sound_info.cpp) for current and legacy SoundInfo_t wire layouts."""
import subprocess
import unittest

from sfm_game import ROOT

CHECKS = ROOT / "build/release/bin/sound_info_checks.exe"


class TestSoundInfo(unittest.TestCase):
    def test_legacy_and_current_layouts(self):
        """a pre-v5 demo's sound stream still decodes, and the current layout round-trips"""
        if not CHECKS.is_file():
            self.skipTest(f"{CHECKS.name} not built (ninja -C build/release sound_info_checks).")
        result = subprocess.run([str(CHECKS)], cwd=CHECKS.parent, capture_output=True, text=True, timeout=60)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn("layouts OK", result.stdout)


if __name__ == "__main__":
    unittest.main()
