"""Create a private hard-linked copy of dist/ per live test run (real files for writable state).

    python tests/sandbox.py <command> [arguments...]
"""
from __future__ import annotations

import contextlib
import os
import shutil
import sys
import tempfile
import time
from pathlib import Path
from typing import IO

import desktop

ROOT = Path(__file__).resolve().parents[1]
BASE = Path(os.environ.get("SFM_TEST_BASE") or os.environ.get("SFM_DIST") or ROOT / "dist").resolve()
LIVE = ROOT / "build/live"
MARK = "SFM_TEST_BASE"  # set in a run that has its own copy: the dist/ it was made from

ASSETS = next((p for p in (BASE.parent / "assets", ROOT / "assets") if p.is_dir()), ROOT / "assets")
MODS = ("usermod", "tf", "tf_movies", "portal2", "hl2")
FOLDERS = ("bin", "iconengines", "imageformats", "platforms", "speech", *MODS)  # what stage.py makes
SKIPPED = {".log", ".mdmp", ".ini", ".tmp"}
# Written in place by a run (the UI rounds swap in their probe), so never linked.
REPLACED = {"bin/sfm_widgets.dll"}
LINKED = {".dll", ".exe", ".pdb", ".pyd", ".py", ".bin", ".vpk", ".vcs"}


def _files(base: Path) -> list[Path]:
    """The staged files of ``base``, relative to it, without what earlier runs or the user added:
    of a mod folder that is its bin/ and what assets/ has for it."""
    out = []
    for folder, dirs, names in os.walk(base):
        rel = Path(folder).relative_to(base)
        if not rel.parts:
            dirs[:] = [d for d in dirs if d in FOLDERS]
        elif rel.parts[0] in MODS and rel.parts[1:2] != ("bin",):
            dirs[:] = [d for d in dirs if (ASSETS / rel / d).is_dir() or rel / d == Path(rel.parts[0], "bin")]
            names = [n for n in names if (ASSETS / rel / n).is_file()]
        out += [rel / n for n in names if Path(n).suffix.lower() not in SKIPPED]
    return out


_owned: dict[Path, IO] = {}  # an open file in each copy of this process: nobody can delete it


def _abandoned(folder: Path) -> bool:
    """Whether the run that made ``folder`` has ended. Its mark goes away with the question."""
    try:
        (folder / "owner").unlink()
        return True
    except FileNotFoundError:
        return time.time() - folder.stat().st_mtime > 60  # else it is being made right now
    except OSError:
        return False


def clean() -> None:
    """Delete copies that interrupted runs left behind."""
    for folder in LIVE.glob("*"):
        with contextlib.suppress(OSError):
            if _abandoned(folder):
                shutil.rmtree(folder, ignore_errors=True)


def make(name: str = "", base: Path = BASE) -> Path:
    """Create a copy of ``base`` in a new folder of build/live and return it (``.../dist``)."""
    LIVE.mkdir(parents=True, exist_ok=True)
    dist = Path(tempfile.mkdtemp(prefix=f"{name or 'run'}-", dir=LIVE)) / "dist"
    _owned[dist] = (dist.parent / "owner").open("w")
    try:
        _fill(dist, base)
    except BaseException:
        remove(dist)
        raise
    return dist


def _fill(dist: Path, base: Path) -> None:
    made = set()
    for rel in _files(base):
        source, target = base / rel, dist / rel
        if rel.parent not in made:
            target.parent.mkdir(parents=True, exist_ok=True)
            made.add(rel.parent)
        if rel.name == "gameinfo.txt" and (ASSETS / rel).is_file():
            source = ASSETS / rel  # without the user's own mounts
        if rel.suffix.lower() in LINKED and rel.as_posix() not in REPLACED:
            try:
                os.link(source, target)
                continue
            except OSError:  # on another drive
                pass
        shutil.copy2(source, target)
    for mod in MODS:
        if (dist / mod / "gameinfo.txt").is_file():
            (dist / mod / "elements/sessions").mkdir(parents=True, exist_ok=True)


def remove(dist: Path) -> None:
    """Delete a copy made by ``make``. Deleting a hard link leaves the staged file alone."""
    folder = dist.parent
    assert folder.parent == LIVE and dist.name == "dist", dist
    if dist in _owned:
        _owned.pop(dist).close()
    for wait in (0.2, 0.5, 1, 2, 4, 8, 15, 30, 0):  # a closed sfm.exe holds its files a while on a busy PC
        shutil.rmtree(folder, ignore_errors=True)
        if not folder.exists():
            return
        time.sleep(wait)
    print(f"{folder} is still in use; the next run deletes it", file=sys.stderr)


def fingerprint(base: Path = BASE) -> dict[str, tuple[int, int]]:
    """Size and time of every linked file, to prove that no run wrote through a link."""
    return {str(rel): ((base / rel).stat().st_size, (base / rel).stat().st_mtime_ns)
            for rel in _files(base) if rel.suffix.lower() in LINKED}


def environment(dist: Path) -> dict[str, str]:
    temp = dist.parent / "temp"  # some temporary files have fixed names
    temp.mkdir(exist_ok=True)
    env = os.environ.copy()
    env.update({"SFM_DIST": str(dist), MARK: str(BASE), "SFM_TEST_ALLOW_MULTIPLE": "1", "TEMP": str(temp), "TMP": str(temp)})
    return env


def run(command: list[str], name: str = "", output=None, cwd=None, timeout: float | None = None,
        env: dict | None = None, on_exit=None) -> int:
    """Run ``command`` with a dist/ and a desktop of its own. ``on_exit(dist)`` can collect files."""
    dist = make(name)
    try:
        code = desktop.run(command, None if desktop.wanted() else desktop.ON_SCREEN,
                           {**environment(dist), **(env or {})}, output, cwd, timeout, end_all=True)
        if on_exit:
            on_exit(dist)
        return code
    finally:
        remove(dist)


def ensure() -> None:
    """Call first in a live test script: runs the script again with a dist/ and a desktop of its
    own, if it has none yet, and exits with its result."""
    if not os.environ.get(MARK):
        clean()
        sys.exit(run([sys.executable, *sys.orig_argv[1:]], Path(sys.argv[0]).stem))


if __name__ == "__main__":
    if not sys.argv[1:]:
        sys.exit(__doc__)
    sys.exit(run(sys.argv[1:]))
