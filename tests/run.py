"""Run the verification suite in parallel isolated sandboxes and desktops.

    python tests/run.py [filter...] [--list] [--jobs N]
Logs and failed-run artifacts are saved under build/tests.
"""
from __future__ import annotations

import argparse
import contextlib
import ctypes
import json
import os
import re
import shutil
import subprocess
import sys
import threading
import time
import unittest
from dataclasses import dataclass, field
from pathlib import Path
from typing import IO

import desktop
import sandbox

TESTS = Path(__file__).resolve().parent
RESULTS = sandbox.ROOT / "build/tests"
TIMES = RESULTS / "times.json"  # how long each test took last time: the longest start first
KEEP_RUNS = 5
LIMIT = 900.0  # seconds; no test takes longer than about a minute and a half

# What one more sfm.exe may need, and what must stay free for everything else.
RAM_EACH, RAM_SPARE = 2.5, 6.0  # GB
VRAM_EACH, VRAM_SPARE = 1.0, 2.0


@dataclass
class Job:
    name: str        # module.Class or module.Class.test
    live: bool       # starts sfm.exe
    private: bool    # needs its own dist/ and desktop
    probe: bool = False    # needs the UI rounds' probe DLL
    alone: bool = False    # takes the real mouse
    seconds: float = 0
    result: str = ""
    skipped: int = 0  # checks in it that did not run
    folder: Path = field(default_factory=Path)

    @property
    def title(self) -> str:
        return self.name.split(".", 1)[1].removeprefix("TestUiRounds.test_")


def _cases(suite) -> list[unittest.TestCase]:
    if isinstance(suite, unittest.TestCase):
        return [suite]
    return [case for part in suite for case in _cases(part)]


def find_jobs() -> list[Job]:
    """One job for each live test and one for each class of offline tests."""
    loader = unittest.TestLoader()
    jobs: dict[str, Job] = {}
    for case in _cases(loader.discover(str(TESTS), "test_*.py")):
        cls = type(case)
        if cls.__module__.startswith("unittest"):  # a test file that could not be imported
            raise SystemExit("\n".join(loader.errors))
        live = getattr(cls, "live", False)
        name = case.id() if live else f"{cls.__module__}.{cls.__qualname__}"
        number = re.search(r"test_round(\d+)_", name)
        jobs.setdefault(name, Job(name, live, live or getattr(cls, "private_dist", False), bool(number),
                                  bool(number) and int(number[1]) in getattr(cls, "alone", ())))
    return list(jobs.values())


def _free_memory() -> float:
    """GB a new process could still get: the smaller of free RAM and free commit."""
    class Status(ctypes.Structure):
        _fields_ = [("size", ctypes.c_ulong), ("load", ctypes.c_ulong)] + \
            [(n, ctypes.c_ulonglong) for n in ("ram", "free_ram", "commit", "free_commit", "virtual", "free_virtual", "extended")]
    s = Status(size=ctypes.sizeof(Status))
    ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(s))
    return min(s.free_ram, s.free_commit) / 2**30


def _free_vram() -> float:
    try:
        out = subprocess.run(["nvidia-smi", "--query-gpu=memory.free", "--format=csv,noheader,nounits"],
                             capture_output=True, text=True, timeout=10, check=True).stdout
        return max(int(line) for line in out.split()) / 1024
    except (OSError, ValueError, subprocess.SubprocessError):
        return float("inf")  # another maker's card: memory decides


def room() -> int:
    """How many sfm.exe this PC has room for now."""
    by_memory = (_free_memory() - RAM_SPARE) / RAM_EACH
    by_vram = (_free_vram() - VRAM_SPARE) / VRAM_EACH
    return max(1, int(min(by_memory, by_vram, (os.cpu_count() or 4) * PER_THREAD)))


PER_THREAD = 0.75


def say(text: str) -> None:
    try:
        print(text, flush=True)
    except (OSError, ValueError):  # the reader of the output is gone; the exit code still counts
        sys.stdout = open(os.devnull, "w")


