"""Correct the anatomy of a prepared creature by hand, without a new source model.

edit_dm1_creature.py CREATURE PREPARED_DIR OUT_DIR
Run it between prepare_dm1_creature.py and export_dm1_creature.py for the creatures in EDITS.
Points are in the rigs' coordinates: Y up, +Z forward, +X the creature's left, 1.8 high."""

import shutil
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw
from scipy.ndimage import distance_transform_cdt, gaussian_filter, map_coordinates
from scipy.spatial import cKDTree

from dm1_joints import normals, turn, unit

MAPS = ("colour", "surface", "normal", "ao")


def rows(v):
    """Every last-axis vector at length one."""
    return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-9)


class Model:
    """p, faces f and uv per face corner, with the maps as arrays. v runs down the maps."""

    def __init__(self, source):
        z = np.load(source / "body.npz")
        self.p, self.f, self.uv, self.sha = z["p"].astype(float), z["f"], z["uv"].reshape(-1, 3, 2).astype(float), z["sha256"]
        self.maps = {n: np.asarray(Image.open(source / f"{n}.png").convert("RGB")).astype(np.float32) / 255 for n in MAPS}

    def save(self, out):
        out.mkdir(parents=True, exist_ok=True)
        used, index = np.unique(self.f, return_inverse=True)
        np.savez(out / "body.npz", p=self.p[used], f=index.reshape(-1, 3), uv=self.uv.reshape(-1, 2), sha256=self.sha)
        for n, m in self.maps.items():
            Image.fromarray((np.clip(m, 0, 1) * 255 + 0.5).astype(np.uint8)).save(out / f"{n}.png")

    def add(self, p, f, uv):
        self.f = np.vstack([self.f, f + len(self.p)])
        self.p = np.vstack([self.p, p])
        self.uv = np.concatenate([self.uv, uv])

    def copy(self, faces, move, mirrored=False):
        """Add the chosen faces again, moved. A mirrored copy is turned the right way out."""
        used, index = np.unique(self.f[faces], return_inverse=True)
        f, uv = index.reshape(-1, 3), self.uv[faces]
        if mirrored:
            f, uv = f[:, ::-1], uv[:, ::-1]
        self.add(move(self.p[used]), f, uv)

    def drop(self, faces):
        self.f, self.uv = self.f[~faces], self.uv[~faces]

    def middle(self):
        return self.p[self.f].mean(1)

    def sample(self, name, uv):
        m = self.maps[name]
        at = np.clip((uv * m.shape[0]).astype(int), 0, m.shape[0] - 1)
        return m[at[:, 1], at[:, 0]]

    def cloud(self, faces, count=400000):
        """Points spread over the chosen faces, with their map coordinates."""
        rng = np.random.default_rng(1)
        t = self.p[self.f[faces]]
        area = np.linalg.norm(np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]), axis=1)
        k = rng.choice(len(t), count, p=area / area.sum())
        b = rng.dirichlet((1, 1, 1), count)
        return np.einsum("ij,ijk->ik", b, t[k]), np.einsum("ij,ijk->ik", b, self.uv[faces][k])

    def texels(self):
        """The place and the normal under every used map pixel, and which pixels are used."""
        size = self.maps["colour"].shape[0]
        im = Image.new("I", (size, size))
        draw = ImageDraw.Draw(im)
        for width in (5, 0):  # first a rim, so that no seam shows
            for i, t in enumerate(self.uv * size):
                corner = [tuple(v) for v in t]
                draw.line(corner + corner[:1], fill=i + 1, width=width) if width else draw.polygon(corner, fill=i + 1)
        face = np.asarray(im)
        row, column = np.nonzero(face)
        k = face[row, column] - 1
        a, b, c = (self.uv[k] * size).transpose(1, 0, 2)
        q = np.stack([column, row], 1) + 0.5 - a
        b, c = b - a, c - a
        area = b[:, 0] * c[:, 1] - b[:, 1] * c[:, 0]
        area = np.where(np.abs(area) < 1e-6, 1e-6, area)
        v, w = (q[:, 0] * c[:, 1] - q[:, 1] * c[:, 0]) / area, (b[:, 0] * q[:, 1] - b[:, 1] * q[:, 0]) / area
        share = np.clip(np.stack([1 - v - w, v, w], 1), -0.5, 1.5)
        corner = self.f[k]
        n = np.einsum("ij,ijk->ik", share, normals(self.p, self.f)[corner])
        return np.einsum("ij,ijk->ik", share, self.p[corner]), rows(n), (row, column)

    def free_patch(self, tall):
        """Largest unused map rectangle that is at least tall times as high as wide."""
        size, cell = self.maps["colour"].shape[0], 8
        im = Image.new("L", (size, size))
        draw = ImageDraw.Draw(im)
        for t in self.uv * size:
            draw.polygon([tuple(v) for v in t], fill=255, outline=255, width=3)
        n = size // cell
        full = (np.asarray(im) > 0).reshape(n, cell, n, cell).any((1, 3))
        best, run = (0,), np.zeros(n, int)
        for y in range(n):
            run = np.where(full[y], 0, run + 1)
            for x in range(n):
                h = n
                for end in range(x, n):
                    h = min(h, run[end])
                    w = end - x + 1
                    if h < tall * w:
                        break
                    if h * w > best[0]:
                        best = (h * w, x, y - h + 1, end + 1, y + 1)
        return tuple(cell * v for v in best[1:])


def tube(path, radius, first, sides_of):
    """Rings along a path. The first ring is given and the rest ease into circles."""
    path = np.asarray(path, float)
    along = np.gradient(path, axis=0)
    along /= np.linalg.norm(along, axis=1)[:, None]
    # carry the first ring's directions down the path without twist
    spokes = first - path[0]
    out = [first]
    for i in range(1, len(path)):
        a, b = along[i - 1], along[i]
        v, c = np.cross(a, b), a @ b
        spokes = spokes + np.cross(v, spokes) + np.cross(v, np.cross(v, spokes)) / (1 + c)
        flat = spokes - np.outer(spokes @ b, b)
        round_ = flat / np.linalg.norm(flat, axis=1)[:, None]
        ease = min(1.0, i / sides_of)
        size = np.linalg.norm(flat, axis=1) * radius[i] / radius[0]
        out.append(path[i] + round_ * ((1 - ease) * size + ease * radius[i])[:, None])
    return np.array(out)


def spline(points, count):
    from scipy.interpolate import CubicSpline

    points = np.asarray(points, float)
    s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(points, axis=0), axis=1))])
    return CubicSpline(s, points)(np.linspace(0, s[-1], count))


