"""Live Qt editor UI probes (round282-round321); see tests/ui/ui_harness.py.

Set SFM_UI_ROUNDS=282,310 or none; SFM_TEST_GAMES selects profiles.
Round 312 takes the real mouse and runs only when explicitly named in SFM_UI_ROUNDS.
"""
import os
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent / "ui"))
import sandbox  # noqa: E402
import ui_harness  # noqa: E402
import sfm_game  # noqa: E402
from test_qt_editor import find_retail_sfm_game  # noqa: E402


# The games whose client.dll, server.dll or content can change what a round checks. The editor
# itself is the same in all of them, so a round about menus, the timeline or session data needs
# one. Together, every game still opens a session, draws it and exports from it.
EDITOR_ONLY = (sfm_game.TF2,)
GAMES = {
    **dict.fromkeys((282, 283, 284, 285, 286, 288, 290, 291, 292, 297, 300, 303, 304, 306, 310, 314, 318, 321), EDITOR_ONLY),
    312: (sfm_game.TF_MOVIES,),
    313: (sfm_game.PORTAL2, sfm_game.HL2),  # 319 visits the same shots in TF Movies
    315: (sfm_game.PORTAL2,),
    # An export takes a path through client.dll that the viewports do not take. 286, 297 and 306 export from TF2.
    316: (sfm_game.TF_MOVIES, sfm_game.PORTAL2, sfm_game.HL2),
    317: (sfm_game.TF2, sfm_game.PORTAL2, sfm_game.HL2),  # TF Movies shares TF2's rendering code
    319: (sfm_game.TF_MOVIES,),
    320: (sfm_game.TF2, sfm_game.PORTAL2, sfm_game.HL2),  # loads levels; TF Movies shares TF2's DLLs
}
# Run twice in the same folder: the second start reads the shader cache, config.cfg, sound cache and
# settings which the first one wrote, like every start of a user but the first.
TWICE = {(313, "hl2")}


def _selected() -> list[int]:
    raw = os.environ.get("SFM_UI_ROUNDS", "").strip().lower()
    rounds = ui_harness.available_rounds()
    if raw in ("none", "0", "off"):
        return []
    if raw:
        wanted = {int(x) for x in raw.replace(" ", "").split(",") if x}
        return [n for n in rounds if n in wanted]
    return [n for n in rounds if n not in ui_harness.POINTER_ROUNDS]


class TestUiRounds(unittest.TestCase):
    live = True  # tests/run.py: starts sfm.exe
    alone = ui_harness.POINTER_ROUNDS

    @classmethod
    def setUpClass(cls):
        if find_retail_sfm_game() is None:
            raise unittest.SkipTest("Retail Source Filmmaker content not found (set SFM_RETAIL_GAME).")
        why = ui_harness.missing_prerequisites()
        if why:
            raise unittest.SkipTest(why)


def _make(n: int, profile):
    def test(self):
        result = ui_harness.run_round(n, profile)
        problems = result.problems()
        if not problems and (n, profile.key) in TWICE:
            result = ui_harness.run_round(n, profile, again=True)
            problems = [f"second start: {p}" for p in result.problems()]
        if problems:
            detail = "\n".join(problems)
            if not result.launch:
                detail += "\n--- harness output ---\n" + result.output[-4000:]
            self.fail(f"round{n} [{profile.key}] ({len(result.verdicts)} verdicts):\n{detail}")
    test.__doc__ = f"Live editor UI probe round{n} [{profile.key}]"
    return test


for _n in _selected():
    for _p in sfm_game.selected(GAMES.get(_n, sfm_game.ALL)):
        setattr(TestUiRounds, f"test_round{_n}_{_p.key}", _make(_n, _p))


if __name__ == "__main__":
    sandbox.ensure()
    unittest.main()
