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
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components
from scipy.spatial import cKDTree

from dm1_creature_dyes import dye as repaint, light, spread
from dm1_creature_rigs_dm2 import TUSK_MOUTHS, tusk_line, tusk_out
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

    def islands(self, chosen, least=40):
        """The connected groups among the chosen faces, as face numbers, joined across map seams."""
        _, spot = np.unique(np.round(self.p, 4), axis=0, return_inverse=True)
        g, n = spot.ravel()[self.f[chosen]], spot.max() + 1
        a, b = np.concatenate([g[:, 0], g[:, 1]]), np.concatenate([g[:, 1], g[:, 2]])
        group = connected_components(coo_matrix((np.ones(len(a)), (a, b)), (n, n)), directed=False)[1][g[:, 0]]
        faces = np.flatnonzero(chosen)
        return [faces[group == k] for k, count in zip(*np.unique(group, return_counts=True)) if count >= least]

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


def spline(points, count):
    from scipy.interpolate import CubicSpline

    points = np.asarray(points, float)
    s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(points, axis=0), axis=1))])
    return CubicSpline(s, points)(np.linspace(0, s[-1], count))


ELBOW = (0.60, 1.10, -0.08)
# Demon: smooth tentacles in place of the hands.
TENTACLE = [
    (0.795, 0.90, 0.085), (0.850, 0.81, 0.135), (0.885, 0.68, 0.165), (0.885, 0.54, 0.195), (0.865, 0.41, 0.27),
    (0.840, 0.335, 0.40), (0.815, 0.335, 0.55), (0.800, 0.43, 0.66), (0.795, 0.55, 0.66), (0.795, 0.59, 0.57),
]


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
    """Short coal-black fur, burning eyes, and a plain rear below the tail."""
    p, f = model.p, model.f
    edge = np.concatenate([f[:, [0, 1]], f[:, [1, 2]], f[:, [2, 0]]])
    edge = np.concatenate([edge, edge[:, ::-1]])
    loose = np.linalg.norm((p - (-0.04, 1.12, -0.74)) / (0.11, 0.24, 0.18), axis=1) < 1
    count = np.maximum(np.bincount(edge[:, 0], minlength=len(p)), 1)[:, None]
    for _ in range(300):
        mean = np.stack([np.bincount(edge[:, 0], p[edge[:, 1], k], len(p)) for k in range(3)], 1) / count
        p[loose] = mean[loose]

    def where(p, tint):
        nose = np.linalg.norm(p - (-0.13, 1.44, 1.85), axis=1)
        grey = np.clip(1 - 5 * (tint.max(1) - tint.min(1) - 0.05), 0, 1)
        return grey * np.clip(nose / 0.12 - 0.6, 0, 1) * np.clip(p[:, 1] / 0.10 - 0.3, 0.1, 1)

    def flow(p):
        legs = np.clip((0.95 - p[:, 1]) / 0.3, 0, 1)
        return np.stack([0 * legs, -0.35 - 0.8 * legs, -1 + 0.85 * legs], 1)

    fur(model, where, flow, shade=0.30, relief=0.6)
    p, _, at = model.texels()
    tint = model.maps["colour"][at]
    red = np.clip((tint[:, 0] - 1.35 * tint[:, 1:].max(1)) * 8, 0, 1)
    eye = red * (np.abs(p[:, 1] - 1.535) < 0.05) * (p[:, 2] > 1.45)
    tint = tint * np.where(red > 0.3, 1, 0.62)[:, None]
    model.maps["colour"][at] = tint * (1 - eye[:, None]) + eye[:, None] * np.array((1.0, 0.42, 0.06))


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
    """Clean marble gets the grain, the pits and the dirt of old, hewn stone."""
    even = lambda p, tint: np.ones(len(p))
    fur(model, even, lambda p: np.ones_like(p), length=0.006, shade=0.13, relief=0.6)
    p, _, at = model.texels()
    blot = stains(p, 0.11, 0.035) + 0.8 * stains(p * (1, 0.25, 1) + 3, 0.05, 0.02)
    low = np.clip(0.5 - p[:, 1], 0, 0.5)
    model.maps["colour"][at] *= np.exp((0.065 * blot - 0.3 * low)[:, None] * (0.95, 1.0, 1.1))
    model.maps["surface"][at] = 0.25 + 0.75 * np.maximum(model.maps["surface"][at], 0.72)


def lord_order(model):
    """Woven cloth with a hem that has walked through the dungeon."""
    cloth = lambda p, tint: np.clip(4 * (tint.min(1) - 0.30), 0, 1)
    fur(model, cloth, lambda p: np.stack([0 * p[:, 0], 0 * p[:, 0] - 1, 0 * p[:, 0]], 1), length=0.10, shade=0.05, relief=0.35)
    p, _, at = model.texels()
    blot = stains(p, 0.07, 0.025)
    mud = np.clip((0.42 + 0.10 * blot - p[:, 1]) / 0.38, 0, 1) ** 1.3 * 0.75 + np.clip(0.05 * blot, 0, 0.2)
    tint = model.maps["colour"][at] * (1 + mud[:, None] * (np.array((0.42, 0.33, 0.24)) - 1))
    # As in the original: a dark face in a steel helmet, blue shoulder pieces, and a red
    # tunic over black trousers where the cloak opens.
    light = tint.mean(1, keepdims=True)
    x, y, front = p[:, 0], p[:, 1], ramp((p[:, 2] - 0.10) / 0.03)
    helmet = ramp((y - 1.56) / 0.02)[:, None]
    face = (ramp((0.055 - np.abs(x - 0.015)) / 0.012) * ramp((1.672 - y) / 0.008) * ramp((y - 1.545) / 0.02) * ramp((p[:, 2] - 0.060) / 0.015))[:, None]
    hand = (ramp((tint[:, 0] - 1.25 * tint[:, 2] - 0.02) / 0.04) * (y > 0.98) * (y < 1.13) * (np.abs(x - 0.05) < 0.08) * front)[:, None]
    skin = np.maximum(face, hand)
    blue = (ramp((tint[:, 2] - tint[:, 0] - 0.015) / 0.02) * (y > 1.40) * (y < 1.56))[:, None]
    left, right = np.interp(y, (0, 0.75, 1.42), (0.004, 0.020, 0.034)), np.interp(y, (0, 1.0, 1.3, 1.45), (0.102, 0.100, 0.085, 0.060))
    gap = ramp((x - left) / 0.005) * ramp((right - x) / 0.005) * front * ramp((1.02 - y) / 0.02)
    gap = np.maximum(gap, 0.9 * front * ramp((0.030 - np.abs(x - 0.02)) / 0.006) * ramp((y - 1.50) / 0.005) * ramp((1.56 - y) / 0.01))[:, None] * (1 - hand)
    low = ramp((0.60 - y) / 0.03)[:, None]
    white = (1 - helmet) * (1 - blue) * (1 - skin)
    tint = tint * (1 - white) + white * light * np.array((0.94, 1.00, 1.10))
    tint = tint * (1 - helmet * (1 - face)) + helmet * (1 - face) * light * np.array((1.10, 1.25, 1.50))
    tint = tint * (1 - skin) + skin * (light + 0.02) * np.array((1.30, 0.70, 0.42))
    tint = tint * (1 - blue) + blue * (light + 0.05) * np.array((0.10, 0.22, 1.30))
    shade = light / 0.62
    tint = tint * (1 - gap) + gap * shade * ((1 - low) * np.array((0.20, 0.008, 0.012)) + low * np.array((0.012, 0.013, 0.018)))
    model.maps["colour"][at] = np.clip(tint, 0, 1)


def lord_chaos(model):
    """Larger, burning red eyes, and a cloak that turns black at the sides and the back, as in the original."""
    p, _, at = model.texels()
    tint = model.maps["colour"][at]
    out = np.abs(p[:, 0] - 0.007)
    eye = np.hypot((out - 0.049) / 0.021, (p[:, 1] - 1.632 - 0.30 * (out - 0.049)) / 0.0095)
    eye = (ramp((1.15 - eye) / 0.3) * (p[:, 2] > 0.2))[:, None]
    dark = 1 - 0.88 * ramp((0.20 - p[:, 2] - 0.25 * ramp((0.9 - p[:, 1]) / 0.9) * 0.5) / 0.14) * ramp((1.60 - p[:, 1]) / 0.1)
    model.maps["colour"][at] = tint * dark[:, None] * (1 - eye) + eye * np.array((1.0, 0.09, 0.02))


