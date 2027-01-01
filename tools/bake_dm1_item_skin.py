#!/usr/bin/env python3
"""Bake the fine surface of a floor item's source GLB into a detail map.

The mesh in src/engine keeps its geometry and vertex colours, so every tone,
dye and palette of the game still applies. The map only holds what the
vertices are too coarse for. The layout is in include/dm1_modern_item_skin.h.
Needs the packages of import_dm1_weapon_glb.py and xatlas.
"""
import argparse
from pathlib import Path
import struct
import tempfile

import numpy as np
from PIL import Image
from scipy.ndimage import distance_transform_edt
from scipy.spatial import cKDTree
import xatlas

import import_dm1_weapon_glb as weapon

SIDE = 1024
SAMPLES = 1500000
MAGIC = b"FSISKIN1"


def unwrap(points, faces):
    atlas = xatlas.Atlas()
    atlas.add_mesh(points.astype(np.float32), faces.astype(np.uint32))
    chart, pack = xatlas.ChartOptions(), xatlas.PackOptions()
    chart.max_cost = 8.0
    pack.resolution, pack.padding, pack.bilinear = SIDE, 5, True
    pack.create_image, pack.bruteForce = False, True
    atlas.generate(chart, pack)
    _, corners, uv = atlas[0]
    if atlas.atlas_count != 1:
        raise SystemExit("The charts need more than one page")
    # The packer leaves an empty strip at the end of one axis. Use it too.
    return (uv / uv.max(0))[corners] * (1 - 4 / SIDE) + 2 / SIDE


