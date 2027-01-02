#!/usr/bin/env python3
"""Bake a textured weapon or armour GLB into a vertex-coloured DM1 Modern floor mesh.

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
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components
from scipy.spatial import cKDTree

COS, SIN = 0.5735764, 0.8191520   # 55 degree floor pitch
MAX_VERTICES, MAX_TRIANGLES = 4096, 5461
# Graphic: name, native size, then the fit
#   column = left + sx*x + shear*z, row = top + slope*x + sin*depth*z - cos*sx*y
# flip points the +Z end of the source to the left.
# top uses the top view of the source and thick scales its height.
# swell moves the surface out along its normals, in native pixels.
# tint multiplies the linear colour.
# mirror swaps near and far. bend lists row offsets along the long axis, from -0.5 at the left end.
WEAPONS = {
    510: dict(size=(64, 4), flip=0, fit=(62.79, 1.113, 31.75, 3.87, 0.125, 0.01)),
    512: dict(size=(64, 17), flip=1, fit=(60.7, 1.305, 29.36, 16.82, -0.5, 0.0)),
    513: dict(size=(80, 17), flip=1,
              fit=(79.5, 0.36, 40.0, 8.8, 0.188, -0.185), thick=0.4, pale_string=1),
    515: dict(size=(46, 5), flip=1, fit=(45.72, 1.0, 23.63, 4.34, 0.25, 0.0)),
    516: dict(size=(26, 9), flip=1, fit=(25.98, 0.887, 14.35, 7.2, 0.294, -0.25)),
    520: dict(size=(64, 14), flip=1, fit=(63.74, 0.925, 33.96, 14.33, 0.281, -0.07)),
    529: dict(size=(73, 9), flip=1, fit=(71.62, 0.859, 36.56, 8.16, 0.138, 0.0)),
    530: dict(size=(22, 3), flip=1, fit=(21.93, 0.325, 11.21, 1.89, 0.15, -0.01), swell=0.25,
              tint=(3.2, 1.7, 0.8)),
    531: dict(size=(49, 4), flip=1, fit=(47.86, 1.169, 24.45, 3.65, 0.225, 0.005)),
    532: dict(size=(77, 16), flip=1, fit=(77, 1.0, 38.5, 16.0, 0.0, 0.0),
              bend=((-0.5, 8), (0.05, 0), (0.5, 0))),
    534: dict(size=(61, 7), flip=1, fit=(58.5, 0.8, 30.0, 7.0, 0.05, -0.066)),
    536: dict(size=(24, 8), flip=1, fit=(24.2, 1.075, 11.06, 8.01, -0.15, -0.048)),
    537: dict(size=(6, 3), flip=1, fit=(5.34, 0.55, 2.76, 1.69, 0.575, -0.07), top=1,
              swell=0.35),
    538: dict(size=(71, 9), flip=1, fit=(70.98, 0.869, 36.03, 8.1, 0.113, 0.01)),
    541: dict(size=(80, 15), flip=1, fit=(80.09, 1.0, 37.92, 15.01, -0.294, 0.025)),
    542: dict(size=(64, 10), flip=1, fit=(62.65, 1.206, 33.07, 11.22, 0.275, -0.05)),
    543: dict(size=(63, 19), flip=1, fit=(63.42, 0.63, 29.8, 16.07, -0.197, 0.172),
              tint=(0.80, 0.94, 1.10)),
    544: dict(size=(73, 25), flip=1, fit=(66.58, 0.737, 36.21, 22.2, -0.994, 0.08), top=1),
    545: dict(size=(47, 7), flip=1, fit=(46.56, 0.7, 24.08, 5.24, 0.237, 0.015)),
    546: dict(size=(13, 7), flip=1, fit=(10.05, 1.0, 5.66, 5.75, 0.2, -0.22)),
    547: dict(size=(32, 5), flip=1, fit=(24.8, 0.812, 14.45, 4.03, -0.063, 0.01)),
    548: dict(size=(15, 9), flip=1, fit=(14.26, 0.906, 6.95, 9.71, -0.013, -0.065)),
    549: dict(size=(60, 11), flip=1, fit=(57.74, 0.681, 28.16, 9.57, -0.194, -0.11)),
    550: dict(size=(64, 14), flip=1, fit=(62.2, 0.99, 32.0, 11.0, -0.044, -0.1)),
    564: dict(size=(32, 14), flip=1, fit=(25.66, 1.3, 11.92, -1.45, 0.4, -0.6), mirror=1),
    581: dict(size=(73, 13), flip=1,
              fit=(72.49, 1.038, 35.4, 12.74, -0.225, 0.01), flames=(43, 65)),
}
# Armour has no long axis to rely on, so each entry lists full poses:
#   yaw, pitch and roll in degrees, the scale of the turned axes, left and top.
# A pair of boots places the same boot twice. part picks one boot of the pair.
# leather and sole set the mean linear colour of the brown and grey parts,
# leaf scales the colour of green ones. cloth colours the pale parts (all
# with whole), up to the share level of the height for the liquid in a flask. steel scales grey metal,
# polish scales its roughness and sets its metalness.
# mirror swaps the source left and right.
POSED = {
    507: dict(size=(74, 24), part="right", poses=(
        (204.7, -50.47, 117.88, 55.33, 52.33, 41.83, 22.56, 14.4),
        (285.0, -5.0, 15.0, 49.69, 43.69, 42.19, 54.33, 11.05)),
        leather=(0.030, 0.027, 0.025), sole=(0.17, 0.058, 0.018)),
    519: dict(size=(59, 25), poses=(
        (243.0, -30.0, -4.0, 56.15, 46.4, 43.4, 29.2, 21.09),)),
    528: dict(size=(74, 24), part="right", poses=(
        (204.7, -50.47, 117.88, 55.33, 52.33, 41.83, 22.56, 14.4),
        (285.0, -5.0, 15.0, 49.69, 43.69, 42.19, 54.33, 11.05)),
        leather=(0.24, 0.085, 0.026), sole=(0.030, 0.022, 0.017)),
    551: dict(size=(34, 20), poses=(
        (238.0, 18.0, -69.0, 31.25, 24.12, 23.37, 6.52, 10.18),)),
    556: dict(size=(48, 25), part="near", poses=(
        (300.0, -13.0, 3.0, 29.88, 29.88, 30.63, 9.47, 13.67),
        (300.0, -13.0, 3.0, 29.88, 29.88, 30.63, 29.47, 13.67)),
        leaf=(0.50, 1.55, 0.42)),
    504: dict(size=(32, 11), poses=(
        (111.38, -7.55, 6.4, 23.5, 20.23, 18.52, 15.06, 8.28),)),
    505: dict(size=(40, 13), poses=(
        (-80.37, 150.18, 7.15, 39.5, 39.89, 42.79, 20.64, -1.57),),
        arch=(-1.06, 0.05), tone=(1.6, 1.1, 0.7)),
    518: dict(size=(59, 21), poses=(
        (81.61, 5.89, 4.66, 51.15, 48.42, 47.79, 26.96, 13.61),)),
    524: dict(size=(27, 16), poses=(
        (-43.87, -41.72, 5.06, 22.85, 26.94, 29.25, 13.46, 12.79),),
        tone=(0.80, 0.68, 0.55)),
    526: dict(size=(19, 13), poses=(
        (113.96, -2.94, 2.18, 15.28, 14.07, 13.02, 7.82, 10.53),),
        tone=(1.05, 0.55, 0.50)),
    527: dict(size=(27, 10), poses=(
        (73.63, 12.0, -7.8, 24.24, 21.61, 19.55, 11.52, 6.97),),
        tone=(1.15, 1.1, 1.0)),
    580: dict(size=(48, 28), poses=(
        (131.28, 6.6, -30.74, 30.39, 27.83, 32.71, 16.77, 19.53),
        (131.28, 6.6, -30.74, 30.39, 27.83, 32.71, 32.77, 19.53))),
    500: dict(size=(39, 8), poses=(
        (92.1, 8.08, 1.33, 35.72, 40.65, 46.18, 19.09, 4.79),)),
    501: dict(size=(16, 18), poses=(
        (171.46, -11.12, -0.44, 19.02, 21.77, 16.71, 6.1, 15.8),),
        cloth=(0.010, 0.026, 0.38), level=0.60, cork=0.86),
    506: dict(size=(64, 16), poses=(
        (64.01, -3.15, 0.72, 60.34, 31.15, 23.08, 35.18, 7.74),),
        cloth=(0.022, 0.085, 0.020), whole=1),
    508: dict(size=(32, 20), poses=(
        (253.35, -5.64, 0.17, 34.99, 29.94, 21.18, 13.67, 18.18),),
        steel=1.8, polish=(0.66, 0.55)),
    509: dict(size=(70, 20), poses=(
        (-1.59, -2.1, 27.14, 59.29, 51.82, 49.88, 39.1, 16.61),)),
    521: dict(size=(55, 26), poses=(
        (190.53, 1.46, 1.23, 51.39, 43.75, 65.9, 25.05, 17.81),),
        steel=0.65, polish=(0.66, 0.55)),
    522: dict(size=(64, 16), poses=(
        (218.18, -0.74, -0.96, 54.69, 28.95, 15.12, 32.26, 9.96),)),
    523: dict(size=(64, 16), poses=(
        (79.79, -3.18, -2.01, 59.71, 32.76, 23.17, 31.61, 7.84),)),
    540: dict(size=(80, 20), poses=(
        (89.44, -11.0, 1.54, 84.61, 80.5, 75.65, 37.35, 12.18),)),
    552: dict(size=(23, 14), poses=(
        (269.75, -18.68, -1.65, 21.79, 14.03, 15.1, 10.54, 10.02),)),
    553: dict(size=(57, 23), poses=(
        (21.94, 24.79, 81.54, 55.78, 46.06, 38.16, 53.12, 1.75),)),
    554: dict(size=(44, 16), poses=(
        (190.89, -4.09, -1.03, 24.76, 21.34, 18.53, 11.21, 3.98),
        (124.38, 1.93, -3.5, 23.46, 20.56, 18.7, 37.34, 6.71)),
        part="left"),
    555: dict(size=(64, 25), poses=(
        (235.0, 0.0, 0.0, 54.0, 34.0, 30.0, 32.0, 17.0),),
        steel=1.6, polish=(0.66, 0.55)),
    562: dict(size=(15, 13), poses=(
        (260.14, -3.65, 2.92, 11.54, 10.33, 9.39, 6.9, 9.8),),
        cloth=(0.018, 0.12, 0.022)),
    565: dict(size=(25, 10), poses=(
        (80.81, 2.61, 12.62, 19.79, 16.12, 14.37, 11.23, 5.72),)),
    566: dict(size=(16, 18), poses=(
        (77.58, -8.75, -1.08, 15.64, 21.58, 12.96, 6.17, 15.93),),
        cloth=(0.006, 0.17, 0.010), level=0.72),
    567: dict(size=(16, 17), poses=(
        (77.58, -8.75, -1.08, 15.64, 21.58, 12.96, 6.17, 14.93),),
        cloth=(0.31, 0.007, 0.005), level=0.72),
    568: dict(size=(61, 18), poses=(
        (67.9, -4.53, 1.17, 58.09, 35.34, 25.16, 32.78, 10.11),),
        cloth=(0.018, 0.036, 0.15), whole=1),
    569: dict(size=(30, 23), poses=(
        (306.83, -0.84, -1.08, 27.27, 23.53, 21.99, 13.68, 16.17),)),
    570: dict(size=(21, 24), poses=(
        (314.41, -2.1, -7.49, 32.77, 27.66, 24.72, 9.17, 19.22),),
        steel=2.2, mirror=1),
    571: dict(size=(32, 15), poses=(
        (119.3, -3.14, 7.4, 38.4, 43.03, 18.94, 14.27, 8.61),)),
    578: dict(size=(15, 13), poses=(
        (260.12, -4.12, 3.14, 11.6, 10.14, 9.3, 6.75, 9.86),),
        cloth=(0.016, 0.085, 0.15)),
    579: dict(size=(16, 18), poses=(
        (-12.6, -9.26, -0.7, 19.14, 22.19, 17.15, 6.12, 15.74),), cork=0.86),
    583: dict(size=(55, 17), poses=(
        (-75.42, 0.15, 6.45, 50.49, 49.77, 33.08, 30.32, 5.4),)),
    498: dict(size=(47, 27), poses=(
        (276.44, 0.81, -0.97, 41.8, 37.79, 34.72, 21.8, 19.58),)),
    503: dict(size=(10, 4), poses=(
        (13.92, 2.28, 90.74, 7.67, 7.4, 5.86, 8.79, 1.85),), cloth=(0.55, 0.33, 0.070), whole=1),
    511: dict(size=(72, 8), poses=(
        (-19.68, -40.72, 56.67, 51.35, 53.82, 52.43, 50.26, 22.57),)),
    514: dict(size=(32, 9), poses=(
        (305.0, 0.0, 0.0, 38.03, 45.63, 22.82, 18.44, 6.19),)),
    517: dict(size=(16, 4), poses=(
        (-6.88, 1.44, 3.7, 14.84, 13.69, 12.62, 7.93, 2.57),), steel=3.0, polish=(0.66, 0.55)),
    525: dict(size=(29, 15), poses=(
        (277.44, -0.68, 3.22, 25.37, 19.98, 15.65, 12.71, 9.2),)),
    533: dict(size=(16, 7), poses=(
        (195.7, 2.16, -0.15, 16.3, 13.38, 10.03, 7.85, 4.2),)),
    539: dict(size=(48, 14), poses=(
        (15, 0, 0, 44, 15, 15.5, 23.3, 7.6),), steel=0.42),
    557: dict(size=(16, 8), poses=(
        (240, 0, 0, 23, 28, 12, 7.1, 4.9),), swell=0.15),
    558: dict(size=(16, 7), poses=(
        (50, 0, 0, 20, 28, 10.5, 7.9, 3.9),), swell=0.3),
    561: dict(size=(16, 5), poses=(
        (265.67, 0.42, 3.99, 14.55, 14.8, 13.9, 7.96, 2.99),)),
    563: dict(size=(30, 13), poses=(
        (336.41, -0.41, 2.33, 30.29, 26.68, 24.44, 15.21, 8.4),), steel=(0.50, 0.85, 2.0)),
    572: dict(size=(16, 7), poses=(
        (305.31, 5.53, -2.46, 15.03, 11.41, 8.64, 7.01, 4.1),), tone=(6.0, 4.6, 0.9), vivid=0.52),
    573: dict(size=(16, 15), poses=(
        (87.4, -0.57, 1.95, 11.25, 19.42, 19.88, 8.73, 12.42),), tone=(1.15, 0.58, 0.38)),
    574: dict(size=(15, 9), poses=(
        (277.6, -3.86, 6.91, 13.74, 18.32, 8.78, 7.86, 6.06),)),
    575: dict(size=(23, 14), poses=(
        (94.62, 0.76, 4.45, 21.73, 17.33, 14.35, 12.14, 9.56),), steel=(0.46, 0.54, 0.62)),
    576: dict(size=(15, 8), poses=(
        (-22, 0, 0, 12.6, 13.5, 13.5, 6.6, 4.4),)),
    577: dict(size=(17, 9), poses=(
        (206.92, 0.34, -1.99, 22.61, 20.96, 18.6, 5.38, 5.46),)),
    582: dict(size=(9, 4), poses=(
        (13.92, 2.28, 90.74, 7.67, 7.4, 5.86, 7.79, 1.85),)),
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
    return dict(points=points, faces=faces, face_normal=normal, normal=unit(mapped[near].mean(1)),
                color=color[near].mean(1), rough=rough[near].mean(1), metal=metal[near].mean(1))


def one_boot(src, part):
    """Keep one boot and centre it, so that both poses turn it in place."""
    p, faces = src["points"], src["faces"]
    if part == "near":
        # The tops of this pair touch. Cut between the boots.
        keep = p[faces][:, :, 0].mean(1) > 0
    else:
        _, weld = np.unique(np.round(p * 65536).astype(np.int64), axis=0, return_inverse=True)
        weld = weld.reshape(-1)[faces]
        edges = np.concatenate([weld[:, :2], weld[:, 1:]])
        size = weld.max() + 1
        graph = coo_matrix((np.ones(len(edges)), (edges[:, 0], edges[:, 1])), (size, size))
        label = connected_components(graph, False)[1][weld[:, 0]]
        side = max if part == "left" else min
        keep = label == side(np.unique(label), key=lambda k: p[faces[label == k]][:, :, 2].mean())
    return {**src, "faces": faces[keep]}


CORK = (0.17, 0.072, 0.028)


def dye(baked, spec):
    """Give the leather and the grey sole their native colours, keeping the baked wear."""
    color = baked["color"]
    if "cloth" in spec or "steel" in spec or "cork" in spec:
        value = color.max(1)
        grey = value - color.min(1) < (1.1 if "whole" in spec else 0.30) * value
        if "steel" in spec:
            return np.where(grey[:, None], color * spec["steel"], color)
        height = baked["points"][:, 1]
        full = height < height.min() + spec.get("level", 1.0) * np.ptp(height)
        if "cork" in spec:
            # The neck glass keeps its colour. Only the stopper above it is brown.
            top = height > height.min() + spec["cork"] * np.ptp(height)
            color = np.where(top[:, None], np.outer(value / value[top].mean(), CORK), color)
            grey = grey & ~top
        if "cloth" not in spec:
            return color
        shade = np.outer(value / value[grey].mean(), spec["cloth"])
        return np.where((grey & (full | ("level" not in spec)))[:, None], shade, color)
    if "leaf" in spec:
        # Brighten the green upper towards the native palette. Keep the brown sole.
        green = color[:, 1] > color[:, 0]
        return np.where(green[:, None], color * spec["leaf"], color)
    if "leather" not in spec:
        # Metal and rope are grey and keep their colour.
        value = color.max(1)
        plain = value - color.min(1) < spec.get("vivid", 0.30) * value
        return np.where(plain[:, None], color, color * spec.get("tone", 1.0))
    value = color.max(1)
    grey = value - color.min(1) < 0.30 * value
    out = np.empty_like(color)
    for part, name in ((~grey, "leather"), (grey, "sole")):
        out[part] = np.outer(value[part] / value[part].mean(), spec[name])
    return out


def openness(points, faces, normal, rays=48):
    """Return the cosine-weighted share of each vertex's view that the mesh leaves open."""
    rng = np.random.default_rng(5)
    a, e1 = points[faces[:, 0]], points[faces[:, 1]] - points[faces[:, 0]]
    e2 = points[faces[:, 2]] - points[faces[:, 0]]
    reach = 0.8 * np.ptp(points, axis=0).max()
    hidden = np.zeros(len(points))
    start = points + 0.004 * reach * normal
    for _ in range(rays):
        way = unit(normal + unit(rng.normal(size=points.shape)))
        for i in range(0, len(points), 256):
            d, o = way[i:i + 256, None], start[i:i + 256, None]
            h = np.cross(d, e2)
            det = (e1 * h).sum(2)
            det = np.where(np.abs(det) < 1e-12, 1e-12, det)
            u = ((o - a) * h).sum(2) / det
            q = np.cross(o - a, e1)
            v = (d * q).sum(2) / det
            t = (e2 * q).sum(2) / det
            hidden[i:i + 256] += ((u >= 0) & (v >= 0) & (u + v <= 1) & (t > 0) & (t < reach)).any(1)
    return 1 - hidden / rays