def grey_lord(model):
    """A gray robe with golden braid, a darker face and whiter hair, as in the original."""
    p, _, at = model.texels()
    tint = model.maps["colour"][at]
    light = tint.mean(1, keepdims=True)
    lead = tint[:, 0] - tint[:, 2]
    x, y = p[:, 0], p[:, 1]
    head = ramp((y - 1.50) / 0.02) * (np.abs(x - 0.02) < 0.17)
    belt = (y > 1.07) * (y < 1.20) * (np.abs(x - 0.02) < 0.2) + (x > 0.06) * (x < 0.15) * (y > 0.60) * (y < 1.1) * (light[:, 0] < 0.34) * (p[:, 2] > 0)
    belt = np.clip(belt, 0, 1)
    skin = ramp((lead - 0.10) / 0.06) * np.clip(head + ramp((np.abs(x) - 0.42) / 0.02) * (y > 1.0), 0, 1)
    gold = ramp((lead - 0.045) / 0.04) * (1 - head) * (1 - belt) * (np.abs(x) < 0.22) * (p[:, 2] > 0) * (y > 0.12)
    pale = ramp((light[:, 0] - 0.45) / 0.10) * (1 - skin) * (1 - gold) * (1 - belt)
    cloth = (1 - skin) * (1 - gold) * (1 - pale) * (1 - belt) * (1 - head)
    for share, to in ((cloth, light * (1.05, 1.16, 1.42) + 0.015), (gold, (light + 0.05) * (1.50, 0.92, 0.15)), (pale, light * (1.10, 1.16, 1.28)), (skin, light * (1.25, 0.70, 0.42))):
        tint = tint * (1 - share[:, None]) + share[:, None] * to
    model.maps["colour"][at] = np.clip(tint, 0, 1)


def swamp_slime(model):
    """Let the ragged hem spread over the floor instead of hanging above it."""
    model.p[:, 1] = np.interp(model.p[:, 1], (0, 0.06, 0.25, 2), (0, 0.022, 0.25, 2))


def scorpion(model):
    """A fourth pair of legs, copied from the front one. The source left only stubs there. The
    old front pair turns outward to make room."""
    m = model.middle()
    legs = model.islands((np.abs(m[:, 0]) > 0.42) & (m[:, 2] < 0.95))
    gone = np.zeros(len(model.f), bool)
    for faces in legs:
        q = model.p[np.unique(model.f[faces])]
        if np.abs(q[:, 0]).max() < 1.1 or not 0.1 < q[:, 2].min() < 0.3:
            continue
        side = np.sign(q[0, 0])
        hip = np.array((0.40 * side, 0.47, 0.24))
        swing = lambda degrees, on: lambda p: (p - hip) @ turn((0, 1, 0), side * degrees).T + hip + (0, 0, on)
        model.copy(faces, swing(5.7, 0.26))
        model.copy(faces, swing(21.7, 0))
        gone[faces] = True
    gone = np.concatenate([gone, np.zeros(len(model.f) - len(gone), bool)])
    print("  leg faces", gone.sum())
    model.drop(gone)


def mummy(model):
    """Threads in the bandages, dust in patches and grimy feet."""
    around = lambda p: np.stack([-p[:, 2] + 1e-3, 0.12 * np.ones(len(p)), p[:, 0]], 1)
    fur(model, lambda p, tint: np.clip(5 * (tint.max(1) - 0.30), 0, 1), around, length=0.06, shade=0.06, relief=0.6)
    p, _, at = model.texels()
    low = np.clip(0.6 - p[:, 1], 0, 0.6)
    model.maps["colour"][at] *= np.exp((0.16 * stains(p, 0.13, 0.04) - 0.3 * low)[:, None] * (0.75, 1.0, 1.3))


def oitu(model):
    """Old bone: pores, and stains that gather low on the shell and the legs."""
    fur(model, lambda p, tint: np.clip(4 * tint.max(1) - 1, 0, 1), lambda p: np.ones_like(p), length=0.004, shade=0.12, relief=0.55)
    p, _, at = model.texels()
    pale = np.clip(4 * model.maps["colour"][at].max(1) - 1, 0, 1)
    dirt = pale * np.clip(0.05 + 0.25 * stains(p, 0.08, 0.025) + 0.25 * np.clip(1 - p[:, 1], 0, 1), 0, 0.85)
    tint = model.maps["colour"][at] * (1 + dirt[:, None] * (np.array((0.60, 0.46, 0.30)) - 1))
    # Green claws, as in the original.
    claw = (ramp((0.46 - p[:, 1]) / 0.03) * ramp((0.34 - light(tint)) / 0.10))[:, None]
    model.maps["colour"][at] = tint * (1 - claw) + claw * (light(tint)[:, None] + 0.04) * np.array((0.30, 1.50, 0.22))


def wasp(model):
    """Six matching legs and even wings. The source has three legs on its left, one of them
    under the chin, and two short ones on its right."""
    m = model.middle()
    thorax = (((m - (0, 1.27, 0.03)) / (0.17, 0.20, 0.24)) ** 2).sum(1) < 1
    parts = model.islands(~thorax & (m[:, 2] > -0.10))
    at = lambda faces: model.p[np.unique(model.f[faces])]
    find = lambda test: next(faces for faces in parts if test(at(faces)))
    chin = find(lambda q: len(q) < 900 and q[:, 2].min() > 0.18 and q[:, 1].max() < 1.2)
    middle = find(lambda q: q[:, 0].max() < -0.1 and 0.75 < q[:, 1].min() < 0.9 and q[:, 1].max() < 1.3)
    short = find(lambda q: q[:, 0].max() < 0 and q[:, 1].min() < 0.65)
    hind = find(lambda q: q[:, 0].min() > 0 and q[:, 1].min() < 0.25)
    spare = find(lambda q: q[:, 0].min() > 0 and 0.35 < q[:, 1].min() < 0.5)
    wing = find(lambda q: q[:, 0].min() > 0 and q[:, 1].max() > 1.6)
    high = find(lambda q: q[:, 0].max() < 0 and q[:, 1].max() > 1.6)
    flip = np.array((-1, 1, 1))
    root = np.array((0.0, 1.18, 0.22))
    front = lambda p: (p - root) @ turn((0, 0, 1), 14).T + root + (0.11, 0.02, -0.02)
    hip = np.array((0.05, 1.07, 0.05))
    back = lambda p: (p - hip) @ turn((1, 0, 0), 28).T + hip + (0, 0.02, -0.02)
    model.copy(chin, front)
    model.copy(chin, lambda p: front(p) * flip, True)
    model.copy(middle, lambda p: p * flip, True)
    model.copy(hind, back)
    model.copy(hind, lambda p: back(p) * flip, True)
    model.copy(wing, lambda p: p * flip, True)
    gone = np.zeros(len(model.f), bool)
    gone[np.concatenate([chin, short, hind, spare, high])] = True
    model.drop(gone)


def ant_man(model):
    """Pits and stains in the shell, so that it reads as grown chitin and not as painted plate.
    CSB paints it dark blue, with bright red eyes, white mandibles and a brown club."""
    fur(model, lambda p, tint: np.clip(4 * tint.max(1), 0.2, 1), lambda p: np.ones_like(p), length=0.004, shade=0.17, relief=0.55)
    p, _, at = model.texels()
    tint = model.maps["colour"][at]
    x, y, z = p.T
    eye = ramp((0.085 - np.hypot(y - 1.655, z)) / 0.01) * ramp((np.abs(x - 0.05) - 0.055) / 0.01) * (np.abs(x - 0.05) < 0.16) * ramp((tint[:, 0] - 1.9 * tint[:, 1]) / 0.02)
    club = ramp((z - 0.05) / 0.02) * (x < -0.25) * ((y > 1.11) | (y < 0.93)).astype(float)
    tusk = ramp((light(tint) - 0.48) / 0.08) * (y > 1.36) * (y < 1.62) * (np.abs(x - 0.05) < 0.10) * (z > 0)
    # Worn edges stay pale and old stains dark, or the shell looks like plastic.
    tint = repaint(tint * (0.45 + 1.3 * light(tint))[:, None], (7, 17, 70), 0.86 * (1 - eye) * (1 - club) * (1 - tusk) * ramp((light(tint) - 0.05) / 0.05))
    tint = repaint(tint, (40, 27, 14), 0.60 * club, float(np.median(light(tint[club > 0.5]))))
    eye = eye[:, None]
    model.maps["colour"][at] = tint * (1 - eye) + eye * np.clip(tint[:, :1] * 1.9 + 0.15, 0, 1) * np.array((1.0, 0.05, 0.02))


