"""Live checks of picture faults that were fixed (picture_faults.py): one test for each."""
import sys
import tempfile
import unittest
from pathlib import Path

import sandbox
import sfm_game

try:
    import picture_faults
except ImportError as e:  # OpenCV, psutil or pywin32 missing
    picture_faults = None
    _IMPORT_ERROR = str(e)


class TestPictureFaults(unittest.TestCase):
    live = True  # tests/run.py: starts sfm.exe

    @classmethod
    def setUpClass(cls):
        if sys.platform != "win32" or picture_faults is None:
            raise unittest.SkipTest(f"Needs Windows, OpenCV, psutil and pywin32 ({_IMPORT_ERROR if picture_faults is None else sys.platform}).")
        if not (sfm_game.DIST / "sfm.exe").is_file():
            raise unittest.SkipTest("dist/sfm.exe not staged.")
        if picture_faults.GAME is None:
            raise unittest.SkipTest("Retail Source Filmmaker content not found (set SFM_RETAIL_GAME to enable live tests).")


def _make(name: str):
    def test(self):
        if name == "fullbright" and not sfm_game.content_available(sfm_game.HL2):
            self.skipTest("Retail hl2 content not installed.")
        with tempfile.TemporaryDirectory(prefix="sfm-picture-") as folder:
            picture_faults.CHECKS[name](Path(folder))

    test.__doc__ = f"{name}: see picture_faults.py"
    return test


# "fullbright" needs an HL2 map; the others open stock sessions of TF Movies.
if picture_faults and sfm_game.selected((sfm_game.TF_MOVIES,)):
    for _name in picture_faults.CHECKS:
        if _name != "fullbright" or sfm_game.HL2 in sfm_game.selected((sfm_game.HL2,)):
            setattr(TestPictureFaults, f"test_picture_{_name}", _make(_name))
elif picture_faults is None:
    TestPictureFaults.test_picture = lambda self: None  # setUpClass skips it and says what is missing


if __name__ == "__main__":
    sandbox.ensure()
    unittest.main()