def boundary(faces):
    """Corner loops around the holes, longest first."""
    edges = {}
    have = {(a, b) for t in faces for a, b in ((t[0], t[1]), (t[1], t[2]), (t[2], t[0]))}
    for a, b in have:
        if (b, a) not in have:
            edges[b] = a
    loops = []
    while edges:
        start = at = next(iter(edges))
        loop = []
        while at in edges:
            loop.append(at)
            at = edges.pop(at)
        if at == start:
            loops.append(loop)
    return sorted(loops, key=len, reverse=True)


ELBOW = (0.60, 1.10, -0.08)
# Demon: smooth tentacles in place of the hands.
TENTACLE = [
    (0.795, 0.90, 0.085), (0.850, 0.81, 0.135), (0.885, 0.68, 0.165), (0.885, 0.54, 0.195), (0.865, 0.41, 0.27),
    (0.840, 0.335, 0.40), (0.815, 0.335, 0.55), (0.800, 0.43, 0.66), (0.795, 0.55, 0.66), (0.795, 0.59, 0.57),
]


def demon(model):
    cut, axis = np.array(TENTACLE[0]), unit(np.subtract(TENTACLE[1], TENTACLE[0]))
    mirror = np.array([-1, 1, 1])
    for s in (1, -1):
        side = np.array([s, 1, 1])
        q = model.middle() * side
        hand = ((q - cut) @ axis > 0) & (q[:, 0] > 0.60) & (q[:, 1] < 0.98)
        model.drop(hand)
    x0, y0, x1, y1 = model.free_patch(3.0)
    print("  tentacle patch", x0, y0, x1, y1)
    rings, w, h = 31, x1 - x0, y1 - y0
    path = spline(TENTACLE, rings)
    t = np.linspace(0, 1, rings)
    baked = False
    for s in (1, -1):
        side = np.array([s, 1, 1])
        near = (np.abs(model.p * side - cut) < 0.25).all(1)
        loop = next(l for l in boundary(model.f) if near[l].all())
        first = model.p[loop] * side
        start = first.mean(0)
        theta = wrist_angle(first - start)
        loop = list(np.array(loop)[np.argsort(theta)])
        theta, first = np.sort(theta), first[np.argsort(theta)]
        first -= np.outer((first - first.mean(0)) @ axis, axis)
        model.p[loop] = first * side
        way = path + (start - path[0]) * (1 - t[:, None]) ** 2
        girth = np.linalg.norm(first - start, axis=1).mean()
        radius = girth * np.interp(t, [0, 0.10, 0.45, 0.8, 0.95, 1], [1, 0.97, 0.72, 0.36, 0.17, 0.05])
        radius *= 1 + 0.035 * np.sin(t * 60) * np.interp(t, [0, 0.1, 0.9], [0, 1, 0.6])
        ring = tube(way, radius, first, 7)
        if not baked:
            baked = True
            bake_skin(model, (x0, y0, w, h), side, start, theta[0])
        n = len(loop)
        points = np.vstack([ring.reshape(-1, 3), way[-1:] + 0.012 * unit(way[-1] - way[-2])]) * side
        u = (x0 + 3 + (w - 6) * (np.r_[theta, theta[0] + 2 * np.pi] - theta[0]) / (2 * np.pi)) / 2048
        v = (y0 + 3 + (h - 6) * t) / 2048
        f, uv = [], []
        for i in range(rings - 1):
            for k in range(n):
                a, b, c, d = i * n + k, i * n + (k + 1) % n, (i + 1) * n + (k + 1) % n, (i + 1) * n + k
                for tri, at in (((a, d, b), ((k, i), (k, i + 1), (k + 1, i))), ((b, d, c), ((k + 1, i), (k, i + 1), (k + 1, i + 1)))):
                    f.append(tri)
                    uv.append([(u[x], v[y]) for x, y in at])
        for k in range(n):
            f.append(((rings - 1) * n + k, rings * n, (rings - 1) * n + (k + 1) % n))
            uv.append([(u[k], v[-1])] * 3)
        f = np.array(f)
        # Join the first ring to the arm, so the light and the joints run on.
        base = len(model.p)
        model.add(points, f, np.array(uv))
        merge = np.arange(len(model.p))
        merge[base:base + n] = loop
        model.f = merge[model.f]
        outward = normals(model.p, model.f)[base + 20 * n:base + 21 * n]
        if ((points[20 * n:21 * n] - way[20] * side) * outward).sum() < 0:
            fresh = slice(len(model.f) - len(f), None)
            model.f[fresh], model.uv[fresh] = model.f[fresh][:, ::-1], model.uv[fresh][:, ::-1]


def wrist_angle(spoke):
    axis = unit(np.subtract(ELBOW, TENTACLE[0]))
    across = unit(np.cross(axis, (0, 0, 1)))
    return np.arctan2(spoke @ np.cross(axis, across), spoke @ across)


