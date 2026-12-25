"""Inspect Source 1 BSP header lump counts without modifying game files.

    python tests/csm/map_limits.py [maps_or_dirs...]
"""
from __future__ import annotations

import argparse
from collections import Counter
from pathlib import Path
import struct

DEFAULTS = [
    Path(r"C:\Program Files\Steam\steamapps\common\Team Fortress 2\tf\maps"),
    Path(r"G:\SteamLibrary\steamapps\common\csgo legacy\csgo\maps"),
]

# Lump number, name, bytes per record by recognized lump version, former
# 64-final header limit. Byte counts for variable-size lumps are informational.
FIELDS = [
    (0, "entity bytes", {0: 1}, None),
    (1, "planes", {0: 20}, 65536),
    (2, "texture data", {0: 32}, 2048),
    (3, "vertices", {0: 12}, 65536),
    (4, "visibility bytes", {0: 1}, 16777216),
    (5, "nodes", {0: 32}, 65536),
    (6, "texture infos", {0: 72}, 12288),
    (7, "faces", {1: 56}, 65536),
    (8, "LDR lighting bytes", {1: 1}, 16777216),
    (10, "leaves", {0: 56, 1: 32}, 65536),
    (12, "edges", {0: 4}, 256000),
    (13, "surface edges", {0: 4}, 512000),
    (14, "models", {0: 48}, 1024),
    (15, "LDR world lights", {0: 88, 1: 100}, 8192),
    (16, "leaf faces", {0: 2}, 65536),
    (17, "leaf brushes", {0: 2}, 65536),
    (18, "brushes", {0: 12}, 8192),
    (19, "brush sides", {0: 8}, 65536),
    (26, "displacements", {0: 176}, 2048),
    (42, "cubemap samples", {0: 16}, 1024),
    (45, "overlays", {0: 352}, 512),
    (53, "HDR lighting bytes", {1: 1}, 16777216),
    (54, "HDR world lights", {0: 88, 1: 100}, 8192),
    (58, "HDR faces", {1: 56}, 65536),
]
HEADER_SIZE = 8 + 64 * 16 + 4


def read_header(path: Path):
    with path.open("rb") as f:
        header = f.read(HEADER_SIZE)
    if len(header) != HEADER_SIZE or header[:4] != b"VBSP":
        raise ValueError(f"{path}: expected a complete little-endian VBSP header")
    version, = struct.unpack_from("<I", header, 4)
    lumps = list(struct.iter_unpack("<4I", header[8:-4]))
    length = path.stat().st_size
    for i, (offset, size, _, _) in enumerate(lumps):
        if size and (offset < HEADER_SIZE or offset + size > length):
            raise ValueError(f"{path}: lump {i} outside file")
    return version, lumps


def report(source: Path) -> None:
    files = sorted(source.glob("*.bsp")) if source.is_dir() else [source]
    if not files:
        raise ValueError(f"{source}: no maps")
    maps = {p.name: read_header(p) for p in files}
    versions = Counter(version for version, _ in maps.values())
    packed = sum(any(stored and decoded for _, stored, _, decoded in lumps)
                 for _, lumps in maps.values())
    print(f"{source} ({len(files)} maps, BSP versions {dict(versions)}, {packed} with compressed lumps)")
    print(f"{'Lump':<24} {'Peak':>11} {'Above old cap':>14}   Peak map")
    issues = []
    for i, name, sizes, old in FIELDS:
        counts = []
        for filename, (_, lumps) in maps.items():
            _, stored, version, decoded = lumps[i]
            if not stored:
                continue
            size = decoded or stored
            if version not in sizes or size % sizes[version]:
                issues.append(f"{filename}: check {name} (lump {i}, v{version}, {size} bytes)")
                continue
            counts.append((size // sizes[version], filename))
        if counts:
            peak, filename = max(counts)
            above = "-" if old is None else str(sum(n > old for n, _ in counts))
            print(f"{name:<24} {peak:>11,} {above:>14}   {filename}")
    for i in range(64):
        versions = Counter(lumps[i][2] for _, lumps in maps.values() if lumps[i][1])
        if len(versions) > 1:
            print(f"Lump {i} versions: {dict(versions)}")
    for issue in issues:
        print(issue)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("sources", type=Path, nargs="*")
    for source in parser.parse_args().sources or DEFAULTS:
        report(source)
