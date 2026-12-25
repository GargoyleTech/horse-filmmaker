"""Live Game Mode hooks check (game_mode_hooks.py) for each selected game profile."""
import sys
import unittest

import sandbox
import sfm_game
from test_qt_editor import find_retail_sfm_game

try:
    import game_mode_hooks
except ImportError as e:  # pywin32 missing
    game_mode_hooks = None
    _IMPORT_ERROR = str(e)


@sfm_game.per_profile
class TestGameModeHooks(unittest.TestCase):
    def _check_game_mode_hooks(self, profile):
        """client.dll and server.dll register the profile's Game Mode hooks and they behave as designed"""
        if sys.platform != "win32" or game_mode_hooks is None:
            self.skipTest(f"Needs Windows and pywin32 ({_IMPORT_ERROR if game_mode_hooks is None else sys.platform}).")
        if not (sfm_game.DIST / "sfm.exe").is_file():
            self.skipTest("dist/sfm.exe not staged.")
        if find_retail_sfm_game() is None:
            self.skipTest("Retail Source Filmmaker content not found (set SFM_RETAIL_GAME to enable live tests).")
        if not sfm_game.content_available(profile):
            self.skipTest(f"Retail {profile.key} content not installed.")
        obs = game_mode_hooks.observe(profile)
        failures = game_mode_hooks.verify(obs)
        self.assertEqual(failures, [], "\n".join(game_mode_hooks.summary(obs)))


if __name__ == "__main__":
    sandbox.ensure()
    unittest.main()