def bake_skin(model, patch, side, start, seam):
    """Paint the patch with the skin of the forearm above it, run back and forth."""
    x0, y0, w, h = patch
    q = model.middle() * side
    elbow, wrist = np.array(ELBOW), start
    arm = (q[:, 0] > 0.50) & (q[:, 1] < 1.16) & (q[:, 1] > 0.86)
    points, at = model.cloud(arm)
    points = points * side
    axis = unit(elbow - wrist)
    far = (points - wrist) @ axis
    spoke = points - wrist - np.outer(far, axis)
    turned = wrist_angle(spoke)
    far, turned, at = np.tile(far, 3), np.concatenate([turned - 2 * np.pi, turned, turned + 2 * np.pi]), np.tile(at, (3, 1))
    # 0.30 of forearm covers the patch in repeats that turn back on themselves
    row, col = np.mgrid[0:h, 0:w]
    grain = np.random.default_rng(3).normal(size=(h, w))
    drift = gaussian_filter(grain, 24) * 24
    walk = row / h * 1.10 + 0.02 * drift
    along = 0.02 + 0.26 * np.abs((walk / 0.26 + 1) % 2 - 1)
    around = seam + 2 * np.pi * np.clip((col - 3) / (w - 6), 0, 1) + 0.35 * np.sin(walk * 5.0) * np.clip(8 * row / h, 0, 1)
    tree = cKDTree(np.c_[far, 0.09 * turned])
    _, k = tree.query(np.c_[along.ravel(), 0.09 * around.ravel()])
    fill = {n: model.sample(n, at[k]).reshape(h, w, 3) for n in MAPS}
    fill = {n: gaussian_filter(m, (0.8, 0.8, 0)) for n, m in fill.items()}
    # fine creases across the tentacle, darker toward the tip
    down = row / h
    crease = np.sin(down * h * 0.42 + 2.2 * gaussian_filter(grain, 10) * 10)
    crease = np.clip(crease, 0, 1) ** 3 * (0.35 + 0.65 * np.clip(gaussian_filter(grain, 14) * 20 + 0.5, 0, 1))
    crease *= np.clip(down * 9, 0, 1)
    shade = (1 - 0.26 * crease) * np.interp(down, [0, 0.35, 1], [1, 0.92, 0.55])
    light = fill["colour"].mean(2)
    height = 0.8 * gaussian_filter(light, 1.0) - 0.05 * crease
    slope_y, slope_x = np.gradient(gaussian_filter(height, 0.8))
    n = np.dstack([-9 * slope_x, 9 * slope_y, np.ones_like(light)])
    n /= np.linalg.norm(n, axis=2)[..., None]
    fill["colour"] = fill["colour"] * shade[..., None]
    fill["normal"] = 0.5 + 0.5 * n
    fill["ao"] = np.repeat((1 - 0.25 * crease)[..., None], 3, 2)
    for name, m in model.maps.items():
        k = m.shape[0] / 2048
        box = [int(v * k) for v in (x0, y0, w, h)]
        piece = fill[name]
        if k != 1:
            byte = Image.fromarray((np.clip(piece, 0, 1) * 255).astype(np.uint8)).resize((box[2], box[3]), Image.BOX)
            piece = np.asarray(byte).astype(np.float32) / 255
        m[box[1]:box[1] + box[3], box[0]:box[0] + box[2]] = piece


def ruster(model):
    """The tail fan gets the fourth blade that the source left out."""
    hub = np.array((0.114, 1.651, -1.285))
    q = model.p - hub
    r, a = np.hypot(q[:, 0], q[:, 1]), np.degrees(np.arctan2(q[:, 1], q[:, 0]))
    blade = (q[:, 2] > -0.12) & (q[:, 2] < 0.2) & (r > 0.030) & (r < 0.22) & (a > 50) & ((a < 142) | ((a < 155) & (r > 0.078)))
    faces = blade[model.f].all(1)
    print("  blade faces", faces.sum())
    model.copy(faces, lambda p: (p - hub) @ (turn((1, 0, 0), 14) @ turn((0, 0, 1), 178)).T + hub + (0.0, 0.0, 0.05))


def smooth(model, chosen, rounds):
    """Even out the surface of the chosen vertices without shrinking it."""
    n = len(model.p)
    e = np.concatenate([model.f[:, [0, 1]], model.f[:, [1, 2]], model.f[:, [2, 0]]])
    e = np.concatenate([e, e[:, ::-1]])
    degree = np.maximum(np.bincount(e[:, 0], minlength=n), 1)[:, None]
    weight = np.asarray(chosen, float)[:, None]
    for i in range(2 * rounds):
        near = np.zeros_like(model.p)
        np.add.at(near, e[:, 0], model.p[e[:, 1]])
        model.p += (-0.53 if i % 2 else 0.5) * weight * (near / degree - model.p)


def swell_relief(model, sigma):
    """Blur the fine relief, so that light runs over a wet surface in broad patches."""
    m = model.maps["normal"]
    m[:] = gaussian_filter(m, (sigma, sigma, 0))


def slim(model, chosen, share, limit):
    """Thin the chosen rods: move each vertex toward the surface behind it."""
    n = normals(model.p, model.f)
    index = np.flatnonzero(chosen)
    near = cKDTree(model.p[index])
    move = np.zeros_like(model.p)
    for i in index:
        around = index[near.query_ball_point(model.p[i], limit)]
        behind = around[n[around] @ n[i] < -0.2]
        if len(behind):
            depth = (model.p[i] - model.p[behind]) @ n[i]
            depth = depth[depth > 0]
            if len(depth):
                move[i] = -n[i] * share * 0.5 * np.median(depth)
    model.p += move


def fur(model, where, flow, length=0.05, shade=0.16, relief=0.5):
    """Comb short fur into the maps. where gives its strength and flow its direction at each point."""
    p, n, at = model.texels()
    size = model.maps["colour"].shape[0]
    amount = np.asarray(where(p, model.maps["colour"][at]), float)
    lie = np.asarray(flow(p), float)
    lie = rows(lie - np.einsum("ij,ij->i", lie, n)[:, None] * n)
    grain = np.random.default_rng(3).standard_normal((96, 96, 96)).astype(np.float32)
    height = np.zeros(len(p))
    for cell, part, reach in ((0.0045, 1.0, 1.0), (0.013, 0.8, 1.4)):
        strand = np.zeros(len(p))
        for k in np.linspace(-0.5, 0.5, 15):
            strand += map_coordinates(grain, ((p + k * reach * length * lie) / cell).T, order=1, mode="grid-wrap")
        height += part * strand / strand.std()
    height = np.clip(height / height.std(), -2.2, 2.2) * amount
    model.maps["colour"][at] *= np.exp(shade * height)[:, None]
    field = np.zeros((size, size))
    field[at] = height
    down, right = np.gradient(gaussian_filter(field, 0.6))
    normal = model.maps["normal"] * 2 - 1
    normal[..., 0] -= relief * right
    normal[..., 1] += relief * down
    model.maps["normal"] = (rows(normal) + 1) / 2


def hound(model):
    """Short fur on the smooth flanks, legs and face."""

    def where(p, tint):
        nose = np.linalg.norm(p - (0.0, 1.27, 1.52), axis=1)
        grey = np.clip(1 - 5 * (tint.max(1) - tint.min(1) - 0.05), 0, 1)
        return grey * np.clip(nose / 0.12 - 0.6, 0, 1) * np.clip(p[:, 1] / 0.10 - 0.3, 0.1, 1)

    def flow(p):
        legs = np.clip((0.95 - p[:, 1]) / 0.3, 0, 1)
        return np.stack([0 * legs, -0.35 - 0.8 * legs, -1 + 0.85 * legs], 1)

    fur(model, where, flow, shade=0.24, relief=0.8)


def stains(p, wide, fine):
    """Smooth noise at each point, about zero, in patches of two sizes."""
    grain = np.random.default_rng(5).standard_normal((64, 64, 64)).astype(np.float32)
    return sum(part * map_coordinates(grain, (p / cell).T, order=1, mode="grid-wrap") for cell, part in ((wide, 1.0), (fine, 0.75)))


