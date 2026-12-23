"""Stand-in for 64/modules/x64_qt/qt6.py: the round scripts only need ``includes``."""
import os


def includes():
    return [p for p in os.environ["SFM_UI_INCLUDES"].split(os.pathsep) if p]
