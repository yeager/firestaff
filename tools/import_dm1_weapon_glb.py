#!/usr/bin/env python3
"""Bake a textured weapon GLB into a vertex-coloured DM1 Modern floor mesh.

The source lies along +Z with +Y up in its side view. PC34 draws floor
weapons from the side, so the side view becomes the top of the model on
the floor. Positions are stored in native pixels of the G5xx graphic.
Needs numpy, scipy, Pillow and fast-simplification.
"""
import argparse
import io
import json
from pathlib import Path
import struct

import fast_simplification
import numpy as np
from PIL import Image
from scipy.spatial import cKDTree

COS, SIN = 0.5735764, 0.8191520   # 55 degree floor pitch
MAX_VERTICES, MAX_TRIANGLES = 4096, 5461
# Graphic: name, native size, then the fit
#   column = left + sx*x + shear*z, row = top + slope*x + sin*depth*z - cos*sx*y
# flip points the +Z end of the source to the left.
# bend lists row offsets along the long axis, from -0.5 at the left end.
WEAPONS = {
    532: dict(size=(77, 16), flip=1, fit=(77, 1.0, 38.5, 16.0, 0.0, 0.0),
              bend=((-0.5, 8), (0.05, 0), (0.5, 0))),
    534: dict(size=(61, 7), flip=1, fit=(58.5, 0.8, 30.0, 7.0, 0.05, -0.066)),
    550: dict(size=(64, 14), flip=1, fit=(62.2, 0.99, 32.0, 11.0, -0.044, -0.1)),
}
COMPONENTS = {5121: np.uint8, 5123: np.uint16, 5125: np.uint32, 5126: np.float32}


def load(path):
    raw = path.read_bytes()
    magic, version, length = struct.unpack_from("<III", raw)
    if magic != 0x46546C67 or version != 2 or length != len(raw):
        raise SystemExit("Not a complete GLB 2.0 file")
    size = struct.unpack_from("<I", raw, 12)[0]
    doc = json.loads(raw[20:20 + size])
    data = raw[28 + size:]
    if doc.get("extensionsRequired"):
        raise SystemExit("Export the GLB without required extensions")

    def view(i):
        v = doc["bufferViews"][i]
        start = v.get("byteOffset", 0)
        return data[start:start + v["byteLength"]], v.get("byteStride")

    def accessor(i):
        a = doc["accessors"][i]
        width = {"SCALAR": 1, "VEC2": 2, "VEC3": 3}[a["type"]]
        kind = np.dtype(COMPONENTS[a["componentType"]])
        block, stride = view(a["bufferView"])
        if stride not in (None, kind.itemsize * width):
            raise SystemExit("Interleaved vertex data is not supported")
        return np.frombuffer(block, kind, a["count"] * width,
                             a.get("byteOffset", 0)).reshape(-1, width)

    def image(reference):
        source = doc["textures"][reference["index"]]["source"]
        block, _ = view(doc["images"][source]["bufferView"])
        return np.asarray(Image.open(io.BytesIO(block)).convert("RGB")) / 255.0

    if len(doc["meshes"]) != 1 or len(doc["meshes"][0]["primitives"]) != 1:
        raise SystemExit("Expected one mesh with one material")
    prim = doc["meshes"][0]["primitives"][0]
    mat = doc["materials"][prim["material"]]
    pbr = mat["pbrMetallicRoughness"]
    attributes = prim["attributes"]
    return dict(
        points=accessor(attributes["POSITION"]).astype(float),
        normals=accessor(attributes["NORMAL"]).astype(float),
        uv=accessor(attributes["TEXCOORD_0"]).astype(float),
        faces=accessor(prim["indices"]).reshape(-1, 3).astype(np.int64),
        color=image(pbr["baseColorTexture"]),
        rm=image(pbr["metallicRoughnessTexture"]),
        bump=image(mat["normalTexture"]))


def unit(v):
    return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-12)


def texel(image, uv):
    h, w = image.shape[:2]
    return image[(uv[:, 1] % 1 * h).astype(int) % h, (uv[:, 0] % 1 * w).astype(int) % w]


def surface_samples(src, count):
    """Scatter shaded samples over the detailed surface."""
    rng = np.random.default_rng(1)
    p, t, n = src["points"][src["faces"]], src["uv"][src["faces"]], src["normals"][src["faces"]]
    e1, e2 = p[:, 1] - p[:, 0], p[:, 2] - p[:, 0]
    area = np.linalg.norm(np.cross(e1, e2), axis=1)
    pick = rng.choice(len(p), count, p=area / area.sum())
    a, b = rng.random((2, count))
    over = a + b > 1
    a[over], b[over] = 1 - a[over], 1 - b[over]
    weight = np.stack([1 - a - b, a, b], 1)[:, :, None]
    points = (p[pick] * weight).sum(1)
    uv = (t[pick] * weight).sum(1)
    normal = unit((n[pick] * weight).sum(1))
    d1, d2 = t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]
    det = d1[:, 0] * d2[:, 1] - d2[:, 0] * d1[:, 1]
    det = np.where(np.abs(det) < 1e-14, 1e-14, det)[:, None]
    tangent = ((e1 * d2[:, 1:] - e2 * d1[:, 1:]) / det)[pick]
    bitangent = ((e2 * d1[:, :1] - e1 * d2[:, :1]) / det)[pick]
    tangent = unit(tangent - normal * (tangent * normal).sum(1, keepdims=True))
    # glTF texture V runs down, while green points up.
    bitangent = -unit(bitangent - normal * (bitangent * normal).sum(1, keepdims=True))
    bump = texel(src["bump"], uv) * 2 - 1
    mapped = unit(tangent * bump[:, :1] + bitangent * bump[:, 1:2] + normal * bump[:, 2:])
    srgb = texel(src["color"], uv)
    linear = np.where(srgb <= 0.04045, srgb / 12.92, ((srgb + 0.055) / 1.055) ** 2.4)
    rm = texel(src["rm"], uv)
    return points, normal, mapped, linear, rm[:, 1], rm[:, 2]


