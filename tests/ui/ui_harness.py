"""Harness for live Qt editor UI probes in tests/ui/rounds/roundNNN.py.

Rewrites round paths to src/editor/qt and tests/ui/shim, patches all probes into one
sfm_widgets.dll gated by SFM_TESTNNN, and runs them against a live sfm.exe session.
"""
from __future__ import annotations

import hashlib
import json
import msvcrt
import os
import re
import shutil
import subprocess
import sys
import time
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tests"))
import desktop  # noqa: E402
import sandbox  # noqa: E402
import sfm_game  # noqa: E402

DIST = sfm_game.DIST
BUILD = Path(os.environ["SFM_BUILD"]).resolve() if os.environ.get("SFM_BUILD") else ROOT / "build/release"
EDITOR = ROOT / "src/editor/qt"
UI = Path(__file__).resolve().parent
SHIM = UI / "shim"
ROUNDS = UI / "rounds"
FIXTURE = UI / "fixtures/scout_history.dmx"
SETTINGS = DIST.parent  # the editor's settings files are beside dist/
WORK = Path(os.environ["SFM_UI_WORK"]).resolve() if os.environ.get("SFM_UI_WORK") else ROOT / "build/ui_rounds"
PROBE = ROOT / "build/ui_rounds/_probe"


def _work_dir(n: int, profile: "sfm_game.Profile") -> Path:
    return WORK / (f"round{n}" if profile is sfm_game.TF2 else f"{profile.key}/round{n}")
# Rounds whose probes need a multi-shot session (scrub past a shot end, shot A -> B):
# the original author staged retail mtt_heavy.dmx for these (64/build/x64_qt6/round312-fixture).
HEAVY_ROUNDS = {284, 312, 313, 317, 318, 319}
HEAVY_SESSION = "tf_movies/elements/sessions/mtt_heavy/mtt_heavy.dmx"
# Rounds that move the real pointer (SetCursorPos/SendInput); run only when named in SFM_UI_ROUNDS,
# on the visible desktop, after _warn_pointer_takeover.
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


def _round_script(n: int, folder: Path, editor: Path) -> Path:
    """The round script with its paths replaced. Its own build step only patches: the compile and
    link call is dropped (see build_probe)."""
    text = (ROUNDS / f"round{n}.py").read_text(encoding="utf8")
    replacements = [
        ("editor=root/'modules/x64_qt/editor'", f"editor=Path(r'{editor}')"),
        ("rt=root/'modules/x64_runtime'", f"rt=Path(r'{SHIM}')"),
        ("d.parent/'native'", f"Path(r'{SETTINGS}')"),
        (f"subprocess.run(f'call \"{{vc}}\" >nul && {{flags}} /c round{n}.cpp > round{n}-build.log 2>&1 && link @round{n}.rsp',shell=True,check=True)",
         "pass"),
    ]
    for old, new in replacements:
        if old not in text and old.startswith("d.parent"):
            continue
        assert old in text, f"round{n}: anchor not found: {old[:60]}"
        text = text.replace(old, new)
    script = folder / f"round{n}.py"
    script.write_text(text, encoding="utf8")
    return script


def _patched_editor(rounds: list[int], folder: Path) -> str:
    """editor.cpp with the probes of all ``rounds``: each script patches the previous one's result."""
    source = folder / "editor"
    source.mkdir(parents=True, exist_ok=True)
    (source / "editor.cpp").write_bytes((EDITOR / "editor.cpp").read_bytes())
    (folder / "ifm_host.lib").write_bytes(b"")
    (folder / "widgets.rsp").write_text("ifm_host.lib qt_shell.obj sfm_widgets.dll sfm_widgets.map\n")
    for n in rounds:
        proc = subprocess.run([sys.executable, str(_round_script(n, folder, source)), "build"], cwd=folder,
                              env=_script_env(), capture_output=True, text=True, errors="replace")
        if proc.returncode:
            raise RuntimeError(f"round{n} could not patch editor.cpp:\n{(proc.stdout + proc.stderr)[-3000:]}")
        shutil.move(folder / f"round{n}.cpp", source / "editor.cpp")
    return (source / "editor.cpp").read_text(encoding="utf8")


