"""Print sections of a sampler report: hot.py report.txt [thread_rank] [section] [rows] [filter]"""
import re, sys
text = open(sys.argv[1], errors="replace").read().split("\n== thread ")
rank = int(sys.argv[2]) if len(sys.argv) > 2 else 0
want = sys.argv[3] if len(sys.argv) > 3 else "self"
rows = int(sys.argv[4]) if len(sys.argv) > 4 else 40
pattern = re.compile(sys.argv[5], re.I) if len(sys.argv) > 5 else None
threads = []
for part in text[1:]:
    tid = part.split()[0]
    if tid not in threads: threads.append(tid)
if want == "threads":
    print(text[0]); sys.exit()
for part in text[1:]:
    head, *lines = part.splitlines()
    tid, title = head.split(" ", 1)
    if tid == threads[rank] and title == want:
        lines = [l for l in lines if not pattern or pattern.search(l)]
        print("\n".join(l[:200] for l in lines[:rows]))
