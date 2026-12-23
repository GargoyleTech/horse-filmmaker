"""Stand-in for 64/modules/x64_runtime/launch.py (only the ``--qt --session`` path).

Starts the staged 64-final ``dist/sfm.exe`` with the same command line and
environment the old launcher used for Qt probe runs, waits until the editor
exits on its own (a probe ends by returning false from QtPump) or until the
timeout, and records the outcome in ``$SFM_UI_RESULT`` as JSON.
"""
import argparse
import json
import os
import subprocess
import sys
import time
from pathlib import Path

import stage

cli = argparse.ArgumentParser()
cli.add_argument("--qt", action="store_true")
cli.add_argument("--session", type=Path, required=True)
cli.add_argument("--start", type=int, default=0)
cli.add_argument("--silent", action="store_true")
cli.add_argument("--timeout", type=int, default=90)
args = cli.parse_args()

dist = stage.root
if not stage.modules():
    sys.exit("stage.modules() failed")

import sfm_game  # tests/sfm_game.py (on PYTHONPATH via the harness)

profile = sfm_game.current()
sfm_game.prepare(profile)
env = os.environ.copy()
for k in ("VGAME", "VMOD", "VPROJECT", "VTOOLS"):
    env.pop(k, None)
if sfm_game.allow_multiple():
    env["VPROJECT"] = str(dist / profile.mod)
system = os.environ["SystemRoot"]
env["PATH"] = f"{stage.bin};{system};{system}\\System32"
env["SFM_TRACE_FAULTS"] = "1"
env["SFM_QT_PYTHON"] = sys.executable
if args.silent:
    env["SFM_QT_SILENT"] = "1"

cmd = [
    str(dist / "sfm.exe"), *sfm_game.game_args(profile), "-windowed", "-w", "1280", "-h", "720",
    "-novid", "-nohltv", "-noreplay", "-condebug", "-console", "-nosteam",
    "-nopreloadmodels", "-norebuildaudiocache", "+mat_hdr_level", "3",
    "-sfm_loadsession", str(args.session.resolve()),
    "-nomouse", "-sfmclientparticles",
    "-sfm_externalcursor", "+mat_focus_sleep", "0", "+fps_max", "60",
    "-sfm_skip_hidden_present", "-sfm_frame", str(args.start),
    *os.environ.get("SFM_UI_ARGS", "").split(),  # e.g. -dx11
]


def source_instance_running() -> bool:
    """launcher.dll exits silently if another Source game holds hl2_singleton_mutex."""
    import ctypes
    k32 = ctypes.windll.kernel32
    k32.OpenMutexW.restype = ctypes.c_void_p
    h = k32.OpenMutexW(0x00100000, False, "hl2_singleton_mutex")  # SYNCHRONIZE
    if h:
        k32.CloseHandle(ctypes.c_void_p(h))
    return bool(h)


waited = time.monotonic() + 120
while not sfm_game.allow_multiple() and source_instance_running() and time.monotonic() < waited:
    time.sleep(1)
if not sfm_game.allow_multiple() and source_instance_running():
    Path(os.environ["SFM_UI_RESULT"]).write_text(json.dumps({"blocked": True}), encoding="utf8")
    sys.exit("another Source engine game (SFM/TF2/Portal 2) is running; close it and rerun")

dumps_before = {p.name for p in dist.glob("sfm_crash_*.mdmp")}
started = time.monotonic()
child = subprocess.Popen(cmd, cwd=str(dist), env=env)
timed_out = False
try:
    child.wait(timeout=args.timeout)
except subprocess.TimeoutExpired:
    timed_out = True
    subprocess.run(["taskkill", "/PID", str(child.pid), "/T", "/F"], capture_output=True, check=False)
    child.wait(timeout=30)
result = {
    "exit_code": child.returncode & 0xFFFFFFFF,
    "timed_out": timed_out,
    "seconds": round(time.monotonic() - started, 1),
    "new_dumps": sorted({p.name for p in dist.glob("sfm_crash_*.mdmp")} - dumps_before),
}
Path(os.environ["SFM_UI_RESULT"]).write_text(json.dumps(result), encoding="utf8")
print("launch result", result, flush=True)
