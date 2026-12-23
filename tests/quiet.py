"""Wait until other programs leave the CPU mostly idle: quiet.py [cores] [max_wait_seconds]"""
import sys, time, psutil
limit = float(sys.argv[1]) if len(sys.argv) > 1 else 2.0
until = time.time() + (float(sys.argv[2]) if len(sys.argv) > 2 else 400)
calm = 0
while time.time() < until:
    used = psutil.cpu_percent(interval=2) / 100 * psutil.cpu_count()
    calm = calm + 1 if used < limit else 0
    if calm >= 4: print(f"quiet: {used:.1f} threads busy"); sys.exit(0)
busy = {}
for p in psutil.process_iter(["name"]): p.cpu_percent()
time.sleep(1)
for p in psutil.process_iter(["name"]):
    try: busy[p.info["name"]] = busy.get(p.info["name"], 0) + p.cpu_percent()
    except psutil.Error: pass
print("still busy:", sorted(((round(v), k) for k, v in busy.items() if v > 20 and k != "System Idle Process"), reverse=True)[:8]); sys.exit(1)
