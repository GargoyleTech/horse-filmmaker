"""Generate a local-only CS:GO map-limit fixture from staged de_mirage.bsp. Do not distribute.

Run after scripts/mount_csgo.py. --entities only upgrades a byte-identical base fixture.
"""
import argparse
from pathlib import Path
import struct
import tempfile

MAPS = Path(__file__).resolve().parents[2] / "dist/csm/maps"
SOURCE = MAPS / "de_mirage.bsp"
OUTPUT = MAPS / "csm_limits_probe.bsp"

# Section number -> (bytes per item, target count).
TARGETS = {6: (72, 32768), 18: (12, 32768), 19: (8, 655360),
           45: (352, 8192), 60: (8, 8192), 61: (4, 8192)}


def section(data, index):
    offset, size, version, decoded = struct.unpack_from("<4I", data, 8 + 16 * index)
    if not size or decoded or version or offset < 1036 or offset + size > len(data):
        raise ValueError(f"Expected an uncompressed version 0 Mirage lump {index}")
    return data[offset:offset + size]


def make_fixture(include_entities):
    if OUTPUT.exists() and not include_entities:
        raise FileExistsError(f"Leaving existing map in place: {OUTPUT}")
    data = bytearray(SOURCE.read_bytes())
    if data[:8] != b"VBSP\x15\x00\x00\x00":
        raise ValueError("Expected the staged CS:GO Legacy version 21 de_mirage.bsp")
    pieces = {i: section(data, i) for i in TARGETS}
    counts = {}
    for i, (size, maximum) in TARGETS.items():
        n, rest = divmod(len(pieces[i]), size)
        if rest or not 0 < n < maximum:
            raise ValueError(f"Unexpected source count for lump {i}")
        counts[i] = n
    if counts[45] != counts[60] or counts[45] != counts[61]:
        raise ValueError("Expected one fade and system-level record per overlay")

    # Keep leaf brush lists intact; added brushes are copies placed outside leaves.
    tex, brushes, sides = (pieces[i] for i in (6, 18, 19))
    leaf_brushes = section(data, 17)
    for (brush,) in struct.iter_unpack("<H", leaf_brushes):
        first, n, _ = struct.unpack_from("<iii", brushes, brush * 12)
        if first < 0 or n <= 0 or first + n > counts[19]:
            raise ValueError("Mirage contains an invalid brush range")
        # Exercise the general collision path and a live high texinfo index.
        surface, = struct.unpack_from("<h", sides, first * 8 + 2)
        if n > 6 and 0 <= surface < counts[6]:
            break
    else:
        raise ValueError("Expected a referenced non-box brush with a texture")
    tex += tex[surface * 72:(surface + 1) * 72] * (32768 - counts[6])
    brushes += brushes[:12] * (32768 - counts[18])
    relocated = sides[first * 8:(first + n) * 8]
    struct.pack_into("<h", relocated, 2, 32767)
    sides += sides[:8] * (655360 - counts[19] - n)
    sides += relocated
    struct.pack_into("<i", brushes, brush * 12, 655360 - n)

    # Face-less overlays initialize the real renderer's overlay objects but
    # never create a fragment or draw duplicate decals. Preserve both parallel
    # metadata arrays. The first real overlay's material and basis stay valid.
    overlays = pieces[45]
    blank = overlays[:352]
    struct.pack_into("<H", blank, 6, 0)
    for i in range(counts[45], 8192):
        struct.pack_into("<i", blank, 0, i)
        overlays += blank
    for i in (60, 61):
        pieces[i] += pieces[i][:TARGETS[i][0]] * (8192 - counts[i])

    # Existing absolute offsets, especially those inside the game lump, stay
    # valid because new data is appended. Do not move the original pakfile.
    for i, piece in pieces.items():
        data.extend(bytes(-len(data) % 4))
        struct.pack_into("<II", data, 8 + 16 * i, len(data), len(piece))
        data.extend(piece)
    upgrade = OUTPUT.exists()
    if upgrade and (not include_entities or OUTPUT.is_symlink() or OUTPUT.read_bytes() != data):
        raise FileExistsError(f"Leaving existing map in place: {OUTPUT}")
    if include_entities:
        # The game allocates info_null edicts before Spawn removes them.
        # An unregistered class exercises key/value parsing without doing so.
        old = section(data, 0)
        records = old.splitlines().count(b"{")
        if not old.endswith(b"\n\0") or records != old.count(b'"classname"') or not 0 < records < 65536:
            raise ValueError("Expected de_mirage entity records and a final NUL")
        extra = b'{\n"classname" "csm_test_record"\n}\n' * (65536 - records)
        entities = old[:-1] + extra + b"\0"
        data.extend(bytes(-len(data) % 4))
        struct.pack_into("<II", data, 8, len(data), len(entities))
        data.extend(entities)
        print(f"Entity records: {records} -> 65536 (unregistered csm_test_record may log warnings)")
    with tempfile.TemporaryDirectory(dir=MAPS) as tmp:
        probe = Path(tmp) / OUTPUT.name
        probe.write_bytes(data)
        check = probe.read_bytes()
        for i, (size, goal) in TARGETS.items():
            readback = section(check, i)
            if len(readback) != size * goal or readback != pieces[i]:
                raise ValueError(f"Readback failed for lump {i}")
            print(f"Lump {i}: {counts[i]} -> {goal}")
        if section(check, 17) != leaf_brushes:
            raise ValueError("Unexpected change to leaf brushes")
        print(f"Referenced brush {brush} now uses sides {655360-n}..655359 and texinfo 32767")
        if include_entities and section(check, 0) != entities:
            raise ValueError("Entity record readback failed")
        if upgrade:
            probe.replace(OUTPUT)
        else:
            OUTPUT.hardlink_to(probe)
    print(OUTPUT)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--entities", action="store_true", help="Add unregistered records to reach 65536 internal entities")
    make_fixture(parser.parse_args().entities)
