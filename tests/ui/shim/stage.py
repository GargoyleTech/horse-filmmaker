"""Stand-in for 64/modules/x64_runtime/stage.py used by the ported round scripts.

The round scripts monkeypatch ``stage.modules`` so it copies their probe
``sfm_widgets.dll`` into ``stage.bin``; the shim ``launch.py`` calls it before
starting ``sfm.exe``. 64-final is already staged by ``scripts/stage.py``.
"""
import os
from pathlib import Path

root = Path(os.environ["SFM_UI_DIST"])
bin = root / "bin"
parent = root.parent


def modules(*args, **kw):
    return True