def turn(yaw, pitch, roll):
    (cy, cp, cr), (sy, sp, sr) = (f(np.radians([yaw, pitch, roll])) for f in (np.cos, np.sin))
    return (np.array([[cr, -sr, 0], [sr, cr, 0], [0, 0, 1]])
            @ np.array([[1, 0, 0], [0, cp, -sp], [0, sp, cp]])
            @ np.array([[cy, 0, sy], [0, 1, 0], [-sy, 0, cy]]))


def arch(baked, spec):
    """Bend a straight model sideways into the curve its graphic shows."""
    amount, middle = spec["arch"]
    points, normal = baked["points"].copy(), baked["normal"].copy()
    along = points[:, 2] - middle
    points[:, 0] += amount * along ** 2
    normal[:, 2] -= 2 * amount * along * normal[:, 0]
    return {**baked, "points": points, "normal": unit(normal)}


def pose(baked, spec):
    """Place every pose of an armour entry. Rows and columns start at zero."""
    centre = (baked["points"].max(0) + baked["points"].min(0)) / 2 if "part" in spec else 0
    points, normals, faces = [], [], []
    for yaw, pitch, roll, sx, sy, sz, left, top in spec["poses"]:
        matrix, scale = turn(yaw, pitch, roll), np.array([sx, sy, sz])
        faces.append(baked["faces"] + len(points) * len(baked["points"]))
        points.append((baked["points"] - centre) @ matrix.T * scale + [left, 0, top / SIN])
        normals.append(unit(baked["normal"] @ matrix.T / scale))
    # Each boot stands on the floor.
    base = min(p[:, 1].min() for p in points)
    for p in points:
        drop = p[:, 1].min() - base
        p -= [0, drop, drop * COS / SIN]
    return np.vstack(points), np.vstack(normals), np.vstack(faces)


