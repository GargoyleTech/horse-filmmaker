"""Run live tests on isolated Windows desktops (DXGI reports occluded; D3D9 uses 9Ex).

    python tests/desktop.py [--user] <command> [arguments...]
Set SFM_TEST_DESKTOP=0 to keep runs on the visible desktop.
"""
from __future__ import annotations

import ctypes
import itertools
import msvcrt
import os
import subprocess
import sys
import threading
from ctypes import wintypes as w

NAME = "SFM tests"  # the start of every test desktop's name
ON_SCREEN = "Default"

GENERIC_ALL = 0x10000000
UOI_NAME = 2
HANDLE_FLAG_INHERIT = 1
STARTF_USESTDHANDLES = 0x100
CREATE_SUSPENDED = 0x4
JOB_LIMITS = 9  # JobObjectExtendedLimitInformation
JOB_KILL_ON_CLOSE = 0x2000
CREATE_UNICODE_ENVIRONMENT = 0x400
WAIT_TIMEOUT = 0x102
TIMED_OUT = 0x102  # run()'s result for a command that was stopped

_numbers = itertools.count(1)
_starting = threading.Lock()  # a child inherits every inheritable handle, so start one at a time


class _StartupInfo(ctypes.Structure):
    _fields_ = [("cb", w.DWORD), ("reserved", w.LPWSTR), ("desktop", w.LPWSTR), ("title", w.LPWSTR),
                *((n, w.DWORD) for n in ("x", "y", "cx", "cy", "columns", "rows", "fill", "flags")),
                ("show", w.WORD), ("cb2", w.WORD), ("reserved2", ctypes.c_void_p),
                ("stdin", w.HANDLE), ("stdout", w.HANDLE), ("stderr", w.HANDLE)]


class _ProcessInfo(ctypes.Structure):
    _fields_ = [("process", w.HANDLE), ("thread", w.HANDLE), ("pid", w.DWORD), ("tid", w.DWORD)]


class _JobLimits(ctypes.Structure):
    _fields_ = [("times", ctypes.c_int64 * 2), ("flags", w.DWORD), ("sizes", ctypes.c_size_t * 2),
                ("processes", w.DWORD), ("affinity", ctypes.c_size_t), ("classes", w.DWORD * 2),
                ("io", ctypes.c_uint64 * 6), ("memory", ctypes.c_size_t * 4)]


def _api():
    user, kernel = ctypes.WinDLL("user32", use_last_error=True), ctypes.WinDLL("kernel32", use_last_error=True)
    for f in (user.CreateDesktopW, user.GetThreadDesktop, user.GetProcessWindowStation,
              kernel.GetStdHandle, kernel.CreateJobObjectW):
        f.restype = w.HANDLE
    user.CreateDesktopW.argtypes = [w.LPCWSTR, w.LPCWSTR, ctypes.c_void_p, w.DWORD, w.DWORD, ctypes.c_void_p]
    user.GetUserObjectInformationW.argtypes = [w.HANDLE, ctypes.c_int, ctypes.c_void_p, w.DWORD, w.LPDWORD]
    kernel.SetHandleInformation.argtypes = [w.HANDLE, w.DWORD, w.DWORD]
    kernel.CreateProcessW.argtypes = [w.LPCWSTR, w.LPWSTR, ctypes.c_void_p, ctypes.c_void_p, w.BOOL, w.DWORD,
                                      ctypes.c_void_p, w.LPCWSTR, ctypes.c_void_p, ctypes.c_void_p]
    kernel.SetInformationJobObject.argtypes = [w.HANDLE, ctypes.c_int, ctypes.c_void_p, w.DWORD]
    kernel.AssignProcessToJobObject.argtypes = [w.HANDLE, w.HANDLE]
    kernel.WaitForSingleObject.argtypes = [w.HANDLE, w.DWORD]
    kernel.GetExitCodeProcess.argtypes = [w.HANDLE, w.LPDWORD]
    kernel.TerminateJobObject.argtypes = [w.HANDLE, w.UINT]
    for f in (kernel.ResumeThread, kernel.CloseHandle, user.CloseDesktop):
        f.argtypes = [w.HANDLE]
    return user, kernel


def _check(ok):
    if not ok:
        raise ctypes.WinError(ctypes.get_last_error())
    return ok


