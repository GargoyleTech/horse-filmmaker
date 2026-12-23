"""Live Qt editor UI action/menu probes ported from 64/build/x64_qt6 (round282-round312).

Each round builds a probe sfm_widgets.dll from the 64-final editor sources,
loads the retail-content Scout fixture session in sfm.exe, and lets the probe
drive the real editor UI (menus, dialogs, playback, timeline edits, undo,
exports, preferences). A round passes when its report has PASS verdicts, no
FAIL verdict, finishes (DONE/END or clean exit) and leaves no crash dump.
See tests/ui/ui_harness.py.

Set SFM_UI_ROUNDS=282,310 to run a subset, or SFM_UI_ROUNDS=none to skip them.
Probe DLLs are prebuilt in parallel before the first round (SFM_UI_BUILD_JOBS).
Each round runs once per game profile (SFM_TEST_GAMES, see sfm_game.py).
"""
import os
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent / "ui"))
import ui_harness  # noqa: E402
import sfm_game  # noqa: E402
from test_qt_editor import find_retail_sfm_game  # noqa: E402


def _selected() -> list[int]:
    raw = os.environ.get("SFM_UI_ROUNDS", "").strip().lower()
    rounds = ui_harness.available_rounds()
    if raw in ("none", "0", "off"):
        return []
    if raw:
        wanted = {int(x) for x in raw.replace(" ", "").split(",") if x}
        return [n for n in rounds if n in wanted]
    return rounds


class TestUiRounds(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if find_retail_sfm_game() is None:
            raise unittest.SkipTest("Retail Source Filmmaker content not found (set SFM_RETAIL_GAME).")
        why = ui_harness.missing_prerequisites()
        if why:
            raise unittest.SkipTest(why)
        # Compile every selected round's probe DLL in parallel, in test order; each test
        # waits only for its own probe, so the first launches as soon as its build is done.
        ui_harness.start_prebuild(_selected())


def _make(n: int, profile):
    def test(self):
        result = ui_harness.run_round(n, profile)
        problems = result.problems()
        if problems:
            detail = "\n".join(problems)
            if not result.launch:
                detail += "\n--- harness output ---\n" + result.output[-4000:]
            self.fail(f"round{n} [{profile.key}] ({len(result.verdicts)} verdicts):\n{detail}")
    test.__doc__ = f"Live editor UI probe round{n} [{profile.key}]"
    return test


for _p in sfm_game.selected():
    for _n in _selected():
        setattr(TestUiRounds, f"test_round{_n}_{_p.key}", _make(_n, _p))


if __name__ == "__main__":
    unittest.main()