def lay_down(v, spec):
    """Turn the side or top view up, with the long axis along the columns."""
    s = -1.0 if spec["flip"] else 1.0
    thick = spec.get("thick", 1.0)
    if spec.get("top"):
        return np.stack([s * v[:, 2], thick * v[:, 1], -s * v[:, 0]], 1)
    # A mirrored model needs its faces reversed, see write().
    away = 1.0 if spec.get("mirror") else -1.0
    return np.stack([s * v[:, 2], -s * thick * v[:, 0], away * v[:, 1]], 1)


def place(points, spec):
    sx, depth, left, top, shear, slope = spec["fit"]
    v = lay_down(points, spec)
    z = depth * sx * v[:, 2] + (slope * sx * v[:, 0] + bend(v[:, 0], spec)) / SIN
    return np.stack([sx * v[:, 0] + shear * sx * v[:, 2], sx * v[:, 1], z], 1), left, top


def bend(t, spec):
    return np.interp(t, *zip(*spec["bend"])) if "bend" in spec else np.zeros_like(t)


def add_flames(p, normal, color, rm, faces, span, row):
    """Append licking tongues of fire along the rod. They lean up and away.

    The metalness of a flame vertex holds its heat, 0 at the red tip to 2
    at the yellow root.
    """
    rng = np.random.default_rng(7)
    rings, sides = 9, 7
    lean = np.array([0.0, 0.62, -0.62])
    out = [p], [normal], [color], [rm], [faces]
    count = len(p)
    tall = [3.5, 6.5, 4.5, 8.5, 6.0, 11.0, 7.0, 9.5, 5.0, 7.0, 3.5, 1.4, 1.2, 1.3]
    tongues = 11
    for k, length in enumerate(tall):
        ember = k >= tongues
        x = span[0] + (span[1] - span[0]) * ((k + 0.5) / tongues if not ember else rng.random())
        x += rng.uniform(-0.5, 0.5)
        base = np.array([x, 0.4, row + rng.uniform(-0.6, 0.6)])
        if ember:
            base += lean * rng.uniform(8, 12)
        width = 0.35 if ember else 0.8 + 0.12 * length
        drift, phase = rng.uniform(-2.2, 2.2), rng.uniform(0, 6.3)
        centres = []
        for i in range(rings + 1):
            t = i / rings
            curl = 0.16 * length * t * np.sin(phase + 5.0 * t)
            centres.append(base + lean * length * t + [drift * t * t + curl, 0, 0])
        for i in range(rings):
            t = i / rings
            r = width * (0.72 + 1.5 * t) * (1 - t) ** 1.25
            a = 2 * np.pi * np.arange(sides) / sides
            ring = np.stack([np.cos(a), 0.55 * np.sin(a), 0.55 * np.sin(a)], 1)
            out[0].append(centres[i] + r * ring)
            out[1].append(unit(ring + 0.3 * lean))
            heat = 0 if ember or t > 0.62 else 1 if t > 0.3 else 2
            out[3].append(np.tile([1.0, heat / 255], (sides, 1)))
        out[0].append(centres[rings][None])
        out[1].append(unit(lean)[None])
        out[3].append(np.array([[1.0, 0.0]]))
        out[2].append(np.tile([0.05, 0.01, 0.0], (rings * sides + 1, 1)))
        ring = np.arange(sides)
        after = (ring + 1) % sides
        for i in range(rings - 1):
            a, b = count + i * sides, count + (i + 1) * sides
            out[4].append(np.stack([a + ring, b + ring, a + after], 1))
            out[4].append(np.stack([a + after, b + ring, b + after], 1))
        a = count + (rings - 1) * sides
        out[4].append(np.stack([a + ring, np.full(sides, count + rings * sides), a + after], 1))
        count += rings * sides + 1
    return [np.vstack(part) for part in out]