def viper_demon(model):
    """Brown hide and scales, and a red belly. The star and the plate stay."""
    p, _, at = model.texels()
    tint = model.maps["colour"][at]
    lead = tint[:, 0] - tint[:, 1]
    belly = ramp((lead - 0.12) / 0.10) * (p[:, 1] < 1.06) * (p[:, 1] > 0.17)
    hide = ramp((lead - 0.02) / 0.03) * (1 - belly) * ((p[:, 1] < 1.20) | (np.abs(p[:, 0]) > 0.12) | (p[:, 1] > 1.40))
    tint = repaint(tint, (72, 36, 10), 0.72 * hide * (1 - ramp((light(tint) - 0.50) / 0.1)))
    model.maps["colour"][at] = repaint(tint, (150, 12, 4), 0.80 * belly, 0.40)


def water(model):
    smooth(model, np.ones(len(model.p)), 5)
    swell_relief(model, 4)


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
    """Moss green, not lime, with a stouter trunk under the cap."""
    p = model.p
    x, z, y = p[:, 0], p[:, 2], p[:, 1]
    r = np.hypot(x, z)
    wide = np.where(r < 0.42, np.interp(r, [0, 0.24, 0.42], [0, 0.31, 0.42]) / np.maximum(r, 1e-6), 1)
    wide = 1 + (wide - 1) * ramp((y - 0.22) / 0.3) * ramp((1.10 - y) / 0.15)
    p[:, 0], p[:, 2] = x * wide, z * wide
    c = model.maps["colour"]
    p, _, at = model.texels()
    c[at] = c[at] * (1 - np.clip(0.18 + 0.28 * stains(p, 0.10, 0.03), 0, 0.5))[:, None]
    lime = np.clip((c[..., 1:2] - 1.08 * c[..., :1]) * 12, 0, 1)
    moss = c.mean(-1, keepdims=True) * np.array((0.72, 1.02, 0.46))
    model.maps["colour"] = (c * (1 - lime) + lime * (0.35 * c * (0.85, 0.9, 1.0) + 0.65 * moss)).astype(c.dtype)


def csb_vexirk(model):
    """CSB draws its Vexirk anew: gray, with a yellow cord, and red eyes."""
    vexirk(model, cloth=(1.20, 1.46, 2.10), cord=(1.0, 0.80, 0.06), iris=(1.0, 0.10, 0.03), skin=(0.30, 0.30, 0.33))


def vexirk(model, cloth=(1.62, 0.84, 0.14), cord=None, iris=(0.10, 0.22, 1.0), skin=(0.70, 0.60, 0.20)):
    """An orange-brown habit without a cord, olive hands, and two blue eyes in a dark hood held upright."""
    p, _, at = model.texels()
    tint = model.maps["colour"][at]
    light = tint.mean(1, keepdims=True)
    out = np.abs(p[:, 0])
    belt = ramp((0.024 - np.abs(p[:, 1] - 1.092)) / 0.006) * (out < 0.24)
    end = ramp((light[:, 0] - 0.19) / 0.04) * (np.abs(p[:, 0] - 0.035) < 0.045) * (p[:, 1] > 0.55) * (p[:, 1] < 1.1) * (p[:, 2] > 0.1)
    cloth = (light + 0.03) * np.array(cloth)
    hand = (ramp((out - 0.40) / 0.02) * ramp((p[:, 1] - 0.74) / 0.02) * ramp((1.02 - p[:, 1]) / 0.02) * ramp((light[:, 0] - 0.20) / 0.08))[:, None]
    tint = cloth * (1 - hand) + hand * light * np.array(skin)
    if cord:
        belt = np.maximum(belt, end)[:, None]
        tint = tint * (1 - belt) + belt * np.clip(light * 2.2, 0, 1) * np.array(cord)
    face = np.linalg.norm((p - (0, 1.53, 0.33)) / (0.095, 0.14, 0.115), axis=1)
    dark = ramp((face - 0.92) / 0.12)[:, None]
    tint = tint * (0.06 + 0.94 * dark) + (1 - dark) * 0.16 * light * np.array((0.7, 0.8, 1.2))
    eye = np.hypot((out - 0.037) / 0.019, (p[:, 1] - 1.561 - 0.25 * (out - 0.037)) / 0.010)
    eye = (ramp((1.15 - eye) / 0.3) * (p[:, 2] > 0.34) * (p[:, 2] < 0.43))[:, None]
    model.maps["colour"][at] = np.clip(tint * (1 - eye) + eye * np.array(iris), 0, 1)
    # It used to stoop so far that the hood hid behind the shoulders.
    q = model.p
    root = np.array((0, 1.42, 0.10))
    hood = ramp((0.50 * (q[:, 1] - 1.42) + 0.87 * (q[:, 2] - 0.08) - 0.01) / 0.20)
    hood = (hood * ramp((0.27 - np.abs(q[:, 0])) / 0.13) * ramp((q[:, 1] - 1.10) / 0.10))[:, None]
    q += hood * ((q - root) * (1.34, 1.36, 1.18) @ turn((1, 0, 0), -27).T + root + (0, 0.05, -0.12) - q)


def giggler(model):
    """Blue arms and green legs on a rust-brown body, as in the original."""
    p, _, at = model.texels()
    tint = model.maps["colour"][at]
    out = np.abs(p[:, 0])
    arm = ramp((out - np.interp(p[:, 1], [0.2, 0.6, 1.0, 1.35, 1.5], [0.42, 0.40, 0.34, 0.24, 0.28])) / 0.05) * (p[:, 1] > 0.15)
    leg = ramp((0.86 - p[:, 1]) / 0.12) * (1 - arm)
    share = 0.74 * (1 - ramp((spread(tint) - 0.40) / 0.1))
    tint = repaint(tint, (104, 50, 20), 0.6 * (1 - arm) * (1 - leg) * share / 0.74)
    tint = repaint(tint, (18, 40, 124), arm * share)
    model.maps["colour"][at] = repaint(tint, (26, 78, 20), leg * share)


def trolin(model):
    """Dark blue hide with green patches from the hips down. The club stays wooden."""
    p, _, at = model.texels()
    tint = model.maps["colour"][at]
    patch = ramp((stains(p, 0.07, 0.025) - 0.25) / 0.3) * ramp((1.05 - p[:, 1]) / 0.25) * (np.abs(p[:, 0]) < 0.52)
    club = (p[:, 0] < -0.5) * (p[:, 1] < 0.62) + (p[:, 2] < -0.30) * (p[:, 1] < 1.0)
    hide = 0.92 * (1 - ramp((light(tint) - 0.80) / 0.12)) * ~club
    tint = repaint(tint, (10, 16, 84), hide * (1 - patch))
    model.maps["colour"][at] = repaint(tint, (15, 48, 13), hide * patch)


def muncher(model):
    """Larger mouths at the ends of the arms, and red skin with dark blotches."""
    p = model.p
    grow = 0.60 * ramp((1.26 - p[:, 1]) / 0.16) * (np.abs(p[:, 0]) > 0.40) * (p[:, 2] > 0.0)
    for s in (1, -1):
        wrist = np.array((0.65 * s, 1.20, 0.31))
        side = s * p[:, 0] > 0
        p[side] += (grow[side, None] * (p[side] - wrist))
    q, _, at = model.texels()
    tint = model.maps["colour"][at]
    light = tint.mean(1)
    pale = ramp((light - 0.40) / 0.1) * ramp((0.20 - (tint[:, 0] - tint[:, 2])) / 0.05)
    amber = ramp((tint[:, 1] - tint[:, 2] - 0.12) / 0.06)
    keep = np.maximum(pale, amber)[:, None]
    blotch = np.clip(0.75 + 0.35 * stains(q, 0.12, 0.04), 0.35, 1.1)[:, None]
    skin = (0.35 * tint + 0.65 * light[:, None]) * np.array((1.40, 0.56, 0.46)) * blotch
    model.maps["colour"][at] = np.clip(tint * keep + skin * (1 - keep), 0, 1)


