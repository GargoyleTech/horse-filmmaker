"""Harness for the live Qt editor UI probes ported from ``64/build/x64_qt6/roundNNN.py``.

Each round script (kept verbatim in ``tests/ui/rounds``) patches a ``probeNNN``
method plus a QtPump hook into ``editor.cpp``. The patched editor is built as a
probe ``sfm_widgets.dll`` and loaded into a live ``sfm.exe`` session. The probe
drives the real editor (menus, dialogs, playback, timeline, undo...) and writes
``CHECK name: PASS|FAIL|SKIP`` / ``PASS ...`` / ``FAIL ...`` lines plus ``DONE``
to ``report.log``.

The harness runs those scripts against 64-final unchanged except for paths:
* ``editor``      -> ``src/editor/qt`` (64-final editor sources)
* ``rt``          -> ``tests/ui/shim`` (stand-in ``stage.py`` / ``launch.py``)
* ``d.parent/'native'`` -> the folder holding ``qt-layout.ini`` (64-final root)
* the old ``cl`` + ``link @roundNNN.rsp`` call -> ``build()`` below, which
  reuses the exact compile and link commands ninja uses for ``sfm_widgets.dll``.
"""
from __future__ import annotations

import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import threading
from concurrent.futures import Future, ThreadPoolExecutor
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tests"))
import sfm_game  # noqa: E402

DIST = sfm_game.DIST
BUILD = Path(os.environ["SFM_BUILD"]).resolve() if os.environ.get("SFM_BUILD") else ROOT / "build/release"
EDITOR = ROOT / "src/editor/qt"
UI = Path(__file__).resolve().parent
SHIM = UI / "shim"
ROUNDS = UI / "rounds"
FIXTURE = UI / "fixtures/scout_history.dmx"
WORK = Path(os.environ["SFM_UI_WORK"]).resolve() if os.environ.get("SFM_UI_WORK") else ROOT / "build/ui_rounds"


def _work_dir(n: int, profile: "sfm_game.Profile") -> Path:
    return WORK / (f"round{n}" if profile is sfm_game.TF2 else f"{profile.key}/round{n}")
# Rounds whose probes need a multi-shot session (scrub past a shot end, shot A -> B):
# the original author staged retail mtt_heavy.dmx for these (64/build/x64_qt6/round312-fixture).
HEAVY_ROUNDS = {284, 312, 313, 317, 318}
HEAVY_SESSION = "tf_movies/elements/sessions/mtt_heavy/mtt_heavy.dmx"
# Rounds whose probes move the real pointer (SetCursorPos/SendInput): touching the
# mouse while they run spoils the result, so warn first (see _warn_pointer_takeover).
POINTER_ROUNDS = {312}
VCVARS = r"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
EDITOR_OBJ = r"src\editor\CMakeFiles\sfm_widgets_objs.dir\qt\editor.cpp.obj"

VERDICT = re.compile(r"^(?:CHECK ([^:\n]+): )?(PASS|FAIL|SKIP)\b(.*)$", re.M)


def available_rounds() -> list[int]:
    return sorted(int(p.stem[5:]) for p in ROUNDS.glob("round*.py"))


def missing_prerequisites() -> str | None:
    if not (DIST / "sfm.exe").is_file():
        return "dist/sfm.exe not staged (run scripts/stage.py)"
    if not (BUILD / "build.ninja").is_file():
        return "build/release not configured (cmake --preset release)"
    if not Path(VCVARS).is_file():
        return "MSVC Build Tools 18 (vcvars64.bat) not found"
    if not FIXTURE.is_file():
        return "tests/ui/fixtures/scout_history.dmx missing"
    return None


def _ninja_commands() -> tuple[str, str]:
    out = subprocess.run(["ninja", "-C", str(BUILD), "-t", "commands", r"bin\sfm_widgets.dll"],
                         capture_output=True, text=True, check=True).stdout.splitlines()
    compile_cmd = next(l for l in out if "/Fo" + EDITOR_OBJ in l)
    link_cmd = out[-1]
    assert "vs_link_dll" in link_cmd and EDITOR_OBJ in link_cmd, link_cmd[:200]
    return compile_cmd, link_cmd


