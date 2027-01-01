#!/usr/bin/env python3
"""Fill the basin of the modelled Medusa fountain with water.

Adds a rippled surface and a thin stream from the mouth to the mesh and the
detail map corners that import_dm1_wall_fitting.py wrote, and removes the
triangles of the back that held its part of the maps. The surface leans a
little towards the viewer: the rim would hide level water, which the original
graphic shows. Run it again after a new import. A second run replaces the
water of the first. Mesh and water must fit a scan of CSB Modern together
(CSB_V22_SCAN_MAX_VERTICES, 6272 triangles).
"""
import argparse
import re
import struct
from pathlib import Path

import numpy as np

UNIT = 8192
MARK = "/* Water of tools/add_dm1_fountain_water.py: %d vertices, %d triangles. */"
# Half the width of the basin at each distance from the wall. The water goes
# into the stone of the rim.
DEPTH = (0.03, 0.12, 0.20, 0.28, 0.32, 0.36, 0.40, 0.425, 0.445)
WIDTH = (0.475, 0.475, 0.445, 0.405, 0.365, 0.325, 0.24, 0.14, 0.06)
BACK, FRONT = -0.212, -0.243   # Height of the surface at either end.
MOUTH = np.array([0.0, -0.046, 0.172])
FALL = np.array([0.0, 0.0, 0.262])  # Where the stream meets the surface.
# Linear colors. The flat vertex color cannot mirror the room, so the slopes
# that would mirror the torch are painted lighter, like the broken water.
DEEP, LIGHT, FOAM = (0.0030, 0.0105, 0.0160), (0.055, 0.080, 0.088), (0.110, 0.125, 0.120)
ROUGH = 18
# The water takes this even part of the maps (left, top, right, bottom) from
# the back of the model, which faces the wall and is left out.
PAGE, SPOUT = (0.055, 0.060, 0.300, 0.270), (0.310, 0.090, 0.345, 0.250)


def mixed(low, high, share):
    return np.array(low) + (np.array(high) - np.array(low)) * np.clip(share, 0.0, 1.0)


def placed(box, across, down):
    return box[0] + (box[2] - box[0]) * across, box[1] + (box[3] - box[1]) * down


def level(x, z):
    share = (z - DEPTH[0]) / (DEPTH[-1] - DEPTH[0])
    away = np.hypot(x - FALL[0], z - FALL[2])
    rings = 0.0045 * np.cos(away * 62.0) * np.exp(-away * 6.0)
    waves = 0.0014 * (np.sin(17.0 * x + 41.0 * z) + np.sin(13.0 * x - 53.0 * z + 1.3)
                      + np.sin(29.0 * x + 23.0 * z + 0.4))
    return BACK + (FRONT - BACK) * share + rings + waves


def surface(rows=16, columns=22):
    points, normals, colors, faces, uv, step = [], [], [], [], [], 1e-3
    lean = (FRONT - BACK) / (DEPTH[-1] - DEPTH[0])
    for i in range(rows + 1):
        z = DEPTH[0] + (DEPTH[-1] - DEPTH[0]) * i / rows
        for j in range(columns + 1):
            x = np.interp(z, DEPTH, WIDTH) * (2.0 * j / columns - 1.0)
            along = (level(x + step, z) - level(x - step, z)) / (2 * step)
            out = (level(x, z + step) - level(x, z - step)) / (2 * step)
            points.append((x, level(x, z), z))
            uv.append(placed(PAGE, j / columns, i / rows))
            normals.append((-along, 1.0, -out))
            away = np.hypot(x - FALL[0], z - FALL[2])
            glint = np.clip((out - lean) * 6.0 + 0.6 * along, 0.0, 1.0) ** 1.6
            color = mixed(DEEP, LIGHT, 0.06 + glint)
            colors.append(mixed(color, FOAM, 1.15 - away / 0.030))
    for i in range(rows):
        for j in range(columns):
            a, b = i * (columns + 1) + j, (i + 1) * (columns + 1) + j
            faces += [(a, b, a + 1), (a + 1, b, b + 1)]
    return points, normals, colors, faces, uv


