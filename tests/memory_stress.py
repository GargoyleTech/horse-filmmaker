"""Push sfm.exe past the old 32-bit memory ceiling with a huge generated scene.

    python tests/memory_stress.py             full run (launches sfm.exe several times)
    python tests/memory_stress.py --dry-run   generate and check the sessions, no sfm.exe

Not part of tests/run.py (the name does not match test_*.py): it takes long and needs several
GiB of free memory. Requires Windows, psutil, pywin32, Pillow and the retail Source Filmmaker
content.

The scene is one shot holding every usable loose studio model of the retail content (tf,
tf_movies, left4dead2_movies, hl2), laid out in front of the camera. Each stage is one editor
run. It measures the private bytes of sfm.exe once they stop growing; when they are below the
target the next, larger scene is generated: first the unique models alone, then position
channels with dense logs (recorded animation) on every model, sized from the measured cost per
key, and more model instances once the session file may not grow further. The stage that reaches
the target renders a frame, saves the session under a new name, and a second sfm.exe reopens it.

PASS: private bytes above --pass-gib (4) both after loading and after reopening, sfm.exe alive,
non-black frames before and after the reopen that agree, the saved file exists, and no new
sfm_crash_*.mdmp. Output (samples.csv, report.json, sessions, frames, logs) is in
build/memory_stress.
"""
from __future__ import annotations

import argparse
import array
import contextlib
import ctypes
import json
import os
import re
import struct
import subprocess
import sys
import threading
import time
import uuid
from pathlib import Path

import psutil
import win32con
import win32gui
import win32process

import game_mode_hooks as gm
import live_game as lg
import sfm_game as sg

OUTPUT = sg.ROOT / "build/memory_stress"
GIB = 1 << 30
MIB = 1 << 20
# Content folders in the order dist/usermod/gameinfo.txt mounts them.
CONTENT_DIRS = ("tf_movies", "tf", "left4dead2_movies", "hl2")
DURATION_TICKS = 600_000  # 60 s in DmeTime units of 0.1 ms
FRAME_RATE = 24.0
KEY_BYTES = 16            # int32 time + 3 float values in the DMX
SAVE_KEY, IMAGE_KEY = win32con.VK_F7, win32con.VK_F8
# Keys the editor reads from ../qt-layout.ini ("ActionBindings/Desktop/<caption>").
BINDINGS = {"ActionBindings": {r"Desktop\Save%20As...": "F7", r"Desktop\Image...": "F8"}}
USER_SETTINGS = ("qt-layout.ini", "qt-options.ini", "sfm-options.ini", "vgui-layout.ini",
                 "qt-scripts.ini", "qt-script-workspace.ini")
ERROR_LINES = re.compile(
    r"(?i)out of memory|failed to allocate|unable to allocate|allocation .*fail|E_OUTOFMEMORY|"
    r"device[ _]removed|too many|overflow|datacache|mdlcache|precache|error mesh|\[SFM model\]|"
    r"limit (reached|exceeded)|Sys_Error|Engine Error")


class Stop(RuntimeError):
    """The run cannot continue without endangering the machine."""


# -- content -----------------------------------------------------------------------------------
def retail_game() -> Path:
    override = os.environ.get("SFM_RETAIL_GAME", "")
    if override:
        return Path(override)
    install = sg._steam_app_dir(1840)
    if not install or not (install / "game").is_dir():
        raise RuntimeError("retail Source Filmmaker content not found (set SFM_RETAIL_GAME)")
    return install / "game"


def usable_model(mdl: Path) -> int:
    """Bytes of a model with geometry (mdl + vvd + dx90.vtx), 0 if it cannot be drawn."""
    stem = str(mdl)[:-4]
    try:
        with mdl.open("rb") as file:
            head = file.read(236)
        size = mdl.stat().st_size + os.path.getsize(stem + ".vvd") + os.path.getsize(stem + ".dx90.vtx")
    except OSError:
        return 0
    if len(head) < 236 or head[:4] != b"IDST" or not 44 <= struct.unpack_from("<i", head, 4)[0] <= 49:
        return 0
    bones, = struct.unpack_from("<i", head, 156)
    parts, = struct.unpack_from("<i", head, 232)
    return size if parts > 0 and 0 < bones <= 128 else 0