def horse_head(model):
    """DM2: a larger head, held high, with a lighter face. It used to sink between the collars."""

    def head(p):
        return ramp((0.55 * (p[:, 1] - 1.55) + 0.83 * (p[:, 2] - 0.08) + 0.03) / 0.06) * (np.abs(p[:, 0]) < 0.13)

    # DM2 draws the horns on the shoulders and the knot of hair twice as large.
    for side in (-1, 1):
        horn = (np.hypot(side * model.p[:, 0] - 0.305, 0.6 * (model.p[:, 1] - 1.50)) < 0.05) & (model.p[:, 1] > 1.462)
        root = np.array((side * 0.300, 1.455, model.p[horn, 2].mean()))
        model.p[horn] = root + (model.p[horn] - root) * (2.0, 2.3, 2.0)
    knot = ramp((model.p[:, 1] - 1.735) / 0.03)[:, None]
    root = np.array((0, 1.735, model.p[model.p[:, 1] > 1.76, 2].mean()))
    model.p += knot * ((model.p - root) * (0.7, 0.6, 0.7))
    w = head(model.p)[:, None]
    hinge = np.array((0, 1.52, 0.06))
    q, _, at = model.texels()
    colour = model.maps["colour"][at]
    hide = head(q) * np.clip(8 * (colour[:, 0] - 1.25 * colour[:, 2]), 0, 1) * np.clip(1 - 3 * (colour.min(1) - 0.35), 0, 1)
    model.maps["colour"][at] = colour * (1 + hide[:, None] * (np.array((0.75, 0.62, 0.50))))
    model.p += w * (1.22 * (model.p - hinge) @ turn((1, 0, 0), -17).T + hinge + (0, 0.035, 0.0) - model.p)
    short = lambda p, tint: head(p) * np.clip(8 * (tint[:, 0] - 1.2 * tint[:, 2]), 0, 1)
    fur(model, short, lambda p: np.stack([0 * p[:, 0], 0.7 + 0 * p[:, 0], -0.7 + 0 * p[:, 0]], 1), length=0.025, shade=0.12, relief=0.4)
    # The hair was black in front and white behind. DM2 has it black, with a pale band around the knot.
    q, _, at = model.texels()
    colour = model.maps["colour"][at]
    grey = np.clip(1.6 - 9 * (colour.max(1) - colour.min(1)), 0, 1)
    hair = grey * ramp((q[:, 1] - 1.592) / 0.012) * (q[:, 2] < 0.26) * (1 - ramp((q[:, 1] - 1.832) / 0.006) * ramp((1.878 - q[:, 1]) / 0.006))
    dark = np.clip(0.030 + 0.16 * colour.mean(1)[:, None] * (1.0, 0.95, 0.95), 0, 1)
    model.maps["colour"][at] = colour + hair[:, None] * (dark - colour)


def slime_devil(model):
    """Amber eyes that show under the brow. They were two red specks in deep shadow."""
    eyes = ((-0.080, 1.506), (0.062, 1.488))
    near = lambda p, x, y: ramp(1.6 - np.hypot((p[:, 0] - x) / 0.034, (p[:, 1] - y) / 0.022)) * (p[:, 2] > 0.36)
    for x, y in eyes:
        model.p[:, 2] += 0.022 * near(model.p, x, y)
    p, _, at = model.texels()
    colour, rough = model.maps["colour"][at], model.maps["surface"][at]
    for x, y in eyes:
        side, up = p[:, 0] - x, p[:, 1] - y
        ring = np.hypot(side / 0.030, up / 0.015)
        ball = (p[:, 2] > 0.36) * ramp((1 - ring) / 0.2)
        slit = ramp((0.005 - np.abs(side)) / 0.002)
        iris = np.array((1.0, 0.60, 0.07)) * (1 - 0.4 * ramp(ring))[:, None] * (1 - 0.95 * slit)[:, None]
        colour += ball[:, None] * (iris - colour)
        rough[:, 1] = np.where(ball > 0.5, 0.08, rough[:, 1])
    model.maps["colour"][at], model.maps["surface"][at] = colour, rough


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
    """DM2: worn weave, a redder lining, yellow metal and a hem that shines yellow, so that the figure is not one dark mass."""
    p, _, at = model.texels()
    colour = model.maps["colour"][at]
    red = np.clip(6 * (colour[:, 0] - 1.35 * colour[:, 1]), 0, 1)[:, None]
    brass = (np.clip((np.abs(p[:, 0]) - 0.50) / 0.03, 0, 1))[:, None]
    wear = 1 + 0.16 * stains(p, 0.05, 0.02)[:, None]
    cloth = np.clip(colour, 0, 1) ** 0.74 * wear
    lining = np.clip(colour * (2.1, 0.9, 0.9), 0, 1)
    metal = np.clip(colour.mean(1)[:, None], 0, 1) ** 0.6 * (1.25, 1.12, 0.20)
    model.maps["colour"][at] = (cloth * (1 - red) + lining * red) * (1 - brass) + metal * brass
    hem = np.clip((0.26 - p[:, 1] + 0.07 * stains(p, 0.03, 0.015)) / 0.08, 0, 1)[:, None]
    model.maps["colour"][at] = model.maps["colour"][at] * (1 - hem) + np.array((0.80, 0.70, 0.10)) * hem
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
    """DM2: wet through and through, a clear purple above and gray mud below."""
    swell_relief(model, 4)
    p, _, at = model.texels()
    colour = model.maps["colour"][at]
    purple = np.clip(6 * (colour[:, 2] - 1.08 * colour[:, 1]), 0, 1)[:, None]
    light = colour.mean(1, keepdims=True)
    eyes = np.clip(6 * (colour[:, 0] - 1.7 * colour[:, 2] - 0.10), 0, 1)[:, None]
    colour = colour * (1 - purple) + purple * light * (1.10, 0.62, 1.55)
    mud = np.clip((0.86 - p[:, 1] + 0.14 * stains(p, 0.25, 0.10)) / 0.22, 0, 1)[:, None] * (1 - eyes)
    colour = colour * (1 - mud) + mud * light * (1.28, 1.36, 1.18)
    colour = colour * (1 - eyes) + eyes * np.clip(light * (3.6, 1.75, 0.10), 0, (1.0, 0.62, 0.06))
    model.maps["colour"][at] = colour * (1 + 0.10 * stains(p, 0.12, 0.05))[:, None]
    rough = model.maps["surface"][at]
    rough[:, 1] *= 0.35
    model.maps["surface"][at] = rough


def dragoth(model):
    """DM2: blue skin, a blood-red harness, gold on belt, wrists and horns, and red eyes."""
    p, _, at = model.texels()
    colour = model.maps["colour"][at]
    light = colour.mean(1, keepdims=True)
    r, g, b = colour.T
    skin = np.clip(14 * (b / np.maximum(r, 0.02) - 1.05), 0, 1) * np.clip(9 * (light[:, 0] - 0.05), 0, 1)
    red = np.clip(8 * (r / np.maximum(g, 0.02) - 1.18), 0, 1)
    x = np.abs(p[:, 0])
    # The face is grey in places, but all of it is skin.
    horns = (x > 0.072) & (x < 0.24) & (p[:, 1] > 1.66)
    head = ~horns & (x < 0.115) & (p[:, 1] > 1.49) & (p[:, 2] > 0.05) & (light[:, 0] < 0.55)
    skin, red = np.maximum(skin * ~horns, 0.9 * head), red * ~head
    pale = np.clip(6 * (light[:, 0] - 0.42), 0, 1) * (1 - red) * (1 - skin)
    wrists = (x > 0.40) & (p[:, 1] > 0.80) & (p[:, 1] < 1.16)
    belt = (x < 0.22) & (p[:, 1] > 0.90) & (p[:, 1] < 1.10)
    horns = horns | ((x > 0.10) & (x < 0.24) & (p[:, 1] > 1.60))
    tips = ramp((p[:, 1] - 1.70) / 0.08)
    horns = horns * (1 - 0.85 * tips)

    def dye(share, tint):
        colour[:] = colour * (1 - share[:, None]) + share[:, None] * np.clip(light * tint, 0, 1)

    dye(0.9 * skin, (0.40, 0.80, 1.50))
    dye(0.9 * red, (1.75, 0.20, 0.17))
    dye(pale * np.maximum(wrists, np.maximum(belt, horns)), (1.12, 0.74, 0.27))
    dye(pale * (1 - np.maximum(wrists, np.maximum(belt, horns))), (0.98, 1.02, 1.10))
    for side in (-1, 1):
        d = np.linalg.norm((p - (side * EYES[0], EYES[1], EYES[2])) / (1.2, 0.6, 3.0), axis=1)
        share = np.clip((0.014 - d) / 0.004, 0, 1)[:, None]
        colour[:] = colour * (1 - share) + share * (1.0, 0.13, 0.02)
    model.maps["colour"][at] = colour
    fur(model, lambda q, tint: 0.6 * skin, lambda q: np.ones_like(q), length=0.005, shade=0.07, relief=0.5)


