"""Process and window helpers for live Game Mode checks (targeted PostMessage only, no global input).

Requires Windows and pywin32.
"""
from __future__ import annotations

import ctypes
import contextlib
import subprocess
import sys
import time
from pathlib import Path

import win32api
import win32con
import win32gui
import win32process

import sfm_game as sg

SESSION = sg.ROOT / "tests/ui/fixtures/scout_history.dmx"
LOGS = ("sfm-movie.log", "sfm-dx11.log")
MOVIE, DX11 = range(2)


def launch_args(profile: sg.Profile, extra=(), sound: bool = False) -> list[str]:
    """``sound``: run the engine sound system on the silent device (-sfm_silent_audio: channels
    start, run their operator stacks and spatialize, the mix is discarded and no audio endpoint is
    ever opened) instead of -nosound, which starts no channel at all. Either way nothing is heard."""
    return [str(sg.DIST / "sfm.exe"), *sg.game_args(profile), "-dx11", "-dx11_debug",
            "-sfm_loadsession", str(SESSION), "-sfm_skip_hidden_present", "-sfm_externalcursor",
            "-sfmclientparticles", "-nomouse", "-nosteam", "-novid", "-nohltv", "-noreplay",
            "-nopreloadmodels", "-norebuildaudiocache", "-sfm_silent_audio" if sound else "-nosound",
            "-windowed", "-w", "1280", "-h", "720", "+mat_hdr_level", "3", "+mat_focus_sleep", "0",
            "+fps_max", "60", *extra]


def silent_audio_supported() -> None:
    """Refuse to start the sound system unless the staged engine has the silent device."""
    engine = sg.DIST / "bin/engine.dll"
    if b"-sfm_silent_audio" not in engine.read_bytes():
        raise RuntimeError(f"{engine} has no -sfm_silent_audio device: refusing to run with sound")


@contextlib.contextmanager
def restored(*paths: Path):
    """Put files back as they were before the block (sfm.exe rewrites config.cfg, for one)."""
    before = {p: p.read_bytes() if p.is_file() else None for p in paths}
    try:
        yield
    finally:
        # Also when the block failed: a test's temporary cfg must never stay in dist/.
        for p, original in before.items():
            current = p.read_bytes() if p.is_file() else None
            if current == original:
                continue
            if original is None:
                p.unlink()
            else:
                p.write_bytes(original)


@contextlib.contextmanager
def prepared(profile: sg.Profile):
    """sg.prepare() for the run. The profile setup may add Steam search paths to gameinfo.txt;
    restore the previous contents unless another process edited the file during play."""
    path = sg.DIST / profile.mod / "gameinfo.txt"
    original = path.read_bytes() if path.is_file() else None
    sg.prepare(profile)
    prepared_bytes = path.read_bytes()
    try:
        yield
    finally:
        if original != prepared_bytes and path.is_file() and path.read_bytes() == prepared_bytes:
            if original is None:
                path.unlink()
            else:
                path.write_bytes(original)


@contextlib.contextmanager
def without_modifiers(hwnd: int):
    """Posted keys take Shift, Ctrl and Alt from the receiving thread's key state, so typing on
    the desktop during a run turned F11 into Shift+F11. Share that state for the posting and
    clear the modifiers in it; no input is synthesized."""
    user32 = ctypes.windll.user32
    mine, theirs = win32api.GetCurrentThreadId(), win32process.GetWindowThreadProcessId(hwnd)[0]
    attached = bool(user32.AttachThreadInput(mine, theirs, True))
    try:
        if attached:
            state = (ctypes.c_ubyte * 256)()
            user32.GetKeyboardState(state)
            for vk in (0x10, 0x11, 0x12, 0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5):
                state[vk] = 0
            user32.SetKeyboardState(state)
        yield
    finally:
        if attached:
            user32.AttachThreadInput(mine, theirs, False)


def modules(pid: int) -> set[Path]:
    """The DLLs a process has loaded, from the loader's own list. (A memory map names a file by
    whichever hard link was opened first, which can be another run's dist/, see sandbox.py.)"""
    process = win32api.OpenProcess(win32con.PROCESS_QUERY_INFORMATION | win32con.PROCESS_VM_READ, False, pid)
    try:
        paths = set()
        for module in win32process.EnumProcessModules(process):
            with contextlib.suppress(win32process.error):  # unloaded since it was listed
                paths.add(Path(win32process.GetModuleFileNameEx(process, module)).resolve())
        return paths
    finally:
        process.Close()