class Runner:
    def __init__(self, jobs: list[Job], slots: int, folder: Path):
        self.jobs, self.slots, self.folder = jobs, slots, folder
        self.lock = threading.Condition()
        self.waiting: list[Job] = []
        self.running: list[Job] = []
        self.probe_env: dict[str, str] | None = None
        self.probe_error = ""
        self.printed = 0

    def _build_probe(self) -> None:
        """In a process of its own, so that the compiler ends with this one."""
        env: dict[str, str] = {}
        try:
            result, log = self.folder / "probe-path.txt", self.folder / "probe.txt"
            with log.open("wb") as output:
                code = desktop.run([sys.executable, str(TESTS / "ui/ui_harness.py"), "--build", str(result)],
                                   desktop.ON_SCREEN, None, output, TESTS, 2 * LIMIT, end_all=True)
            text = log.read_text(errors="replace").strip()
            if code:
                self.probe_error = "no probe DLL, see above"
                say(f"FAILED to build the probe of the UI rounds:\n{text[-4000:]}")
            else:
                text and say(text)
                probe = result.read_text(encoding="utf8")  # empty: the rounds will say why they cannot run
                env = {"SFM_UI_PROBE": probe} if probe else {}
        except Exception as e:
            self.probe_error = f"no probe DLL: {type(e).__name__}: {e}"
        finally:
            with self.lock:
                self.probe_env = env
                self.lock.notify_all()

    def _run(self, job: Job) -> None:
        job.folder = self.folder / re.sub(r"\W+", "-", job.title)
        job.folder.mkdir(parents=True, exist_ok=True)
        started = time.monotonic()
        env = {"SFM_UI_WORK": str(job.folder / "ui")}
        if job.probe and self.probe_error:
            code, text = 1, self.probe_error
        else:
            env.update(self.probe_env or {})
            command = [sys.executable, "-m", "unittest", "-v", job.name]
            log = job.folder / "output.txt"
            with log.open("wb") as output:
                if job.private:
                    code = sandbox.run(command, "t", output, TESTS, LIMIT, env, lambda dist: self._collect(dist, job.folder))
                else:
                    code = desktop.run(command, None, {**os.environ, **env}, output, TESTS, LIMIT)
            text = log.read_text(errors="replace")
        job.seconds = time.monotonic() - started
        skipped = re.search(r"^OK \(skipped=(\d+)\)", text, re.M)
        ran = re.search(r"^Ran (\d+) tests?", text, re.M)
        job.skipped = int(skipped[1]) if skipped else 0
        if code == desktop.TIMED_OUT and not ran:
            text += f"\nstopped after {LIMIT:.0f} s"
        if code or not ran:
            job.result = "FAILED"
        elif job.skipped and job.skipped >= int(ran[1]):  # a class skipped as a whole counts as one, of 0 run
            job.result = "skipped"
        else:
            job.result = "ok" if int(ran[1]) else "FAILED"
        with self.lock:
            self.printed += 1
            say(f"[{self.printed}/{len(self.jobs)}] {job.result:7} {job.title}  {job.seconds:.0f} s")
            if job.result == "FAILED":
                say("    " + "\n    ".join(text.strip().splitlines()[-40:]))
            for reason in dict.fromkeys(re.findall(r"\.\.\. skipped ['\"](.*)['\"]$", text, re.M)):
                say(f"    skipped: {reason}")
        if job.result != "FAILED":  # pictures and exports are only needed to look into a failure
            for report in (job.folder / "ui").rglob("report.log"):
                shutil.copy2(report, job.folder)
            shutil.rmtree(job.folder / "ui", ignore_errors=True)

    @staticmethod
    def _collect(dist: Path, folder: Path) -> None:
        for file in [*dist.glob("*.log"), *dist.glob("*.mdmp"), *dist.glob("*/console.log")]:
            target = folder / "dist" / file.relative_to(dist)
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(file, target)

    def _ready(self, job: Job) -> bool:
        """Whether ``job`` may start now."""
        if job.probe and self.probe_env is None:
            return False
        if job.alone:
            return not self.running and not any(not j.alone for j in self.waiting)
        if any(j.alone for j in self.running):
            return False
        if not job.live:
            return True
        live = sum(j.live for j in self.running)
        return live == 0 or (live < self.slots and _free_memory() > RAM_EACH + RAM_SPARE / 2)

    def _thread(self, job: Job) -> None:
        try:
            self._run(job)
        except Exception as e:
            job.result = "FAILED"
            say(f"FAILED {job.title}: {type(e).__name__}: {e}")
        finally:
            with self.lock:
                self.running.remove(job)
                self.lock.notify_all()

    def run(self) -> None:
        if any(j.probe for j in self.jobs):
            threading.Thread(target=self._build_probe, daemon=True).start()
        self.waiting = list(self.jobs)
        with self.lock:
            while self.waiting or self.running:
                job = next((j for j in self.waiting if self._ready(j)), None)
                if job:
                    self.waiting.remove(job)
                    self.running.append(job)
                    threading.Thread(target=self._thread, args=(job,), daemon=True).start()
                else:
                    self.lock.wait(1.0)  # short, so Ctrl+C works and freed memory is noticed