def stream(rings=13, sides=8):
    points, normals, colors, faces, uv = [], [], [], [], []
    end = np.array([0.0, level(0.0, FALL[2]) - 0.01, FALL[2]])
    for i in range(rings + 1):
        t = i / rings
        middle = np.array([0.0, MOUTH[1] + (end[1] - MOUTH[1]) * t * t,
                           MOUTH[2] + (end[2] - MOUTH[2]) * t])
        radius = 0.013 - 0.005 * t + 0.0012 * np.sin(23.0 * t) + 0.010 * max(0.0, t - 0.90) / 0.10
        for j in range(sides + 1):
            turn = 2 * np.pi * j / sides
            out = np.array([np.cos(turn), 0.0, np.sin(turn)])
            points.append(middle + radius * out)
            uv.append(placed(SPOUT, j / sides, t))
            normals.append(out)
            streak = 0.5 + 0.5 * np.sin(3.0 * turn + 9.0 * t + 1.7 * np.sin(17.0 * t))
            colors.append(mixed(mixed(LIGHT, DEEP, 0.75), FOAM, streak ** 2 + 2.0 * max(0.0, t - 0.8)))
    for i in range(rings):
        for j in range(sides):
            a, b = i * (sides + 1) + j, (i + 1) * (sides + 1) + j
            faces += [(a, a + 1, b), (a + 1, b + 1, b)]
    return points, normals, colors, faces, uv


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--mesh", type=Path, default=Path("src/engine/dm1_modern_fitting_medusa.inc"))
    parser.add_argument("--corners", type=Path, default=Path("assets-v2/items/skins/900_corners.uv"))
    args = parser.parse_args()
    lines = args.mesh.read_text(encoding="ascii").splitlines()
    pattern = re.escape(MARK).replace("%d", r"(\d+)")
    old = [re.fullmatch(pattern, line) for line in lines]
    old = next((m for m in old if m), None)
    vertices_end = lines.index("};")
    triangles_end = lines.index("};", vertices_end + 1)
    magic, number, corners = struct.unpack("<8sII", args.corners.read_bytes()[:16])
    uv = args.corners.read_bytes()[16:]
    if old:
        v, t = int(old[1]), int(old[2])
        del lines[triangles_end - t:triangles_end]
        del lines[vertices_end - v:vertices_end]
        lines.remove(old[0])
        uv, corners = uv[:len(uv) - 12 * t], corners - 3 * t
        vertices_end = lines.index("};")
        triangles_end = lines.index("};", vertices_end + 1)
    base = vertices_end - lines.index("static const FittingVertex medusa_vertices[]={") - 1
    first_face = lines.index("static const uint16_t medusa_indices[]={") + 1
    used = np.frombuffer(uv, "<u2").reshape(-1, 3, 2) / 65535
    back = [all(((used[i].max(0) > box[:2]) & (used[i].min(0) < box[2:])))
            for box in (PAGE, SPOUT) for i in range(len(used))]
    back = np.array(back).reshape(2, -1).any(0)
    points = np.array([[int(x) for x in re.findall(r"-?\d+", line)[:3]]
                       for line in lines[vertices_end - base:vertices_end]], float)
    corner = points[[[int(x) for x in re.findall(r"\d+", line)]
                     for line in lines[first_face:triangles_end]]]
    normal = np.cross(corner[:, 1] - corner[:, 0], corner[:, 2] - corner[:, 0])
    if (normal[back, 2] > 0).any():
        raise SystemExit("the page of the water holds more than the back")
    for i in np.nonzero(back)[0][::-1]:
        del lines[first_face + i]
    uv, corners = np.round(used[~back] * 65535).astype("<u2").tobytes(), corners - 3 * int(back.sum())
    triangles_end -= int(back.sum())
    rows, faces, added = [], [], []
    for points, normals, colors, triangles, page in (surface(), stream()):
        first = base + len(rows)
        for p, n, c in zip(np.array(points), np.array(normals), colors):
            c = np.round(255 * np.sqrt(c)).astype(int)
            n = np.round(127 * n / np.linalg.norm(n)).astype(int)
            rows.append("{" + ",".join(map(str, (*np.round(p * UNIT).astype(int), *n, *c, ROUGH, 0))) + "},")
        added.append(np.array(page)[np.array(triangles)])
        faces += [",".join(str(first + k) for k in f) + "," for f in triangles]
    lines[triangles_end:triangles_end] = faces
    lines[vertices_end:vertices_end] = rows
    lines.insert(1, MARK % (len(rows), len(faces)))
    if corners // 3 + len(faces) > 6272:
        raise SystemExit("too many triangles for CSB Modern")
    args.mesh.write_text("\n".join(lines + [""]), encoding="ascii")
    added = np.round(np.concatenate(added) * 65535).astype("<u2").tobytes()
    args.corners.write_bytes(struct.pack("<8sII", magic, number, corners + 3 * len(faces)) + uv + added)
    print(f"{len(rows)} vertices, {len(faces)} triangles, {back.sum()} of the back removed")


if __name__ == "__main__":
    main()