def reduce(points, faces, target):
    _, first, weld = np.unique(np.round(points * 65536).astype(np.int64), axis=0,
                               return_index=True, return_inverse=True)
    faces = weld.reshape(-1)[faces]
    points = points[first]
    keep = (faces[:, 0] != faces[:, 1]) & (faces[:, 1] != faces[:, 2]) & (faces[:, 0] != faces[:, 2])
    p, f = fast_simplification.simplify(points.astype(np.float32), faces[keep].astype(np.int32),
                                        target_count=target, agg=5)
    size = np.linalg.norm(np.cross(p[f[:, 1]] - p[f[:, 0]], p[f[:, 2]] - p[f[:, 0]]), axis=1)
    f = f[size > 1e-10]
    used, f = np.unique(f, return_inverse=True)
    return p[used].astype(float), f.reshape(-1, 3)


def bake(src, triangles, neighbours=10):
    points, faces = reduce(src["points"], src["faces"], triangles)
    if len(points) > MAX_VERTICES or len(faces) > MAX_TRIANGLES:
        raise SystemExit(f"{len(points)} vertices and {len(faces)} triangles exceed the limits")
    at, smooth, mapped, color, rough, metal = surface_samples(src, 400000)
    corner = points[faces]
    face = np.cross(corner[:, 1] - corner[:, 0], corner[:, 2] - corner[:, 0])
    normal = np.zeros_like(points)
    for k in range(3):
        np.add.at(normal, faces[:, k], face)
    normal = unit(normal)
    _, near = cKDTree(at).query(points, 4 * neighbours)
    # Prefer samples on the same side of thin parts, nearest first.
    order = np.argsort((smooth[near] * normal[:, None]).sum(2) < 0.3, axis=1, kind="stable")
    near = np.take_along_axis(near, order, 1)[:, :neighbours]
    return dict(points=points, faces=faces, normal=unit(mapped[near].mean(1)),
                color=color[near].mean(1), rough=rough[near].mean(1), metal=metal[near].mean(1))


def lay_down(v, flip):
    """Turn the side view up and point the long axis along the columns."""
    s = -1.0 if flip else 1.0
    return np.stack([s * v[:, 2], -s * v[:, 0], -v[:, 1]], 1)


def place(points, spec):
    sx, depth, left, top, shear, slope = spec["fit"]
    v = lay_down(points, spec["flip"])
    z = depth * sx * v[:, 2] + (slope * sx * v[:, 0] + bend(v[:, 0], spec)) / SIN
    return np.stack([sx * v[:, 0] + shear * sx * v[:, 2], sx * v[:, 1], z], 1), left, top


def bend(t, spec):
    return np.interp(t, *zip(*spec["bend"])) if "bend" in spec else np.zeros_like(t)


def write(path, graphic, baked, source):
    spec = WEAPONS[graphic]
    width, height = spec["size"]
    p, left, top = place(baked["points"], spec)
    # Transform normals with the inverse transpose of the same linear map,
    # then follow the local slope of the bend.
    straight = {**spec, "bend": ((-1, 0), (1, 0))}
    linear = place(np.vstack([np.zeros(3), np.eye(3)]), straight)[0]
    normal = baked["normal"] @ np.linalg.inv(linear[1:] - linear[0]).T
    t = lay_down(baked["points"], spec["flip"])[:, 0]
    tilt = (bend(t + 0.01, spec) - bend(t - 0.01, spec)) / (0.02 * spec["fit"][0] * SIN)
    normal[:, 0] -= tilt * normal[:, 2]
    normal = unit(normal)
    low = p[:, 1].min()
    rise = p[:, 1].max() - low
    p[:, 0] += left - width / 2
    p[:, 1] -= low
    p[:, 2] += (top - height / 2 - COS * (low + rise / 2)) / SIN
    stored = np.clip(np.round(p * 256), -32768, 32767).astype(int)
    shade = np.clip(np.round(255 * np.sqrt(np.clip(baked["color"], 0, 1))), 0, 255).astype(int)
    rm = np.clip(np.round(255 * np.stack([baked["rough"], baked["metal"]], 1)), 0, 255).astype(int)
    n = np.round(127 * normal).astype(int)
    rows = np.hstack([stored, n, shade, rm])
    lines = [f"/* Generated by tools/import_dm1_weapon_glb.py from {source}. */",
             f"static const WeaponVertex G{graphic}_vertices[]={{"]
    lines += ["{" + ",".join(map(str, r)) + "}," for r in rows]
    lines += ["};", f"static const uint16_t G{graphic}_indices[]={{"]
    lines += [",".join(map(str, f)) + "," for f in baked["faces"]]
    lines += ["};", ""]
    path.write_text("\n".join(lines), encoding="ascii")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("graphic", type=int, choices=sorted(WEAPONS))
    parser.add_argument("output", type=Path)
    parser.add_argument("--triangles", type=int, default=5000)
    args = parser.parse_args()
    baked = bake(load(args.source), args.triangles)
    write(args.output, args.graphic, baked, args.source.name)
    print(f"{len(baked['points'])} vertices, {len(baked['faces'])} triangles")


if __name__ == "__main__":
    main()