def axe_warrior(model):
    """DM2: the axes show their broad side to the party and are larger. They hung edge on, like two knives."""
    for side in (-1, 1):
        fist, tip = np.array((side * 0.612, 0.72, 0.055)), np.array((side * 0.715, 0.46, 0.190))
        shaft = unit(tip - fist)
        p = model.p
        along = (p - fist) @ shaft
        aside = np.linalg.norm(p - fist - along[:, None] * shaft, axis=1)
        here = (side * p[:, 0] > 0.50) & (p[:, 1] > 0.27) & (p[:, 1] < 0.74)
        w = (here * np.maximum(ramp((along - 0.03) / 0.05), ramp((aside - 0.09) / 0.02) * (p[:, 2] > 0.12)))[:, None]
        moved = (p - fist) @ (turn((0, 0, 1), side * 20) @ turn(shaft, side * -62)).T
        model.p = p + w * (1.28 * moved + fist - p)


def lion_man(model):
    """DM2: yellow skin under a brown mane and kilt, with short fur on the smooth limbs and a bare chest."""
    p, _, at = model.texels()
    colour = model.maps["colour"][at]
    hair = np.clip((0.44 - colour @ (0.3, 0.5, 0.2)) / 0.14, 0, 1) * ((np.abs(p[:, 0]) < 0.5) & (p[:, 1] > 0.3))
    hair = (hair * (1 - ((np.abs(p[:, 0]) < 0.10) & (p[:, 2] > 0.33))))
    chest = ramp((1.30 - p[:, 1]) / 0.08) * ramp((p[:, 1] - 0.86) / 0.06) * ramp((p[:, 2] + 0.05) / 0.05) * hair
    light = np.clip((colour @ (0.3, 0.5, 0.2)) / 0.20, 0.55, 1.45)[:, None]
    colour = colour * (1 - chest[:, None]) + chest[:, None] * np.array((0.50, 0.44, 0.38)) * light
    hair = (hair * (1 - chest))[:, None]
    model.maps["colour"][at] = np.clip(colour * ((1.10, 0.96, 0.50) * (1 - hair) + np.array((1.25, 0.66, 0.50)) * hair), 0, 1)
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


def tusk_plant(model):
    """DM2: thick white tusks that close over the mouths like petals, in place of the thin curved ones."""
    middle = model.middle()
    tint = model.sample("colour", model.uv.mean(1))
    thin = (tint.min(1) > 0.33) & (middle[:, 1] > 1.0) & (middle[:, 2] > 0.25)
    thin |= (middle[:, 1] > 1.0) & (middle[:, 2] > 0.54)
    model.drop(thin)
    p, _, at = model.texels()
    colour = model.maps["colour"][at]
    light = colour.mean(1, keepdims=True)
    near_mouth = np.min([np.linalg.norm(p - m, axis=1) for m in TUSK_MOUTHS.values()], 0)
    gold = np.clip((0.52 - near_mouth) / 0.20, 0, 1)[:, None]
    stalk = np.clip((p[:, 1] - 0.22) / 0.15, 0, 1)[:, None]
    bark = light * ((1.70, 0.85, 0.42) * (1 - gold) + gold * np.array((1.9, 1.35, 0.48)))
    moss = np.clip(5 * (stains(p, 0.07, 0.03)[:, None] - 0.30), 0, 1) * (1 - gold)
    bark = bark * (1 - 0.75 * moss) + 0.75 * moss * light * (0.45, 1.25, 0.28)
    model.maps["colour"][at] = np.clip(colour * (1 - 0.85 * stalk) + 0.85 * stalk * bark, 0, 1)
    left, top, right, bottom = model.free_patch(1.0)
    size = model.maps["colour"].shape[0]
    v, u = np.mgrid[0 : bottom - top, 0 : right - left]
    u, v = u / (right - left), v / (bottom - top)
    rng = np.random.default_rng(56)
    grain = gaussian_filter(rng.normal(size=u.shape), (18, 1.2), mode="wrap")
    grain /= np.abs(grain).max()
    worn = gaussian_filter(rng.normal(size=u.shape), 9, mode="wrap")
    worn /= np.abs(worn).max()
    shade = (0.90 + 0.10 * grain + 0.10 * worn - 0.45 * np.clip(1 - v / 0.10, 0, 1) - 0.10 * np.clip((v - 0.85) / 0.15, 0, 1))[..., None]
    at = (slice(top, bottom), slice(left, right))
    model.maps["colour"][at] = np.clip(shade * (0.77, 0.89, 1.0), 0, 1)
    model.maps["ao"][at] = np.clip(0.55 + 4 * v, 0, 1)[..., None]
    surface = np.zeros((*u.shape, 3), np.float32)
    surface[..., 1] = 0.52 + 0.12 * worn
    model.maps["surface"][at] = surface
    model.maps["normal"][at] = np.stack([0.5 + 0.10 * grain, 0.5 + 0 * u, 0.98 + 0 * u], -1)
    around, count = 14, 22
    for side in TUSK_MOUTHS:
        for k in range(4):
            line, girth = tusk_line(side, k, count)
            ahead = rows(np.gradient(line, axis=0))
            aside = np.cross((0.0, 0.0, 1.0), tusk_out(k))
            up = rows(np.cross(aside, ahead))
            a = np.linspace(0, 2 * np.pi, around + 1)
            ring = line[:, None] + girth[:, None, None] * (np.cos(a)[None, :, None] * aside * 1.15 + np.sin(a)[None, :, None] * up[:, None])
            spot = np.stack(np.meshgrid(left + 4 + np.linspace(0, 1, around + 1) * (right - left - 8), top + 4 + np.linspace(0, 1, count) * (bottom - top - 8)), -1) / size
            n = around + 1
            i, j = [v.ravel() for v in np.mgrid[0 : count - 1, 0:around]]
            f = np.concatenate([np.stack([i * n + j, i * n + j + 1, i * n + n + j], 1), np.stack([i * n + j + 1, i * n + n + j + 1, i * n + n + j], 1)])
            p, uv = ring.reshape(-1, 3), spot.reshape(-1, 2)
            out = np.einsum("ij,ij->i", np.cross(p[f[:, 1]] - p[f[:, 0]], p[f[:, 2]] - p[f[:, 0]]), p[f].mean(1) - line[np.concatenate([i, i])]).sum()
            model.add(p, f if out > 0 else f[:, ::-1], uv[f if out > 0 else f[:, ::-1]])


def skull(model):
    """DM2: the front of the miner's skull, which looks out of another wall."""
    m = model.middle()
    model.drop(~((m[:, 2] > -0.37) & (m[:, 1] > 1.385) & (np.linalg.norm(m - (0.50, 1.55, -0.34), axis=1) < 0.26)))
    # Empty the rest of the maps, which keeps the files small.
    used = np.zeros(model.maps["colour"].shape[:2])
    used[model.texels()[2]] = 1
    used = gaussian_filter(used, 6)[..., None] > 0.02
    for name, plain in (("colour", 0.4), ("surface", 0.5), ("normal", (0.5, 0.5, 1.0))):
        model.maps[name] = np.where(used, model.maps[name], plain)


def gargoyle(model):
    """DM2: plain stone between the legs."""
    def here(p):
        inside = lambda v, r: np.clip((r - np.abs(v)) / 0.04, 0, 1)
        return inside(p[:, 0] - 0.01, 0.13) * inside(p[:, 1] - 0.34, 0.20) * np.clip((p[:, 2] + 0.10) / 0.05, 0, 1)

    edges = np.unique(np.sort(np.concatenate([model.f[:, [0, 1]], model.f[:, [1, 2]], model.f[:, [2, 0]]]), axis=1), axis=0)
    a, b = np.concatenate([edges, edges[:, ::-1]]).T
    count = np.maximum(np.bincount(a, minlength=len(model.p)), 1)[:, None]
    much = here(model.p)[:, None]
    for _ in range(150):
        mean = np.stack([np.bincount(a, model.p[b, k], len(model.p)) for k in range(3)], 1) / count
        model.p = model.p + 0.6 * much * (mean - model.p)
    p, _, at = model.texels()
    share = np.clip(2 * here(p), 0, 1)[:, None]
    model.maps["normal"][at] = model.maps["normal"][at] * (1 - share) + share * (0.5, 0.5, 1.0)