def _compile(cpp: Path, dll: Path) -> None:
    """Compile and link ``cpp`` like ninja builds sfm_widgets.dll."""
    folder, name = cpp.parent, cpp.stem
    compile_cmd, link_cmd = _ninja_commands()
    src = str(EDITOR / "editor.cpp")
    assert f'"{src}"' in compile_cmd
    compile_cmd = (compile_cmd.replace(f'"{src}"', f'"{cpp}"')
                   .replace("/Fo" + EDITOR_OBJ, f'/Fo"{folder / (name + ".obj")}"')
                   .replace(" /showIncludes", " /cgthreads8"))  # the compiler uses 4 threads by default
    compile_cmd = re.sub(r"/Fd\S+", lambda m: f'/Fd"{folder / (name + "-cl.pdb")}"', compile_cmd)
    intdir = folder / "intdir"
    intdir.mkdir(exist_ok=True)
    link_cmd = (link_cmd.replace(EDITOR_OBJ, f'"{folder / (name + ".obj")}"')
                .replace(r"/out:bin\sfm_widgets.dll", f'/out:"{dll}"')
                .replace(r"/implib:lib\sfm_widgets.lib", f'/implib:"{folder / (name + ".lib")}"')
                .replace(r"/pdb:bin\sfm_widgets.pdb", f'/pdb:"{folder / (name + ".pdb")}"'))
    link_cmd = re.sub(r"--intdir=\S+", lambda m: f'--intdir="{intdir}"', link_cmd)
    script = folder / f"{name}-build.cmd"
    # A batch file expands %VAR% (empty when unset), unlike ninja's cmd /C;
    # keep literal percents such as /PDBALTPATH:%_PDB% for the linker.
    compile_cmd, link_cmd = compile_cmd.replace("%", "%%"), link_cmd.replace("%", "%%")
    script.write_text(f'@call "{VCVARS}" >nul\r\ncd /d "{BUILD}"\r\n{compile_cmd}\r\nif errorlevel 1 exit /b 1\r\n{link_cmd}\r\n',
                      encoding="utf8")
    log = folder / f"{name}-build.log"
    with log.open("w", encoding="utf8") as f:
        rc = subprocess.run(["cmd", "/d", "/c", str(script)], stdout=f, stderr=subprocess.STDOUT).returncode
    if rc or not dll.is_file():
        lines = [l for l in log.read_text(errors="replace").splitlines() if re.search(r"\berror\b", l)] or \
            log.read_text(errors="replace").splitlines()
        raise RuntimeError(f"probe build failed (see {log}):\n" + "\n".join(lines[:25]))
    # The ~280 MB object (and the compiler's own PDB) is dead weight once linked.
    for leftover in (folder / f"{name}.obj", folder / f"{name}-cl.pdb", folder / f"{name}.ilk"):
        leftover.unlink(missing_ok=True)
    shutil.rmtree(intdir, ignore_errors=True)


def build_probe(log=print) -> Path:
    """The probe DLL with every round in it, built once for each state of the rounds and the editor.
    Each has a folder of its own, so a run that is using one keeps it when another run builds."""
    folder = PROBE
    folder.mkdir(parents=True, exist_ok=True)
    with (folder / "lock").open("a+") as lock:  # another test run may be building it
        while True:
            try:
                lock.seek(0)
                msvcrt.locking(lock.fileno(), msvcrt.LK_NBLCK, 1)
                break
            except OSError:
                time.sleep(0.5)
        text = _patched_editor(available_rounds(), folder)
        state = hashlib.sha256(text.encode("utf8"))
        for file in (BUILD / "bin/sfm_widgets.dll", *sorted(p for p in EDITOR.parent.rglob("*") if p.suffix in (".inl", ".h"))):
            state.update(file.read_bytes())
        key = state.hexdigest()
        own = folder / key[:16]
        cpp, dll, complete = own / "probe.cpp", own / "probe.dll", own / "complete"
        if dll.is_file() and complete.is_file():
            complete.touch()
            return dll
        used = sorted(folder.glob("*/complete"), key=lambda p: p.stat().st_mtime)[-2:]
        for old in folder.glob("[0-9a-f]" * 16):
            if old / "complete" not in used:
                shutil.rmtree(old, ignore_errors=True)
        own.mkdir(exist_ok=True)
        started = time.monotonic()
        cpp.write_text(text, encoding="utf8")
        _compile(cpp, dll)
        complete.touch()
        log(f"[ui rounds] built the probe for {len(available_rounds())} rounds in {time.monotonic() - started:.0f} s")
        return dll


# The editor keeps its preferences (recent files, window geometry, layouts,
# options) in these files beside dist/. A round must not see the previous one's leftovers.
USER_SETTINGS = ("qt-layout.ini", "qt-options.ini", "sfm-options.ini", "vgui-layout.ini", "qt-scripts.ini", "qt-script-workspace.ini")