def start_folder() -> tuple[Path, IO]:
    """A folder for this run's results, and an open file in it that shows other runs it is in use."""
    old = sorted(p for p in RESULTS.glob("run-*") if p.is_dir())
    for folder in old[:-KEEP_RUNS + 1]:
        with contextlib.suppress(OSError):
            (folder / "running").unlink(missing_ok=True)
            shutil.rmtree(folder, ignore_errors=True)
    folder = RESULTS / time.strftime(f"run-%Y%m%d-%H%M%S-{os.getpid()}")
    folder.mkdir(parents=True)
    return folder, (folder / "running").open("w")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("names", nargs="*", help="only tests whose name contains one of these")
    parser.add_argument("--jobs", type=int, default=int(os.environ.get("SFM_TEST_JOBS") or 0))
    parser.add_argument("--list", action="store_true")
    args = parser.parse_args()
    try:
        times = json.loads(TIMES.read_text())
    except (OSError, ValueError):
        times = {}
    everything = find_jobs()
    for name in args.names:
        if not any(name.lower() in j.name.lower() for j in everything):
            why = " takes the real mouse: name it in SFM_UI_ROUNDS as well" if name.lower().startswith("round312") else ": no such test"
            say(name + why)
            return 1
    jobs = [j for j in everything if not args.names or any(n.lower() in j.name.lower() for n in args.names)]
    jobs.sort(key=lambda j: -times.get(j.name, 30.0 if j.live else 5.0))
    if args.list or not jobs:
        say("\n".join(j.name for j in jobs) or "nothing to run")
        return 0 if jobs else 1

    folder, running = start_folder()
    sandbox.clean()
    slots = args.jobs or (room() if desktop.wanted() else 1)  # on screen they would take the foreground from each other
    say(f"{len(jobs)} tests, up to {slots} sfm.exe at a time; results in {folder}")
    before = sandbox.fingerprint()
    started = time.monotonic()
    Runner(jobs, slots, folder).run()
    took = time.monotonic() - started

    times.update({j.name: round(j.seconds, 1) for j in jobs if j.result == "ok"})
    TIMES.write_text(json.dumps(times, indent=1, sort_keys=True))
    count = {r: sum(j.result == r for j in jobs) for r in ("ok", "skipped", "FAILED")}
    partly = sum(j.skipped for j in jobs if j.result == "ok")
    running.close()
    say(f"\n{count['ok']} passed{f' ({partly} checks in them skipped)' if partly else ''}, "
          f"{count['skipped']} skipped, {count['FAILED']} failed "
          f"in {took // 60:.0f} min {took % 60:.0f} s")
    for job in jobs:
        if job.result == "FAILED":
            say(f"FAILED {job.title}: {job.folder}")
    changed = [name for name, state in sandbox.fingerprint().items() if before.get(name) != state]
    if changed:
        say(f"FAILED: the run changed files of {sandbox.BASE}: {changed[:10]}")
    return 1 if count["FAILED"] or changed else 0


if __name__ == "__main__":
    sys.exit(main())