def find_models(game: Path) -> list[tuple[str, int, int]]:
    """(model path, geometry bytes, skin families) of every distinct model, largest first."""
    found: dict[str, tuple[str, int, int]] = {}
    for folder in CONTENT_DIRS:
        root = game / folder / "models"
        if not root.is_dir():
            continue
        for mdl in root.rglob("*.mdl"):
            name = "models/" + mdl.relative_to(root).as_posix().lower()
            if name in found or not name.isascii():
                continue
            size = usable_model(mdl)
            if size:
                with mdl.open("rb") as file:
                    file.seek(224)
                    skins, = struct.unpack("<i", file.read(4))
                found[name] = (name, size, max(1, skins))
    return sorted(found.values(), key=lambda m: -m[1])


# -- binary 5 sfm_session 20 writer ------------------------------------------------------------
class Dmx:
    """Just enough of the binary DMX encoding; large arrays are shared byte strings."""

    def __init__(self):
        self.strings: dict[str, int] = {}
        self.elements: list[tuple[int, int, list]] = []

    def sym(self, text: str) -> int:
        return self.strings.setdefault(text, len(self.strings))

    def add(self, kind: str, name: str, **attributes) -> int:
        index = len(self.elements)
        self.elements.append((self.sym(kind), self.sym(name), []))
        for key, (tag, value) in attributes.items():
            self.set(index, key, tag, value)
        return index

    def set(self, index: int, key: str, tag: str, value) -> None:
        pack = struct.pack
        if tag == "element":
            data = b"\x01" + pack("<i", value)
        elif tag == "int":
            data = b"\x02" + pack("<i", value)
        elif tag == "float":
            data = b"\x03" + pack("<f", value)
        elif tag == "bool":
            data = b"\x04" + pack("<?", value)
        elif tag == "string":
            data = b"\x05" + pack("<i", self.sym(value))
        elif tag == "time":
            data = b"\x07" + pack("<i", value)
        elif tag == "vec3":
            data = b"\x0a" + pack("<3f", *value)
        elif tag == "quat":
            data = b"\x0d" + pack("<4f", *value)
        elif tag == "element[]":
            data = b"\x0f" + pack("<i%di" % len(value), len(value), *value)
        elif tag in ("int[]", "time[]", "vec3[]"):
            count, raw = value  # already encoded
            data = {"int[]": b"\x10", "time[]": b"\x15", "vec3[]": b"\x18"}[tag] + pack("<i", count), raw
        else:
            raise ValueError(tag)
        self.elements[index][2].append((self.sym(key), data))

    def write(self, path: Path) -> int:
        with path.open("wb") as out:
            out.write(b"<!-- dmx encoding binary 5 format sfm_session 20 -->\n\0")
            out.write(struct.pack("<i", len(self.strings)))
            out.write(b"".join(s.encode() + b"\0" for s in self.strings))
            out.write(struct.pack("<i", len(self.elements)))
            namespace = uuid.UUID("5f3a7b0e-64b1-4c0d-9a51-6e2f2c3d4b10")
            for index, (kind, name, _) in enumerate(self.elements):
                out.write(struct.pack("<ii", kind, name) + uuid.uuid5(namespace, str(index)).bytes_le)
            for _, _, attributes in self.elements:
                out.write(struct.pack("<i", len(attributes)))
                for key, data in attributes:
                    out.write(struct.pack("<i", key))
                    if isinstance(data, tuple):
                        out.write(data[0])
                        out.write(data[1])
                    else:
                        out.write(data)
        return path.stat().st_size


