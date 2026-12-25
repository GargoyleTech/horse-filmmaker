"""Build a local 32,768-displacement load probe from unmodified CS:GO Mirage.

Tests loading and mesh allocation only (patches sit outside the scene, collision off). Do not distribute.
"""
from pathlib import Path
import struct
import tempfile

MAPS = Path(__file__).resolve().parents[2] / "dist/csm/maps"
OUTPUT = MAPS / "csm_disps_probe.bsp"
TARGET = 32768
TEMPLATE = 499


def require(ok, message):
    if not ok:
        raise ValueError(message)


def section(data, i):
    offset, size, version, decoded = struct.unpack_from("<4I", data, 8 + 16 * i)
    require(size and not decoded and 1036 <= offset <= len(data) - size, f"Unexpected lump {i}")
    return data[offset:offset + size]


def check_location(data):
    # Verify an envelope around all translated quads against the BSP.
    nodes, planes, leaves = (section(data, i) for i in (5, 1, 10))
    limits = ((-650, -596), (4700, 12690), (-96, -24))
    stack = [0]
    seen = set()
    while stack:
        node = stack.pop()
        if node < 0:
            contents, cluster = struct.unpack_from("<ih", leaves, (-1 - node) * 32)
            require(contents & 1 and cluster == -1, "Expected only solid, unclustered space")
            continue
        require(node not in seen, "Invalid node traversal")
        seen.add(node)
        plane, front, back = struct.unpack_from("<iii", nodes, node * 32)
        *normal, dist = struct.unpack_from("<4f", planes, plane * 20)
        if sum(max(a*n, b*n) for (a, b), n in zip(limits, normal)) >= dist:
            stack.append(front)
        if sum(min(a*n, b*n) for (a, b), n in zip(limits, normal)) <= dist:
            stack.append(back)


def main():
    if OUTPUT.exists():
        raise FileExistsError(f"Existing map left untouched: {OUTPUT}")
    data = bytearray((MAPS / "de_mirage.bsp").read_bytes())
    require(data[:8] == b"VBSP\x15\0\0\0", "Expected CS:GO Legacy Mirage")
    check_location(data)
    parts = {i: section(data, i) for i in (7, 26, 27, 28, 31, 33, 34, 48, 53, 58)}
    disps, vertices, tris = parts[26], parts[33], parts[48]
    count = len(disps) // 176
    extra = TARGET - count
    require(len(disps) == 954 * 176, "Unexpected Mirage displacement count")
    d = disps[176*TEMPLATE:176*(TEMPLATE+1)]
    v, t, power, flags = struct.unpack_from("<4I", d, 12)
    face, = struct.unpack_from("<H", d, 36)
    samples, = struct.unpack_from("<I", d, 44)
    require(power == 2 and flags == 0x80000000 and face == 16603, "Unexpected displacement template")
    require(all(d[j:j+2] == b"\xff\xff" for j in range(48, 96, 6))
            and all(d[j] == 0 for j in range(104, 136, 10)), "Template has neighbors")
    require(not any(vertices[v*20:v*20+500]), "Expected a flat, unpainted template")
    source = {i: parts[i][face*56:face*56+56] for i in (7, 58)}
    first_face = len(parts[58]) // 56
    first_original = len(parts[27]) // 56
    require(len(parts[7]) == len(parts[58]) and first_face + extra <= 65536, "Face limit")
    original, = struct.unpack_from("<i", source[58], 44)
    source[27] = parts[27][original*56:original*56+56]
    require(all(struct.unpack_from("<h", f, 12)[0] == TEMPLATE for f in source.values()), "Face mismatch")

    # Validate base geometry and the exact HDR lighting layout before cloning.
    surf_edges, edges, points = (section(data, i) for i in (13, 12, 3))
    first_edge, n, tex = struct.unpack_from("<ihh", source[58], 4)
    require(n == 4, "Expected a quad")
    for e in struct.unpack_from("<4i", surf_edges, first_edge*4):
        index = struct.unpack_from("<HH", edges, abs(e)*4)[e < 0]
        x, y, z = struct.unpack_from("<3f", points, index*12)
        require(-640 <= x <= -608 and y == 632 and -84 <= z <= -32, "Changed quad bounds")
    require(struct.unpack_from("<I", section(data, 6), tex*72+64)[0] & 0x800, "Expected bumped lightmap")
    require(struct.unpack_from("<I", section(data, 59))[0] & 0x14 == 0x14, "Expected directional lighting")
    require(source[58][16:20] == b"\0\xff\xff\xff" and
            struct.unpack_from("<ii", source[58], 36) == (3, 4), "Expected 20 luxels and one style")
    offset, = struct.unpack_from("<i", source[58], 20)
    # One style average, four RGBExp planes and one directional plane.
    light = parts[53][offset-4:offset+20*5*4]
    sample_data = parts[34][samples:samples+80]
    require(struct.unpack_from("<I", disps, 176*(TEMPLATE+1)+44)[0] == samples+80, "Sample range")
    norm_start = sum(row[0] for row in struct.iter_unpack("<8xH46x", parts[58][:face*56]))
    normals = parts[31][norm_start*2:norm_start*2+8]
    tri_data = tris[t*2:t*2+64]

    # No VPhysics hull, hull traces or ray traces for added test patches.
    hulls = parts[28]
    require(struct.unpack_from("<H", hulls)[0] == count, "Unexpected hull table")
    struct.pack_into("<H", hulls, 0, TARGET)
    hulls[2+2*count:2+2*count] = b"\xff\xff" * extra
    struct.pack_into("<I", d, 24, 0x8000000E)
    for j in range(extra):
        number = count + j
        struct.pack_into("<II", d, 12, len(vertices)//20, len(tris)//2)
        struct.pack_into("<H", d, 36, first_face+j)
        struct.pack_into("<I", d, 44, len(parts[34]))
        disps.extend(d)
        # All 25 vertices translate along Y. Each patch has a unique plane.
        vertices.extend(struct.pack("<5f", 0, 1, 0, 4096 + j * 0.25, 0) * 25)
        tris.extend(tri_data)
        parts[34].extend(sample_data)
        parts[31].extend(normals)
        struct.pack_into("<i", source[58], 20, len(parts[53])+4)
        parts[53].extend(light)
        for i, f in source.items():
            struct.pack_into("<h", f, 12, number)
            if i != 27:
                struct.pack_into("<i", f, 44, first_original+j)
            parts[i].extend(f)

    # Preserve original indices, including all submodels and absolute game
    # lump offsets. Displacement faces are reached through their map-face IDs.
    for i, piece in parts.items():
        data.extend(bytes(-len(data) % 4))
        struct.pack_into("<II", data, 8+16*i, len(data), len(piece))
        data.extend(piece)
    with tempfile.TemporaryDirectory(dir=MAPS) as tmp:
        local = Path(tmp) / OUTPUT.name
        local.write_bytes(data)
        check = local.read_bytes()
        require(all(section(check, i) == p for i, p in parts.items()), "Readback mismatch")
        require(len(disps) == TARGET*176 and len(vertices) == (29226 + 25*extra)*20
                and len(tris) == (39744 + 32*extra)*2, "Inconsistent record counts")
        OUTPUT.hardlink_to(local)
    print(f"{OUTPUT}: {TARGET} displacements, {len(vertices)//20} vertices, {len(tris)//2} triangles")


if __name__ == "__main__":
    main()