def tree_gorgon(model):
    """DM2: the crown was flat, so it is spread to the front and the back. Green light shines from the eyes and the mouth."""
    p, _, at = model.texels()
    colour = model.maps["colour"][at]
    out = np.abs(p[:, 0])
    # The eyes are slits under the brows that rise outwards.
    along, off = out - 0.088, p[:, 1] - 0.637 - 0.55 * (out - 0.088)
    eyes = np.clip(1.6 - (along / 0.042) ** 2 - (off / 0.014) ** 2, 0, 1)
    gaps = np.clip(1.5 - (p[:, 0] / 0.085) ** 2 - ((p[:, 1] - 0.505 - 1.2 * out**2) / 0.030) ** 2, 0, 1) * np.clip((0.30 - colour.max(1)) / 0.10, 0, 1)
    light = (np.maximum(eyes, 0.8 * gaps) * (p[:, 2] > 0.05))[:, None]
    model.maps["colour"][at] = colour * (1 - light) + np.array((0.45, 0.95, 0.16)) * light
    model.p[:, 2] *= 1 + 0.8 * ramp((model.p[:, 1] - 0.80) / 0.35)


def spread_crown(model, low, high, most):
    """DM2: the crown was flat, so its boughs are turned about the trunk, more the higher they start."""
    p = model.p
    a = most * ramp((p[:, 1] - low) / (high - low))
    x, z = p[:, 0].copy(), p[:, 2].copy()
    p[:, 0], p[:, 2] = np.cos(a) * x + np.sin(a) * z, np.cos(a) * z - np.sin(a) * x


def twisted_tree(model):
    spread_crown(model, 0.55, 1.60, 1.75)


OAK_HOLLOWS = ((96, 0.62, 0.065, 0.12), (184, 0.68, 0.075, 0.13), (206, 0.46, 0.060, 0.10), (280, 0.60, 0.070, 0.12))


def in_hollow(p, lip=1.15, soft=0.18):
    """1 inside the hollows, down to 0 at their lips. Each has a turn, a height, a half width and a half height."""
    turn, r = np.arctan2(p[:, 0], p[:, 2]), np.hypot(p[:, 0], p[:, 2])
    deep = np.zeros(len(p))
    for angle, y, wide, tall in OAK_HOLLOWS:
        across = (turn - np.radians(angle) + np.pi) % (2 * np.pi) - np.pi
        away = np.hypot(across * r / wide + 0.25 * np.sin(23 * p[:, 1]), (p[:, 1] - y) / tall)
        deep = np.maximum(deep, np.where((r < 0.60) & (np.abs(across) < 0.6), ramp((lip - away) / soft), 0))
    return deep


def hollow_oak(model):
    """DM2: the trunk has hollows, which the model shows from the front only."""
    spread_crown(model, 0.95, 1.55, 1.45)
    p, _, at = model.texels()
    lips = in_hollow(p, 1.55, 0.3)
    model.maps["colour"][at] *= ((1 + 0.45 * lips) * (1 - 0.96 * in_hollow(p)))[:, None]
    model.p *= 1 - in_hollow(model.p)[:, None] * (0.25, 0, 0.25)


def gate_leg(model):
    """DM2: a leg of a stone gate is wider than it is high, so two stones lean against each other."""
    p = model.p
    p[:, 0] += 0.13 * p[:, 1]
    first = len(model.f)
    model.copy(np.arange(first), lambda q: q * (-1, 1, -1) + (0.80, 0, 0))


EYES = (0.034, 1.631, 0.20)  # Dragoth's
EYE = (0.055, 0.82, 0.40)
def banded_crawler(model, keep=0.35):
    """Straighten the body, which was made curling away behind its head. keep is how much of the curl stays."""
    spine = np.array([(-0.58, 1.9), (-0.58, 1.2), (-0.57, 0.75), (-0.45, 0.35), (-0.20, -0.05), (0.08, -0.45), (0.34, -0.85), (0.62, -1.25), (0.86, -1.60), (1.00, -1.90)])
    fine = np.linspace(0, len(spine) - 1, 400)
    line = np.stack([np.interp(fine, np.arange(len(spine)), spine[:, k]) for k in (0, 1)], 1)
    line = np.stack([gaussian_filter(line[:, k], 14, mode="nearest") for k in (0, 1)], 1)
    along = np.gradient(line, axis=0)
    size = np.linalg.norm(along, axis=1)
    angle = np.arctan2(along[:, 0], -along[:, 1])
    less = np.stack([np.sin(keep * angle), -np.cos(keep * angle)], 1)
    new = np.concatenate([[line[0]], line[0] + np.cumsum(0.5 * (less[1:] * size[1:, None] + less[:-1] * size[:-1, None]), 0)])
    new += (0.58, 0)
    # Each point follows a smooth blend of the places on the line near it, so the hide does not tear.
    flat = model.p[:, [0, 2]]
    gap = ((flat[:, None] - line[None]) ** 2).sum(2)
    near = np.exp(-(gap - gap.min(1, keepdims=True)) / 0.02)
    at = (near * fine).sum(1) / near.sum(1)
    pick = lambda v: np.stack([np.interp(at, fine, v[:, k]) for k in (0, 1)], 1)
    swing = np.interp(at, fine, (1 - keep) * angle)
    off = flat - pick(line)
    c, s = np.cos(swing), np.sin(swing)
    moved = pick(new) + np.stack([c * off[:, 0] + s * off[:, 1], c * off[:, 1] - s * off[:, 0]], 1)
    model.p[:, 0], model.p[:, 2] = moved[:, 0], moved[:, 1] + 0.3


def dye(colour, share, target, grey):
    """Give a share of each pixel the target colour, with the light and dark of the old one. grey is the level that gets it."""
    level = colour.mean(-1, keepdims=True) / grey
    return colour * (1 - share[:, None]) + share[:, None] * np.clip(level * np.asarray(target), 0, 1)


def gray_brute(model):
    """The belt and the loincloth are red, as in the sixteen-colour editions."""
    at, _, (row, column) = model.texels()
    c = model.maps["colour"][row, column]
    warm = np.clip((c[:, 0] / np.maximum(c[:, 2], 1e-3) - 1.30) / 0.25, 0, 1)
    low = np.clip((1.06 - at[:, 1]) / 0.03, 0, 1) * np.clip((at[:, 1] - 0.26) / 0.03, 0, 1) * (np.abs(at[:, 0]) < 0.50)
    model.maps["colour"][row, column] = dye(c, 0.85 * warm * low, (0.52, 0.07, 0.05), 0.24)


def ape_merchant(model, robe, hood):
    """The brown and the blue merchant of the sixteen-colour editions. The sculpt wears red."""
    at, _, (row, column) = model.texels()
    c = model.maps["colour"][row, column]
    x, y, z = np.abs(at[:, 0]), at[:, 1], at[:, 2]
    soft = lambda v, a, b: np.clip((v - a) / (b - a), 0, 1)
    warm = (c[:, 0] - c[:, 1]) / np.maximum(c[:, 0], 1e-3)
    yellow = (c[:, 1] - c[:, 2]) / np.maximum(c[:, 0], 1e-3)
    head = soft(y, 1.485, 1.50) * soft(0.30 - x, 0, 0.02)
    cloth = soft(warm, 0.42, 0.52) * (1 - soft(yellow, 0.16, 0.26)) * (1 - head)
    hair = soft(np.interp(y, [1.48, 1.50, 1.62, 1.68, 1.72, 1.8], [-0.3, 0.04, 0.05, 0.14, 0.4, 0.4]) - z, -0.008, 0.008)
    hair *= 1 - soft(yellow, 0.26, 0.36)
    trim = soft(yellow, 0.16, 0.26) * soft(warm, 0.08, 0.16) * (1 - hair)
    face = ((y > 1.36) & (x < 0.17) & (z > 0.03)) * (1 - trim) * (1 - cloth)
    c = dye(c, cloth, robe, 0.25)
    c = dye(c, trim, (0.86, 0.61, 0.18), 0.52)
    if hood:
        edge = np.abs(np.interp(y, [1.48, 1.50, 1.62, 1.68, 1.72, 1.8], [-0.3, 0.04, 0.05, 0.14, 0.4, 0.4]) - z)
        rim = hair * (1 - soft(edge, 0.022, 0.028)) * soft(y, 1.48, 1.50) * (1 - soft(y, 1.72, 1.73))
        c = dye(c, hair, robe, 0.27)
        c = dye(c, rim, (0.86, 0.61, 0.18), 0.33)
        skin = face * (1 - hair) * (1 - soft(x, 0.065 + 0.02 * soft(y, 1.5, 1.6), 0.085 + 0.02 * soft(y, 1.5, 1.6)))
        c = dye(c, skin, (0.34, 0.16, 0.10), 0.62)
        c = dye(c, face * (1 - hair) * (1 - skin), (0.34, 0.34, 0.36), 0.60)
    else:
        mane = np.maximum(hair, face * soft(x, 0.085, 0.105) * (1 - soft(y, 1.66, 1.68)))
        mane = np.maximum(mane, face * (1 - soft(y, 1.385, 1.40)))
        c = dye(c, mane * (1 - hair), (0.24, 0.13, 0.07), 0.55)
        c = dye(c, hair, (0.24, 0.13, 0.07), 0.24)
    model.maps["colour"][row, column] = c