def _sha(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def build(name: str) -> None:
    """Compile ``<cwd>/<name>.cpp`` into ``<cwd>/<name>.dll`` like ninja builds sfm_widgets.dll."""
    work = Path.cwd()
    cpp, dll = work / f"{name}.cpp", work / f"{name}.dll"
    key = _sha(cpp) + _sha(BUILD / "bin/sfm_widgets.dll")
    stamp = work / f"{name}.buildkey"
    if dll.is_file() and stamp.is_file() and stamp.read_text() == key:
        print(f"{name}: probe DLL up to date", flush=True)
        return
    compile_cmd, link_cmd = _ninja_commands()
    src = str(EDITOR / "editor.cpp")
    assert f'"{src}"' in compile_cmd
    compile_cmd = (compile_cmd.replace(f'"{src}"', f'"{cpp}"')
                   .replace("/Fo" + EDITOR_OBJ, f'/Fo"{work / (name + ".obj")}"')
                   .replace(" /showIncludes", ""))
    compile_cmd = re.sub(r"/Fd\S+", lambda m: f'/Fd"{work / (name + "-cl.pdb")}"', compile_cmd)
    intdir = work / "intdir"
    intdir.mkdir(exist_ok=True)
    link_cmd = (link_cmd.replace(EDITOR_OBJ, f'"{work / (name + ".obj")}"')
                .replace(r"/out:bin\sfm_widgets.dll", f'/out:"{dll}"')
                .replace(r"/implib:lib\sfm_widgets.lib", f'/implib:"{work / (name + ".lib")}"')
                .replace(r"/pdb:bin\sfm_widgets.pdb", f'/pdb:"{work / (name + ".pdb")}"'))
    link_cmd = re.sub(r"--intdir=\S+", lambda m: f'--intdir="{intdir}"', link_cmd)
    script = work / f"{name}-build.cmd"
    # A batch file expands %VAR% (empty when unset), unlike ninja's cmd /C;
    # keep literal percents such as /PDBALTPATH:%_PDB% for the linker.
    compile_cmd, link_cmd = compile_cmd.replace("%", "%%"), link_cmd.replace("%", "%%")
    script.write_text(f'@call "{VCVARS}" >nul\r\ncd /d "{BUILD}"\r\n{compile_cmd}\r\nif errorlevel 1 exit /b 1\r\n{link_cmd}\r\n',
                      encoding="utf8")
    log = work / f"{name}-build.log"
    with log.open("w", encoding="utf8") as f:
        rc = subprocess.run(["cmd", "/d", "/c", str(script)], stdout=f, stderr=subprocess.STDOUT).returncode
    if rc or not dll.is_file():
        tail = "\n".join(log.read_text(errors="replace").splitlines()[-25:])
        raise RuntimeError(f"{name} probe build failed (see {log}):\n{tail}")
    stamp.write_text(key)
    # The ~280 MB object (and the compiler's own PDB) is dead weight once linked;
    # a full run leaves dozens of them behind otherwise.
    for leftover in (work / f"{name}.obj", work / f"{name}-cl.pdb", work / f"{name}.ilk"):
        leftover.unlink(missing_ok=True)
    shutil.rmtree(intdir, ignore_errors=True)


def _rewrite(text: str, n: int) -> str:
    replacements = [
        ("editor=root/'modules/x64_qt/editor'", f"editor=Path(r'{EDITOR}')"),
        ("rt=root/'modules/x64_runtime'", f"rt=Path(r'{SHIM}')"),
        ("d.parent/'native'", f"Path(r'{ROOT}')"),
        (f"subprocess.run(f'call \"{{vc}}\" >nul && {{flags}} /c round{n}.cpp > round{n}-build.log 2>&1 && link @round{n}.rsp',shell=True,check=True)",
         f"__import__('ui_harness').build('round{n}')"),
    ]
    for old, new in replacements:
        if old not in text and old.startswith("d.parent"):
            continue
        assert old in text, f"round{n}: anchor not found: {old[:60]}"
        text = text.replace(old, new)
    return text


# The editor keeps its preferences (recent files, window geometry, layouts,
# options) in these files beside the install. A round must neither see the
# previous round's leftovers nor leave its own in the user's settings.
USER_SETTINGS = ("qt-layout.ini", "qt-options.ini", "sfm-options.ini", "vgui-layout.ini", "qt-scripts.ini", "qt-script-workspace.ini")


def _snapshot_settings() -> dict[str, bytes | None]:
    return {name: (ROOT / name).read_bytes() if (ROOT / name).is_file() else None for name in USER_SETTINGS}


def _put_back_settings(saved: dict[str, bytes | None]) -> None:
    for name, data in saved.items():
        path = ROOT / name
        if data is None:
            path.unlink(missing_ok=True)
        elif not path.is_file() or path.read_bytes() != data:
            path.write_bytes(data)


def _restore_widgets() -> None:
    clean = BUILD / "bin/sfm_widgets.dll"
    dest = DIST / "bin/sfm_widgets.dll"
    if clean.is_file() and (not dest.is_file() or _sha(dest) != _sha(clean)):
        shutil.copy2(clean, dest)


@dataclass
class RoundResult:
    round: int
    report: str = ""
    launch: dict = field(default_factory=dict)
    output: str = ""

    @property
    def verdicts(self) -> list[tuple[str, str, str]]:
        return [(m.group(1) or m.group(3).strip()[:80], m.group(2), m.group(0)) for m in VERDICT.finditer(self.report)]

    @property
    def finished(self) -> bool:
        return bool(re.search(r"^(DONE|END)\b", self.report, re.M)) or (bool(self.launch) and not self.launch.get("timed_out"))

    def problems(self) -> list[str]:
        out = []
        if self.launch.get("blocked"):
            return ["another Source engine game (SFM/TF2/Portal 2) held hl2_singleton_mutex for 2 minutes; close it and rerun"]
        if not self.launch:
            out.append("editor was never launched")
        if not self.report:
            out.append("no report.log written (probe never ran)")
        fails = [line for _, v, line in self.verdicts if v == "FAIL"]
        out += [f"FAIL: {line[:300]}" for line in fails]
        if self.report and not any(v == "PASS" for _, v, _ in self.verdicts):
            out.append("report has no PASS verdicts")
        if self.report and not self.finished:
            out.append(f"probe did not finish (timed out after {self.launch.get('seconds')}s without DONE)")
        if self.launch.get("new_dumps"):
            out.append(f"crash dump(s) written: {self.launch['new_dumps']}")
        return out


def _reuse_probe(n: int, work: Path) -> None:
    """The probe DLL does not depend on the game profile: seed this work dir with an up-to-date
    build from another profile's dir so build() can skip the multi-minute editor.cpp compile.

    A build key is sha(patched cpp) + sha(bin/sfm_widgets.dll). Only a key that ends with the
    current sfm_widgets.dll hash is fresh; a stale key left here by an earlier run must not
    block reuse (it used to, so every profile recompiled the same probe after each rebuild).
    """
    name = f"round{n}"
    widgets = BUILD / "bin/sfm_widgets.dll"
    if not widgets.is_file():
        return
    current = _sha(widgets)

    def fresh(d: Path) -> bool:
        key = d / f"{name}.buildkey"
        return key.is_file() and (d / f"{name}.dll").is_file() and key.read_text().endswith(current)

    if fresh(work):
        return
    for other in [_probe_dir(n)] + [_work_dir(n, p) for p in sfm_game.ALL]:
        if other != work and fresh(other):
            for suffix in (".cpp", ".dll", ".buildkey"):
                shutil.copy2(other / f"{name}{suffix}", work / f"{name}{suffix}")
            return


def _warn_pointer_takeover(n: int, profile: "sfm_game.Profile") -> None:
    """Give whoever is at the machine a visible heads-up before a round grabs the mouse.

    Prints a banner on the real console (unittest may be buffering stdout) and shows a
    topmost Windows message box that closes on its own after a countdown, so unattended
    runs never block. ``SFM_UI_POINTER_WARN_SECONDS`` sets the countdown (default 5; 0 = off).
    """
    try:
        secs = int(os.environ.get("SFM_UI_POINTER_WARN_SECONDS", "5"))
    except ValueError:
        secs = 5
    if secs <= 0:
        return
    msg = (f"SFM UI test round{n} [{profile.key}] is about to take over the mouse pointer "
           f"for about a minute. Please don't touch the mouse or keyboard until the SFM window closes.")
    banner = "\n" + "!" * 78 + f"\n!! {msg}\n!! Starting in {secs} s.\n" + "!" * 78 + "\n"
    try:
        sys.__stderr__.write(banner)
        sys.__stderr__.flush()
    except Exception:
        pass
    if sys.platform != "win32":
        import time
        time.sleep(secs)
        return
    import ctypes
    MB_OK, MB_ICONWARNING, MB_TOPMOST, MB_SETFOREGROUND = 0x0, 0x30, 0x40000, 0x10000
    flags = MB_OK | MB_ICONWARNING | MB_TOPMOST | MB_SETFOREGROUND
    # MessageBoxTimeoutW (user32, undocumented but stable since XP) closes itself after
    # the countdown; pressing OK just starts the round sooner.
    try:
        ctypes.windll.user32.MessageBoxTimeoutW(None, msg + f"\n\n(This closes and the test starts in {secs} s.)",
                                               "SFM tests: mouse takeover", flags, 0, secs * 1000)
    except Exception:
        import time
        time.sleep(secs)


def _probe_dir(n: int) -> Path:
    return WORK / "_probes" / f"round{n}"


def _script_env() -> dict[str, str]:
    env = os.environ.copy()
    # Other tests (test_abi's embedded Python 2.7 check) can leave PYTHONHOME/PYTHONPATH
    # pointing at dist/bin/python27; never let that leak into the Python 3 round scripts.
    for k in ("PYTHONHOME", "PYTHONPATH", "PYTHONSTARTUP", "PYTHONNOUSERSITE"):
        env.pop(k, None)
    env["PYTHONPATH"] = os.pathsep.join([str(SHIM), str(UI), str(UI.parent)])
    env["SFM_UI_DIST"] = str(DIST)
    env["SFM_UI_INCLUDES"] = str(EDITOR)
    return env


def _write_round_inputs(n: int, work: Path, widgets: Path) -> Path:
    """The rewritten round script plus the inputs the old scripts expect beside themselves."""
    work.mkdir(parents=True, exist_ok=True)
    script = work / f"round{n}.py"
    script.write_text(_rewrite((ROUNDS / f"round{n}.py").read_text(encoding="utf8"), n), encoding="utf8")
    (work / "ifm_host.lib").write_bytes(b"")
    (work / "widgets.rsp").write_text("ifm_host.lib qt_shell.obj sfm_widgets.dll sfm_widgets.map\n")
    shutil.copy2(widgets, work / "sfm_widgets.dll")
    return script


def _prebuild_one(n: int) -> None:
    """Run only the round script's ``build`` step, in a folder shared by all profiles."""
    work = _probe_dir(n)
    script = _write_round_inputs(n, work, BUILD / "bin/sfm_widgets.dll")
    # Below-normal priority (inherited by cl/link): the background compiles must not starve
    # the editor a round is driving, or its load and probe timeouts trip under the build load.
    flags = getattr(subprocess, "BELOW_NORMAL_PRIORITY_CLASS", 0)
    proc = subprocess.run([sys.executable, "-u", str(script), "build"], cwd=str(work), env=_script_env(),
                          capture_output=True, text=True, errors="replace", timeout=1800,
                          creationflags=flags)
    if proc.returncode:
        raise RuntimeError(f"round{n} prebuild failed:\n{(proc.stdout + proc.stderr)[-3000:]}")


_prebuilds: dict[int, Future] = {}
_prebuild_lock = threading.Lock()


def start_prebuild(rounds: "list[int]") -> None:
    """Compile the probe DLLs of ``rounds`` in the background, in parallel and in the given
    order, so each round only waits for its own probe (see run_round). The probe does not
    depend on the game profile, so one build serves every profile.

    ``SFM_UI_BUILD_JOBS`` sets how many compile at once (default: a quarter of the CPUs,
    1-4; each editor.cpp compile is large). ``SFM_UI_BUILD_JOBS=0`` turns prebuilding off.
    """
    try:
        jobs = int(os.environ.get("SFM_UI_BUILD_JOBS", ""))
    except ValueError:
        jobs = max(1, min(4, (os.cpu_count() or 4) // 4))
    if jobs <= 0 or not (BUILD / "bin/sfm_widgets.dll").is_file():
        return
    _restore_widgets()
    with _prebuild_lock:
        todo = [n for n in rounds if n not in _prebuilds]
        if not todo:
            return
        pool = ThreadPoolExecutor(max_workers=jobs, thread_name_prefix="probe-build")
        for n in todo:
            _prebuilds[n] = pool.submit(_prebuild_one, n)
        pool.shutdown(wait=False)
    print(f"[ui rounds] prebuilding {len(todo)} probe DLL(s), {jobs} at a time", file=sys.__stderr__, flush=True)


def _wait_prebuild(n: int) -> None:
    fut = _prebuilds.get(n)
    if fut is None:
        return
    try:
        fut.result()
    except Exception as e:  # the round's own build step retries and reports the error
        print(f"[ui rounds] {e}", file=sys.__stderr__, flush=True)


def run_round(n: int, profile: "sfm_game.Profile | None" = None) -> RoundResult:
    profile = profile or sfm_game.current()
    work = _work_dir(n, profile)
    _wait_prebuild(n)
    _restore_widgets()
    script = _write_round_inputs(n, work, DIST / "bin/sfm_widgets.dll")
    _reuse_probe(n, work)
    result_file = work / "launch.json"
    result_file.unlink(missing_ok=True)
    before = {p.name for p in work.glob(f"round{n}-*") if p.is_dir()}

    env = _script_env()
    env["SFM_TEST_GAME"] = profile.key
    env["SFM_UI_RESULT"] = str(result_file)
    # Fresh copy each run: probes save the session and write output folders
    # beside it, which must never land in the source tree or retail content.
    source = FIXTURE
    if n in HEAVY_ROUNDS or str(n) in os.environ.get("SFM_UI_HEAVY", "").split(","):
        sys.path.insert(0, str(UI.parent))
        from test_qt_editor import find_retail_sfm_game
        retail = find_retail_sfm_game()
        if retail is None or not (retail / HEAVY_SESSION).is_file():
            raise RuntimeError(f"round{n} needs retail {HEAVY_SESSION}")
        source = retail / HEAVY_SESSION
    fixture_dir = work / "fixture"
    shutil.rmtree(fixture_dir, ignore_errors=True)
    fixture_dir.mkdir(parents=True)
    fixture = fixture_dir / source.name
    shutil.copy2(source, fixture)
    env[f"FRAME{n}"] = str(fixture)
    saved_settings = _snapshot_settings()
    if n in POINTER_ROUNDS:
        _warn_pointer_takeover(n, profile)
    try:
        proc = subprocess.run([sys.executable, "-u", str(script), "build", "run"], cwd=str(work), env=env,
                              capture_output=True, text=True, errors="replace", timeout=1800)
        output = proc.stdout + proc.stderr
    finally:
        _restore_widgets()
        _put_back_settings(saved_settings)
    res = RoundResult(n, output=output)
    if result_file.is_file():
        res.launch = json.loads(result_file.read_text())
    new = sorted((p for p in work.glob(f"round{n}-*") if p.is_dir() and p.name not in before), key=lambda p: p.stat().st_mtime)
    if new and (new[-1] / "report.log").is_file():
        res.report = (new[-1] / "report.log").read_text(encoding="utf8", errors="replace")
    return res


if __name__ == "__main__":
    for arg in sys.argv[1:] or [str(n) for n in available_rounds()]:
        r = run_round(int(arg))
        print(f"round{r.round}: launch={r.launch} verdicts={len(r.verdicts)}")
        for p in r.problems():
            print("  ", p)
        if not r.launch:
            print(r.output[-3000:])
