"""SoundInfo_t wire layouts: tests/sound_info.cpp, built as sound_info_checks.exe by ninja.

Server-sent soundentries now carry their 32-bit name hash, with nFlags ahead of nSoundNum. Demos
recorded before DEMO_PROTOCOL_SOUND_SCRIPTHANDLES (5) keep the stock layout (a 13-bit index
first); the check encodes a message of sounds in that layout and decodes it the way
CClientState::ProcessSounds does for such a demo, and round-trips the current layout.
"""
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