def _clear_settings() -> None:
    for name in USER_SETTINGS:
        (SETTINGS / name).unlink(missing_ok=True)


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
        """The probe wrote its last line."""
        return bool(re.search(r"^(DONE|END)\b", self.report, re.M))

    def problems(self) -> list[str]:
        out = []
        if self.launch.get("blocked"):
            return ["another Source engine game (SFM/TF2/Portal 2) held hl2_singleton_mutex for 2 minutes; close it and rerun"]
        if not self.launch:
            out.append("editor was never launched")
        if self.launch.get("never_opened"):
            out.append(f"the editor did not open the session within {self.launch['seconds']:.0f} s")
        if not self.report:
            out.append("no report.log written (probe never ran)")
        fails = [line for _, v, line in self.verdicts if v == "FAIL"]
        out += [f"FAIL: {line[:300]}" for line in fails]
        if self.report and not any(v == "PASS" for _, v, _ in self.verdicts):
            out.append("report has no PASS verdicts")
        if self.report and not self.finished:
            out.append(f"probe did not finish: no DONE after {self.launch.get('seconds')} s")
        if self.launch and not self.launch.get("timed_out") and self.launch.get("exit_code"):
            out.append(f"the editor ended with exit code {self.launch['exit_code']:#x}")
        if self.launch.get("new_dumps"):
            out.append(f"crash dump(s) written: {self.launch['new_dumps']}")
        return out


def _warn_pointer_takeover(n: int, profile: "sfm_game.Profile") -> None:
    """Warn before a round takes over the real mouse (auto-closes after SFM_UI_POINTER_WARN_SECONDS, default 5)."""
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
    MB_OK, MB_ICONWARNING, MB_TOPMOST, MB_SETFOREGROUND = 0x0, 0x30, 0x40000, 0x10000
    flags = MB_OK | MB_ICONWARNING | MB_TOPMOST | MB_SETFOREGROUND
    # MessageBoxTimeoutW (user32, undocumented but stable since XP) closes itself after
    # the countdown; pressing OK just starts the round sooner.
    show = "import ctypes, sys; ctypes.windll.user32.MessageBoxTimeoutW(None, sys.argv[1], sys.argv[2], {}, 0, {})"
    try:
        desktop.run([sys.executable, "-c", show.format(flags, secs * 1000),
                     msg + f"\n\n(This closes and the test starts in {secs} s.)",
                     "SFM tests: mouse takeover"], desktop.ON_SCREEN)
    except Exception:
        import time
        time.sleep(secs)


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


def run_round(n: int, profile: "sfm_game.Profile | None" = None, again: bool = False) -> RoundResult:
    """Run one round in this process's private dist/ (tests/sandbox.py). ``again`` keeps the
    settings of the round before it; the caches and config.cfg stay in any case."""
    if not os.environ.get(sandbox.MARK):
        raise RuntimeError("UI rounds replace a DLL in dist/: run them through tests/sandbox.py")
    profile = profile or sfm_game.current()
    probe = Path(os.environ.get("SFM_UI_PROBE") or build_probe())
    work = _work_dir(n, profile)
    work.mkdir(parents=True, exist_ok=True)
    _restore_widgets()
    if not again:
        _clear_settings()
    script = _round_script(n, work, EDITOR)
    shutil.copy2(DIST / "bin/sfm_widgets.dll", work / "sfm_widgets.dll")
    shutil.copy2(probe, work / f"round{n}.dll")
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
    command = [sys.executable, "-u", str(script), "run"]
    if n in POINTER_ROUNDS:
        _warn_pointer_takeover(n, profile)
        env["SFM_TEST_DESKTOP"] = "0"
        command = [sys.executable, desktop.__file__, "--user", *command]
    try:
        proc = subprocess.run(command, cwd=str(work), env=env,
                              capture_output=True, text=True, errors="replace", timeout=1800)
        output = proc.stdout + proc.stderr
    finally:
        _restore_widgets()
        for used in (work / "sfm_widgets.dll", work / f"round{n}.dll"):
            used.unlink(missing_ok=True)
    res = RoundResult(n, output=output)
    if result_file.is_file():
        res.launch = json.loads(result_file.read_text())
    new = sorted((p for p in work.glob(f"round{n}-*") if p.is_dir() and p.name not in before), key=lambda p: p.stat().st_mtime)
    if new and (new[-1] / "report.log").is_file():
        res.report = (new[-1] / "report.log").read_text(encoding="utf8", errors="replace")
    return res


if __name__ == "__main__":
    if sys.argv[1:2] == ["--build"]:  # tests/run.py: writes the DLL's path, or nothing if the rounds cannot run here
        sys.path.insert(0, str(UI.parent))
        from test_qt_editor import find_retail_sfm_game
        why = missing_prerequisites() or (None if find_retail_sfm_game() else "no retail Source Filmmaker content")
        Path(sys.argv[2]).write_text("" if why else str(build_probe()), encoding="utf8")
        sys.exit(0)
    sandbox.ensure()
    for arg in sys.argv[1:] or [str(n) for n in available_rounds()]:
        r = run_round(int(arg))
        print(f"round{r.round}: launch={r.launch} verdicts={len(r.verdicts)}")
        for p in r.problems():
            print("  ", p)
        if not r.launch:
            print(r.output[-3000:])