def quilled_beast(model):
    """DM2 in sixteen colours: the lion man is a gray beast there, with a coat of red-brown quills and a wide white grin."""
    p, _, at = model.texels()
    colour = model.maps["colour"][at]
    light = colour @ (0.3, 0.5, 0.2)
    shag = lambda p, light: np.clip((0.44 - light) / 0.14, 0, 1) * ((np.abs(p[:, 0]) < 0.5) & (p[:, 1] > 0.3)) * (1 - ((np.abs(p[:, 0]) < 0.10) & (p[:, 2] > 0.33)))
    hair = shag(p, light)
    chest = ramp((1.30 - p[:, 1]) / 0.08) * ramp((p[:, 1] - 0.86) / 0.06) * ramp((p[:, 2] + 0.05) / 0.05) * hair
    hair = hair * (1 - chest) * (1 - 0.75 * ramp((0.95 - p[:, 1]) / 0.10))
    teeth = np.clip((colour.min(1) - 0.50) / 0.12, 0, 1) * (np.linalg.norm(p - (0.0, 1.40, 0.45), axis=1) < 0.16)
    colour = dye(colour, (1 - hair) * (1 - teeth), (0.60, 0.50, 0.46), 0.50)
    colour = dye(colour, chest * (1 - teeth), (0.42, 0.34, 0.31), 0.24)
    colour = dye(colour, hair, (0.30, 0.08, 0.04), 0.24)
    colour = dye(colour, teeth, (0.95, 0.95, 0.90), 0.62)
    model.maps["colour"][at] = colour
    away = lambda p: np.clip(np.linalg.norm(p - (0.0, 1.45, 0.45), axis=1) / 0.10 - 0.6, 0, 1)
    fur(model, lambda p, tint: away(p), lambda p: np.stack([0.25 * np.sign(p[:, 0]), 0 * p[:, 0] - 1, 0 * p[:, 0] - 0.2], 1), length=0.055, shade=0.14, relief=0.7)
    # A dyed strip for the quills: dark at the root, red-brown, and pale at the point.
    left, top, right, bottom = model.free_patch(1.0)
    size = model.maps["colour"].shape[0]
    for name in MAPS:
        # The maps differ in size.
        m = model.maps[name]
        part = m.shape[0] / size
        at = (slice(int(top * part), int(bottom * part)), slice(int(left * part), int(right * part)))
        v = np.linspace(0, 1, at[0].stop - at[0].start)[:, None]
        if name == "colour":
            tone = ((0.10, 0.24, 0.36, 0.50, 0.62), (0.03, 0.06, 0.10, 0.32, 0.52), (0.02, 0.035, 0.05, 0.24, 0.42))
            m[at] = np.stack([np.interp(v, [0, 0.25, 0.7, 0.9, 1], t) for t in tone], -1)
        elif name == "ao":
            m[at] = np.clip(0.45 + 2 * v, 0, 1)[..., None]
        else:
            m[at] = (0.0, 0.5, 0.0) if name == "surface" else (0.5, 0.5, 1.0)
    faces = np.flatnonzero(shag(model.middle(), model.sample("colour", model.uv.mean(1)) @ (0.3, 0.5, 0.2) * 0 + 0.2) > 0)
    spot, place = model.cloud(faces, 60000)
    across = rows(np.cross(model.p[model.f[faces, 1]] - model.p[model.f[faces, 0]], model.p[model.f[faces, 2]] - model.p[model.f[faces, 0]]))
    from scipy.spatial import cKDTree

    facing = rows(across[cKDTree(model.p[model.f[faces]].mean(1)).query(spot, k=6)[1]].sum(1))
    # They stand on the head, the back and the shoulders, not in the face or on the belly.
    back = spot[:, 1] - 1.02 - 1.6 * np.maximum(spot[:, 2] - 0.02, 0) * (spot[:, 1] < 1.42)
    fine = (back > 0) & (facing[:, 1] > -0.35) & ((facing[:, 2] < 0.45) | (spot[:, 1] > 1.58)) & ((spot[:, 2] < 0.30) | (spot[:, 1] > 1.62))
    fine &= np.abs(spot[:, 0]) < 0.42
    spot, facing = spot[fine], facing[fine]
    kept = []
    for i in range(len(spot)):
        if all(np.linalg.norm(spot[i] - spot[j]) > 0.062 for j in kept):
            kept.append(i)
    rng = np.random.default_rng(82)
    sides, rings = 4, 4
    i, j = [n.ravel() for n in np.mgrid[0 : rings - 1, 0:sides]]
    n = sides + 1
    shell = np.concatenate([np.stack([i * n + j, i * n + j + 1, i * n + n + j], 1), np.stack([i * n + j + 1, i * n + n + j + 1, i * n + n + j], 1)])
    for k in kept:
        way = rows(facing[k] * 0.75 + (0.25 * np.sign(spot[k, 0]), 0.30, -0.55) + 0.18 * rng.normal(size=3))
        long = rng.uniform(0.15, 0.30) * (1.15 if spot[k, 1] > 1.5 else 1.0)
        aside = rows(np.cross(way, (0.3, 0.1, 1.0)))
        up = np.cross(way, aside)
        t = np.linspace(0, 1, rings)
        line = spot[k] - 0.02 * way + t[:, None] * long * way + (t**2)[:, None] * np.array((0, -0.05, 0))
        girth = np.interp(t, [0, 0.5, 1], [0.017, 0.012, 0.0008])
        a = np.linspace(0, 2 * np.pi, n)
        ring = line[:, None] + girth[:, None, None] * (np.cos(a)[None, :, None] * aside + np.sin(a)[None, :, None] * up)
        uv = np.stack(np.meshgrid(left + 4 + np.linspace(0, 1, n) * (right - left - 8), top + 4 + t * (bottom - top - 8)), -1) / size
        q = ring.reshape(-1, 3)
        out = np.einsum("ij,ij->i", np.cross(q[shell[:, 1]] - q[shell[:, 0]], q[shell[:, 2]] - q[shell[:, 0]]), q[shell].mean(1) - line[np.concatenate([i, i])]).sum()
        turned = shell if out > 0 else shell[:, ::-1]
        model.add(q, turned, uv.reshape(-1, 2)[turned])


def two_swords(model):
    """DM2: the skeleton fights with a sword in each hand. The left forearm and the shield give way to a copy of the right one."""
    palm, tip = np.array((-0.52, 0.95, -0.03)), np.array((-0.81, 0.51, 0.26))
    along = rows((tip - palm)[None])[0]
    out = (model.p[:, 0] < -0.40) & (model.p[:, 1] > 0.30)
    far = (model.p - palm) @ along
    # Longer blades, as in DM2.
    model.p += np.where(out, np.maximum(far - 0.12, 0) * 0.45, 0)[:, None] * along
    low = model.p[:, 1] > 0.30
    left = ((model.p[:, 0] > 0.345) & (model.p[:, 1] > 0.50) & (model.p[:, 1] < 1.30))[model.f].all(1)
    right = ((model.p[:, 0] < -0.345) & low & (model.p[:, 1] < 1.30))[model.f].all(1)
    model.copy(np.flatnonzero(right), lambda q: q * (-1, 1, 1), mirrored=True)
    model.drop(np.concatenate([left, np.zeros(len(model.f) - len(left), bool)]))


