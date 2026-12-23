"""Time unattended movie exports and record how busy the machine was.

    python tests/bench_export.py --dist dist-base --backend dx9 --width 1280
    python tests/bench_export.py --dist dist --backend dx11 --width 1280 --detail

Each run appends one JSON row to build/bench/results.jsonl. ``export`` runs from
the first encoder folder to the finished movie. ``total`` adds startup, map load
and exit. The movie, logs and profile stay in build/bench/<tag>.
"""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import threading
import time

ROOT = Path(__file__).resolve().parents[1]
FILMS = {"soldier": 2276, "heavy": 2347, "engineer": 2204}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--dist", default="dist")
    ap.add_argument("--backend", choices=["dx9", "dx11"], required=True)
    ap.add_argument("--film", choices=FILMS, default="soldier")
    ap.add_argument("--session", help="Another version of the same film")
    ap.add_argument("--width", type=int, default=1280)
    ap.add_argument("--start", type=int, default=0)
    ap.add_argument("--count", type=int, default=0, help="0 renders to the end")
    ap.add_argument("--format", default="mp4")
    ap.add_argument("--tag", default="")
    ap.add_argument("--audio", action="store_true", help="Mix the session's sound into the movie")
    ap.add_argument("--profile", action="store_true", help="Coarse engine scopes")
    ap.add_argument("--detail", action="store_true", help="Engine scopes plus GPU timers (slower)")
    ap.add_argument("--sample", type=float, default=0, metavar="SECONDS", help="Run the CPU sampler")
    ap.add_argument("--sample-delay", type=float, default=5, help="Seconds after the export begins")
    ap.add_argument("--env", action="append", default=[], metavar="NAME=VALUE")
    ap.add_argument("--resume", action="store_true", help="Keep the folder of an interrupted run with the same tag")
    ap.add_argument("--threads", action="store_true", help="CPU time of each thread and child process")
    ap.add_argument("--timeout", type=float, default=3600)
    ap.add_argument("extra", nargs="*", help="More engine arguments, after --")
    opt = ap.parse_args()

    dist = (ROOT / opt.dist).resolve()
    os.environ["SFM_DIST"] = str(dist)
    os.environ.setdefault("SFM_TEST_ALLOW_MULTIPLE", "1")
    sys.path.insert(0, str(ROOT / "tests"))
    import psutil
    import sfm_game as sg

    game = Path(os.environ.get("SFM_RETAIL_GAME", r"O:\SteamLibrary\steamapps\common\SourceFilmmaker\game"))
    session = game / f"tf_movies/elements/sessions/mtt_{opt.film}/mtt_{opt.film}.dmx"
    if opt.session:
        session = Path(opt.session).resolve()
    count = opt.count or FILMS[opt.film] - opt.start
    name = opt.tag or f"{opt.film}-{opt.backend}-{opt.width}-{opt.start}+{count}"
    folder = ROOT / "build/bench" / name
    if folder.exists() and not opt.resume:
        shutil.rmtree(folder)
    folder.mkdir(parents=True, exist_ok=True)
    movie = folder / f"movie.{opt.format}"
    height = opt.width * 9 // 16
    args = [str(dist / "sfm.exe"), *sg.game_args(sg.TF_MOVIES), f"-{opt.backend}",
            "-windowed", "-w", "1280", "-h", "720", "-novid", "-nohltv", "-noreplay", "-nosteam",
            "-nosound", "-nopreloadmodels", "-norebuildaudiocache", "+mat_hdr_level", "3",
            "-sfm_loadsession", str(session), "-nomouse", "-sfmclientparticles", "-sfm_externalcursor",
            "+mat_focus_sleep", "0", "+fps_max", "120", "-sfm_skip_hidden_present",
            "-sfm_frame", str(opt.start), *opt.extra]
    env = sg.launch_env(sg.TF_MOVIES)
    env.update(SFM_RETAIL_GAME=str(game), SFM_QT_PYTHON=sys.executable, SFM_QT_MOVIE=str(movie),
               SFM_QT_COUNT=str(count), SFM_QT_OUTPUT_WIDTH=str(opt.width), SFM_QT_OUTPUT_HEIGHT=str(height),
               SFM_QT_EXR_PASSES="0", SFM_QT_EXR_PRECISION="float", SFM_QT_EXR_COMPRESSION="none")
    if not opt.audio:
        env["SFM_QT_SILENT"] = "1"
    if opt.profile or opt.detail:
        env["SFM_RENDER_PROFILE"] = str(folder / "profile.csv")
    if opt.detail:
        env["SFM_RENDER_DETAIL"] = "1"
    for item in opt.env:
        key, value = item.split("=", 1)
        env[key] = value
    logs = {n: (dist / n).stat().st_size if (dist / n).exists() else 0
            for n in ("sfm-movie.log", "sfm-dx11.log", "sfm-fault.log")}

    startup = subprocess.STARTUPINFO()
    startup.dwFlags = subprocess.STARTF_USESHOWWINDOW
    startup.wShowWindow = 0
    others = [p.pid for p in psutil.process_iter(["name"]) if (p.info["name"] or "").lower() == "sfm.exe"]
    launched = time.perf_counter()
    cpu0 = psutil.cpu_times()
    child = subprocess.Popen(args, cwd=dist, env=env, startupinfo=startup)
    process = psutil.Process(child.pid)
    begin = end = None
    recovery = folder / f"{movie.name}.sfm-render"
    first = movie if opt.format == "mp4" else None
    tree_cpu, names, threads, started, looked = {}, {}, {}, {}, 0
    peak = 0
    gpu = []
    done = threading.Event()

    def watch_gpu():
        smi = shutil.which("nvidia-smi")
        while smi and not done.wait(2):
            try:
                row = subprocess.run([smi, "--query-gpu=utilization.gpu,clocks.sm,memory.used",
                                      "--format=csv,noheader,nounits"], capture_output=True, text=True, timeout=5)
                gpu.append([time.perf_counter()] + [int(x) for x in row.stdout.split(",")])
            except (OSError, ValueError, subprocess.SubprocessError):
                return

    threading.Thread(target=watch_gpu, daemon=True).start()
    sampler = None
    while child.poll() is None:
        now = time.perf_counter()
        if begin is None and (recovery.exists() if first else any(folder.glob(f"*.{opt.format}"))):
            begin = now
            if opt.sample:
                sampler = subprocess.Popen([str(ROOT / "build/sampler.exe"), str(child.pid), str(opt.sample),
                                            str(folder / "samples.txt"), "2", str(opt.sample_delay)])
        if end is None and first and movie.exists():
            end = now
        # Listing every process is slow, and it would compete with the export.
        if now - looked >= 1:
          looked = now
          try:
            peak = max(peak, process.memory_info().private)
            for p in [process, *process.children(recursive=True)]:
                t = p.cpu_times()
                tree_cpu[p.pid] = t.user + t.system
                if p.pid not in names:
                    names[p.pid] = p.name()
                if opt.threads and p.pid == child.pid and begin:
                    for t in p.threads():
                        threads[t.id] = round(t.user_time + t.system_time, 1)
                        started.setdefault(t.id, threads[t.id])
          except psutil.Error:
            pass
        if now - launched > opt.timeout:
            child.kill()
            raise SystemExit("timed out")
        time.sleep(0.05)
    stopped = time.perf_counter()
    done.set()
    if sampler:
        sampler.wait()
    if end is None and (movie.exists() or not first):
        end = stopped
    cpu1 = psutil.cpu_times()
    busy = sum(cpu1) - cpu1.idle - sum(cpu0) + cpu0.idle
    # psutil counts DPC and interrupt time inside system as well.
    busy -= sum(getattr(cpu1, n, 0) - getattr(cpu0, n, 0) for n in ("interrupt", "dpc"))
    for log, offset in logs.items():
        if (dist / log).exists():
            with (dist / log).open("rb") as file:
                file.seek(offset)
                text = file.read()
            if text:
                (folder / log).write_bytes(text)
    in_export = [g for g in gpu if begin and begin <= g[0] <= (end or stopped)]
    mean = lambda i: round(sum(g[i] for g in in_export) / len(in_export), 1) if in_export else None
    row = dict(tag=name, when=time.strftime("%Y-%m-%d %H:%M:%S"), dist=opt.dist, backend=opt.backend, film=opt.film,
               width=opt.width, start=opt.start, count=count, audio=opt.audio, extra=opt.extra, env=opt.env,
               profile=opt.profile or opt.detail, exit=child.returncode, finished=movie.exists() or not first,
               total=round(stopped - launched, 2), startup=begin and round(begin - launched, 2),
               export=begin and end and round(end - begin, 2),
               size=movie.stat().st_size if movie.exists() else None,
               own_cpu=round(sum(tree_cpu.values()), 1), other_cpu=round(busy - sum(tree_cpu.values()), 1),
               other_cores=round((busy - sum(tree_cpu.values())) / (stopped - launched), 2),
               gpu_busy=mean(1), gpu_mhz=mean(2), peak_mb=peak >> 20, other_sfm=len(others))
    if opt.threads:
        row["threads"] = sorted((round(threads[t] - started[t], 1) for t in threads), reverse=True)[:8]
        by_name = {}
        for pid, seconds in tree_cpu.items():
            by_name[names[pid]] = round(by_name.get(names[pid], 0) + seconds, 1)
        row["processes"] = by_name
    with (ROOT / "build/bench/results.jsonl").open("a") as file:
        file.write(json.dumps(row) + "\n")
    print(json.dumps(row, indent=1))
    return 0 if row["finished"] and not child.returncode else 1


if __name__ == "__main__":
    raise SystemExit(main())