def write(path, graphic, baked, source):
    spec = {**WEAPONS, **POSED}[graphic]
    width, height = spec["size"]
    if "poses" in spec:
        if "arch" in spec:
            baked = arch(baked, spec)
        if "mirror" in spec:
            baked = {**baked, **{k: baked[k] * [1, 1, -1]
                                 for k in ("points", "normal", "face_normal")}}
        p, normal, faces = pose(baked, spec)
        left = top = 0
        copies = len(spec["poses"])
        # The renderer has no light occlusion, so darken the hollow insides here.
        light = openness(baked["points"], baked["faces"], baked["face_normal"])[:, None]
        color = np.tile(dye(baked, spec) * light ** 1.5, (copies, 1))
        rough, metal = baked["rough"], baked["metal"]
        if "polish" in spec:
            value = baked["color"].max(1)
            grey = value - baked["color"].min(1) < 0.30 * value
            rough = np.where(grey, rough * spec["polish"][0], rough)
            metal = np.where(grey, spec["polish"][1], metal)
        rm = np.stack([1 - (1 - rough) * light[:, 0], metal * light[:, 0]], 1)
        rm = np.tile(rm, (copies, 1))
    else:
        p, left, top = place(baked["points"], spec)
        # Transform normals with the inverse transpose of the same linear map,
        # then follow the local slope of the bend.
        straight = {**spec, "bend": ((-1, 0), (1, 0))}
        linear = place(np.vstack([np.zeros(3), np.eye(3)]), straight)[0]
        normal = baked["normal"] @ np.linalg.inv(linear[1:] - linear[0]).T
        t = lay_down(baked["points"], spec)[:, 0]
        tilt = (bend(t + 0.01, spec) - bend(t - 0.01, spec)) / (0.02 * spec["fit"][0] * SIN)
        normal[:, 0] -= tilt * normal[:, 2]
        normal = unit(normal)
        color, rm, faces = baked["color"], np.stack([baked["rough"], baked["metal"]], 1), baked["faces"]
    if "swell" in spec:
        p += spec["swell"] * normal
    if spec.get("mirror"):
        faces = faces[:, ::-1]
    solid = len(p)
    if spec.get("pale_string"):
        green = color[:, 1] > color[:, 0]
        color[green] = color[green].max(1, keepdims=True) * [2.2, 2.0, 1.6]
    if "tint" in spec:
        color = color * spec["tint"]
    if "flames" in spec:
        p, normal, color, rm, faces = add_flames(
            p, normal, color, rm, faces, np.array(spec["flames"]) - left, np.median(p[:, 2]))
    if len(p) > MAX_VERTICES or len(faces) > MAX_TRIANGLES:
        raise SystemExit("Too many vertices or triangles")
    low = p[:, 1].min()
    rise = p[:, 1].max() - low
    p[:, 0] += left - width / 2
    p[:, 1] -= low
    p[:, 2] += (top - height / 2 - COS * (low + rise / 2)) / SIN
    stored = np.clip(np.round(p * 256), -32768, 32767).astype(int)
    # Rounding can flatten a sliver. Drop it.
    edge = stored[faces]
    kept = np.any(np.cross(edge[:, 1] - edge[:, 0], edge[:, 2] - edge[:, 0]) != 0, axis=1)
    faces = faces[kept]
    shade = np.clip(np.round(255 * np.sqrt(np.clip(color, 0, 1))), 0, 255).astype(int)
    rm = np.clip(np.round(255 * rm), 0, 255).astype(int)
    n = np.round(127 * normal).astype(int)
    rows = np.hstack([stored, n, shade, rm])
    lines = [f"/* Generated by tools/import_dm1_weapon_glb.py from {source}. */",
             f"static const WeaponVertex G{graphic}_vertices[]={{"]
    lines += ["{" + ",".join(map(str, r)) + "}," for r in rows]
    lines += ["};", f"static const uint16_t G{graphic}_indices[]={{"]
    lines += [",".join(map(str, f)) + "," for f in faces]
    lines += ["};", f"enum {{ G{graphic}_SOLID={solid} }};", ""]
    path.write_text("\n".join(lines), encoding="ascii")
    return kept


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("graphic", type=int, choices=sorted({**WEAPONS, **POSED}))
    parser.add_argument("output", type=Path)
    parser.add_argument("--triangles", type=int, default=5000)
    args = parser.parse_args()
    source, armour = load(args.source), POSED.get(args.graphic, {})
    if "part" in armour:
        source = one_boot(source, armour["part"])
    baked = bake(source, args.triangles // len(armour.get("poses", (0,))))
    write(args.output, args.graphic, baked, args.source.name)
    print(f"{len(baked['points'])} vertices, {len(baked['faces'])} triangles")


if __name__ == "__main__":
    main()
