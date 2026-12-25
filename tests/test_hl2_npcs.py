"""Live checks of Half-Life 2's NPCs in Game Mode (hl2_npcs.py): one test, and one map, for each."""
import sys
import unittest

import sandbox
import sfm_game
from test_qt_editor import find_retail_sfm_game

try:
    import hl2_npcs
except ImportError as e:  # psutil / pywin32 missing
    hl2_npcs = None
    _IMPORT_ERROR = str(e)


class TestHl2Npcs(unittest.TestCase):
    live = True  # tests/run.py: starts sfm.exe

    @classmethod
    def setUpClass(cls):
        if sys.platform != "win32" or hl2_npcs is None:
            raise unittest.SkipTest(f"Needs Windows, psutil and pywin32 ({_IMPORT_ERROR if hl2_npcs is None else sys.platform}).")
        if not (sfm_game.DIST / "sfm.exe").is_file():
            raise unittest.SkipTest("dist/sfm.exe not staged.")
        if find_retail_sfm_game() is None:
            raise unittest.SkipTest("Retail Source Filmmaker content not found (set SFM_RETAIL_GAME to enable live tests).")
        if not sfm_game.content_available(sfm_game.HL2):
            raise unittest.SkipTest("Retail hl2 content not installed.")


def _make(name: str):
    def test(self):
        failures = hl2_npcs.check([name])
        self.assertEqual(failures, [], "\n".join(failures))

    test.__doc__ = f"{name} in Half-Life 2's Game Mode"
    return test


if hl2_npcs and sfm_game.HL2 in sfm_game.selected((sfm_game.HL2,)):
    for _name in hl2_npcs.CHECKS:
        setattr(TestHl2Npcs, f"test_npc_{_name}", _make(_name))
elif hl2_npcs is None:
    TestHl2Npcs.test_npc = lambda self: None  # setUpClass skips it and says what is missing


if __name__ == "__main__":
    sandbox.ensure()
    unittest.main()