def snake_warrior(model):
    """DM2 in sixteen colours: the archer looks ahead, has four horns and a bow in the left hand. The sculpt stands beside its tail."""
    middle = np.array((-0.235, 0.0, 0.27))
    for island in model.islands(np.ones(len(model.f), bool), 1):
        spot = model.p[model.f[island]].reshape(-1, 3)
        if len(island) < 300 and spot[:, 1].max() < 0.5 and spot[:, 1].min() > 0.2:
            model.drop(np.isin(np.arange(len(model.f)), island))
            break
    p = model.p
    # A second tip grows out of the tail. Press it flat.
    spur = (p[:, 0] < -0.12) & (p[:, 2] > -0.28) & (p[:, 2] < 0.10) & (p[:, 1] < 0.26)
    p[spur, 0] = -0.12 + 0.06 * (p[spur, 0] + 0.12)
    out = np.abs(p[:, 0] - middle[0])
    head = ~((p[:, 2] < 0.31) & (out > 0.175)) & (p[:, 1] > 1.38) & (out < 0.34)
    share = ramp((p[:, 1] - 1.38) / 0.16) * head
    for i in np.flatnonzero(share):
        p[i] = turn((0, 1, 0), -52 * share[i]) @ (p[i] - middle) + middle
    c = model.sample("colour", model.uv.mean(1))
    at = model.middle() - middle
    horn = (at[:, 1] > 1.63) & (np.abs(at[:, 0]) < 0.24) & (c[:, 2] > 0.34) & (c.max(1) - c.min(1) < 0.36) & (at[:, 2] < 0.06)
    for side in (1, -1):
        mine = np.flatnonzero(horn & (side * at[:, 0] > 0))
        if len(mine) < 10:
            continue
        q = model.p[model.f[mine]].reshape(-1, 3)
        root = q[q[:, 2] > np.quantile(q[:, 2], 0.9)].mean(0)
        away = turn((0, 0, 1), -side * 42)
        model.copy(mine, lambda q, root=root, away=away, side=side: (q - root) @ away.T * 0.72 + root + (side * 0.035, -0.06, -0.01))
    # The markings of the front go on over the back.
    at, _, (row, column) = model.texels()
    c = model.maps["colour"][row, column]
    wave3 = lambda k: np.sin(at @ np.array(k[:3]) + k[3])
    field = wave3((21, 9, 5, 0.3)) + wave3((-7, 17, 13, 1.9)) + wave3((9, -13, 19, 4.0)) + 0.5 * wave3((31, 27, -23, 2.0))
    green = np.clip((c[:, 1] - 0.90 * c[:, 0]) / 0.04, 0, 1) * np.clip((c[:, 1] - 1.12 * c[:, 2]) / 0.03, 0, 1) * (at[:, 1] < 1.72)
    edge = np.clip(1 - np.abs(field - 0.35) / 0.30, 0, 1)
    blotch = np.clip((0.1 - field) / 0.15, 0, 1)
    belly = np.clip(((c[:, 0] - c[:, 1]) / np.maximum(c[:, 0], 1e-3) - 0.12) / 0.06, 0, 1) * np.clip((1.02 - at[:, 1]) / 0.08, 0, 1) * (1 - green)
    belly *= 1 - np.clip(((c[:, 1] - c[:, 2]) / np.maximum(c[:, 0], 1e-3) - 0.34) / 0.08, 0, 1)
    c = dye(c, 0.85 * green * (1 - blotch), (0.12, 0.36, 0.11), 0.22)
    c = dye(c, 0.80 * green * blotch, (0.32, 0.42, 0.13), 0.24)
    c = dye(c, 0.45 * green * edge, (0.06, 0.16, 0.05), 0.24)
    c = dye(c, 0.65 * belly, (0.48, 0.20, 0.09), 0.34)
    low = np.clip((0.95 - at[:, 1]) / 0.1, 0, 1)
    along = np.where(at[:, 1] > 0.3, at[:, 1], 0.3 - 0.9 * (0.6 - at[:, 2]))
    ring = np.clip((np.cos(2 * np.pi * along / 0.23) - 0.80) / 0.1, 0, 1)
    model.maps["colour"][row, column] = dye(c, 0.75 * green * low * ring, (0.48, 0.07, 0.04), 0.24)
    add_bow(model, np.array((0.255, 0.86, 0.43)))
    model.p -= (middle[0], 0, 0.20)


def add_bow(model, grip, half=0.62, bend=0.20):
    """A wooden bow that lies along the way of the body, with the string over it, and stands upright when the arm is lifted ahead."""
    left, top, right, bottom = model.free_patch(1.0)
    size = model.maps["colour"].shape[0]
    for name in MAPS:
        m = model.maps[name]
        part = m.shape[0] / size
        at = (slice(int(top * part), int(bottom * part)), slice(int(left * part), int(right * part)))
        v, u = np.meshgrid(np.linspace(0, 1, at[0].stop - at[0].start), np.linspace(0, 1, at[1].stop - at[1].start), indexing="ij")
        if name == "colour":
            grain = 0.85 + 0.15 * np.sin(40 * u + 3 * np.sin(9 * v)) - 0.45 * (np.abs(v - 0.4) < 0.045)
            m[at] = np.where(v[..., None] > 0.85, (0.72, 0.68, 0.58), grain[..., None] * np.array((0.38, 0.17, 0.07)))
        elif name == "ao":
            m[at] = 1.0
        else:
            m[at] = (0.0, 0.6, 0.0) if name == "surface" else (0.5, 0.5, 1.0)
    def tube(line, girth, low, high):
        n, rings = 7, len(line)
        ahead = rows(np.gradient(line, axis=0))
        side = np.tile((1.0, 0.0, 0.0), (rings, 1))
        up = np.cross(ahead, side)
        a = np.linspace(0, 2 * np.pi, n)
        ring = line[:, None] + girth[:, None, None] * (np.cos(a)[None, :, None] * side[:, None] + np.sin(a)[None, :, None] * up[:, None])
        i, j = [k.ravel() for k in np.mgrid[0 : rings - 1, 0 : n - 1]]
        f = np.concatenate([np.stack([i * n + j, i * n + j + 1, i * n + n + j], 1), np.stack([i * n + j + 1, i * n + n + j + 1, i * n + n + j], 1)])
        uv = np.stack(np.meshgrid(left + 4 + np.linspace(0, 1, n) * (right - left - 8), top + (low + (high - low) * np.linspace(0, 1, rings)) * (bottom - top)), -1) / size
        q = ring.reshape(-1, 3)
        outward = np.einsum("ij,ij->", np.cross(q[f[:, 1]] - q[f[:, 0]], q[f[:, 2]] - q[f[:, 0]]), q[f].mean(1) - line[np.concatenate([i, i])])
        f = f if outward > 0 else f[:, ::-1]
        model.add(q, f, uv.reshape(-1, 2)[f])

    t = np.linspace(-1, 1, 23)
    wood = grip + np.stack([0 * t, half * (bend * 2 * np.abs(t) ** 1.7 - 0.12 * np.abs(t) ** 6), half * t], 1)
    tube(wood, np.interp(np.abs(t), [0, 0.15, 0.9, 1], [0.024, 0.021, 0.012, 0.004]), 0.05, 0.75)
    tip = wood[[1, -2]]
    tube(tip[0] + np.linspace(0, 1, 5)[:, None] * (tip[1] - tip[0]), np.full(5, 0.0035), 0.90, 0.97)


EDITS = {
    429: snake_warrior,
    165: two_swords,
    482: quilled_beast,
    0: scorpion, 1: swamp_slime, 2: giggler, 16: trolin, 3: wizard_eye, 6: screamer, 7: rock_pile, 9: golem, 10: mummy, 13: couatl, 14: vexirk,
    17: wasp, 20: water, 21: oitu, 23: lord_chaos, 25: lord_order, 26: grey_lord, 41: slime_devil, 44: hound, 54: csb_vexirk, 62: viper_demon, 56: ant_man, 57: muncher,
    109: ooze, 123: dragoth, 113: beaked_plant, 114: barbarian, 128: bat, 129: larva, 131: trident_mage, 144: horse_head, 156: tusk_plant, 166: axe_warrior, 173: wraith, 182: lion_man, 414: gray_brute, 415: banded_crawler,
    467: lambda model: ape_merchant(model, (0.36, 0.20, 0.09), False), 468: lambda model: ape_merchant(model, (0.07, 0.10, 0.43), True),
    211: gargoyle, 214: skull, 213: hollow_oak, 219: twisted_tree, 220: gate_leg, 118: tree_gorgon,
}

if __name__ == "__main__":
    creature, source, out = int(sys.argv[1]), Path(sys.argv[2]), Path(sys.argv[3])
    model = Model(source)
    EDITS[creature](model)
    model.save(out)
    print(len(model.f), "triangles")
