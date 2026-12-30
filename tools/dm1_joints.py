"""Joint a creature mesh, weigh its vertices and solve its poses."""

import numpy as np


def unit(v):
    return np.asarray(v, float) / np.linalg.norm(v)


def between(a, b):
    """Shortest rotation that carries direction a onto direction b."""
    a, b = unit(a), unit(b)
    v, c = np.cross(a, b), a @ b
    if c < -0.99999:
        raise ValueError("opposite directions need a twist")
    k = np.array([[0, -v[2], v[1]], [v[2], 0, -v[0]], [-v[1], v[0], 0]])
    return np.eye(3) + k + k @ k / (1 + c)


def basis(along, aside):
    x = unit(along)
    y = unit(np.asarray(aside, float) - x * (x @ aside))
    return np.stack([x, y, np.cross(x, y)], 1)


def turn(axis, degrees):
    a, t = unit(axis), np.radians(degrees)
    k = np.array([[0, -a[2], a[1]], [a[2], 0, -a[0]], [-a[1], a[0], 0]])
    return np.eye(3) + np.sin(t) * k + (1 - np.cos(t)) * k @ k


def normals(p, f):
    face = np.cross(p[f[:, 1]] - p[f[:, 0]], p[f[:, 2]] - p[f[:, 0]])
    n = np.zeros_like(p)
    for c in range(3):
        np.add.at(n, f[:, c], face)
    return n / np.maximum(np.linalg.norm(n, axis=1), 1e-12)[:, None]


class Sculpt:
    def __init__(self, spec, points, faces, body, rigid):
        self.spec, self.P, self.F = spec, points, faces
        j = spec["joints"]
        self.names = [x[0] for x in j]
        self.index = {n: i for i, n in enumerate(self.names)}
        self.parent = [self.index[x[1]] if x[1] else -1 for x in j]
        self.head = np.array([x[2] for x in j], float)
        self.tail = np.array([x[3] for x in j], float)
        self.along = self.tail - self.head
        self.reach = np.array([x[4] for x in j], float)
        shape = []
        for i, x in enumerate(j):
            d = unit(self.along[i])
            girth = np.asarray(x[5], float) * np.ones(3)
            shape.append(np.diag(girth) @ (np.eye(3) - np.outer(d, d)) + x[6] * np.outer(d, d))
        self.shape = np.array(shape)
        self.W = self.weigh(body, rigid)

    def weigh(self, body, rigid):
        n = len(self.P)
        score = np.full((n, len(self.names)), -1e9)
        for i, r in enumerate(self.reach):
            if r <= 0:
                continue
            d = self.along[i]
            t = np.clip((self.P - self.head[i]) @ d / (d @ d), 0, 1)
            gap = np.linalg.norm(self.P - self.head[i] - t[:, None] * d, axis=1) / r
            score[:, i] = -self.spec.get("grip", 5.0) * gap**2
        for name, keep in self.spec.get("limits", {}).items():
            score[~keep(self.P), self.index[name]] = -1e9
        w = np.exp(score - score.max(1, keepdims=True))
        w /= w.sum(1, keepdims=True)
        e = np.concatenate([self.F[:, [0, 1]], self.F[:, [1, 2]], self.F[:, [2, 0]]])
        e = np.concatenate([e, e[:, ::-1]])
        degree = np.maximum(np.bincount(e[:, 0], minlength=n), 1)[:, None]
        for _ in range(self.spec.get("relax", 4)):
            near = np.zeros_like(w)
            np.add.at(near, e[:, 0], w[e[:, 1]])
            w = 0.5 * w + 0.5 * near / degree
        if rigid:
            w[body:] = 0
            w[body:, self.index[rigid]] = 1
        order = np.argsort(-w, 1)[:, :4]
        four = np.take_along_axis(w, order, 1)
        four[four < 0.02] = 0
        w = np.zeros_like(w)
        np.put_along_axis(w, order, four / four.sum(1, keepdims=True), 1)
        return w

    def solve(self, pose):
        n = len(self.names)
        R, C, A = np.zeros((n, 3, 3)), np.zeros((n, 3)), np.zeros((n, 3, 3))
        for i, name in enumerate(self.names):
            q = self.parent[i]
            shift = np.array(self.spec.get("shift", {}).get(name, (0, 0, 0)), float)
            shift = shift + pose.get("shift", {}).get(name, (0, 0, 0))
            C[i] = shift + (C[q] + A[q] @ (self.head[i] - self.head[q]) if q >= 0 else self.head[i])
            base = R[q] if q >= 0 else np.eye(3)
            want = pose.get(name)
            if want is None:
                R[i] = base
            elif isinstance(want, np.ndarray):
                R[i] = base @ want
            elif want[0] == "world":
                R[i] = want[1]
            elif np.ndim(want) == 1:
                R[i] = between(self.along[i], want)
            else:
                along, aside_from, aside_to = want
                R[i] = basis(along, aside_to) @ basis(self.along[i], aside_from).T
            limb = pose.get("legs", {}).get(name)
            if limb:  # two-bone reach for an ankle, knees toward the pole
                ankle, pole, foot = limb
                knee = next(k for k in range(n) if self.parent[k] == i)
                sole = next(k for k in range(n) if self.parent[k] == knee)
                a = np.linalg.norm(self.shape[i] @ (self.head[knee] - self.head[i]))
                b = np.linalg.norm(self.shape[knee] @ (self.head[sole] - self.head[knee]))
                to = np.array(ankle, float) - C[i]
                d = min(np.linalg.norm(to), 0.9995 * (a + b))
                to = unit(to)
                up = unit(np.array(pole, float) - to * (to @ pole))
                c = np.clip((a * a + d * d - b * b) / (2 * a * d), -1, 1)
                bend = C[i] + a * (c * to + np.sqrt(1 - c * c) * up)
                pose = dict(pose)
                R[i] = between(self.shape[i] @ (self.head[knee] - self.head[i]), bend - C[i])
                pose[self.names[knee]] = tuple(C[i] + to * d - bend)
                pose[self.names[sole]] = ("world", foot)
            A[i] = R[i] @ self.shape[i]
        return R, C, A

    def pose(self, pose):
        R, C, A = self.solve(pose)
        local = self.P[:, None] - self.head
        return np.einsum("ij,ijk->ik", self.W, np.einsum("jkl,ijl->ijk", A, local) + C), C
