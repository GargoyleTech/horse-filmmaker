"""Stand-in for 64/modules/x64_runtime/stage.py; copies probe sfm_widgets.dll into stage.bin."""
import os
from pathlib import Path

root = Path(os.environ["SFM_UI_DIST"])
bin = root / "bin"
parent = root.parent


def modules(*args, **kw):
    return True
