"""Opt-in paired SFM movie exports. Requires numpy and an OpenEXR-enabled OpenCV build."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import csv
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

os.environ.setdefault("OPENCV_IO_ENABLE_OPENEXR", "1")
import cv2
import numpy as np

import sandbox
import sfm_game as sg
from test_qt_editor import find_retail_sfm_game

# A short shot with shutter samples, screen refraction or animated light styles.
# The second number is the full length of the corresponding retail DMX.
FILMS = {"soldier": (207, 2276), "heavy": (1650, 2347), "engineer": (1090, 2204)}
COLUMNS = ("frame", "nonblack", "mean", "rms", "peak", "over4", "block8", "peak_x", "peak_y")
LINEAR_COLUMNS = ("linear_mean", "linear_peak", "linear_block8")


def export(folder, backend, film, start, count, fmt, width, debug):
    game = find_retail_sfm_game()
    if not game:
        raise FileNotFoundError("Set SFM_RETAIL_GAME to the SourceFilmmaker/game directory.")
    session = game / f"tf_movies/elements/sessions/mtt_{film}/mtt_{film}.dmx"
    if not session.is_file():
        raise FileNotFoundError(session)
    folder.mkdir(parents=True, exist_ok=True)
    name = f"{film}-{start}-{width}-{fmt}"
    if any(folder.glob(f"{name}*.{fmt}")):
        raise FileExistsError(f"Use an empty destination for {name}, or pass --compare-only.")
    args = [str(sg.DIST / "sfm.exe"), *sg.game_args(sg.TF_MOVIES), f"-{backend}",
            "-windowed", "-w", "1280", "-h", "720", "-novid", "-nohltv", "-noreplay", "-nosteam",
            "-nosound", "-nopreloadmodels", "-norebuildaudiocache", "+mat_hdr_level", "3",
            "-sfm_loadsession", str(session), "-nomouse", "-sfmclientparticles", "-sfm_externalcursor",
            "+mat_focus_sleep", "0", "+fps_max", "60", "-sfm_skip_hidden_present", "-sfm_frame", str(start)]+os.environ.get("SFM_EXTRA_FLAGS","").split()
    if debug and backend == "dx11":
        args.append("-dx11_debug")
    env = sg.launch_env(sg.TF_MOVIES)
    env.update(SFM_RETAIL_GAME=str(game), SFM_QT_PYTHON=sys.executable, SFM_QT_SILENT="1",
               SFM_QT_MOVIE=str(folder / f"{name}.{fmt}"), SFM_QT_COUNT=str(count),
               SFM_QT_EXR_PASSES="0", SFM_QT_EXR_PRECISION="float", SFM_QT_EXR_COMPRESSION="none",
               SFM_QT_OUTPUT_WIDTH=str(width), SFM_QT_OUTPUT_HEIGHT=str(width * 9 // 16))
    log = sg.DIST / "sfm-dx11.log"
    offset = log.stat().st_size if log.exists() else 0
    print(f"Rendering {count} frames of {name} on {backend}", flush=True)
    startup = subprocess.STARTUPINFO()
    startup.dwFlags = subprocess.STARTF_USESHOWWINDOW
    startup.wShowWindow = 0
    subprocess.run(args, cwd=sg.DIST, env=env, startupinfo=startup, check=True)
    if backend == "dx11":
        with log.open("rb") as file:
            file.seek(offset)
            trace = file.read().decode(errors="replace")
        (folder / f"{name}-sfm-dx11.log").write_text(trace, encoding="utf-8")
        check_device(trace)


def check_device(trace):
    if not re.search(r"Direct3D 11 shutdown: draws=[1-9]\d* rejected=0\b", trace):
        raise RuntimeError("Missing successful D3D11 draw and shutdown report")
    for line in trace.splitlines():
        if re.search(r"D3D11 \[[012]/| failed\b|Unsupported texture|Rejected draw", line, re.I):
            raise RuntimeError(line)


def linear_light(image):
    # The default SFM EXR beauty pass stores extended sRGB. Use the same
    # inverse transfer as FloatFrame::splitLighting, preserving values over 1.
    positive = np.maximum((image + 0.055) / 1.055, 0)
    return np.where(image <= 0.04045, image / 12.92, cv2.pow(positive, 2.4))


def compare(dirs, film, start, count, fmt, width, report):
    # Compare as stored, plus linear-light error for EXR. One level is 1/255.
    height = width * 9 // 16
    prefix = f"{film}-{start}-{width}-{fmt}"
    expected = [f"{prefix}{n:06}.{fmt}" for n in range(start, start + count)]
    for folder in dirs:
        if sorted(path.name for path in folder.glob(f"{prefix}*.{fmt}")) != expected:
            raise RuntimeError(f"Missing or unexpected frames for {prefix} in {folder}")
    trace = dirs[1] / f"{prefix}-sfm-dx11.log"
    if trace.is_file():
        check_device(trace.read_text(encoding="utf-8", errors="replace"))

    def metric(name):
        frames = []
        for folder in dirs:
            path = folder / name
            frame = cv2.imread(str(path), cv2.IMREAD_UNCHANGED)
            dtype = np.float32 if fmt == "exr" else np.uint8
            if frame is None or frame.shape != (height, width, 3) or frame.dtype != dtype:
                raise ValueError(f"Incorrect dimensions or format in {path}")
            if fmt == "exr" and not np.isfinite(frame).all():
                raise ValueError(f"Non-finite pixel in {path}")
            frames.append(frame)
        a, b = frames
        if a.any() != b.any():
            raise RuntimeError(f"Only one renderer produced a black frame for {name}")
        error = cv2.absdiff(a, b).astype(np.float32, copy=False)
        if fmt == "exr":
            error *= 255
        y, x, _ = np.unravel_index(error.argmax(), error.shape)
        mean, std = cv2.meanStdDev(error)
        rms = np.sqrt((mean**2 + std**2).mean())
        block = cv2.resize(error, (width // 8, height // 8), interpolation=cv2.INTER_AREA)
        row = (int(Path(name).stem[-6:]), int(a.any()), mean.mean(), rms, error.max(),
               np.count_nonzero(error > 4), block.max(), x, y)
        if fmt == "exr":
            delta = cv2.absdiff(linear_light(a), linear_light(b)) * 255
            if not np.isfinite(delta).all():
                raise ValueError(f"Non-finite linear error in {name}")
            region = cv2.resize(delta, (width // 8, height // 8), interpolation=cv2.INTER_AREA)
            row += (delta.mean(dtype=np.float64), delta.max(), region.max())
        return row

    cv2.setNumThreads(1)
    with ThreadPoolExecutor(max_workers=4 if width <= 1920 else 1) as pool:
        rows = list(pool.map(metric, expected))
    with report.open("w", newline="") as file:
        writer = csv.writer(file)
        writer.writerow(COLUMNS + (LINEAR_COLUMNS if fmt == "exr" else ()))
        writer.writerows(rows)
    data = np.array(rows)
    if not data[:, 1].any():
        raise RuntimeError(f"All reference frames are black in {prefix}")
    worst = data[data[:, 2].argmax()]
    block = data[data[:, 6].argmax()]
    print(f"{prefix}  {count} pairs  mean {data[:, 2].mean():.6g}  worst mean {worst[2]:.6g} "
          f"at {int(worst[0])}  peak {data[:, 4].max():.6g}  max block {block[6]:.6g} "
          f"at {int(block[0])}  channels over 4: {int(data[:, 5].sum())}")
    if fmt == "exr":
        print(f"Linear light  mean {data[:, 9].mean():.6g}  worst mean {data[:, 9].max():.6g} "
              f"peak {data[:, 10].max():.6g}  max block {data[:, 11].max():.6g}")
    return data


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--film", choices=FILMS)
    ap.add_argument("--format", choices=["png", "exr"])
    ap.add_argument("--start", type=int)
    ap.add_argument("--count", type=int, default=3)
    ap.add_argument("--full", action="store_true", help="Render complete retail sessions.")
    ap.add_argument("--width", type=int, default=640)
    ap.add_argument("--debug", action="store_true", help="Enable the optional D3D11 debug layer.")
    ap.add_argument("--max-mean", type=float, help="Fail if any frame's mean absolute error exceeds this many levels.")
    ap.add_argument("--max-block", type=float, help="Fail if any 8x8 channel mean exceeds this many error levels.")
    ap.add_argument("--out", type=Path)
    ap.add_argument("--compare-only", type=Path, nargs=2, metavar=("DX9", "DX11"))
    args = ap.parse_args()
    if args.width < 16 or args.width % 16 or args.count < 1:
        ap.error("Use a positive frame count and a width divisible by 16.")
    if any(v is not None and (not np.isfinite(v) or v < 0) for v in (args.max_mean, args.max_block)):
        ap.error("Error limits must be finite and nonnegative.")
    if args.start is not None and (not args.film or args.full):
        ap.error("--start requires a single film and a partial export.")
    base = sg.ROOT / "build/dx11"
    base.mkdir(parents=True, exist_ok=True)
    out = args.out.resolve() if args.out else Path(tempfile.mkdtemp(dir=base, prefix="pairs-"))
    out.mkdir(parents=True, exist_ok=True)
    print(f"Writing reports in {out}")
    dirs = args.compare_only or [out / "dx9", out / "dx11"]
    for film in [args.film] if args.film else FILMS:
        first, length = FILMS[film]
        start = 0 if args.full else first if args.start is None else args.start
        count = length if args.full else args.count
        if start < 0 or start + count > length:
            ap.error(f"Requested range exceeds {film} duration ({length} frames).")
        for fmt in [args.format] if args.format else ["png", "exr"]:
            if not args.compare_only:
                for backend, folder in zip(("dx9", "dx11"), dirs):
                    export(folder, backend, film, start, count, fmt, args.width, args.debug)
            report = out / f"{film}-{start}-{args.width}-{fmt}.csv"
            rows = compare(dirs, film, start, count, fmt, args.width, report)
            for column, limit in ((2, args.max_mean), (6, args.max_block)):
                if limit is None:
                    continue
                worst = rows[rows[:, column].argmax()]
                if worst[column] > limit:
                    raise RuntimeError(f"{report.name} frame {int(worst[0])} "
                                       f"{COLUMNS[column]} error {worst[column]:.6g} exceeds {limit}")


if __name__ == "__main__":
    sandbox.ensure()
    main()