def couatl(model):
    """Two new fangs. The old ones were cast in one piece with the lower lip, which held the jaw."""
    middle = model.middle()
    ivory = model.uv[(np.linalg.norm(middle - (0.140, 1.189, 0.394), axis=1) < 0.002)][:1]
    gone = np.zeros(len(middle), bool)
    made = []
    for path in (
        [(0.092, 1.222, 0.428), (0.081, 1.175, 0.420), (0.072, 1.155, 0.407), (0.062, 1.130, 0.390), (0.057, 1.115, 0.381)],
        [(0.138, 1.222, 0.394), (0.131, 1.180, 0.387), (0.122, 1.165, 0.374), (0.108, 1.145, 0.362), (0.092, 1.130, 0.352)],
    ):
        line = spline(path, 60)
        gap, near = cKDTree(line).query(middle)
        gone |= (gap < 0.0145) & (middle[:, 1] < 1.213) & (near < 59)
        t = np.linspace(0, 1, 9)
        spine = line[(t * 47).astype(int)]
        along = rows(np.gradient(spine, axis=0))
        side = rows(np.cross(along, (0.6, 0.0, -0.8)))
        third = np.cross(along, side)
        turns = 2 * np.pi * np.arange(8) / 8
        radius = 0.0135 * (1 - t) ** 0.7 + 0.0006
        ring = side[:, None] * np.cos(turns)[None, :, None] + third[:, None] * np.sin(turns)[None, :, None]
        p = (spine[:, None] + radius[:, None, None] * ring).reshape(-1, 3)
        a = (8 * np.arange(8)[:, None] + np.arange(8)).ravel()
        b = (8 * np.arange(8)[:, None] + (np.arange(8) + 1) % 8).ravel()
        f = np.concatenate([np.stack([a, b, a + 8], 1), np.stack([b, b + 8, a + 8], 1)])
        out = np.cross(p[f[:, 1]] - p[f[:, 0]], p[f[:, 2]] - p[f[:, 0]])
        if np.einsum("ij,ij->i", out, p[f].mean(1) - spine[f[:, 0] // 8]).mean() < 0:
            f = f[:, ::-1]
        made.append((p, f))
    print("  old fang faces", gone.sum())
    model.drop(gone)
    for p, f in made:
        model.add(p, f, np.repeat(ivory, len(f), 0))


def spare_square(model):
    """The largest square of the maps that no face uses: its corner and side, in map pixels."""
    size = model.maps["colour"].shape[0]
    used = Image.new("L", (size, size))
    draw = ImageDraw.Draw(used)
    for t in model.uv * size:
        draw.polygon([tuple(v) for v in t], fill=255, outline=255, width=3)
    room = distance_transform_cdt(np.pad(np.asarray(used) == 0, 1))[1:-1, 1:-1]
    y, x = np.unravel_index(room.argmax(), room.shape)
    half = room[y, x] - 4
    return x - half, y - half, 2 * half


def wizard_eye(model):
    """Two inner eyelids, grey and veined, that close over the eye from the sides (Shut.L and .R)."""
    size = model.maps["colour"].shape[0]
    x0, y0, n = spare_square(model)
    corner, side = np.array((x0, y0)) / size, n / size
    print("  spare square", n, "pixels")
    down, right = np.mgrid[0:n, 0:n] / (n - 1)  # right runs from the free edge to the hinge
    grain = gaussian_filter(np.random.default_rng(8).standard_normal((n, n)), (1.2, 7))
    vein = gaussian_filter(np.random.default_rng(9).standard_normal((n, n)), (2.5, 9))
    grain, vein = grain / grain.std(), vein / vein.std()
    lines = np.exp(-((vein / 0.16) ** 2))
    tone = 0.46 * np.exp(0.13 * grain) * (0.62 + 0.38 * np.clip(right / 0.25, 0, 1))
    skin = tone[..., None] * (1.0, 0.97, 0.90) * (1 - 0.35 * lines[..., None] * (0.3, 1.0, 1.0))
    model.maps["colour"][y0 : y0 + n, x0 : x0 + n] = skin
    model.maps["surface"][y0 : y0 + n, x0 : x0 + n, 1] = 0.30
    model.maps["surface"][y0 : y0 + n, x0 : x0 + n, 2] = 0
    if "ao" in model.maps:
        model.maps["ao"][y0 : y0 + n, x0 : x0 + n] = 1
    slope = np.gradient(gaussian_filter(0.5 * grain + lines, 0.8))
    normal = rows(np.stack([-0.35 * slope[1], 0.35 * slope[0], np.ones((n, n))], -1))
    model.maps["normal"][y0 : y0 + n, x0 : x0 + n] = (normal + 1) / 2
    across, up = 9, 13
    v, u = np.mgrid[0:up, 0:across]
    v, u = v.ravel() / (up - 1), u.ravel() / (across - 1)
    cell = np.arange((up - 1) * across).reshape(-1, across)[:, :-1].ravel()
    f = np.concatenate([np.stack([cell, cell + 1, cell + across], 1), np.stack([cell + 1, cell + across + 1, cell + across], 1)])
    uv = (corner + side * (0.03 + 0.94 * np.stack([u, v], 1)))[f]
    for sign in (1, -1):
        slit = 7 * np.cos(np.pi * (v - 0.5)) ** 2
        yaw = np.radians(slit + (48 - slit) * u) * sign
        rise = np.radians((26 - 52 * v) * np.sqrt(1 - (0.93 * u) ** 2) - 1)
        edge = 0.007 * np.exp(-((u / 0.10) ** 2))  # a thicker rim along the slit
        r = 0.601 + edge
        p = np.stack([r * np.cos(rise) * np.sin(yaw), 0.62 + r * np.sin(rise), r * np.cos(rise) * np.cos(yaw)], 1)
        model.add(p, f[:, ::-1] if sign > 0 else f, uv[:, ::-1] if sign > 0 else uv)


def golem(model):
    """The smooth clay gets the grain, the pits and the dull face of hewn stone."""
    even = lambda p, tint: np.ones(len(p))
    fur(model, even, lambda p: np.ones_like(p), length=0.006, shade=0.13, relief=0.75)
    p, _, at = model.texels()
    blot = stains(p, 0.09, 0.035)
    model.maps["colour"][at] *= np.exp(0.16 * blot[:, None] * (1.0, 0.95, 0.85))
    model.maps["surface"][at] = 0.25 + 0.75 * np.maximum(model.maps["surface"][at], 0.72)


def trolin(model):
    """Leathery pores, old dirt and blue and green dapples on the pale, knotted hide."""
    even = lambda p, tint: np.ones(len(p))
    fur(model, even, lambda p: np.ones_like(p), length=0.005, shade=0.14, relief=0.7)
    p, _, at = model.texels()
    dirt = np.clip(0.30 + 0.28 * stains(p, 0.10, 0.03), 0, 0.85)
    colour = model.maps["colour"][at] * (1 + dirt[:, None] * (np.array((0.52, 0.45, 0.36)) - 1))
    # The hide is dappled: slate blue on the body, mossy green from the thighs down.
    mark = np.clip(0.75 * stains(p * (1.0, 0.62, 1.0), 0.060, 0.022) + 0.05, 0, 1)
    face = np.clip((np.linalg.norm(p - (0.0, 1.50, 0.45), axis=1) - 0.10) / 0.12, 0, 1)
    club = np.clip((-0.53 - p[:, 0]) / 0.04, 0, 1) * np.clip((0.70 - p[:, 1]) / 0.04, 0, 1)
    legs = np.clip((0.70 + 0.12 * stains(p, 0.15, 0.05) - p[:, 1]) / 0.2, 0, 1)[:, None]
    light = colour.mean(1, keepdims=True)
    tint = light * ((1 - legs) * (0.50, 0.82, 1.36) + legs * (0.66, 1.08, 0.56))
    amount = (0.80 * mark * (0.35 + 0.65 * face) * (1 - club))[:, None]
    model.maps["colour"][at] = colour * (1 - amount) + tint * amount


def lord_order(model):
    """Woven cloth with a hem that has walked through the dungeon."""
    cloth = lambda p, tint: np.clip(4 * (tint.min(1) - 0.30), 0, 1)
    fur(model, cloth, lambda p: np.stack([0 * p[:, 0], 0 * p[:, 0] - 1, 0 * p[:, 0]], 1), length=0.10, shade=0.05, relief=0.35)
    p, _, at = model.texels()
    blot = stains(p, 0.07, 0.025)
    mud = np.clip((0.42 + 0.10 * blot - p[:, 1]) / 0.38, 0, 1) ** 1.3 * 0.75 + np.clip(0.05 * blot, 0, 0.2)
    model.maps["colour"][at] *= 1 + mud[:, None] * (np.array((0.42, 0.33, 0.24)) - 1)


def scorpion(model):
    """Fine pits and grime in the shell."""
    fur(model, lambda p, tint: np.ones(len(p)), lambda p: np.ones_like(p), length=0.004, shade=0.15, relief=0.55)


def mummy(model):
    """Threads in the bandages, and dry skin without gloss."""
    linen = lambda tint: np.clip(5 * (tint.max(1) - 0.30), 0, 1)
    around = lambda p: np.stack([-p[:, 2] + 1e-3, 0.12 * np.ones(len(p)), p[:, 0]], 1)
    fur(model, lambda p, tint: linen(tint), around, length=0.06, shade=0.06, relief=0.6)
    p, _, at = model.texels()
    skin = 1 - linen(model.maps["colour"][at])
    rough = model.maps["surface"][at]
    rough[:, 1] = np.maximum(rough[:, 1], 0.92 * skin)
    model.maps["surface"][at] = rough


def oitu(model):
    """Old bone: pores, and stains that gather low on the shell and the legs."""
    fur(model, lambda p, tint: np.clip(4 * tint.max(1) - 1, 0, 1), lambda p: np.ones_like(p), length=0.004, shade=0.12, relief=0.55)
    p, _, at = model.texels()
    pale = np.clip(4 * model.maps["colour"][at].max(1) - 1, 0, 1)
    dirt = pale * np.clip(0.22 + 0.30 * stains(p, 0.08, 0.025) + 0.25 * np.clip(1 - p[:, 1], 0, 1), 0, 0.85)
    model.maps["colour"][at] *= 1 + dirt[:, None] * (np.array((0.60, 0.46, 0.30)) - 1)


def wasp(model):
    """Hair on the thorax and a worn, pitted shell. The wings stay clean."""
    hub = np.array((0.0, 1.28, 0.02))

    def where(p, tint):
        body = np.linalg.norm(p - hub, axis=1) < 0.30
        return body * np.clip(3 - 9 * tint.max(1), 0, 1) * (np.abs(p[:, 0]) < 0.24)

    fur(model, where, lambda p: (p - hub) * (1, 1, 0.3) + (0, -0.15, -0.1), length=0.07, shade=0.32, relief=0.9)
    shell = lambda p, tint: (np.abs(p[:, 0]) < 0.20) * (p[:, 1] < 1.02) * 1.0
    fur(model, shell, lambda p: np.ones_like(p), length=0.004, shade=0.13, relief=0.5)


def ant_man(model):
    """Pits and stains in the shell, so that it reads as grown chitin and not as painted plate."""
    fur(model, lambda p, tint: np.clip(4 * tint.max(1), 0.2, 1), lambda p: np.ones_like(p), length=0.004, shade=0.17, relief=0.55)


def swamp_slime(model):
    """A stout column of slime with a flat crown. Dark, wet mouths open around the crown."""
    p = model.p
    r = np.hypot(p[:, 0], p[:, 2])
    y = p[:, 1].copy()
    arms = (r > 0.225) & (y < 1.40) & (y > 0.54)
    smooth(model, ~arms, 9)
    swell_relief(model, 5)
    r, y = np.hypot(p[:, 0], p[:, 2]), p[:, 1].copy()
    # the stem, thicker and slightly waisted, and under the crown wide enough to carry it
    stem = r * np.interp(y, [0, 0.12, 0.3, 0.55, 0.9, 1.1, 1.22, 1.34], [1.0, 1.12, 1.45, 1.65, 1.62, 1.75, 2.05, 2.4])
    under = np.interp(r, [0, 0.2, 0.5, 0.6], [0, 0.42, 0.5, 0.6])
    ease = np.clip((y - 1.28) / 0.08, 0, 1)
    grown = np.where(arms, r + 0.05, (1 - ease) * stem + ease * under)
    # the dome sinks to a flat top with upright sides
    top = np.clip((y - 1.43) / 0.05, 0, 1) * ~arms
    share = np.clip(r / 0.485, 0, 1)
    rings = np.arange(0, 0.52, 0.03)
    dome = np.array([y[~arms & (np.abs(r - ring) < 0.03)].max() for ring in rings])
    below = np.interp(r, rings, np.maximum.accumulate(dome[::-1])[::-1]) - y  # keeps the lining under the skin
    flat = 1.43 + 0.33 * (1 - share**6) - 0.8 * below
    p[:, 1] = y + top * (flat - y)
    size = np.maximum(r, 1e-6)
    p[:, [0, 2]] *= ((1 - top) * grown + top * np.minimum(r * 1.03, 0.49))[:, None] / size[:, None]
    mouths = [(np.sin(a), 1.575 + 0.02 * np.cos(3 * a), np.cos(a)) for a in 2 * np.pi * (np.arange(9) + 0.08) / 9]

    def mouth(q):
        """How far each point lies inside a mouth, from 0 at the lips to 1 in the middle."""
        near = np.full(len(q), 9.0)
        for x, h, z in mouths:
            side = q[:, 0] * z - q[:, 2] * x
            out = q[:, 0] * x + q[:, 2] * z
            near = np.minimum(near, np.where(out > 0.2, np.hypot(side / 0.078, (q[:, 1] - h) / 0.062), 9))
        return near

    deep = np.clip(1.15 - mouth(p), 0, 1)
    deep = deep * deep * (3 - 2 * deep)
    lips = np.exp(-(((mouth(p) - 1.25) / 0.25) ** 2))
    out = p[:, [0, 2]] / np.maximum(np.hypot(p[:, 0], p[:, 2]), 1e-6)[:, None]
    p[:, [0, 2]] += out * (0.020 * lips - 0.055 * deep)[:, None]
    q, _, at = model.texels()
    gap = mouth(q)
    colour = model.maps["colour"][at]
    colour *= (0.04 + 0.96 * np.clip((gap - 0.72) / 0.35, 0, 1))[:, None]
    colour *= 1 + 0.55 * np.exp(-(((gap - 1.22) / 0.14) ** 2))[:, None]
    model.maps["colour"][at] = colour
    rough = model.maps["surface"][at]
    rough[:, 1] = np.where(gap < 1, np.maximum(rough[:, 1], 0.9), rough[:, 1])
    model.maps["surface"][at] = rough


def water(model):
    smooth(model, np.ones(len(model.p)), 5)
    swell_relief(model, 4)


def rat(model):
    """Whiskers as thin as wire."""
    x, y, z = model.p.T
    chosen = (np.abs(x) > 0.075) & (y > 0.38) & (y < 0.86) & (z > 1.12)
    print("  whisker points", chosen.sum())
    slim(model, chosen, 0.8, 0.05)

    def where(p, tint):
        """Not on red scratches, ears, claws, tail, nose or in the mouth."""
        sandy = np.clip(1.6 - 2.2 * (tint[:, 0] / np.maximum(tint[:, 1], 0.02) - 1), 0, 1)
        nose = np.linalg.norm(p - (0.0, 0.68, 1.47), axis=1)
        return sandy * np.clip(nose / 0.10 - 0.8, 0, 1) * np.clip(p[:, 1] / 0.12 - 0.5, 0, 1) * (p[:, 2] > -0.95)

    def flow(p):
        legs = np.clip((0.55 - p[:, 1]) / 0.2, 0, 1)
        return np.stack([0 * legs, -0.45 - 0.7 * legs, -1 + 0.9 * legs], 1)

    fur(model, where, flow, length=0.07, shade=0.21, relief=0.8)


def giggler(model):
    """Arms with some flesh on them. The fur and the claws keep their size."""
    x, y, z = np.abs(model.p[:, 0]), model.p[:, 1], model.p[:, 2]
    arm = np.clip((x - 0.38) / 0.06, 0, 1) * np.clip((y - 0.52) / 0.12, 0, 1)
    arm *= y < np.interp(x, [0.36, 0.42, 0.5, 0.6], [1.30, 1.42, 1.36, 1.25])
    model.p += (0.017 * arm)[:, None] * normals(model.p, model.f)

    def where(p, tint):
        """The brown coat, but not the grin or the eyes."""
        brown = np.clip(6 * (tint[:, 0] / np.maximum(tint[:, 2], 0.02) - 1.25), 0, 1) * np.clip(4 - 6 * tint.max(1), 0, 1)
        return brown * (np.abs(p[:, 0]) < 0.48) * (p[:, 1] > 0.72) * (tint[:, 0] < 2.2 * tint[:, 1]) * np.clip(8 * (tint[:, 0] / np.maximum(tint[:, 1], 0.02) - 1.1), 0, 1)

    fur(model, where, lambda p: np.stack([0.5 * p[:, 0], 0 * p[:, 0] - 1, 0.5 * p[:, 2]], 1), length=0.09, shade=0.30, relief=0.9)


def rock_pile(model):
    """A sixth arm from a copy of the middle one, and the eye out where it can be seen."""
    path = spline([(0.08, 1.05, 0.22), (-0.08, 1.33, 0.44), (-0.19, 1.62, 0.55), (0.05, 1.77, 0.86)], 80)
    gap, near = cKDTree(path).query(model.p)
    inside = (gap < 0.13) & (near > 6)
    tint = model.sample("colour", model.uv.mean(1))
    flesh = (tint[:, 0] > 1.7 * tint[:, 1]) | (near[model.f] > 58).all(1)
    faces = inside[model.f].all(1) & flesh
    print("  arm faces", faces.sum())
    root = np.array((0.02, 1.16, 0.30))
    place = np.array((0.32, 0.965, 0.18))
    model.copy(faces, lambda p: (p - root) * (-0.92, 0.90, 0.96) @ turn((0, 1, 0), 14).T + place, mirrored=True)
    eye = np.array(EYE)
    gap = np.linalg.norm((model.p - eye) / (1.15, 1, 1.3), axis=1)
    ball = (gap < 0.05)[model.f].any(1)
    size = model.maps["colour"].shape[0]
    lit = Image.new("L", (size, size))
    for t in model.uv[ball] * size:
        ImageDraw.Draw(lit).polygon([tuple(v) for v in t], fill=255)
    lit = gaussian_filter(np.asarray(lit).astype(np.float32) / 255, 1.5)[..., None]
    model.maps["colour"] *= 1 + lit * (np.array((1.75, 1.35, 0.70)) - 1)
    grow = np.clip(1 - (gap - 0.055) / 0.09, 0, 1)
    grow = (grow * grow * (3 - 2 * grow))[:, None]
    model.p += grow * ((model.p - eye) * 1.0 + np.array((0.0, -0.012, 0.085)))
    # Four loose stones that close the opening at rest. They wait in a row far in front of the
    # heap, where the rig can tell them apart, and the poses carry them in (ROCK_LID).
    middle = model.middle()
    corner = model.p[model.f]
    out = rows(np.cross(corner[:, 1] - corner[:, 0], corner[:, 2] - corner[:, 0]))[:, 0]
    y0, z0 = 0.44, -0.23
    stone = (np.hypot((middle[:, 2] - z0) / 0.225, (middle[:, 1] - y0) / 0.265) < 1) & (middle[:, 0] > 0.3) & (out > 0.05)
    front = np.percentile(middle[stone, 0], 90)
    stone = stone & (middle[:, 0] > front - 0.22)
    print("  stone faces", stone.sum())
    faces = np.flatnonzero(stone)
    for i, (size, roll) in enumerate(((1.12, 10), (1.0, 200), (0.95, 100), (0.6, 45))):
        def carry(p):
            q = np.stack([z0 - p[:, 2], p[:, 1] - y0, np.maximum(p[:, 0] - front, -0.35)], 1)
            return size * q @ turn((0, 0, 1), roll).T + (0, 0.5, 3 + i)
        model.copy(faces, carry)


def ramp(x):
    x = np.clip(x, 0, 1)
    return x * x * (3 - 2 * x)


def screamer(model):
    """A stout trunk under the cap, as thick as the original's. The source had a thin, twisted one."""
    p = model.p
    x, z, y = p[:, 0], p[:, 2] + 0.07, p[:, 1]
    r = np.hypot(x, z)
    wide = np.interp(r, [0, 0.27, 0.70, 9], [0, 0.45, 0.72, 9]) / np.maximum(r, 1e-6)
    wide = 1 + (np.where(r < 0.70, wide, 1) - 1) * ramp((y - 0.10) / 0.35) * ramp((1.30 - y) / 0.2)
    p[:, 0], p[:, 2] = x * wide, z * wide - 0.07


def horse_head(model):
    """DM2: a larger head, held high, with a lighter face. It used to sink between the collars."""

    def head(p):
        return ramp((0.55 * (p[:, 1] - 1.55) + 0.83 * (p[:, 2] - 0.08) + 0.03) / 0.06) * (np.abs(p[:, 0]) < 0.13)

    w = head(model.p)[:, None]
    hinge = np.array((0, 1.52, 0.06))
    q, _, at = model.texels()
    colour = model.maps["colour"][at]
    hide = head(q) * np.clip(8 * (colour[:, 0] - 1.25 * colour[:, 2]), 0, 1) * np.clip(1 - 3 * (colour.min(1) - 0.35), 0, 1)
    model.maps["colour"][at] = colour * (1 + hide[:, None] * (np.array((0.75, 0.62, 0.50))))
    model.p += w * (1.22 * (model.p - hinge) @ turn((1, 0, 0), -17).T + hinge + (0, 0.035, 0.0) - model.p)
    short = lambda p, tint: head(p) * np.clip(8 * (tint[:, 0] - 1.2 * tint[:, 2]), 0, 1)
    fur(model, short, lambda p: np.stack([0 * p[:, 0], 0.7 + 0 * p[:, 0], -0.7 + 0 * p[:, 0]], 1), length=0.025, shade=0.12, relief=0.4)


def larva(model):
    """DM2: eyes that show under the brow, and a mouth that is more than a crease."""
    for x in (0.092, -0.110):
        eye = np.array((x, 1.575, 1.425))
        gap = np.linalg.norm(model.p - eye, axis=1)
        model.p += (0.022 * ramp(1 - gap / 0.045))[:, None] * np.array((0.45 * np.sign(x), 0.05, 0.9))
    p, _, at = model.texels()
    colour = model.maps["colour"][at]
    rough = model.maps["surface"][at]
    for x in (0.092, -0.110):
        front = (p[:, 2] > 1.38) & (np.abs(p[:, 0] - x) < 0.06)
        side, up = p[:, 0] - x - 0.006 * np.sign(x), p[:, 1] - 1.573
        ring = np.hypot(side, up * 1.25)
        ball = front * ramp((0.030 - ring) / 0.004)
        slit = ramp((0.007 - np.abs(side) - 0.10 * np.abs(up)) / 0.003)
        iris = np.array((0.95, 0.62, 0.06)) * (1 - 0.45 * ramp((ring - 0.012) / 0.016))[:, None]
        colour += ball[:, None] * (iris * (1 - 0.97 * slit)[:, None] - colour)
        rim = front * np.exp(-(((ring - 0.034) / 0.006) ** 2))
        colour *= 1 - 0.7 * rim[:, None]
        rough[:, 1] = np.where(ball > 0.5, 0.06, rough[:, 1])
    face = (p[:, 2] > 1.25) & (np.abs(p[:, 0]) < 0.19)
    line = p[:, 1] - 1.492 + 0.5 * p[:, 0] ** 2
    colour *= 1 - 0.85 * (face * np.exp(-((line / 0.007) ** 2)))[:, None]
    colour *= 1 + 0.35 * (face * np.exp(-(((np.abs(line) - 0.020) / 0.009) ** 2)))[:, None]
    model.maps["colour"][at], model.maps["surface"][at] = colour, rough
    fur(model, lambda p, tint: np.ones(len(p)), lambda p: np.ones_like(p), length=0.005, shade=0.12, relief=0.6)


def wraith(model):
    """DM2's hovering skeleton: embers in the eye sockets and a black shroud without bright specks."""
    p, _, at = model.texels()
    colour = model.maps["colour"][at]
    light, spread = colour.max(1), np.ptp(colour, axis=1)
    spine = (np.abs(p[:, 0]) < 0.08) & (p[:, 2] > -0.27) & (p[:, 1] > 0.58)
    low = (p[:, 1] < 0.88) & (p[:, 2] < -0.19) & ~spine
    speck = low & ((light > 0.36) | (spread > 0.14))
    colour[speck] = (0.13, 0.13, 0.14)
    cloth = low | ((spread < 0.09) & (light < 0.42) & (p[:, 2] < -0.05))
    colour[cloth] *= 0.55
    for x in (0.054, -0.054):
        gap = np.hypot(p[:, 0] - x, 1.15 * (p[:, 1] - 1.618))
        ember = ((p[:, 2] > -0.08) & (p[:, 2] < 0.09)) * ramp((0.017 - gap) / 0.008)
        colour += ember[:, None] * (np.array((1.0, 0.07, 0.02)) - colour)
    print("  specks", speck.sum())
    model.maps["colour"][at] = colour


def beaked_plant(model):
    """DM2: clearer greens, a lit rind and pale veins. It lives in the darkest caves."""
    p, _, at = model.texels()
    colour = model.maps["colour"][at]
    vein = np.exp(-((stains(p, 0.045, 0.018) / 0.16) ** 2))
    green = np.clip(6 * (colour[:, 1] - colour[:, 0]), 0, 1)
    colour = np.clip(colour, 0, 1) ** 0.72
    colour *= 1 + (green * (0.30 * vein + 0.10 * stains(p, 0.09, 0.03)))[:, None]
    model.maps["colour"][at] = colour
    fur(model, lambda p, tint: np.ones(len(p)), lambda p: np.ones_like(p), length=0.005, shade=0.10, relief=0.5)


def trident_mage(model):
    """DM2: worn weave, a redder lining and bright metal, so that the figure is not one dark mass."""
    p, _, at = model.texels()
    colour = model.maps["colour"][at]
    red = np.clip(6 * (colour[:, 0] - 1.35 * colour[:, 1]), 0, 1)[:, None]
    brass = (np.clip((np.abs(p[:, 0]) - 0.50) / 0.03, 0, 1))[:, None]
    wear = 1 + 0.16 * stains(p, 0.05, 0.02)[:, None]
    cloth = np.clip(colour, 0, 1) ** 0.74 * wear
    lining = np.clip(colour * (2.1, 0.9, 0.9), 0, 1)
    metal = np.clip(colour, 0, 1) ** 0.6 * (1.15, 0.95, 0.60)
    model.maps["colour"][at] = (cloth * (1 - red) + lining * red) * (1 - brass) + metal * brass
    rough = model.maps["surface"][at]
    rough[:, 1] = rough[:, 1] * (1 - brass[:, 0]) + 0.28 * brass[:, 0]
    model.maps["surface"][at] = rough
    fur(model, lambda p, tint: np.abs(p[:, 0]) < 0.48, lambda p: np.stack([0 * p[:, 0], 0 * p[:, 0] - 1, 0 * p[:, 0]], 1), length=0.09, shade=0.07, relief=0.4)


def bat(model):
    """DM2: a web of veins in the wings and short fur on the body."""
    p, _, at = model.texels()
    colour = model.maps["colour"][at]
    skin = np.clip(8 * (colour[:, 0] - 1.7 * colour[:, 1]), 0, 1) * np.clip((np.abs(p[:, 0]) - 0.30) / 0.1, 0, 1)
    branch = np.exp(-((stains(p, 0.13, 0.05) / 0.10) ** 2)) + 0.6 * np.exp(-((stains(p + 3.1, 0.05, 0.02) / 0.10) ** 2))
    model.maps["colour"][at] = colour * (1 - skin * 0.55 * np.clip(branch, 0, 1))[:, None] * (1 + 0.12 * skin * stains(p, 0.2, 0.08))[:, None]
    body = lambda p, tint: np.clip(1 - 8 * (tint[:, 0] - 1.7 * tint[:, 1]), 0, 1) * np.clip((0.42 - np.abs(p[:, 0])) / 0.08, 0.15, 1)
    fur(model, body, lambda p: np.stack([0 * p[:, 0], 0 * p[:, 0] - 0.7, 0 * p[:, 0] - 0.7], 1), length=0.05, shade=0.20, relief=0.7)


def ooze(model):
    """DM2: wet through and through, in a clearer purple."""
    swell_relief(model, 4)
    p, _, at = model.texels()
    colour = model.maps["colour"][at]
    purple = np.clip(6 * (colour[:, 2] - 1.08 * colour[:, 1]), 0, 1)[:, None]
    light = colour.mean(1, keepdims=True)
    colour = colour * (1 - purple) + purple * light * (1.10, 0.62, 1.55)
    model.maps["colour"][at] = colour * (1 + 0.10 * stains(p, 0.12, 0.05))[:, None]
    rough = model.maps["surface"][at]
    rough[:, 1] *= 0.35
    model.maps["surface"][at] = rough


def lion_man(model):
    """DM2: short fur on the smooth limbs and belly, longer in the mane."""
    away = lambda p: np.clip(np.linalg.norm(p - (0.0, 1.45, 0.45), axis=1) / 0.10 - 0.6, 0, 1)
    fur(model, lambda p, tint: away(p), lambda p: np.stack([0.25 * np.sign(p[:, 0]), 0 * p[:, 0] - 1, 0 * p[:, 0] - 0.2], 1), length=0.055, shade=0.12, relief=0.7)


def barbarian(model):
    """DM2: pores, body hair and dirt on the bare skin."""
    bare = lambda tint: np.clip(4 * (tint[:, 0] - 0.35), 0, 1)
    fur(model, lambda p, tint: bare(tint), lambda p: np.ones_like(p), length=0.005, shade=0.10, relief=0.6)
    hair = lambda p, tint: 0.7 * bare(tint) * np.clip(0.6 + 0.5 * stains(p, 0.12, 0.05), 0, 1) * (p[:, 1] < 1.38)
    fur(model, hair, lambda p: np.stack([0.3 * np.sign(p[:, 0]), 0 * p[:, 0] - 1, 0 * p[:, 0]], 1), length=0.03, shade=0.12, relief=0.3)
    p, _, at = model.texels()
    dirt = np.clip(0.14 + 0.09 * stains(p, 0.10, 0.035) + 0.4 * ramp((0.35 - p[:, 1]) / 0.35), 0, 0.7)
    model.maps["colour"][at] *= 1 + dirt[:, None] * (np.array((0.55, 0.44, 0.36)) - 1)


EYE = (0.055, 0.82, 0.40)
EDITS = {
    0: scorpion, 1: swamp_slime, 2: giggler, 3: wizard_eye, 4: rat, 5: ruster, 6: screamer, 7: rock_pile, 9: golem, 10: mummy, 13: couatl, 16: trolin,
    17: wasp, 20: water, 21: oitu, 22: demon, 25: lord_order, 44: hound, 56: ant_man,
    109: ooze, 113: beaked_plant, 114: barbarian, 128: bat, 129: larva, 131: trident_mage, 144: horse_head, 173: wraith, 182: lion_man,
}

if __name__ == "__main__":
    creature, source, out = int(sys.argv[1]), Path(sys.argv[2]), Path(sys.argv[3])
    model = Model(source)
    EDITS[creature](model)
    model.save(out)
    print(len(model.f), "triangles")