def _name(user, handle) -> str:
    text = ctypes.create_unicode_buffer(256)
    _check(user.GetUserObjectInformationW(handle, UOI_NAME, text, ctypes.sizeof(text), None))
    return text.value


def current() -> str:
    """Name of the desktop this program's windows, and the ones it can find, are on."""
    user, kernel = _api()
    return _name(user, user.GetThreadDesktop(kernel.GetCurrentThreadId()))


def new_name() -> str:
    return f"{NAME} {os.getpid()}-{next(_numbers)}"


def run(command: list[str], name: str | None = None, env: dict | None = None, output=None,
        cwd=None, timeout: float | None = None, end_all: bool = False) -> int:
    """Run ``command`` on a new or named desktop and return its exit code (or ``TIMED_OUT``)."""
    user, kernel = _api()
    name = name or new_name()
    desk = _check(user.CreateDesktopW(name, None, None, 0, GENERIC_ALL, None)) if name != ON_SCREEN else None
    start = _StartupInfo(cb=ctypes.sizeof(_StartupInfo), flags=STARTF_USESTDHANDLES,
                         desktop=_name(user, user.GetProcessWindowStation()) + "\\" + name)
    job, limits, child = _check(kernel.CreateJobObjectW(None, None)), _JobLimits(), _ProcessInfo()

    def limit(flags: int) -> None:
        limits.flags = flags
        _check(kernel.SetInformationJobObject(job, JOB_LIMITS, ctypes.byref(limits), ctypes.sizeof(limits)))

    limit(JOB_KILL_ON_CLOSE)
    line = ctypes.create_unicode_buffer(subprocess.list2cmdline([str(c) for c in command]))
    block = None if env is None else ctypes.create_unicode_buffer(
        "".join(f"{k}={v}\0" for k, v in sorted(env.items(), key=lambda kv: kv[0].upper())) + "\0")
    sys.stdout and sys.stdout.flush()
    with _starting:
        own = None
        if output is not None:
            own = msvcrt.get_osfhandle(output.fileno())
            kernel.SetHandleInformation(own, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT)
        for field, number in (("stdin", -10), ("stdout", -11), ("stderr", -12)):
            handle = own if own and field != "stdin" else kernel.GetStdHandle(number & 0xFFFFFFFF)
            if handle:
                kernel.SetHandleInformation(handle, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT)
                setattr(start, field, handle)
        try:
            _check(kernel.CreateProcessW(None, line, None, None, True, CREATE_SUSPENDED | CREATE_UNICODE_ENVIRONMENT,
                                         block, str(cwd) if cwd else None, ctypes.byref(start), ctypes.byref(child)))
        finally:
            if own:
                kernel.SetHandleInformation(own, HANDLE_FLAG_INHERIT, 0)
    _check(kernel.AssignProcessToJobObject(job, child.process))
    kernel.ResumeThread(child.thread)
    late = kernel.WaitForSingleObject(child.process, 0xFFFFFFFF if timeout is None else int(timeout * 1000)) == WAIT_TIMEOUT
    if late:
        kernel.TerminateJobObject(job, TIMED_OUT)
        kernel.WaitForSingleObject(child.process, 90000)  # a busy PC needs half a minute to free its memory
    elif end_all:
        kernel.TerminateJobObject(job, 1)
    else:
        limit(0)
    code = w.DWORD()
    _check(kernel.GetExitCodeProcess(child.process, ctypes.byref(code)))
    for handle in (child.thread, child.process, job):
        kernel.CloseHandle(handle)
    if desk:
        user.CloseDesktop(desk)
    return TIMED_OUT if late else code.value


def wanted() -> bool:
    return os.environ.get("SFM_TEST_DESKTOP", "").strip() != "0"


def on_test_desktop() -> bool:
    return current().startswith(NAME)


def check() -> None:
    """Refuse to start sfm.exe where it would take the foreground and the mouse."""
    if wanted() and not on_test_desktop():
        raise RuntimeError("Live tests run on their own desktop: python tests/desktop.py <command>. "
                           "SFM_TEST_DESKTOP=0 allows them on the desktop on screen.")


if __name__ == "__main__":
    command = sys.argv[1:]
    on_screen = command[:1] == ["--user"]
    command = command[on_screen:]
    if not command:
        sys.exit(__doc__)
    sys.exit(run(command, ON_SCREEN if on_screen else None))
