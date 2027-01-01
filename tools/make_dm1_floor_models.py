#!/usr/bin/env python3
"""Shape two small floor things and write them as GLB files.

ash-heap (G539): a generated scan looked like a piece of fur, so this heap is a
height field with two low crests like the original graphic, loose slopes, fine
grains and a few charred crumbs.
lock-picks (G576): a rolled leather case with a strap, a buckle and the ends of
four steel picks.

Import the result with import_dm1_weapon_glb.py and bake its
maps with bake_dm1_item_skin.py. Needs numpy, scipy, Pillow and trimesh.
"""

import argparse
import io
import json
import struct
from pathlib import Path

import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter, map_coordinates
import trimesh

SIDE = 2048
RINGS, SPOKES = 110, 360


def noise(rng, scale):
    field = gaussian_filter(rng.standard_normal((SIDE, SIDE)), scale, mode="wrap")
    return field / field.std()


def byte_image(rgb):
    out = io.BytesIO()
    Image.fromarray((np.clip(rgb, 0, 1) * 255 + 0.5).astype(np.uint8)).save(out, "PNG")
    return out.getvalue()


def height_field(rng):
    """Height over the square from -0.55 to 0.55, columns x and rows z."""
    axis = np.linspace(-0.55, 0.55, SIDE)
    x, z = np.meshgrid(axis, axis)
    angle = np.arctan2(z, x)
    edge = 0.44 + 0.030 * np.sin(3 * angle + 0.6) + 0.022 * np.sin(7 * angle + 2) \
        + 0.016 * np.sin(13 * angle + 1) + 0.011 * np.sin(23 * angle + 4) \
        + 0.007 * np.sin(41 * angle)
    reach = np.clip(np.hypot(x, z) / edge, 0, 1)
    crests = 0.34 * np.exp(-((x + 0.17) / 0.13) ** 2 - ((z + 0.02) / 0.19) ** 2) \
        + 0.30 * np.exp(-((x - 0.19) / 0.11) ** 2 - ((z - 0.04) / 0.17) ** 2)
    body = 0.07 * (1 - reach ** 1.6) + crests * (1 - reach ** 4)
    lumps = 0.016 * noise(rng, 70) + 0.010 * noise(rng, 28) + 0.0035 * noise(rng, 10)
    return body + lumps * np.minimum(1, 4 * (1 - reach)), edge, reach