class LiveSfm:
    """One hidden sfm.exe run. Use as a context manager; the logs it appended are saved to
    ``output`` as ``<profile>-<log>`` when it stops."""

    def __init__(self, profile: sg.Profile, output: Path, extra_args=(), env=None, sound: bool = False):
        self.profile = profile
        self.output = output
        self.logs = [sg.DIST / name for name in LOGS]
        self.offsets = [p.stat().st_size if p.exists() else 0 for p in self.logs]
        self.env = sg.launch_env(profile)
        self.env.update(SFM_TRACE_FAULTS="1", SFM_QT_PYTHON=sys.executable, SFM_QT_SILENT="1")
        self.env.pop("SFM_QT_MOVIE", None)
        self.env.update(env or {})
        self.args = launch_args(profile, extra_args, sound)
        self.proc: subprocess.Popen | None = None

    def __enter__(self):
        if "-sfm_silent_audio" in self.args:
            # An engine without the silent device would ignore the flag and open the real one.
            silent_audio_supported()
        self.output.mkdir(parents=True, exist_ok=True)
        start = subprocess.STARTUPINFO()
        start.dwFlags |= subprocess.STARTF_USESHOWWINDOW
        start.wShowWindow = win32con.SW_HIDE
        self.proc = subprocess.Popen(self.args, cwd=sg.DIST, env=self.env, startupinfo=start)
        return self

    def __exit__(self, *exc):
        if self.proc.poll() is None:
            self.proc.terminate()
        try:
            self.proc.wait(timeout=10)
        except subprocess.TimeoutExpired:
            # Never leave it running: it would rewrite the files the caller restores next.
            self.proc.kill()
            self.proc.wait(timeout=90)  # a busy PC needs half a minute to free its memory
        for i, path in enumerate(self.logs):
            (self.output / f"{self.profile.key}-{path.name}").write_bytes(self.read(i).encode("utf-8"))
        return False

    # -- logs -------------------------------------------------------------------------------
    def read(self, i: int = MOVIE) -> str:
        if not self.logs[i].exists():
            return ""
        with self.logs[i].open("rb") as file:
            file.seek(self.offsets[i])
            return file.read().decode(errors="replace")

    def alive(self) -> None:
        if self.proc.poll() is not None:
            raise RuntimeError(f"sfm.exe exited {self.proc.returncode & 0xffffffff:#x}")

    def wait(self, text: str, timeout: float = 12, after: int = 0) -> int:
        """Wait for ``text`` in sfm-movie.log past character ``after``; return where it ends."""
        until = time.monotonic() + timeout
        while time.monotonic() < until:
            self.alive()
            at = self.read(MOVIE).find(text, after)
            if at >= 0:
                return at + len(text)
            time.sleep(0.1)
        raise TimeoutError(text)

    # -- process and windows ----------------------------------------------------------------
    def check_modules(self) -> None:
        """client.dll and server.dll were loaded from the profile's GameBin."""
        loaded = modules(self.proc.pid)
        for dll in ("client.dll", "server.dll"):
            if (self.profile.dll_dir / dll).resolve() not in loaded:
                raise RuntimeError(f"Expected {self.profile.dll_dir / dll}")

    def window(self, game: bool) -> int:
        candidates = []

        def find(hwnd, _):
            if win32process.GetWindowThreadProcessId(hwnd)[1] != self.proc.pid:
                return
            name = win32gui.GetClassName(hwnd)
            title = win32gui.GetWindowText(hwnd)
            if game:
                # Game Mode, or a Record Game take ("... Pre-roll 29.0 s     [F11 to stop]").
                if name == "Valve001" and ("Game Mode" in title or "[F11 to stop]" in title):
                    candidates.append((1, hwnd))
            elif name.startswith("Qt") and title:
                x, y, right, bottom = win32gui.GetWindowRect(hwnd)
                candidates.append(((right-x)*(bottom-y), hwnd))

        win32gui.EnumWindows(find, None)
        if not candidates:
            raise RuntimeError("Game window not found" if game else "Editor window not found")
        return max(candidates)[1]

    def dialog(self, title: str) -> int | None:
        """A visible top-level window of this process with exactly this title (a Qt dialog)."""
        found = []

        def find(hwnd, _):
            if win32process.GetWindowThreadProcessId(hwnd)[1] == self.proc.pid and \
                    win32gui.IsWindowVisible(hwnd) and win32gui.GetWindowText(hwnd) == title:
                found.append(hwnd)

        win32gui.EnumWindows(find, None)
        return found[0] if found else None

    def editor(self) -> int:
        """The editor window, shown (it starts hidden) so F11 reaches it."""
        hwnd = self.window(False)
        if not win32gui.IsWindowVisible(hwnd):
            win32gui.ShowWindow(hwnd, win32con.SW_SHOW)
            time.sleep(0.3)
        return hwnd

    def key(self, hwnd: int, vk: int, hold: float = 0.08) -> None:
        """WM_KEYDOWN, then WM_KEYUP, posted to this process's window only."""
        if win32process.GetWindowThreadProcessId(hwnd)[1] != self.proc.pid:
            raise RuntimeError("Window changed ownership")
        flags = 1 | (win32api.MapVirtualKey(vk, 0) << 16)
        with without_modifiers(hwnd):
            win32gui.PostMessage(hwnd, win32con.WM_KEYDOWN, vk, flags)
            time.sleep(hold)
            if win32gui.IsWindow(hwnd):  # a dialog the key-down accepted is gone
                win32gui.PostMessage(hwnd, win32con.WM_KEYUP, vk, flags | 0xc0000000)
                time.sleep(0.05)  # read while the modifiers are still clear

    def f11(self, hwnd: int) -> None:
        self.key(hwnd, win32con.VK_F11)