def placement(i: int, count: int) -> tuple[float, float, float]:
    """A grid inside the camera's view: depth layers of 24 x 14 cells."""
    columns, rows = 24, 14
    layers = max(1, -(-count // (columns * rows)))
    layer, cell = divmod(i, columns * rows)
    row, column = divmod(cell, columns)
    x = -60.0 + 340.0 * layer / layers
    distance = x + 300.0  # from the camera
    y = (column / (columns - 1) - 0.5) * 1.6 * distance
    z = 120.0 + (row / (rows - 1) - 0.5) * 0.85 * distance
    return x, y, z


def write_session(path: Path, models, instances: int, keys: int) -> dict:
    """``instances`` game models cycling through ``models``; ``keys`` log keys shared among them."""
    d = Dmx()
    identity = (0.0, 0.0, 0.0, 1.0)

    def transform(position):
        return d.add("DmeTransform", "transform", position=("vec3", position), orientation=("quat", identity))

    def clip(name, **more):
        frame = d.add("DmeTimeFrame", "timeFrame", start=("time", 0), duration=("time", DURATION_TICKS),
                      offset=("time", 0), scale=("float", 1.0))
        return d.add("DmeFilmClip", name, timeFrame=("element", frame), mute=("bool", False), **more)

    def track(name, kind, children):
        return d.add("DmeTrack", name, children=("element[]", children), clipType=("int", kind),
                     synched=("bool", True), mute=("bool", False), volume=("float", 1.0))

    def group(name, tracks):
        return d.add("DmeTrackGroup", name, tracks=("element[]", tracks), visible=("bool", True),
                     mute=("bool", False), volume=("float", 1.0))

    root = d.add("DmElement", "session")
    refinement = d.add("DmElement", "ProgressiveRefinementSettings", on=("bool", False))
    render = d.add("DmElement", "renderSettings", frameRate=("float", FRAME_RATE),
                   ProgressiveRefinement=("element", refinement))
    settings = d.add("DmElement", "sessionSettings", renderSettings=("element", render))

    camera = d.add("DmeCamera", "camera1", transform=("element", transform((-300.0, 0.0, 120.0))),
                   visible=("bool", True), children=("element[]", []), fieldOfView=("float", 90.0),
                   znear=("float", 4.0), zfar=("float", 28000.0), focalDistance=("float", 300.0),
                   toneMapScale=("float", 1.0), bloomScale=("float", 0.28))

    per_model = min(DURATION_TICKS, keys // instances) if instances else 0
    if per_model:
        step = DURATION_TICKS // per_model
        times = array.array("i", range(0, per_model * step, step)).tobytes()

    children, channels = [camera], []
    for i in range(instances):
        name, _, skins = models[i % len(models)]
        position = placement(i, instances)
        node = transform(position)
        children.append(d.add(
            "DmeGameModel", f"m{i}", transform=("element", node), modelName=("string", name),
            visible=("bool", True), skin=("int", (i // len(models)) % skins), body=("int", 0),
            children=("element[]", []), bones=("element[]", []),
            globalFlexControllers=("element[]", [])))
        if per_model:
            layer = d.add("DmeVector3LogLayer", "vector3 log", times=("time[]", (per_model, times)),
                          curvetypes=("int[]", (0, b"")),
                          values=("vec3[]", (per_model, struct.pack("<3f", *position) * per_model)))
            log = d.add("DmeVector3Log", "vector3 log", layers=("element[]", [layer]),
                        usedefaultvalue=("bool", False))
            channels.append(d.add(
                "DmeChannel", f"m{i}_pos", fromElement=("element", -1), fromAttribute=("string", ""),
                toElement=("element", node), toAttribute=("string", "position"), fromIndex=("int", 0),
                toIndex=("int", 0), mode=("int", 3), log=("element", log)))

    scene = d.add("DmeDag", "scene", transform=("element", transform((0.0, 0.0, 0.0))),
                  visible=("bool", True), children=("element[]", children))
    shot_groups = []
    if channels:
        frame = d.add("DmeTimeFrame", "timeFrame", start=("time", 0), duration=("time", DURATION_TICKS),
                      offset=("time", 0), scale=("float", 1.0))
        clip_channels = d.add("DmeChannelsClip", "recorded", timeFrame=("element", frame),
                              mute=("bool", False), channels=("element[]", channels))
        shot_groups.append(group("channelTrackGroup", [track("animSetEditorChannels", 0, [clip_channels])]))
    shot = clip("shot1", mapname=("string", ""), camera=("element", camera), scene=("element", scene),
                trackGroups=("element[]", shot_groups), animationSets=("element[]", []),
                bookmarkSets=("element[]", []), activeBookmarkSet=("int", 0))
    film = clip("memory stress", mapname=("string", "stage"), trackGroups=("element[]", []),
                animationSets=("element[]", []), bookmarkSets=("element[]", []),
                subClipTrackGroup=("element", group("subClipTrackGroup", [track("Film", 3, [shot])])))
    d.set(root, "activeClip", "element", film)
    d.set(root, "settings", "element", settings)
    d.set(root, "clipBin", "element[]", [film])
    d.set(root, "miscBin", "element[]", [])
    d.set(root, "cameraBin", "element[]", [])
    size = d.write(path)
    return {"instances": instances, "unique_models": min(instances, len(models)),
            "keys": per_model * instances, "elements": len(d.elements), "session_bytes": size}


def check_with_converter(path: Path) -> None:
    """The engine's own datamodel reads the file (bin/sfm_session_convert.exe, no sfm.exe)."""
    exe = sg.DIST / "bin/sfm_session_convert.exe"
    out = path.with_suffix(".converted.dmx")
    out.unlink(missing_ok=True)
    env = os.environ.copy()
    env["PATH"] = f"{sg.DIST / 'bin'};{env.get('PATH', '')}"
    result = subprocess.run([str(exe), str(path), str(out)], cwd=exe.parent, env=env,
                            capture_output=True, text=True, timeout=900)
    try:
        if result.returncode or not out.is_file() or out.stat().st_size < path.stat().st_size // 2:
            raise RuntimeError(f"sfm_session_convert rejected {path.name} ({result.returncode}): "
                               f"{result.stdout} {result.stderr}")
    finally:
        out.unlink(missing_ok=True)


# -- system and process memory -----------------------------------------------------------------
class _MemoryStatus(ctypes.Structure):
    _fields_ = [("length", ctypes.c_ulong), ("load", ctypes.c_ulong)] + \
               [(n, ctypes.c_ulonglong) for n in ("total_phys", "avail_phys", "total_commit",
                                                  "avail_commit", "total_virtual", "avail_virtual",
                                                  "extended")]


def system_memory() -> tuple[int, int]:
    """(available physical bytes, commit the system can still grant)."""
    status = _MemoryStatus()
    status.length = ctypes.sizeof(status)
    if not ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(status)):
        raise ctypes.WinError()
    return status.avail_phys, status.avail_commit


class Sampler(threading.Thread):
    """Samples the process twice a second and kills it before the machine runs out."""

    def __init__(self, proc, args, label: str, csv: Path):
        super().__init__(daemon=True)
        self.proc, self.args, self.label, self.csv = proc, args, label, csv
        self.private = self.working = self.peak_private = self.peak_working = 0
        self.reason = ""
        self.stopping = threading.Event()

    def run(self):
        process, start = psutil.Process(self.proc.pid), time.monotonic()
        with self.csv.open("a", encoding="utf-8") as out:
            while not self.stopping.is_set() and self.proc.poll() is None:
                try:
                    info = process.memory_info()
                except psutil.Error:
                    break
                self.private, self.working = info.private, info.rss
                self.peak_private = max(self.peak_private, info.private)
                self.peak_working = max(self.peak_working, info.rss)
                physical, commit = system_memory()
                out.write(f"{self.label},{time.monotonic() - start:.1f},{info.private},{info.rss},{physical},{commit}\n")
                out.flush()
                if commit < self.args.min_free_gib * GIB:
                    self.reason = f"system free commit fell to {commit / GIB:.1f} GiB"
                elif physical < self.args.min_free_ram_gib * GIB:
                    self.reason = f"free physical memory fell to {physical / GIB:.1f} GiB"
                elif info.private > self.args.max_gib * GIB:
                    self.reason = f"sfm.exe passed --max-gib {self.args.max_gib}"
                if self.reason:
                    self.proc.kill()
                    break
                self.stopping.wait(0.5)

    def check(self):
        if self.reason:
            raise Stop(f"sfm.exe was stopped: {self.reason}")


def gpu_memory(pid: int) -> dict:
    """WDDM's per-process counters in bytes (English counter names), and the adapter total."""
    result = {}
    for name, counter in (("dedicated", "Dedicated Usage"), ("shared", "Shared Usage"),
                          ("committed", "Total Committed")):
        script = (f"(Get-Counter '\\GPU Process Memory(pid_{pid}_*)\\{counter}' -ErrorAction Stop)"
                  ".CounterSamples | Measure-Object CookedValue -Sum | ForEach-Object Sum")
        with contextlib.suppress(Exception):
            out = subprocess.run(["powershell", "-NoProfile", "-Command", script],
                                 capture_output=True, text=True, timeout=60).stdout.strip()
            result[name] = int(float(out))
    with contextlib.suppress(Exception):
        result["adapter"] = subprocess.run(
            ["nvidia-smi", "--query-gpu=name,memory.used,memory.total", "--format=csv,noheader"],
            capture_output=True, text=True, timeout=30).stdout.strip()
    return result


# -- driving the editor ------------------------------------------------------------------------
class Editor:
    """One hidden sfm.exe on a session, with its memory sampler."""

    def __init__(self, args, session: Path, label: str):
        self.args, self.session, self.label = args, session, label
        extra = ["-condebug", "-sfm_noautosave"]
        if not args.stock_heap:
            # Engine model data cache = heapsize - hunk; the default 1 GiB evicts and reloads.
            extra += ["-heapsize", str(args.heap_kb)]
        self.sfm = lg.LiveSfm(sg.TF2, OUTPUT / label, extra_args=extra,
                              env={"SFM_RETAIL_GAME": str(retail_game())})
        self.sfm.args[self.sfm.args.index("-sfm_loadsession") + 1] = str(session)
        self.console = sg.DIST / sg.TF2.mod / "console.log"
        self.fault = sg.DIST / "sfm-fault.log"

    def __enter__(self):
        self.marks = {p: p.stat().st_size if p.exists() else 0 for p in (self.console, self.fault)}
        self.sfm.__enter__()
        self.sampler = Sampler(self.sfm.proc, self.args, self.label, OUTPUT / "samples.csv")
        self.sampler.start()
        return self

    def __exit__(self, *exc):
        self.sampler.stopping.set()
        self.sampler.join(timeout=5)
        self.sfm.__exit__(*exc)
        return False

    def alive(self):
        self.sampler.check()
        self.sfm.alive()

    def log(self) -> str:
        text = self.sfm.read(lg.MOVIE) + self.sfm.read(lg.DX11)
        for path, offset in self.marks.items():
            if path.exists():
                with path.open("rb") as file:
                    file.seek(offset if path.stat().st_size >= offset else 0)
                    text += file.read().decode(errors="replace")
        return text

    def until(self, what: str, condition, timeout: float):
        end = time.monotonic() + timeout
        while time.monotonic() < end:
            self.alive()
            value = condition()
            if value:
                return value
            time.sleep(0.5)
        raise TimeoutError(what)

    def load(self) -> int:
        """Wait for the editor, show it (models load as they are first drawn) and for the memory
        to stop growing. Returns the settled private bytes."""
        self.until("Qt editor ready", lambda: "Qt editor ready: session" in self.sfm.read(), self.args.timeout)
        self.window = self.sfm.editor()
        # One Game Mode round trip: until then Qt does not treat the hidden-start window as active
        # and posted shortcut keys (Save As, export) are ignored.
        self.sfm.f11(self.window)
        self.until("Game mode active", lambda: "Game mode active" in self.sfm.read(), self.args.timeout)
        time.sleep(3)
        self.sfm.f11(self.sfm.window(True))
        self.until("Game mode ended", lambda: "Game mode ended" in self.sfm.read(), self.args.timeout)
        time.sleep(3)
        self.window = self.sfm.editor()
        history: list[tuple[float, int]] = []

        def settled():
            now = time.monotonic()
            history.append((now, self.sampler.private))
            recent = [v for t, v in history if t >= now - 30]
            return now - history[0][0] >= 45 and max(recent) - min(recent) < 64 * MIB
        try:
            self.until("memory to settle", settled, self.args.settle)
        except TimeoutError:
            print(f"  {self.label}: still growing after {self.args.settle:.0f} s, using the current value")
        return self.sampler.private

    def loaded_models(self) -> int:
        found = re.findall(r"^Opened .* models=(\d+) ", self.sfm.read(), re.M)
        return int(found[-1]) if found else -1

    def file_dialog(self, vk: int, title: str, path: Path) -> None:
        """Open a picker with its bound key, replace the file name with ``path`` and accept."""
        dialog = None
        for _ in range(6):
            self.sfm.key(self.sfm.editor(), vk)
            with contextlib.suppress(TimeoutError):
                dialog = self.until(title, lambda: self.sfm.dialog(title), 30)
            if dialog:
                break
        if not dialog:
            seen = []

            def collect(hwnd, _):
                if win32process.GetWindowThreadProcessId(hwnd)[1] == self.sfm.proc.pid and win32gui.IsWindowVisible(hwnd):
                    seen.append((win32gui.GetClassName(hwnd), win32gui.GetWindowText(hwnd)))
            win32gui.EnumWindows(collect, None)
            raise TimeoutError(f"the '{title}' dialog did not open; visible windows: {seen}; "
                               f"layout: {[l for l in gm.QT_LAYOUT.read_text(errors='replace').splitlines() if 'Desktop' in l and ('Image' in l or 'Save' in l)]}")
        time.sleep(2)
        self.sfm.key(dialog, win32con.VK_END, hold=0.02)
        for _ in range(200):
            self.sfm.key(dialog, win32con.VK_BACK, hold=0.005)
        for ch in str(path):
            win32gui.PostMessage(dialog, win32con.WM_CHAR, ord(ch), 1)
        time.sleep(1)
        self.sfm.key(dialog, win32con.VK_RETURN)

    def written(self, path: Path) -> int:
        """Wait for a non-empty file whose size has stopped changing."""
        seen = [-1, time.monotonic()]

        def stable():
            size = path.stat().st_size if path.is_file() else -1
            if size != seen[0]:
                seen[:] = [size, time.monotonic()]
            return size > 0 and time.monotonic() - seen[1] > 5 and size
        return self.until(f"{path} to be written", stable, self.args.timeout)

    def render(self, path: Path) -> dict:
        path.unlink(missing_ok=True)
        time.sleep(3)
        self.file_dialog(IMAGE_KEY, "Export Image from Viewport", path)
        self.written(path)
        from PIL import Image, ImageStat
        image = Image.open(path).convert("L")
        stat = ImageStat.Stat(image)
        lit = sum(image.histogram()[24:]) / (image.width * image.height)
        return {"file": str(path), "mean": round(stat.mean[0], 1), "stddev": round(stat.stddev[0], 1),
                "lit_fraction": round(lit, 3)}


def non_black(frame: dict) -> bool:
    return frame["mean"] > 8 and frame["stddev"] > 8 and frame["lit_fraction"] > 0.1


def frame_difference(a: str, b: str) -> float:
    from PIL import Image, ImageChops, ImageStat
    first = Image.open(a).convert("RGB").resize((320, 180))
    second = Image.open(b).convert("RGB").resize((320, 180))
    return sum(ImageStat.Stat(ImageChops.difference(first, second)).mean) / 3


def error_lines(log: str) -> dict:
    counted: dict[str, int] = {}
    for line in log.splitlines():
        if ERROR_LINES.search(line):
            counted[line[:300]] = counted.get(line[:300], 0) + 1
    return {"total": sum(counted.values()), "distinct": len(counted), "first": list(counted)[:40]}


def crash_dumps() -> set:
    return {str(p) for folder in (sg.DIST, sg.DIST / "bin") for p in folder.glob("sfm_crash_*.mdmp")}


# -- the run -----------------------------------------------------------------------------------
def require_headroom(args, session_bytes: int) -> None:
    """Saving re-encodes the whole session, hence the multiple of the file size."""
    physical, commit = system_memory()
    need = args.target_gib * GIB + 3 * session_bytes + args.min_free_gib * GIB
    print(f"system: {physical / GIB:.1f} GiB free RAM, {commit / GIB:.1f} GiB free commit, "
          f"want {need / GIB:.1f} GiB commit")
    if commit < need or physical < args.pass_gib * GIB + args.min_free_ram_gib * GIB:
        raise Stop("not enough free memory to run safely; close other programs or lower --target-gib")


def next_scene(args, models, history) -> tuple[int, int] | None:
    """(instances, keys) of the next stage from the measured (scene, private bytes) pairs, or
    None when the scene cannot grow."""
    scene, private = history[-1]
    instances, keys = scene["instances"], scene["keys"]
    key_cap = 0 if args.no_keys else int(args.max_session_mb * MIB - instances * 600) // KEY_BYTES
    key_cap = min(key_cap, instances * DURATION_TICKS)
    if keys < key_cap * 0.98:
        if not keys:
            return instances, min(key_cap, 256 * MIB // KEY_BYTES)
        previous = next((h for h in reversed(history[:-1]) if h[0]["keys"] < keys), None)
        slope = (private - previous[1]) / (keys - previous[0]["keys"]) if previous else 0
        wanted = keys + int((args.target_gib * GIB * 1.03 - private) / slope) if slope > 1 else keys * 3
        return instances, min(key_cap, max(wanted, keys + 4 * MIB))
    if instances < args.max_instances:
        more = min(args.max_instances, max(instances * 2, len(models)))
        return more, 0 if args.no_keys else keys
    return None


def run(args) -> int:
    OUTPUT.mkdir(parents=True, exist_ok=True)
    game = retail_game()
    models = find_models(game)[:args.max_models or None]
    if not models:
        raise RuntimeError(f"no usable models under {game}")
    print(f"{len(models)} distinct models, {sum(m[1] for m in models) / GIB:.2f} GiB of mdl/vvd/vtx in {game}")

    if args.dry_run:
        for label, instances, keys in (("dry-unique", len(models), 0), ("dry-keys", len(models), 4_000_000)):
            path = OUTPUT / f"{label}.dmx"
            scene = write_session(path, models, instances, keys)
            print(f"{label}: {scene}")
            check_with_converter(path)
            print(f"{label}: sfm_session_convert read it")
            path.unlink()
        physical, commit = system_memory()
        print(f"system: {physical / GIB:.1f} GiB free RAM, {commit / GIB:.1f} GiB free commit. Dry run OK.")
        return 0

    if not (sg.DIST / "sfm.exe").is_file():
        raise RuntimeError("dist/sfm.exe is not staged")
    (OUTPUT / "samples.csv").write_text("run,seconds,private,working_set,free_physical,free_commit\n", "utf-8")
    report = {"models_available": len(models), "heap_kb": None if args.stock_heap else args.heap_kb,
              "stages": [], "result": "FAIL", "failures": []}
    failures = report["failures"]
    dumps_before = crash_dumps()
    saved = OUTPUT / "saved.dmx"
    saved.unlink(missing_ok=True)
    cfg = sg.DIST / sg.TF2.mod / "cfg"
    layout = sg.DIST.parent / "qt-layout.ini"
    history: list[tuple[dict, int]] = []
    editors: list[Editor] = []

    def record(editor: Editor, scene: dict, private: int) -> dict:
        entry = {"run": editor.label, **scene, "models_loaded": editor.loaded_models(),
                 "private_gib": round(private / GIB, 3),
                 "peak_private_gib": round(editor.sampler.peak_private / GIB, 3),
                 "peak_working_set_gib": round(editor.sampler.peak_working / GIB, 3),
                 "gpu": gpu_memory(editor.sfm.proc.pid)}
        report["stages"].append(entry)
        print(json.dumps(entry), flush=True)
        return entry

    def finish(editor: Editor, entry: dict) -> None:
        entry["peak_private_gib"] = round(editor.sampler.peak_private / GIB, 3)
        entry["peak_working_set_gib"] = round(editor.sampler.peak_working / GIB, 3)
        entry["errors"] = error_lines(editor.log())

    try:
        with lg.prepared(sg.TF2), lg.restored(cfg / "config.cfg", *(sg.ROOT / n for n in USER_SETTINGS)):
            text = layout.read_text("utf-8", errors="replace") if layout.is_file() else ""
            layout.write_bytes(gm.with_settings(text, BINDINGS).encode("utf-8"))

            scene_plan: tuple[int, int] | None = (len(models), 0)
            before = None
            for stage in range(1, args.stages + 1):
                session = OUTPUT / f"stage{stage}.dmx"
                scene = write_session(session, models, *scene_plan)
                print(f"stage {stage}: {scene}", flush=True)
                require_headroom(args, scene["session_bytes"])
                with Editor(args, session, f"stage{stage}") as editor:
                    editors.append(editor)
                    private = editor.load()
                    entry = record(editor, scene, private)
                    history.append((scene, private))
                    scene_plan = next_scene(args, models, history)
                    if private < args.target_gib * GIB and scene_plan and stage < args.stages:
                        finish(editor, entry)
                        session.unlink()
                        continue
                    before = editor.render(OUTPUT / "frame_loaded.png")
                    entry["frame"] = before
                    editor.file_dialog(SAVE_KEY, "Save Document", saved)
                    report["saved_bytes"] = editor.written(saved)
                    time.sleep(3)
                    editor.alive()
                    finish(editor, entry)
                    break
            final_scene, final_private = history[-1]
            if final_private <= args.pass_gib * GIB:
                failures.append(f"private bytes only reached {final_private / GIB:.2f} GiB with "
                                f"{final_scene['instances']} models and {final_scene['keys']} keys; growth was "
                                f"capped by --stages/--max-session-mb/--max-instances, not by sfm.exe failing")
            if not non_black(before):
                failures.append(f"the frame after loading is black or flat: {before}")
            session.unlink(missing_ok=True)

            with Editor(args, saved, "reopen") as editor:
                editors.append(editor)
                private = editor.load()
                entry = record(editor, final_scene, private)
                after = editor.render(OUTPUT / "frame_reopened.png")
                entry["frame"] = after
                editor.alive()
                finish(editor, entry)
            if private <= args.pass_gib * GIB:
                failures.append(f"after reopening, private bytes are only {private / GIB:.2f} GiB")
            if not non_black(after):
                failures.append(f"the frame after reopening is black or flat: {after}")
            difference = frame_difference(before["file"], after["file"])
            report["frame_difference"] = round(difference, 2)
            if difference > 25:
                failures.append(f"the reopened frame differs from the loaded one (mean {difference:.1f}/255)")
            if entry["models_loaded"] != final_scene["instances"]:
                failures.append(f"reopen loaded {entry['models_loaded']} of {final_scene['instances']} models")
    except Exception as e:  # report what was measured, whatever stopped the run
        failures.append(f"{type(e).__name__}: {e}")
        if editors:
            report["last_errors"] = error_lines(editors[-1].log())

    new_dumps = sorted(crash_dumps() - dumps_before)
    report["new_crash_dumps"] = new_dumps
    if new_dumps:
        failures.append(f"new crash dumps: {new_dumps}")
    peaks = [e.sampler for e in editors if hasattr(e, "sampler")]
    report["peak_private_gib"] = round(max((s.peak_private for s in peaks), default=0) / GIB, 3)
    report["peak_working_set_gib"] = round(max((s.peak_working for s in peaks), default=0) / GIB, 3)
    report["result"] = "FAIL" if failures else "PASS"
    (OUTPUT / "report.json").write_text(json.dumps(report, indent=2), "utf-8")
    print(json.dumps({k: v for k, v in report.items() if k != "stages"}, indent=2))
    print(f"{report['result']}: peak private {report['peak_private_gib']} GiB, "
          f"report in {OUTPUT / 'report.json'}")
    return 0 if not failures else 1


def main() -> int:
    p = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    p.add_argument("--dry-run", action="store_true", help="generate and check sessions without sfm.exe")
    p.add_argument("--target-gib", type=float, default=6.0)
    p.add_argument("--pass-gib", type=float, default=4.0)
    p.add_argument("--max-gib", type=float, default=12.0, help="kill sfm.exe above this")
    p.add_argument("--min-free-gib", type=float, default=4.0, help="system free commit to keep")
    p.add_argument("--min-free-ram-gib", type=float, default=2.0)
    p.add_argument("--max-models", type=int, default=0, help="distinct models, 0 = all")
    p.add_argument("--max-instances", type=int, default=20000)
    p.add_argument("--max-session-mb", type=int, default=1500, help="DMX offsets are 32-bit: keep below 2000")
    p.add_argument("--no-keys", action="store_true", help="grow by model instances only")
    p.add_argument("--stages", type=int, default=6, help="editor runs before giving up")
    p.add_argument("--heap-kb", type=int, default=2_000_000, help="-heapsize (below 2097152)")
    p.add_argument("--stock-heap", action="store_true", help="keep the default 1 GiB engine heap/model cache")
    p.add_argument("--timeout", type=float, default=1800, help="seconds for a load, save or export")
    p.add_argument("--settle", type=float, default=900, help="seconds to wait for memory to settle")
    args = p.parse_args()
    if not 0 < args.heap_kb < 2_097_152 or not 0 < args.max_session_mb < 2000:
        p.error("--heap-kb must be below 2097152 and --max-session-mb below 2000")
    try:
        return run(args)
    except (Stop, RuntimeError) as e:
        print(f"STOPPED: {e}")
        return 2


if __name__ == "__main__":
    sys.exit(main())