def ash_heap():
    rng = np.random.default_rng(539)
    height, edge, reach = height_field(rng)

    def at(field, x, z):
        scale = (SIDE - 1) / 1.1
        return map_coordinates(field, [(z + 0.55) * scale, (x + 0.55) * scale], order=1)

    turn = np.arange(SPOKES) * 2 * np.pi / SPOKES
    rim = at(edge, 0.3 * np.cos(turn), 0.3 * np.sin(turn))
    part = (np.arange(1, RINGS + 1) / RINGS)[:, None]
    x, z = (part * rim * np.cos(turn)).ravel(), (part * rim * np.sin(turn)).ravel()
    x, z = np.append(x, 0), np.append(z, 0)
    y = np.maximum(at(height, x, z), 0)
    y[(RINGS - 1) * SPOKES:RINGS * SPOKES] = 0
    ring = np.arange(RINGS * SPOKES).reshape(RINGS, SPOKES)
    a, b = ring[:-1], ring[1:]
    a2, b2 = np.roll(a, -1, 1), np.roll(b, -1, 1)
    faces = [np.stack([a, a2, b], -1).reshape(-1, 3), np.stack([a2, b2, b], -1).reshape(-1, 3),
             np.stack([np.full(SPOKES, RINGS * SPOKES), np.roll(ring[0], -1), ring[0]], -1)]
    points, uv = [np.stack([x, y, z], 1)], [np.stack([x, z], 1) / 1.1 + 0.5]
    count = len(x)

    # Crumbs of charcoal, half sunk into the slopes and around the foot.
    for _ in range(34):
        lump = trimesh.creation.icosphere(subdivisions=1)
        where, far = rng.uniform(0, 2 * np.pi), rng.uniform(0.35, 1.06)
        px, pz = (f(where) * 0.47 * far for f in (np.cos, np.sin))
        size = rng.uniform(0.007, 0.017) * rng.uniform(0.7, 1.3, 3)
        v = lump.vertices * rng.uniform(0.75, 1.15, (len(lump.vertices), 1)) * size
        points.append(v + [px, max(float(at(height, np.array([px]), np.array([pz]))[0]), 0) + size[1] * 0.3, pz])
        # The page's corners lie outside the heap and hold the charcoal.
        uv.append(0.03 + 0.03 * (lump.vertices[:, :2] * 0.5 + 0.5))
        faces.append(lump.faces + count)
        count += len(v)
    points, uv, faces = np.vstack(points), np.vstack(uv), np.vstack(faces).astype(np.uint32)
    normals = np.array(trimesh.Trimesh(points, faces, process=False).vertex_normals)

    # Pale grey, warmer in the hollows, with white flakes and black specks.
    fine, broad = noise(rng, 1.3), noise(rng, 45)
    hollow = gaussian_filter(height, 45) - height
    tone = 0.36 + 0.03 * broad + 0.045 * fine - 4.5 * np.clip(hollow, -0.045, 0.05)
    flakes, specks = noise(rng, 2.6), noise(rng, 3.4)
    tone = np.where(flakes > 2.1, tone + 0.20, tone)
    tone = np.where(specks > 2.15, tone * 0.38, tone)
    tone *= 1 - 0.45 * np.clip((reach - 0.72) / 0.28, 0, 1)
    color = tone[..., None] * np.array([1.0, 0.975, 0.94])
    color[:SIDE // 8, :SIDE // 8] = (0.13 + 0.03 * fine[:SIDE // 8, :SIDE // 8])[..., None]
    rough = np.stack([np.zeros_like(tone), np.full_like(tone, 0.95), np.zeros_like(tone)], -1)
    grains = 0.55 * fine + 0.9 * noise(rng, 4) + 1.2 * np.where(flakes > 2.1, 1.0, 0.0)
    dz, dx = np.gradient(grains)
    bump = np.stack([-dx, dz, np.full_like(dx, 2.2)], -1)
    bump /= np.linalg.norm(bump, axis=-1, keepdims=True)

    return points, normals, uv, faces, color, rough, bump


def sweep(loops, uvs):
    """Join equal closed loops of points, one station after the other."""
    stations, side = len(loops), len(loops[0])
    at = np.arange(stations * side).reshape(stations, side)
    a, b = at[:-1], at[1:]
    a2, b2 = np.roll(a, -1, 1), np.roll(b, -1, 1)
    faces = np.vstack([np.stack([a, b, a2], -1).reshape(-1, 3),
                       np.stack([a2, b, b2], -1).reshape(-1, 3)])
    return np.vstack(loops), np.vstack(uvs), faces


def lock_picks():
    rng = np.random.default_rng(576)
    parts = []
    # The case: a sheet of leather rolled up two and a half turns along x.
    turns = np.linspace(0, 2.5 * 2 * np.pi, 110)
    radius = 0.045 + 0.125 * turns / turns[-1]
    half = 0.017
    outer, inner = radius + half, radius - half
    ring = np.concatenate([outer, inner[::-1]])
    angle = np.concatenate([turns, turns[::-1]]) + 2.6
    around = np.concatenate([turns, turns[::-1]]) / turns[-1]
    loops, uvs = [], []
    for x in np.linspace(-0.43, 0.43, 41):
        waist = 1 - 0.14 * np.exp(-((x + 0.08) / 0.055) ** 2) + 0.03 * np.sin(9 * x + 1)
        flat = np.array([1.12, 0.86]) * waist
        loops.append(np.stack([np.full_like(ring, x) + 0.012 * np.sin(angle),
                               ring * np.sin(angle) * flat[1], ring * np.cos(angle) * flat[0]], 1))
        uvs.append(np.stack([0.02 + 0.44 * around, np.full_like(ring, 0.5 + x)], 1))
    points, uv, faces = sweep(loops, uvs)
    n = len(turns)
    first = np.arange(n - 1)
    cap = np.vstack([np.stack([first, first + 1, 2 * n - 1 - first], 1),
                     np.stack([first + 1, 2 * n - 2 - first, 2 * n - 1 - first], 1)])
    faces = np.vstack([faces, cap, cap[:, ::-1] + 40 * 2 * n])
    parts.append((points, uv, faces))

    # The strap around its waist.
    loops, uvs = [], []
    for t in np.linspace(0, 2 * np.pi, 49):
        out, across = np.array([0, np.sin(t) * 0.86, np.cos(t) * 1.12]), np.array([1.0, 0, 0])
        profile = [(-0.04, 0.152), (-0.04, 0.178), (0.04, 0.178), (0.04, 0.152)]
        loops.append(np.array([out * r + across * (w - 0.08) for w, r in profile]))
        uvs.append(np.array([[0.52 + 0.1 * k, 0.02 + 0.4 * t / (2 * np.pi)] for k in range(4)]))
    points, uv, faces = sweep(loops, uvs)
    parts.append((points, uv, faces[:, ::-1]))

    def steel(mesh):
        v = np.array(mesh.vertices)
        parts.append((v, 0.75 + 0.2 * (v[:, [0, 2]] % 1), np.array(mesh.faces)))

    # The buckle on top, a frame of four bars, and the ends of the picks.
    top = 0.160
    for centre, size in (((-0.135, top, 0.03), (0.018, 0.022, 0.10)),
                         ((-0.025, top, 0.03), (0.018, 0.022, 0.10)),
                         ((-0.08, top, -0.02), (0.11, 0.022, 0.018)),
                         ((-0.08, top, 0.08), (0.11, 0.022, 0.018)),
                         ((-0.08, top + 0.006, 0.03), (0.11, 0.012, 0.012))):
        bar = trimesh.creation.box(size)
        bar.apply_translation(centre)
        steel(bar)
    for y, z, length, hook in ((0.05, 0.07, 0.17, 0.045), (-0.02, -0.08, 0.13, -0.04),
                               (0.075, -0.04, 0.20, 0.035), (-0.05, 0.05, 0.10, 0.05)):
        start, bend = np.array([0.36, y, z]), np.array([0.43 + length, y + 0.01, z])
        tip = bend + [0.022, hook * 0.6, hook]
        for a, b in ((start, bend), (bend, tip)):
            steel(trimesh.creation.cylinder(radius=0.013, sections=8, segment=[a, b]))

    points, uv, faces, count = [], [], [], 0
    for v, t, f in parts:
        points.append(v)
        uv.append(t)
        faces.append(f + count)
        count += len(v)
    points, uv, faces = np.vstack(points), np.vstack(uv), np.vstack(faces).astype(np.uint32)
    points[:, 1] -= points[:, 1].min()
    normals = np.array(trimesh.Trimesh(points, faces, process=False).vertex_normals)

    fine, broad, creases = noise(rng, 1.5), noise(rng, 40), noise(rng, 7)
    wear = np.clip(0.9 + 0.10 * broad + 0.07 * creases + 0.05 * fine, 0.4, 1.4)
    color = wear[..., None] * np.array([0.33, 0.20, 0.12])
    column = np.broadcast_to(np.arange(SIDE) / SIDE, (SIDE, SIDE))
    row = column.T
    strap, metal = (column > 0.5) & (row < 0.5), (column > 0.5) & (row >= 0.5)
    color[strap] *= 0.5
    color[metal] = (0.62 + 0.03 * broad + 0.02 * fine)[metal][:, None] * np.array([1, 0.98, 0.94])
    rough = np.stack([np.zeros_like(row), np.where(metal, 0.35, 0.72 - 0.04 * broad),
                      np.where(metal, 1.0, 0.0)], -1)
    dz, dx = np.gradient(np.where(metal, 0.1, 1.0) * (0.5 * fine + 1.6 * creases))
    bump = np.stack([-dx, dz, np.full_like(dx, 2.2)], -1)
    bump /= np.linalg.norm(bump, axis=-1, keepdims=True)
    return points, normals, uv, faces, color, rough, bump


def write(path, points, normals, uv, faces, color, rough, bump):
    blocks = [points.astype("<f4").tobytes(), normals.astype("<f4").tobytes(),
              uv.astype("<f4").tobytes(), faces.astype("<u4").tobytes(),
              byte_image(color), byte_image(rough), byte_image(bump * 0.5 + 0.5)]
    views, body = [], b""
    for block in blocks:
        views.append(dict(buffer=0, byteOffset=len(body), byteLength=len(block)))
        body += block + b"\0" * (-len(block) % 4)
    accessors = [dict(bufferView=i, componentType=5126, count=len(points), type=t)
                 for i, t in enumerate(("VEC3", "VEC3", "VEC2"))]
    accessors[0].update(min=points.min(0).tolist(), max=points.max(0).tolist())
    accessors.append(dict(bufferView=3, componentType=5125, count=faces.size, type="SCALAR"))
    doc = dict(
        asset=dict(version="2.0", generator="make_dm1_floor_models.py"), scene=0,
        scenes=[dict(nodes=[0])], nodes=[dict(mesh=0)],
        meshes=[dict(primitives=[dict(
            attributes=dict(POSITION=0, NORMAL=1, TEXCOORD_0=2), indices=3, material=0)])],
        materials=[dict(pbrMetallicRoughness=dict(
            baseColorTexture=dict(index=0), metallicRoughnessTexture=dict(index=1)),
            normalTexture=dict(index=2))],
        textures=[dict(source=i) for i in range(3)],
        images=[dict(bufferView=4 + i, mimeType="image/png") for i in range(3)],
        accessors=accessors, bufferViews=views, buffers=[dict(byteLength=len(body))])
    text = json.dumps(doc).encode()
    text += b" " * (-len(text) % 4)
    path.write_bytes(struct.pack("<III", 0x46546C67, 2, 28 + len(text) + len(body))
                     + struct.pack("<II", len(text), 0x4E4F534A) + text
                     + struct.pack("<II", len(body), 0x004E4942) + body)
    print(f"{len(points)} vertices, {len(faces)} triangles, height {points[:, 1].max():.3f}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    models = {"ash-heap": ash_heap, "lock-picks": lock_picks}
    parser.add_argument("model", choices=models)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    write(args.output, *models[args.model]())
