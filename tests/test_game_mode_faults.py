"""Live checks of fixed Game Mode faults (game_mode_faults.py) for each selected game profile."""
import sys
import unittest

import sandbox
import sfm_game
from test_qt_editor import find_retail_sfm_game

try:
    import game_mode_faults
except ImportError as e:  # psutil / pywin32 missing
    game_mode_faults = None
    _IMPORT_ERROR = str(e)


@sfm_game.per_profile
class TestGameModeFaults(unittest.TestCase):
    def _check_game_mode_faults(self, profile):
        """saves, props, guns, bodies, level changes and Portal 2's elevator script work in Game Mode"""
        if sys.platform != "win32" or game_mode_faults is None:
            self.skipTest(f"Needs Windows, psutil and pywin32 ({_IMPORT_ERROR if game_mode_faults is None else sys.platform}).")
        if not (sfm_game.DIST / "sfm.exe").is_file():
            self.skipTest("dist/sfm.exe not staged.")
        if find_retail_sfm_game() is None:
            self.skipTest("Retail Source Filmmaker content not found (set SFM_RETAIL_GAME to enable live tests).")
        if not sfm_game.content_available(profile):
            self.skipTest(f"Retail {profile.key} content not installed.")
        failures = game_mode_faults.check(profile)
        self.assertEqual(failures, [], "\n".join(failures))


if __name__ == "__main__":
    sandbox.ensure()
    unittest.main()
