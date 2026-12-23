"""Compare numbered PNGs in two folders by absolute frame number."""
import argparse, re
from pathlib import Path
import cv2, numpy as np
ap = argparse.ArgumentParser()
ap.add_argument("a"); ap.add_argument("b"); ap.add_argument("--glob", default="*soldier*png*.png"); ap.add_argument("--top", type=int, default=8)
o = ap.parse_args()
def frames(folder):
    out = {}
    for p in Path(folder).glob(o.glob):
        m = re.search(r"(\d{6})\.png$", p.name)
        if m: out[int(m[1])] = p
    return out
a, b = frames(o.a), frames(o.b)
rows = []
for n in sorted(a.keys() & b.keys()):
    x, y = cv2.imread(str(a[n])), cv2.imread(str(b[n]))
    d = cv2.absdiff(x, y)
    rows.append((d.mean(), int(d.max()), int((d > 4).sum()), n))
if not rows: raise SystemExit(f"no common frames ({len(a)} vs {len(b)})")
print(f"{len(rows)} common frames, identical {sum(r[1]==0 for r in rows)}, mean {np.mean([r[0] for r in rows]):.6f}, peak {max(r[1] for r in rows)}")
for r in sorted(rows, reverse=True)[:o.top]: print("  frame %d mean %.6f peak %d over4 %d" % (r[3], r[0], r[1], r[2]))