def raster(uv, side):
    """Return the face and the barycentric weights of every covered texel."""
    face = np.full((side, side), -1, np.int32)
    weight = np.zeros((side, side, 3), np.float32)
    for i, corner in enumerate(uv * side):
        low = np.clip(np.floor(corner.min(0) - 0.5).astype(int), 0, side - 1)
        high = np.clip(np.ceil(corner.max(0) + 0.5).astype(int), 0, side - 1)
        x, y = np.meshgrid(np.arange(low[0], high[0] + 1), np.arange(low[1], high[1] + 1))
        a, b, c = corner
        area = (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
        if abs(area) < 1e-9:
            continue
        px, py = x + 0.5, y + 0.5
        v = ((px - a[0]) * (c[1] - a[1]) - (py - a[1]) * (c[0] - a[0])) / area
        w = ((b[0] - a[0]) * (py - a[1]) - (b[1] - a[1]) * (px - a[0])) / area
        u = 1 - v - w
        inside = (u >= -1e-4) & (v >= -1e-4) & (w >= -1e-4)
        face[y[inside], x[inside]] = i
        weight[y[inside], x[inside]] = np.stack([u, v, w], 2)[inside]
    return face, weight


def bilinear(image, uv):
    h, w = image.shape[:2]
    x, y = uv[:, 0] % 1 * w - 0.5, uv[:, 1] % 1 * h - 0.5
    x0, y0 = np.floor(x).astype(int), np.floor(y).astype(int)
    fx, fy = (x - x0)[:, None], (y - y0)[:, None]

    def at(i, j):
        return image[(y0 + j) % h, (x0 + i) % w]
    return ((1 - fx) * (1 - fy) * at(0, 0) + fx * (1 - fy) * at(1, 0)
            + (1 - fx) * fy * at(0, 1) + fx * fy * at(1, 1))


class Source:
    """Finds the source surface that belongs to a point of the reduced mesh."""

    def __init__(self, src):
        self.src = src
        self.p, self.t, self.n = (src[k][src["faces"]] for k in ("points", "uv", "normals"))
        e1, e2 = self.p[:, 1] - self.p[:, 0], self.p[:, 2] - self.p[:, 0]
        area = np.linalg.norm(np.cross(e1, e2), axis=1)
        rng = np.random.default_rng(2)
        pick = rng.choice(len(area), SAMPLES, p=area / area.sum())
        a, b = rng.random((2, SAMPLES))
        over = a + b > 1
        a[over], b[over] = 1 - a[over], 1 - b[over]
        self.at = self.p[pick, 0] + a[:, None] * e1[pick] + b[:, None] * e2[pick]
        self.side = weapon.unit(np.cross(e1, e2))[pick]
        self.pick, self.tree = pick, cKDTree(self.at)
        d1, d2 = self.t[:, 1] - self.t[:, 0], self.t[:, 2] - self.t[:, 0]
        det = d1[:, 0] * d2[:, 1] - d2[:, 0] * d1[:, 1]
        det = np.where(np.abs(det) < 1e-14, 1e-14, det)[:, None]
        self.tangent = (e1 * d2[:, 1:] - e2 * d1[:, 1:]) / det
        self.bitangent = (e2 * d1[:, :1] - e1 * d2[:, :1]) / det

    def look(self, points, normal):
        distance, near = self.tree.query(points, 12)
        wrong = (self.side[near] * normal[:, None]).sum(2) < 0.2
        best = np.argmin(distance + 1e3 * wrong, axis=1)
        face = self.pick[near[np.arange(len(near)), best]]
        # Project the point onto that triangle.
        a = self.p[face, 0]
        e1, e2, d = self.p[face, 1] - a, self.p[face, 2] - a, points - a
        g11, g12, g22 = (e1 * e1).sum(1), (e1 * e2).sum(1), (e2 * e2).sum(1)
        h1, h2 = (d * e1).sum(1), (d * e2).sum(1)
        det = np.maximum(g11 * g22 - g12 * g12, 1e-20)
        v = np.clip((g22 * h1 - g12 * h2) / det, 0, 1)
        w = np.clip((g11 * h2 - g12 * h1) / det, 0, 1)
        total = np.maximum(v + w, 1)
        v, w = v / total, w / total
        weight = np.stack([1 - v - w, v, w], 1)[:, :, None]
        uv = (self.t[face] * weight).sum(1)
        n = weapon.unit((self.n[face] * weight).sum(1))
        t, b = self.tangent[face], self.bitangent[face]
        t = weapon.unit(t - n * (t * n).sum(1, keepdims=True))
        b = -weapon.unit(b - n * (b * n).sum(1, keepdims=True))
        bump = bilinear(self.src["bump"], uv) * 2 - 1
        mapped = weapon.unit(t * bump[:, :1] + b * bump[:, 1:2] + n * bump[:, 2:])
        srgb = bilinear(self.src["color"], uv)
        linear = np.where(srgb <= 0.04045, srgb / 12.92, ((srgb + 0.055) / 1.055) ** 2.4)
        return linear, mapped, bilinear(self.src["rm"], uv)[:, 1]


def recolour(color, points, spec):
    """The colour steps of write(), for vertices and texels together."""
    if "poses" in spec:
        dyed = weapon.dye(dict(color=color, points=points), spec)
        if np.array_equal(dyed, color):
            return color
        # The dye tells grey parts from brown ones. Single texels often fall on the
        # wrong side, so each takes the middle change of its neighbourhood.
        change = dyed / np.maximum(color, 1e-4)
        some = np.random.default_rng(3).choice(len(points), min(len(points), 120000), replace=False)
        tree, change = cKDTree(points[some]), change[some]
        for i in range(0, len(points), 200000):
            part = slice(i, i + 200000)
            near = tree.query(points[part], 24)[1]
            dyed[part] = color[part] * np.median(change[near], axis=1)
        return dyed
    if spec.get("pale_string"):
        color = color.copy()
        green = color[:, 1] > color[:, 0]
        color[green] = color[green].max(1, keepdims=True) * [2.2, 2.0, 1.6]
    return color


def bake(src, baked, spec):
    points, faces = baked["points"], baked["faces"]
    uv = unwrap(points, faces)
    fine = 2 * SIDE
    face, weight = raster(uv, fine)
    inside = face >= 0
    index, w = faces[face[inside]], weight[inside][:, :, None].astype(float)
    at = (points[index] * w).sum(1)
    flat = weapon.unit((baked["face_normal"][index] * w).sum(1))
    smooth = weapon.unit((baked["normal"][index] * w).sum(1))
    linear, mapped, rough = Source(src).look(at, flat)
    count = len(points)
    color = recolour(np.vstack([baked["color"], linear]), np.vstack([points, at]), spec)
    coarse = np.maximum((color[:count][index] * w).sum(1), 0.004)
    ratio = np.clip((color[count:] + 0.002) / (coarse + 0.002), 0, 4)
    # Slopes along +u and +v against the normal that the vertices give.
    corner, chart = points[faces], uv
    e1, e2 = corner[:, 1] - corner[:, 0], corner[:, 2] - corner[:, 0]
    d1, d2 = chart[:, 1] - chart[:, 0], chart[:, 2] - chart[:, 0]
    det = d1[:, 0] * d2[:, 1] - d2[:, 0] * d1[:, 1]
    det = np.where(np.abs(det) < 1e-14, 1e-14, det)[:, None]
    along = ((e1 * d2[:, 1:] - e2 * d1[:, 1:]) / det)[face[inside]]
    across = ((e2 * d1[:, :1] - e1 * d2[:, :1]) / det)[face[inside]]
    along = weapon.unit(along - smooth * (along * smooth).sum(1, keepdims=True))
    across = weapon.unit(across - smooth * (across * smooth).sum(1, keepdims=True))
    slope = np.stack([(mapped * along).sum(1), (mapped * across).sum(1)], 1)
    slope *= np.minimum(1, 0.75 / np.maximum(np.linalg.norm(slope, axis=1, keepdims=True), 1e-9))
    change = rough - (baked["rough"][index] * w[:, :, 0]).sum(1)
    page = np.zeros((fine, fine, 6))
    page[inside] = np.concatenate([ratio, change[:, None], slope], 1)
    # Average to the final size over covered texels, then spread into the gaps.
    cover = inside.reshape(SIDE, 2, SIDE, 2).sum((1, 3))
    page = page.reshape(SIDE, 2, SIDE, 2, 6).sum((1, 3)) / np.maximum(cover, 1)[:, :, None]
    y, x = distance_transform_edt(cover == 0, return_distances=False, return_indices=True)
    page = page[y, x]
    return uv, page, (cover > 0).mean()


def store(folder, graphic, uv, page):
    def byte(x):
        return np.clip(np.round(x), 0, 255).astype(np.uint8)
    color = byte(255 * np.sqrt(page[..., :3] / 4))
    grey = np.concatenate([byte(127 + 127 * page[..., k]) for k in (4, 5, 3)])
    size = 0
    for name, pixels, quality in (("color", color, 88), ("relief", grey, 78)):
        path = folder / f"{graphic}_{name}.jpg"
        Image.fromarray(pixels).save(path, quality=quality, optimize=True, subsampling=0)
        size += path.stat().st_size
    corners = np.clip(np.round(uv.reshape(-1, 2) * 65535), 0, 65535).astype("<u2")
    path = folder / f"{graphic}_corners.uv"
    path.write_bytes(MAGIC + struct.pack("<II", graphic, len(corners)) + corners.tobytes())
    return size + path.stat().st_size


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("graphic", type=int, choices=sorted({**weapon.WEAPONS, **weapon.POSED}))
    parser.add_argument("mesh", type=Path, help="the generated .inc file in src/engine")
    parser.add_argument("output", type=Path, help="the folder for the maps")
    parser.add_argument("--triangles", type=int, help="as given to import_dm1_weapon_glb.py")
    args = parser.parse_args()
    spec = {**weapon.WEAPONS, **weapon.POSED}[args.graphic]
    src = weapon.load(args.source)
    if "part" in spec:
        src = weapon.one_boot(src, spec["part"])
    copies = len(spec.get("poses", (0,)))
    indices = args.mesh.read_text().split("_indices[]={")[1].split("};")[0]
    count = args.triangles or (indices.count(",") // 3 + 99) // 100 * 100
    baked = weapon.bake(src, count // copies)
    # The map only fits the mesh it was made for.
    with tempfile.TemporaryDirectory(dir=args.output) as scratch:
        again = Path(scratch) / "again.inc"
        kept = weapon.write(again, args.graphic, baked, args.source.name)
        if again.read_text().splitlines()[1:] != args.mesh.read_text().splitlines()[1:]:
            raise SystemExit(f"G{args.graphic}: the source gives another mesh than {args.mesh}")
    uv, page, cover = bake(src, baked, spec)
    corners = np.tile(uv, (copies, 1, 1))
    # Flames have no source surface. They read the first corner, which the game ignores.
    corners = np.concatenate([corners, np.zeros((len(kept) - len(corners), 3, 2))])[kept]
    size = store(args.output, args.graphic, corners, page)
    print(f"G{args.graphic}: {len(corners)} triangles, {100 * cover:.0f}% of the page, {size / 1024:.0f} KB")


if __name__ == "__main__":
    main()
