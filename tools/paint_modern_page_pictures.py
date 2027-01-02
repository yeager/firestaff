#!/usr/bin/env python3
"""Paint the Modern pictures of fixed parts of the source page.

The eye, the mouth, a champion's empty places with and without bandages, the
movement arrows and the small buttons stand in for the original ones in DM1
and CSB Modern (include/m11_modern_page_pictures.h). Everything is made from
formulas; the original only gave the layout: what stands where in the 16x16
source pixels of a place, or in the 27x21 of an arrow's box.

Needs numpy, scipy and Pillow.

    python3 tools/paint_modern_page_pictures.py assets-v2/items/pictures
"""

import math
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw
from scipy.ndimage import distance_transform_edt as edt, gaussian_filter as gf

# A place is 16 source pixels wide; U is the number of painted pixels in each.
N = 768
U = N / 16
Y, X = np.mgrid[0:N, 0:N].astype(np.float32)
X = (X + 0.5) / U
Y = (Y + 0.5) / U


def sm(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def blur(a, s):
    f = np.fft.rfft2(np.pad(a, N // 4, mode='edge'))
    n = N + 2 * (N // 4)
    fy = np.fft.fftfreq(n)[:, None]
    fx = np.fft.rfftfreq(n)[None]
    return np.fft.irfft2(f * np.exp(-2 * (math.pi * s * U) ** 2 * (fx * fx + fy * fy)), s=(n, n))[
        N // 4 : -(N // 4), N // 4 : -(N // 4)
    ].astype(np.float32)


SN = lambda x: np.clip(np.sin(x), 0, 1)
rng = np.random.default_rng(7)


def noise(s, seed):
    a = np.random.default_rng(seed).standard_normal((N, N)).astype(np.float32)
    a = blur(a, s)
    return a / a.std()


def mix(a, b, t):
    t = np.asarray(t)[..., None]
    return a * (1 - t) + np.asarray(b, np.float32) * t


def light(h, base, spec=0.25, shin=24, amb=0.42, strength=1.0):
    gy, gx = np.gradient(h * U)
    n = np.stack([-gx * strength, -gy * strength, np.ones_like(h)], -1)
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    l = np.array([-0.45, -0.6, 0.72])
    l /= np.linalg.norm(l)
    hv = l + [0, 0, 1]
    hv /= np.linalg.norm(hv)
    d = np.clip(n @ l, 0, 1)
    s = np.clip(n @ hv, 0, 1) ** shin
    spec = np.broadcast_to(np.asarray(spec, np.float32), h.shape)
    return base * (amb + (1 - amb) * 1.3 * d)[..., None] + (spec * s)[..., None]


def save(rgb, a, name, out):
    rgb = np.clip(rgb, 0, 1)
    a = np.clip(np.broadcast_to(a, (N, N)), 0, 1)[..., None]
    p = np.concatenate([rgb * a, a], -1).reshape(N // 4, 4, N // 4, 4, 4).mean((1, 3))
    al = p[..., 3:]
    c = np.where(al > 0, p[..., :3] / np.maximum(al, 1e-6), 0)
    Image.fromarray(
        (np.concatenate([np.clip(c, 0, 1) ** (1 / 2.2), al], -1) * 255 + 0.5).astype(np.uint8)
    ).save(out / f'page-{name}.png', optimize=True)


def lin(*c):
    return np.array(c, np.float32) ** 2.2


SKIN = lin(0.80, 0.56, 0.43)


def skin(h, seed, tone=None):
    h = h + 0.006 * noise(0.05, seed) + 0.007 * noise(0.16, seed + 1)
    b = np.broadcast_to(SKIN, (N, N, 3)).copy()
    b *= (1 + 0.05 * noise(1.2, seed + 2) + 0.035 * noise(0.12, seed + 3))[..., None]
    b = mix(b, b * [1.05, 0.82, 0.78], np.clip(0.35 + 0.35 * noise(1.6, seed + 4), 0, 0.7))
    if tone is not None:
        b = b * tone
    return h, b


def strokes(list_, width):
    """Tapered curves as an opacity mask: (x0,y0,xc,yc,x1,y1,w)."""
    m = np.zeros((N, N), np.float32)
    for x0, y0, xc, yc, x1, y1, w in list_:
        for t in np.linspace(0, 1, 70):
            x = (1 - t) ** 2 * x0 + 2 * t * (1 - t) * xc + t * t * x1
            y = (1 - t) ** 2 * y0 + 2 * t * (1 - t) * yc + t * t * y1
            r = w * width * (1 - t * 0.9) * min(1, 0.35 + t * 6)
            k = int((r + 0.05) * U) + 2
            cx, cy = int(x * U), int(y * U)
            a, b, c, d = max(cy - k, 0), min(cy + k + 1, N), max(cx - k, 0), min(cx + k + 1, N)
            if a >= b or c >= d:
                continue
            q = np.hypot(X[a:b, c:d] - x, Y[a:b, c:d] - y)
            m[a:b, c:d] = np.maximum(m[a:b, c:d], 1 - sm(r * 0.6, r * 1.25 + 0.01, q))
    return m


GREEN = ((0.60, 0.62, 0.22), (0.20, 0.60, 0.25), (0.05, 0.17, 0.09))
BROWN = ((0.66, 0.42, 0.14), (0.42, 0.23, 0.08), (0.10, 0.05, 0.02))


def eye(px, py, low, iris=GREEN, lash=1.0):
    # lid curves
    L, R = 0.9, 14.2
    u = np.clip((X - L) / (R - L), 0, 1)
    up = 9.4 - (3.55 - low * 0.5) * SN(math.pi * u**0.82) ** 0.85 + 0.5 * u
    dn = 9.4 + 2.35 * SN(math.pi * u**1.12) ** 0.9 + 0.5 * u
    inside = sm(-0.05, 0.05, Y - up) * sm(-0.05, 0.05, dn - Y) * (X > L) * (X < R)
    d_up = Y - up
    h = 1.5 * np.exp(-(((X - 7.5) / 7) ** 2) - ((Y - 4.2) / 2.3) ** 2) + 0.35 * np.exp(
        -(((X - 7.5) / 7) ** 2) - ((Y - 13.0) / 2) ** 2
    )
    lid = np.exp(-(((d_up + 0.75) / 0.62) ** 2)) * SN(math.pi * u) ** 0.6 * 0.55
    crease = np.exp(-(((d_up + 1.75) / 0.17) ** 2)) * SN(math.pi * u) ** 0.5
    pouch = np.exp(-(((Y - dn - 0.35) / 0.3) ** 2)) * SN(math.pi * u) * 0.16
    bag = np.exp(-(((Y - dn - 1.5) / 0.16) ** 2)) * SN(math.pi * u) ** 2
    h = h + lid + pouch - crease * 0.25 - bag * 0.05
    h, b = skin(h, 11)
    b = mix(b, b * [0.55, 0.36, 0.32], np.clip(crease * 0.75 + bag * 0.28, 0, 1))
    b = mix(b, b * [0.72, 0.50, 0.47], np.exp(-(((d_up + 0.6) / 0.9) ** 2)) * SN(math.pi * u) * 0.6)
    b = mix(
        b, lin(0.78, 0.42, 0.38), np.exp(-(((Y - dn - 0.12) / 0.13) ** 2)) * 0.6 * (u > 0) * (u < 1)
    )
    c = light(h, b, 0.10, 18, 0.45, 0.9)
    # eyeball
    r = np.hypot(X - 7.5, Y - 9.4) / 7.6
    ball = np.clip(1 - r * r, 0, 1) ** 0.5
    w = mix(
        np.broadcast_to(lin(0.93, 0.91, 0.88), (N, N, 3)),
        lin(0.86, 0.62, 0.56),
        np.clip(np.abs(X - 7.5) / 7.2, 0, 1) ** 3 * 0.8,
    )
    vein = np.clip(1 - np.abs(noise(0.28, 31)) * 9, 0, 1) * np.clip(
        (np.abs(X - 7.5) - 3.2) / 3, 0, 1
    )
    w = mix(w, lin(0.78, 0.25, 0.2), vein * 0.4) * (0.45 + 0.6 * ball)[..., None]
    q = np.hypot(X - px, Y - py)
    th = np.arctan2(Y - py, X - px)
    IR = 2.55
    PU = 1.0
    k = np.zeros((N, N), np.float32)
    gr = np.random.default_rng(5)
    for f in (17, 29, 43, 61, 83):
        k += np.sin(th * f + gr.uniform(0, 6.3) + np.sin(q * gr.uniform(2, 5) + f) * 0.9) / 3.2
    t = np.clip((q - PU) / (IR - PU), 0, 1)
    ir = mix(np.broadcast_to(lin(*iris[0]), (N, N, 3)), lin(*iris[1]), sm(0.08, 0.4, t))
    ir = ir * (1 + 0.42 * k * (1 - 0.3 * t))[..., None]
    ir = mix(ir, lin(*iris[2]), sm(0.74, 1.0, t) * 0.9)
    ir = (
        ir
        * (0.65 + 0.75 * np.clip(((Y - py) * 0.7 + (X - px) * 0.45) / IR * 0.5 + 0.5, 0, 1))[
            ..., None
        ]
        * 1.25
    )
    w = mix(w, ir, 1 - sm(IR - 0.12, IR + 0.16, q))
    w = mix(w, lin(0.02, 0.02, 0.025), 1 - sm(PU - 0.06, PU + 0.1, q))
    w = w * (1 - 0.72 * np.exp(-np.clip(d_up, 0, 9) / 0.55))[..., None]
    w = w * (1 - 0.30 * np.exp(-np.clip(dn - Y, 0, 9) / 0.3))[..., None]
    gl = (1 - sm(0.36, 0.48, np.hypot((X - px + 1.0), (Y - py + 0.95) * 1.1))) + 0.4 * (
        1 - sm(0.1, 0.2, np.hypot(X - px - 0.95, Y - py - 1.0))
    )
    w = w + gl[..., None] * 0.95
    # tear corner
    w = mix(
        w,
        lin(0.80, 0.45, 0.42),
        (1 - sm(0.35, 0.9, np.hypot((X - L - 0.55) * 0.8, Y - 9.45))) * 0.9,
    )
    c = mix(c, w, inside)
    c = c * (1 - 0.6 * np.exp(-(((d_up) / 0.16) ** 2)) * (u > 0) * (u < 1))[..., None]
    s = []
    g = np.random.default_rng(3)
    for i in range(62):
        v = 0.07 + 0.9 * (i + g.uniform(-0.3, 0.3)) / 62
        x = L + v * (R - L)
        yy = (
            9.4
            - (3.55 - low * 0.5) * math.sin(math.pi * min(max(v, 0), 1) ** 0.82) ** 0.85
            + 0.5 * v
        )
        a = -math.pi / 2 + (v - 0.42) * 1.5 + g.uniform(-0.12, 0.12)
        l = (1.05 + 0.75 * v) * g.uniform(0.75, 1.1)
        s.append(
            (
                x,
                yy + 0.05,
                x + math.cos(a) * l * 0.35,
                yy + 0.10 - l * 0.15,
                x + math.cos(a) * l,
                yy + math.sin(a) * l * 0.9,
                1,
            )
        )
    c = mix(c, lin(0.07, 0.045, 0.04), strokes(s, 0.085 * lash) * 0.95 * lash)
    s = []
    for i in range(34):
        v = 0.25 + 0.7 * (i + g.uniform(-0.3, 0.3)) / 34
        x = L + v * (R - L)
        yy = 9.4 + 2.35 * math.sin(math.pi * v**1.12) ** 0.9 + 0.5 * v
        l = 0.7 * g.uniform(0.6, 1.1)
        s.append((x, yy + 0.06, x + (v - 0.5) * 0.4, yy + 0.35, x + (v - 0.45) * 1.3, yy + l, 1))
    c = mix(c, lin(0.12, 0.07, 0.05), strokes(s, 0.05 * lash) * 0.75 * lash)
    s = []
    for i in range(520):
        v = g.uniform(0, 1)
        x = 1.9 + 12.6 * v
        mid = (
            3.35
            - 1.45 * math.sin(math.pi * min(v * 0.62 + 0.06, 1))
            + 1.9 * max(v - 0.55, 0) ** 1.35
            + low * 0.15
        )
        half = 0.72 * (1 - 0.75 * v) * min(1, 0.45 + v * 5)
        o = g.uniform(-1, 1)
        a = -0.95 + 1.25 * v + o * 0.35 + g.uniform(-0.15, 0.15)
        l = g.uniform(0.8, 1.35)
        y = mid + o * half
        s.append(
            (
                x,
                y,
                x + math.cos(a) * l * 0.5,
                y + math.sin(a) * l * 0.5 - 0.05,
                x + math.cos(a * 0.5) * l,
                y + math.sin(a * 0.6) * l * 0.8,
                1,
            )
        )
    m = strokes(s, 0.055)
    c = mix(c, c * [0.45, 0.38, 0.36], blur(m, 0.3) * 0.7)
    c = mix(c, lin(0.11, 0.07, 0.05), m * 0.93)
    return c


def mouth(kind, lips=(0.71, 0.24, 0.22)):
    """kind: open teeth (205), half open (206) or closed (207)."""
    top, gap, bot = {
        'open': (6.3, 2.55, 12.2),
        'half': (7.1, 1.35, 11.4),
        'shut': (7.55, 0, 10.75),
    }[kind]
    wd = {'open': 6.2, 'half': 6.1, 'shut': 6.1}[kind]
    cx = 7.9
    u = (X - cx) / wd
    a = np.clip(1 - u * u, 0, 1)
    mid = {'open': 9.15, 'half': 9.1, 'shut': 9.0}[kind]
    bow = 0.42 * np.exp(-((u / 0.13) ** 2)) - 0.12 * np.exp(-(((np.abs(u) - 0.24) / 0.16) ** 2))
    ut = mid - (mid - top) * (a**0.72) + bow * a
    lb = mid + (bot - mid) * a**0.62
    iu = mid - gap * 0.48 * a**0.75 + (0.10 * np.exp(-((u / 0.2) ** 2)) if not gap else 0)
    il = mid + gap * 0.52 * a**0.7 + (0.10 * np.exp(-((u / 0.2) ** 2)) if not gap else 0)
    on = np.abs(u) < 1
    lipu = sm(-0.06, 0.08, Y - ut) * sm(-0.05, 0.05, iu - Y) * on
    lipl = sm(-0.05, 0.05, Y - il) * sm(-0.08, 0.1, lb - Y) * on
    cav = sm(-0.05, 0.05, Y - iu) * sm(-0.05, 0.05, il - Y) * on * (gap > 0)
    h = np.zeros((N, N), np.float32)
    h += 1.9 * np.exp(-(((X - 7.9) / 2.1) ** 2) - ((Y + 0.6) / 2.5) ** 2)  # tip of the nose
    for s in (-1, 1):
        h += 1.0 * np.exp(-(((X - 7.9 - s * 2.35) / 1.05) ** 2) - ((Y - 0.9) / 1.35) ** 2)
    nos = np.zeros_like(h)
    for s in (-1, 1):
        q = ((X - 7.9 - s * 1.35) / 0.78) ** 2 + (
            (Y - 2.2 - 0.18 * s * (X - 7.9 - s * 1.35)) / 0.33
        ) ** 2
        nos += np.exp(-q * 1.4)
    ph = np.exp(-(((X - 7.9) / 0.42) ** 2)) * sm(2.7, 3.6, Y) * sm(0, 0.9, ut - Y)
    h += -0.13 * ph + 0.07 * np.exp(-(((np.abs(X - 7.9) - 0.75) / 0.34) ** 2)) * sm(
        2.7, 3.6, Y
    ) * sm(-0.3, 0.6, ut - Y)
    for s in (-1, 1):
        h -= (
            0.30
            * np.exp(
                -(((X - 7.9 - s * (3.0 + 0.95 * np.sqrt(np.clip(Y - 0.6, 0, 20)))) / 0.75) ** 2)
            )
            * sm(0.8, 2.5, Y)
            * (1 - sm(5, 9, Y))
        )
    h += 1.2 * np.exp(-(((X - 7.9) / 3.4) ** 2) - ((Y - 15.2) / 2.1) ** 2) - 0.35 * np.exp(
        -(((X - 7.9) / 3) ** 2) - ((Y - lb - 0.75) / 0.5) ** 2
    )
    h += 0.10 * np.exp(-(((Y - ut + 0.12) / 0.16) ** 2)) * on
    h, b = skin(h, 51)
    b = mix(b, lin(0.13, 0.05, 0.04), np.clip(nos, 0, 1) * 0.97)
    b = mix(
        b,
        b * [0.72, 0.55, 0.52],
        np.clip(np.exp(-(((X - 7.9) / 3) ** 2) - ((Y - 2.9) / 0.6) ** 2) * 0.8, 0, 1),
    )
    beard = np.clip(noise(0.035, 70) - 1.5, 0, 1) * sm(9, 12, Y) * 0.25
    b = mix(b, lin(0.35, 0.24, 0.2), beard)
    c = light(h, b, 0.09, 16, 0.45, 0.85)
    c = (
        c
        * (1 - 0.38 * np.exp(-np.clip(Y - lb, 0, 9) / 0.55) * on * (Y > lb - 0.1) * a**0.5)[
            ..., None
        ]
    )
    fu = np.clip((Y - ut) / np.maximum(iu - ut, 0.05), 0, 1)
    fl = np.clip((Y - il) / np.maximum(lb - il, 0.05), 0, 1)
    cr = noise(0.05, 80)
    cr = blur(cr, 0.05)
    warp = X + 0.25 * (u * 3) * (Y - mid) * 0.25
    lines = (
        sum(
            np.sin(warp * f + p + 1.1 * np.sin(Y * 1.1 + f))
            for f, p in ((5.3, 0), (8.9, 1.7), (13.1, 0.6), (19.7, 2.2))
        )
        / 4
    )
    lh = (
        SN(math.pi * fu**0.8) ** 0.7 * 0.75 * lipu + SN(math.pi * fl**0.75) ** 0.7 * 1.05 * lipl
    ) * (a**0.35) + 0.045 * lines
    lb_ = (
        np.broadcast_to(lin(*lips), (N, N, 3))
        * (1 + 0.10 * lines + 0.05 * noise(0.3, 82))[..., None]
    )
    lc = light(lh, lb_, 0.34, 30, 0.38, 0.8) * (1 - 0.35 * sm(0.6, 1, fu) * lipu)[..., None]
    if gap:
        dark = np.broadcast_to(lin(0.17, 0.04, 0.04), (N, N, 3)).copy()
        ton = np.exp(-(((X - cx) / 3.2) ** 2) - ((Y - il + 0.1) / 0.75) ** 2)
        dark = mix(dark, lin(0.62, 0.25, 0.24), ton * 0.85)

        def teeth(y0, y1, w, shade):
            px = (X - cx) / w
            i = np.floor(px)
            f = px - i
            e = np.minimum(f, 1 - f) * w
            r = 0.16
            bite = np.where(y1 > y0, 1, 1)
            yy = (Y - y0) / (y1 - y0)
            m = sm(0, 0.07, e) * (1 - sm(0.80, 1.02, yy + 0.5 * np.clip(r - e, 0, 1))) * (yy > -0.5)
            tone = (
                np.broadcast_to(lin(0.93, 0.89, 0.80), (N, N, 3))
                * (0.62 + 0.42 * np.sin(math.pi * np.clip(f, 0.02, 0.98)) ** 0.5)[..., None]
                * shade
            )
            return (
                m * (np.abs(i + 0.5) < 5.2),
                tone * (1 - 0.45 * np.clip((np.abs(X - cx) - 1.2) / 4, 0, 1))[..., None],
            )

        m, t = teeth(iu - 0.5, iu + gap * (0.40 if kind == 'open' else 0.62) * a**0.3, 1.12, 1.0)
        dark = mix(dark, t, m)
        if kind == 'open':
            m2 = (
                (sm(0.0, 0.10, np.abs(((X - cx) / 0.8) % 1 - 0.5) * -1 + 0.5))
                * sm(0, 0.12, Y - (il - 0.42 * a))
                * (np.abs(X - cx) < 3.4)
            )
            dark = mix(dark, np.broadcast_to(lin(0.80, 0.75, 0.66), (N, N, 3)), m2 * 0.9)
        dark = dark * (1 - 0.6 * np.exp(-np.clip(Y - iu, 0, 9) / 0.22))[..., None]
        c = mix(c, dark, cav)
    c = mix(c, lc, np.clip(lipu + lipl, 0, 1))
    if not gap:
        c = c * (1 - 0.78 * np.exp(-(((Y - iu) / 0.10) ** 2)) * on)[..., None]
    for s in (-1, 1):
        c = (
            c
            * (1 - 0.5 * np.exp(-(((X - cx - s * wd) / 0.35) ** 2) - ((Y - mid) / 0.3) ** 2))[
                ..., None
            ]
        )
    # the jaw's corners stand against the page
    jaw = sm(-0.12, 0.12, 15.9 + 0.0 * X - np.maximum(0, np.abs(X - 7.9) - 4.2) * 1.12 - Y + 0.9)
    edge = np.exp(
        -np.clip(15.9 + 0.9 - np.maximum(0, np.abs(X - 7.9) - 4.2) * 1.12 - Y, 0, 9) / 0.5
    )
    c = c * (1 - 0.6 * edge * (np.abs(X - 7.9) > 4.2))[..., None]
    return c, jaw


def curve(p, closed=True, k=24):
    p = [np.array(q, float) for q in p]
    n = len(p)
    o = []
    for i in range(n if closed else n - 1):
        g = lambda j: p[j % n] if closed else p[min(max(j, 0), n - 1)]
        a, b, c, d = g(i - 1), g(i), g(i + 1), g(i + 2)
        for t in np.linspace(0, 1, k, endpoint=False):
            o.append(
                0.5
                * (
                    2 * b
                    + (c - a) * t
                    + (2 * a - 5 * b + 4 * c - d) * t * t
                    + (3 * b - a - 3 * c + d) * t**3
                )
            )
    return o


def dist(shapes):
    """Signed distance in icon pixels, inside positive; room for cut edges."""
    M = int(3 * U)
    im = Image.new('L', (N + 2 * M, N + 2 * M))
    d = ImageDraw.Draw(im)
    for s in shapes:
        d.polygon([(x * U + M, y * U + M) for x, y in s], fill=1)
    a = np.array(im) > 0
    r = (edt(a) - edt(~a)) / U
    return blur(r[M:-M, M:-M].astype(np.float32), 0.05)


def form(dd, tone, rim=0.9, fill=0.34, width=0.2):
    """A rounded shape, faint inside, with a bright soft rim."""
    R = 1.5
    q = np.clip(dd / R, 0, 1)
    h = R * np.sqrt(np.clip(1 - (1 - q) ** 2, 0, 1)) * 0.75
    base = np.broadcast_to(tone, (N, N, 3)) * (1 + 0.05 * noise(0.5, 9))[..., None]
    c = light(h, base, 0.12, 20, 0.35, 0.9)
    line = np.exp(-(((dd - width) / width) ** 2))
    c = mix(c, tone * 1.25, line * 0.55)
    a = np.clip(
        sm(-0.06, 0.06, dd) * (fill + 0.16 * np.exp(-np.clip(dd, 0, 9) / 0.9)) + rim * line * 0.62,
        0,
        1,
    )
    sh = np.exp(-np.clip(-dd - 0.0, 0, 9) / 0.3) * (dd < 0.0) * 0.35
    return c * (a / np.maximum(a + sh * (1 - a), 1e-5))[..., None], a + sh * (1 - a)


def over(c0, a0, c1, a1):
    a = a1 + a0 * (1 - a1)
    return (c1 * a1[..., None] + c0 * (a0 * (1 - a1))[..., None]) / np.maximum(a, 1e-5)[
        ..., None
    ], a


def bandage(cx, cy, w, h, turn, stain, seed, clip=None):
    t = math.radians(turn)
    x = (X - cx) * math.cos(t) + (Y - cy) * math.sin(t)
    y = -(X - cx) * math.sin(t) + (Y - cy) * math.cos(t)
    wob = 0.16 * noise(0.5, seed)
    d = np.minimum(w / 2 - np.abs(x), h / 2 - np.abs(y) + 0.25 * np.cos(x / w * 3)) + wob
    r = 0.9
    q = np.clip(d / r, 0, 1)
    band = 1.55
    s = y + x * 0.16 + 0.12 * noise(0.8, seed + 1)
    f = (s / band) % 1
    hh = (
        0.5 * np.sqrt(np.clip(1 - (1 - q) ** 2, 0, 1))
        + 0.22 * sm(0, 0.22, f) * (1 - 0.5 * f)
        + 0.02 * noise(0.1, seed + 2)
        - 0.12 * np.exp(-(np.sin(x * 1.9 + s) ** 2) / 0.05) * 0.25
    )
    weave = (np.sin(x * 38) * np.sin(y * 38)) * 0.02
    b = (
        np.broadcast_to(lin(0.90, 0.87, 0.80), (N, N, 3))
        * (1 + 0.04 * noise(0.4, seed + 3) + weave)[..., None]
    )
    sx, sy, sr = stain
    q = (
        np.hypot(X - sx, (Y - sy) * 1.15) / sr
        + 0.22 * noise(0.45, seed + 4)
        + 0.06 * noise(0.12, seed + 5)
    )
    b = mix(b, lin(0.66, 0.10, 0.08), 1 - sm(0.55, 1.05, q))
    b = mix(b, lin(0.38, 0.02, 0.02), (1 - sm(0.1, 0.75, q)) * 0.8)
    b = mix(b, lin(0.72, 0.35, 0.27), np.exp(-(((q - 1.0) / 0.12) ** 2)) * 0.5)
    c = light(hh, b, 0.05, 10, 0.42, 1.0) * (1 - 0.45 * np.exp(-f / 0.06))[..., None]
    return c, sm(-0.05, 0.07, d)


TAN = lin(0.86, 0.58, 0.44)
LEATHER = lin(0.58, 0.34, 0.16)


def mirror(p):
    return [(16 - x, y) for x, y in p]


head = curve(
    [
        (5.6, 19),
        (5.5, 14.6),
        (4.6, 13),
        (3.6, 10.6),
        (3.5, 8.2),
        (4.7, 6),
        (6.4, 5.1),
        (8, 4.9),
        (9.6, 5.1),
        (11.3, 6),
        (12.5, 8.2),
        (12.4, 10.6),
        (11.4, 13),
        (10.5, 14.6),
        (10.4, 19),
    ]
)
neck = curve(
    [
        (5.6, -4),
        (5.6, 0.5),
        (5.5, 2.6),
        (4.4, 4.2),
        (2.4, 5.6),
        (-1, 7),
        (-4, 8),
        (-4, 14),
        (20, 14),
        (20, 8),
        (17, 7),
        (13.6, 5.6),
        (11.6, 4.2),
        (10.5, 2.6),
        (10.4, 0.5),
        (10.4, -4),
    ]
)
torso = curve(
    [
        (4, -3),
        (3.4, 0.2),
        (1.4, 1.5),
        (-1, 3),
        (-3, 8),
        (-1, 8),
        (0.9, 6.2),
        (2.4, 5.0),
        (2.8, 7.2),
        (3.5, 11),
        (3.4, 14),
        (3.0, 19),
        (13, 19),
        (12.6, 14),
        (12.5, 11),
        (13.2, 7.2),
        (13.6, 5),
        (15.1, 6.2),
        (17, 8),
        (19, 8),
        (17, 3),
        (14.6, 1.5),
        (12.6, 0.2),
        (12, -3),
    ]
)
leg = curve(
    [
        (2.6, -3),
        (2.4, 2),
        (2.5, 6),
        (3.0, 9),
        (3.3, 11),
        (3.6, 14),
        (3.7, 19),
        (7.1, 19),
        (7.0, 14),
        (7.4, 11),
        (7.3, 8.6),
        (7.6, 5),
        (7.8, 1),
        (7.8, -3),
    ]
)
foot = curve(
    [
        (4.0, -3),
        (4.2, 2),
        (4.6, 6),
        (4.8, 9),
        (4.2, 11.1),
        (2.2, 12.8),
        (0.4, 14),
        (0.2, 15.2),
        (1.6, 15.7),
        (4.0, 15.5),
        (6.2, 14.7),
        (7.3, 13.2),
        (7.5, 11),
        (7.3, 8),
        (7.6, 4),
        (7.6, -3),
    ]
)
hand = [
    curve(
        [
            (18, -3),
            (13.6, 1.8),
            (11.3, 4.5),
            (8.6, 4.2),
            (5.7, 4.6),
            (3.5, 5.3),
            (3.6, 6.2),
            (5.6, 6.3),
            (7.2, 6.5),
            (5.2, 7.9),
            (3.7, 9.6),
            (3.1, 11.2),
            (3.7, 11.9),
            (4.6, 11.2),
            (4.4, 12.3),
            (5.0, 12.9),
            (6.0, 12.1),
            (6.1, 12.9),
            (6.9, 13.1),
            (7.7, 11.9),
            (8.3, 12.0),
            (9.3, 10.4),
            (10.3, 9.4),
            (12.4, 7.8),
            (13.8, 6.4),
            (20, 1),
        ]
    )
]


def one(out, name, c, a, w=None):
    save(c, a, name, out)
    if w:
        b, m = bandage(*w)
        sh = np.clip(blur(m, 0.35) * 1.2, 0, 1) * 0.45
        c, a = over(c, a, b * 0, sh * (1 - m))
        c, a = over(c, a, b, m)
        save(c, a, name + '-hurt', out)


def knuckles(c, a, flip):
    L = [((4.9, 11.0), (6.7, 8.6)), ((6.2, 11.9), (7.8, 9.5)), ((7.8, 11.7), (9.0, 10.0))]
    for p, q in L:
        if flip:
            p, q = (16 - p[0], p[1]), (16 - q[0], q[1])
        v = np.array(q) - p
        t = np.clip(((X - p[0]) * v[0] + (Y - p[1]) * v[1]) / (v @ v), 0, 1)
        g = np.hypot(X - p[0] - t * v[0], Y - p[1] - t * v[1])
        m = np.exp(-((g / 0.12) ** 2)) * 0.7
        c = mix(c, TAN * 1.1, m)
        a = np.maximum(a, m)
    return c, a


Q = 48


class Canvas:
    def __init__(s, w, h):
        s.w, s.h = w, h
        s.Y, s.X = np.mgrid[0 : h * Q, 0 : w * Q].astype(np.float32)
        s.X = (s.X + 0.5) / Q
        s.Y = (s.Y + 0.5) / Q

    def sd(s, polys, rnd=0):
        M = 2 * Q
        im = Image.new('L', (s.w * Q + 2 * M, s.h * Q + 2 * M))
        d = ImageDraw.Draw(im)
        for p in polys:
            d.polygon([(x * Q + M, y * Q + M) for x, y in p], fill=1)
        a = np.array(im) > 0
        if rnd:
            a = edt(a) > rnd * Q
            a = edt(~a) < rnd * Q
            a = edt(~a) < rnd * Q
            a = edt(a) > rnd * Q
        r = (edt(a) - edt(~a)) / Q
        return gf(r, 0.04 * Q)[M:-M, M:-M].astype(np.float32)

    def lit(s, h, base, spec=0.5, shin=30, amb=0.4):
        gy, gx = np.gradient(h * Q)
        n = np.stack([-gx, -gy, np.ones_like(h)], -1)
        n /= np.linalg.norm(n, axis=-1, keepdims=True)
        l = np.array([-0.45, -0.6, 0.72])
        l /= np.linalg.norm(l)
        v = l + [0, 0, 1]
        v /= np.linalg.norm(v)
        return (
            base * (amb + (1 - amb) * 1.35 * np.clip(n @ l, 0, 1))[..., None]
            + (spec * np.clip(n @ v, 0, 1) ** shin)[..., None]
        )

    def save(s, rgb, a, name, o, px=12):
        k = Q // px
        rgb = np.clip(rgb, 0, 1)
        a = np.clip(np.broadcast_to(a, rgb.shape[:2]), 0, 1)[..., None]
        p = np.concatenate([rgb * a, a], -1).reshape(s.h * px, k, s.w * px, k, 4).mean((1, 3))
        al = p[..., 3:]
        c = np.where(al > 0, p[..., :3] / np.maximum(al, 1e-6), 0)
        Image.fromarray(
            (np.concatenate([np.clip(c, 0, 1) ** (1 / 2.2), al], -1) * 255 + 0.5).astype(np.uint8)
        ).save(o / f'page-{name}.png', optimize=True)


def bevel(d, r, k=0.8):
    return k * r * np.sqrt(np.clip(1 - (1 - np.clip(d / r, 0, 1)) ** 2, 0, 1))


def metal(c, d, name, o):
    """A cast piece; its grey is laid over the page's own colour."""
    rng = np.random.default_rng(4)
    g = gf(rng.standard_normal(d.shape), (0.06 * Q, 0.7 * Q))
    g /= g.std()
    base = np.full(d.shape + (3,), 0.215, np.float32) * (1 + 0.06 * g)[..., None]
    rgb = c.lit(bevel(d, 1.5, 0.75) + 0.004 * g, base, 0.55, 26, 0.35)
    # The boxes of the Japanese FM Towns page lack the first and the last row.
    Canvas(c.w, c.h - 2).save(rgb[Q:-Q], sm(-0.05, 0.05, d)[Q:-Q], name, o)


def arc(cx, cy, r, a0, a1, n=40):
    return [(cx + r * math.cos(t), cy + r * math.sin(t)) for t in np.linspace(a0, a1, n)]


def paint_face(o):
    save(eye(7.2, 9.1, 0), 1, 'eye', o)
    save(eye(9.6, 9.75, 1.0), 1, 'eye-looking', o)
    for n, k in (('mouth-open', 'open'), ('mouth-chewing', 'half'), ('mouth-closed', 'shut')):
        c, a = mouth(k)
        save(c, a, n, o)


def paint_places(o):
    c, a = form(dist([neck]), TAN)
    save(c, a * (1 - sm(5.2, 7.6, Y)), 'neck', o)
    for n, f, w in (
        ('ready-hand', 0, (10.7, 4.9, 7.2, 6.6, -48, (10.2, 6.4), 1.9) + (21,)),
        ('action-hand', 1, (4.6, 4.3, 7.2, 6.2, 48, (5.0, 4.4), 1.9) + (22,)),
    ):
        w = (*w[:5], (*w[5], w[6]), w[7])
        s = hand if not f else [mirror(hand[0])]
        c, a = form(dist(s), TAN)
        c, a = knuckles(c, a, f)
        one(o, n, c, a, w)
    d = dist([head])
    c, a = form(d, TAN)
    one(o, 'head', c, a, (8, 7.1, 10.2, 3.7, -14, (4.9, 7.4, 1.7), 23))
    d = dist([torso])
    c, a = form(d, TAN)
    one(o, 'torso', c, a, (8, 11.4, 11.6, 4.6, 4, (9.4, 12.0, 1.9), 24))
    d = dist([leg])
    d = np.maximum(d, dist([mirror(leg)]))
    c, a = form(d, TAN)
    one(o, 'legs', c, a, (5.1, 11.7, 5.6, 5.6, -3, (4.9, 12.3, 1.7), 25))
    d = np.maximum(dist([foot]), dist([mirror(foot)]))
    c, a = form(d, TAN)
    one(o, 'feet', c, a, (11.2, 8.6, 6.0, 8.0, -10, (11.2, 8.2, 1.8), 26))

    # the hand on the attack button of a champion who carries nothing
    c, a = form(dist([mirror(hand[0])]), TAN * 0.45, fill=1.0)
    c, a = knuckles(c, a, 1)
    save(c, sm(0.5, 0.9, a), 'empty-hand', o)

    # belt things
    def belt(slope):
        y = 2.1 + slope * (X - 8)
        d = 1.35 - np.abs(Y - y)
        h = 0.5 * np.sqrt(np.clip(1 - (1 - np.clip(d / 0.7, 0, 1)) ** 2, 0, 1)) + 0.01 * noise(
            0.08, 41
        )
        b = (
            np.broadcast_to(lin(0.17, 0.13, 0.11), (N, N, 3))
            * (1 + 0.1 * noise(0.3, 42))[..., None]
        )
        st = np.exp(-(((np.abs(Y - y) - 0.95) / 0.07) ** 2)) * (np.abs(((X * 1.4) % 1) - 0.5) < 0.3)
        b = mix(b, lin(0.5, 0.4, 0.28), st * 0.8)
        return light(h, b, 0.25, 24, 0.35), sm(-0.05, 0.05, d) * 0.95

    def leather(sh, **k):
        return form(dist([curve(s) for s in sh]), LEATHER, **k)

    def stud(c, a, x, y):
        q = np.hypot(X - x, Y - y) / 0.62
        h = 0.6 * np.sqrt(np.clip(1 - q * q, 0, 1))
        g = light(h, np.broadcast_to(lin(0.72, 0.56, 0.30), (N, N, 3)), 0.9, 30, 0.3)
        return over(c, a, g, 1 - sm(0.9, 1.06, q))

    def seam(c, a, pts, w=0.1, op=0.75):
        m = np.zeros((N, N), np.float32)
        im = Image.new('L', (N, N))
        ImageDraw.Draw(im).line(
            [(x * U, y * U) for x, y in curve(pts, False)], fill=255, width=int(w * 2 * U)
        )
        m = blur(np.array(im) / 255.0, 0.05) * op
        return mix(c, LEATHER * 1.5, m), np.maximum(a, m)

    c, a = leather(
        [
            [
                (6.4, 4.2),
                (9.4, 4.3),
                (11.4, 5.6),
                (11.9, 9),
                (11.0, 13),
                (9.0, 15),
                (5.6, 15.4),
                (2.0, 14.8),
                (1.0, 13),
                (2.0, 9.4),
                (4.2, 6),
            ]
        ]
    )
    c, a = seam(c, a, [(3.4, 8.4), (5.2, 10.4), (7.6, 10), (10.6, 6.8)])
    c, a = stud(c, a, 5.6, 11.2)
    b = belt(-0.12)
    save(*over(c, a, *b), 'pouch-1', o)
    c, a = leather(
        [
            [
                (3.9, 4.2),
                (7.9, 4.0),
                (13, 9.4),
                (18, 15),
                (14, 20),
                (9.9, 15.6),
                (6.2, 11.2),
                (3.9, 8.8),
            ]
        ]
    )
    c, a = seam(c, a, [(6.2, 4.4), (6.4, 9.4), (10.6, 14.6), (13, 17.4)])
    b = belt(0.13)
    save(*over(c, a, *b), 'quiver', o)
    c, a = leather(
        [
            [
                (2.4, 3.2),
                (8, 2.5),
                (13.6, 3.2),
                (14.5, 5.5),
                (14.4, 11.5),
                (13.4, 14),
                (8, 14.7),
                (2.6, 14),
                (1.6, 11.5),
                (1.5, 5.5),
            ]
        ]
    )
    c, a = seam(c, a, [(2.0, 5.8), (4.6, 7.4), (8.5, 8.3), (11.6, 7.4), (14.0, 5.8)])
    c, a = stud(c, a, 8.5, 10.1)
    save(c, a, 'pouch-2', o)


def paint_controls(o):
    up = lambda cx, y0, w: [
        (cx, y0),
        (cx + 8.6, y0 + 8.9),
        (cx + 5.5, y0 + 8.9),
        (cx + 5.5, y0 + 14.9),
        (cx - 5.5, y0 + 14.9),
        (cx - 5.5, y0 + 8.9),
        (cx - 8.6, y0 + 8.9),
    ]
    c = Canvas(27, 21)
    metal(c, c.sd([up(13.5, 2, 0)], 0.45), 'forward', o)
    metal(c, c.sd([[(x, 21 - y) for x, y in up(13.5, 2, 0)]], 0.45), 'back', o)
    left = [(6, 10.5), (15, 1.9), (15, 5.0), (21, 5.0), (21, 16), (15, 16), (15, 19.1)]
    c = Canvas(28, 21)
    metal(c, c.sd([left], 0.45), 'left', o)
    metal(c, c.sd([[(28 - x, y) for x, y in left]], 0.45), 'right', o)
    # the party turns on the spot: a bent arrow
    R = 7.6
    r = 3.5
    cx, cy = 13.2, 12.4
    band = arc(cx, cy, R, math.radians(62), math.radians(-118)) + arc(
        cx, cy, r, math.radians(-118), math.radians(62)
    )
    m = math.radians(-118)
    t = (math.sin(m), -math.cos(m))
    mid = (R + r) / 2
    px, py = cx + mid * math.cos(m), cy + mid * math.sin(m)
    hd = [
        (px + 4.3 * math.cos(m) - 0.2 * t[0], py + 4.3 * math.sin(m) - 0.2 * t[1]),
        (px - 4.3 * math.cos(m) - 0.2 * t[0], py - 4.3 * math.sin(m) - 0.2 * t[1]),
        (px + 5.6 * t[0], py + 5.6 * t[1]),
    ]
    metal(c, c.sd([band, hd], 0.25), 'turn-left', o)
    f = lambda p: [(28 - x, y) for x, y in p]
    metal(c, c.sd([f(band), f(hd)], 0.25), 'turn-right', o)
    # diskette, 9x9
    c = Canvas(9, 9)
    X, Y = c.X, c.Y
    S = lambda *p: c.sd([list(p)], 0)
    rect = lambda x0, y0, x1, y1: [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]
    d = c.sd([[(0.1, 0.1), (8, 0.1), (8.9, 1), (8.9, 8.9), (0.1, 8.9)]], 0.25)
    rgb = c.lit(bevel(d, 0.4), np.broadcast_to(lin(0.10, 0.20, 0.72), X.shape + (3,)), 0.35, 30)
    s = c.sd([rect(1.9, 0.1, 6.9, 3.9)], 0.12)
    br = 0.03 * gf(np.random.default_rng(1).standard_normal(X.shape), (1, 40)) * 8
    sh = c.lit(
        bevel(s, 0.25),
        np.broadcast_to(lin(0.74, 0.76, 0.79), X.shape + (3,)) * (1 + br)[..., None],
        0.6,
        30,
    )
    rgb = rgb * (1 - 0.5 * np.exp(-np.clip(-s, 0, 9) / 0.15) * (s < 0))[..., None]
    rgb = mix(rgb, sh, sm(-0.03, 0.03, s))
    w = c.sd([rect(4.9, 0.8, 5.95, 3.1)], 0.1)
    rgb = mix(
        rgb, lin(0.07, 0.12, 0.42) * (0.6 + 0.5 * sm(0.8, 3, Y))[..., None], sm(-0.03, 0.03, w)
    )
    l = c.sd([rect(1.1, 4.9, 7.9, 8.9)], 0.15)
    lab = c.lit(
        bevel(l, 0.15, 0.5), np.broadcast_to(lin(0.95, 0.94, 0.90), X.shape + (3,)), 0.05, 10, 0.5
    )
    ln = np.zeros_like(X)
    for y in (6.0, 6.9, 7.8):
        ln += np.exp(-(((Y - y) / 0.07) ** 2)) * (X > 1.7) * (X < 7.3)
    lab = mix(lab, lin(0.45, 0.55, 0.78), np.clip(ln, 0, 1) * 0.8)
    rgb = mix(rgb, lab, sm(-0.03, 0.03, l))
    c.save(rgb, sm(-0.05, 0.05, d), 'disk', o, 16)
    # music, 9x9: an eighth note
    c = Canvas(9, 9)
    X, Y = c.X, c.Y
    head = np.hypot(
        (X - 2.9) * 0.93 + (Y - 6.5) * 0.36, ((Y - 6.5) * 0.93 - (X - 2.9) * 0.36) * 1.45
    )
    stem = [(4.1, 0.7), (4.9, 0.7), (4.9, 6.4), (4.1, 6.4)]
    flag = [(4.5, 0.7), (5.4, 0.8), (8.3, 1.5), (8.3, 2.6), (5.4, 2.1), (4.5, 2.1)]
    beam = [(4.5, 3.0), (7.2, 3.6), (7.2, 4.6), (4.5, 4.1)]
    d = np.maximum(c.sd([stem, flag, beam], 0.08), 1.75 - head)
    shadow = gf(np.roll(sm(-0.1, 0.1, d), (int(0.6 * Q), int(0.6 * Q)), (0, 1)), 0.14 * Q) * 0.8
    rgb = c.lit(
        bevel(d, 0.6), np.broadcast_to(lin(0.95, 0.68, 0.14), X.shape + (3,)), 0.7, 26, 0.35
    )
    al = sm(-0.04, 0.04, d)
    c.save(rgb * al[..., None], np.maximum(al, shadow), 'music', o, 16)
    # close, 9x9
    d = c.sd([rect(0.05, 0.05, 8.95, 8.95)], 0.5)
    rgb = c.lit(
        bevel(d, 0.7),
        np.broadcast_to(lin(0.80, 0.07, 0.06), X.shape + (3,)) * (1.15 - 0.03 * Y)[..., None],
        0.35,
        26,
    )
    cr = [
        [(1.2, 2.4), (2.4, 1.2), (7.8, 6.6), (6.6, 7.8)],
        [(7.8, 2.4), (6.6, 1.2), (1.2, 6.6), (2.4, 7.8)],
    ]
    x = c.sd(cr, 0.2)
    rgb = (
        rgb
        * (
            1
            - 0.55
            * np.exp(
                -np.clip(-c.sd([[(a + 0.2, b + 0.25) for a, b in p] for p in cr], 0.2), 0, 9) / 0.25
            )
            * (x < 0)
        )[..., None]
    )
    rgb = mix(
        rgb,
        c.lit(bevel(x, 0.5), np.broadcast_to(lin(0.96, 0.95, 0.93), X.shape + (3,)), 0.2, 20, 0.5),
        sm(-0.03, 0.03, x),
    )
    c.save(rgb, sm(-0.05, 0.05, d), 'close', o, 16)
    # sleep: three Zs on a green plate, 19x11
    c = Canvas(19, 11)
    X, Y = c.X, c.Y
    d = c.sd([rect(1.05, 1.05, 17.95, 9.95)], 0.5)
    rgb = c.lit(
        bevel(d, 0.7),
        np.broadcast_to(lin(0.10, 0.56, 0.16), X.shape + (3,)) * (1.2 - 0.04 * Y)[..., None],
        0.3,
        26,
    )
    al = sm(-0.05, 0.05, d)

    def zed(x, y, w, h, t):
        return [
            (x, y),
            (x + w, y),
            (x + w, y + t * 0.95),
            (x + t * 1.55, y + h - t),
            (x + w, y + h - t),
            (x + w, y + h),
            (x, y + h),
            (x, y + h - t * 0.95),
            (x + w - t * 1.55, y + t),
            (x, y + t),
        ]

    for x, y, w, h, t in (
        (0.75, 6.35, 4.3, 4.0, 1.0),
        (5.9, 3.3, 5.2, 4.9, 1.15),
        (12.0, 0.75, 6.1, 6.1, 1.35),
    ):
        z = c.sd([zed(x, y, w, h, t)], 0.1)
        edge = sm(-0.55, -0.35, z)
        rgb = mix(rgb, lin(0.03, 0.04, 0.03), edge * 0.95)
        al = np.maximum(al, edge)
        rgb = mix(
            rgb,
            c.lit(
                bevel(z, 0.45),
                np.broadcast_to(lin(0.98, 0.84, 0.12), X.shape + (3,)),
                0.5,
                24,
                0.45,
            ),
            sm(-0.03, 0.03, z),
        )
    c.save(rgb, al, 'sleep', o, 16)


def wood(c, seed):
    """A board with slanting grain, worn at its edges."""
    X, Y = c.X, c.Y
    g = np.random.default_rng(seed)
    t = math.radians(-52 + g.uniform(-4, 4))
    H = X.shape
    a = X * math.cos(t) + Y * math.sin(t)
    b = -X * math.sin(t) + Y * math.cos(t)
    w = gf(g.standard_normal(H), 1.6 * Q)
    w /= w.std()
    w2 = gf(g.standard_normal(H), 0.5 * Q)
    w2 /= w2.std()
    b = b + 0.60 * w + 0.045 * w2
    line = np.interp(b * 9, np.arange(-400, 400), gf(g.standard_normal(800), 0.8))
    fine = np.interp(b * 26, np.arange(-1200, 1200), gf(g.standard_normal(2400), 0.7))
    line /= line.std()
    fine /= fine.std()
    pore = gf(g.standard_normal(H), (0.02 * Q, 0.02 * Q))
    streak = np.interp(b * 33, np.arange(-1500, 1500), g.standard_normal(3000)) * np.clip(
        np.sin(a * 1.3 + b * 5) + 0.2, 0, 1
    )
    d = c.sd([[(0.1, 0.1), (c.w - 0.1, 0.1), (c.w - 0.1, c.h - 0.1), (0.1, c.h - 0.1)]], 0.35)
    tone = mix(
        np.broadcast_to(lin(0.60, 0.35, 0.13), H + (3,)),
        lin(0.30, 0.15, 0.06),
        np.clip(0.42 + 0.25 * line + 0.13 * fine, 0, 1),
    )
    tone = mix(tone, lin(0.76, 0.48, 0.19), np.clip(0.25 * line - 0.1 * fine + 0.1 * w, 0, 1) * 0.6)
    crack = np.clip(-line - 1.35, 0, 1) * np.clip(w2 + 0.3, 0, 1)
    tone = mix(tone, lin(0.08, 0.04, 0.02), np.clip(crack * 1.8, 0, 1))
    h = bevel(d, 0.9, 0.7) + 0.025 * line + 0.012 * fine + 0.006 * streak - 0.10 * crack
    rgb = c.lit(h, tone, 0.10, 14, 0.38)
    e = np.exp(-np.clip(d, 0, 9) / 0.35)
    rgb = rgb * (1 - 0.35 * e * ((X > c.w - 2) | (Y > c.h - 2)))[..., None]
    return rgb, sm(-0.05, 0.05, d)


def steel(c, rgb, d, bright, seed=4):
    g = np.random.default_rng(seed)
    X, Y = c.X, c.Y
    n = gf(g.standard_normal(X.shape), (0.05 * Q, 0.9 * Q))
    n /= n.std()
    m = gf(g.standard_normal(X.shape), 0.5 * Q)
    m /= m.std()
    k = int(0.55 * Q)
    sh = np.roll(np.roll(sm(-0.25, 0.1, d), k, 0), k, 1)
    sh = gf(sh, 0.28 * Q)
    rgb = rgb * (1 - 0.72 * np.clip(sh, 0, 1))[..., None]
    rgb = mix(rgb, lin(0.10, 0.10, 0.11), sm(-0.24, -0.10, d))
    base = (
        np.broadcast_to(lin(0.60, 0.62, 0.65) * bright, X.shape + (3,))
        * (1 + 0.05 * n + 0.07 * m)[..., None]
    )
    sheen = 0.16 * np.exp(-(((((X + Y * 0.9) - 13) % 9 - 4.5) / 1.1) ** 2))
    return mix(
        rgb,
        c.lit(bevel(d, 1.0, 0.8) + 0.004 * n, base, 0.75, 34, 0.34) + sheen[..., None] * 0.5,
        sm(-0.03, 0.03, d),
    )


def paint_boards(o, W=29, H=23):
    up = lambda cx, y0: [
        (cx, y0),
        (cx + 9, y0 + 9.3),
        (cx + 5.3, y0 + 9.3),
        (cx + 5.3, y0 + 14.4),
        (cx - 5.3, y0 + 14.4),
        (cx - 5.3, y0 + 9.3),
        (cx - 9, y0 + 9.3),
    ]
    left = [
        (4.6, H / 2 - 0.3),
        (14, 1.9),
        (14, 5.0),
        (20.4, 5.0),
        (20.4, H - 5.6),
        (14, H - 5.6),
        (14, H - 2.5),
    ]
    R, r = 7.6, 3.4
    cx, cy = 13.2, 13.0
    q = math.radians(-118)
    band = arc(cx, cy, R, math.radians(62), q) + arc(cx, cy, r, q, math.radians(62))
    t = (math.sin(q), -math.cos(q))
    m = (R + r) / 2
    px, py = cx + m * math.cos(q), cy + m * math.sin(q)
    hd = [
        (px + 4.4 * math.cos(q) - 0.2 * t[0], py + 4.4 * math.sin(q) - 0.2 * t[1]),
        (px - 4.4 * math.cos(q) - 0.2 * t[0], py - 4.4 * math.sin(q) - 0.2 * t[1]),
        (px + 5.7 * t[0], py + 5.7 * t[1]),
    ]
    f = lambda p: [(W - 0.6 - x, y) for x, y in p]
    u = up(13.6, 2.4)
    for i, (n, s, rn) in enumerate(
        (
            ('turn-left', [band, hd], 0.25),
            ('forward', [u], 0.35),
            ('turn-right', [f(band), f(hd)], 0.25),
            ('left', [left], 0.35),
            ('back', [[(x, H - 0.6 - y) for x, y in u]], 0.35),
            ('right', [f(left)], 0.35),
        )
    ):
        c = Canvas(W, H)
        rgb, a = wood(c, 20 + i)
        d = c.sd(s, rn)
        c.save(steel(c, rgb, d, 1.0), a, 'board-' + n, o)
        c.save(steel(c, rgb * 0.8, d, 1.7), a, 'board-' + n + '-pressed', o)


def framed(o, name, W):
    """A button in a steel frame on black, and the same one pressed in."""
    H = 13
    c = Canvas(W, H)
    X, Y = c.X, c.Y
    R = lambda a, b, e, f: c.sd([[(a, b), (e, b), (e, f), (a, f)]], 0.15)
    im = np.asarray(Image.open(o / f'page-{name}.png').convert('RGBA'), np.float32) / 255
    for down in (0, 1):
        out = R(1.05, 1.05, W - 1.05, H - 1.05)
        inn = R(
            1.95 + 0.25 * down, 1.95 + 0.25 * down, W - 1.95 + 0.25 * down, H - 1.95 + 0.25 * down
        )
        g = np.stack(
            [gf(np.random.default_rng(6).standard_normal(X.shape), (0.05 * Q, 0.6 * Q))] * 3, -1
        )
        g /= g.std()
        rgb = c.lit(
            bevel(np.minimum(out, -inn + 0.0), 0.45, 0.9 if not down else -0.6),
            np.broadcast_to(lin(0.58, 0.59, 0.62), X.shape + (3,)) * (1 + 0.05 * g),
            0.6,
            26,
            0.35,
        ) * (1 - 0.45 * down)
        fill = c.lit(
            bevel(inn, 0.3, 0.3),
            np.broadcast_to(
                lin(0.34, 0.18, 0.08) if name == 'music' else lin(0.12, 0.12, 0.13), X.shape + (3,)
            ),
            0.15,
            20,
            0.45,
        )
        x0, y0, w, h = (2 + 0.25 * down, 2 + 0.25 * down, W - 4, H - 4)
        u = np.clip((X - x0) / w * im.shape[1], 0, im.shape[1] - 1).astype(int)
        v = np.clip((Y - y0) / h * im.shape[0], 0, im.shape[0] - 1).astype(int)
        q = im[v, u]
        al = q[..., 3:] * ((X > x0) & (X < x0 + w) & (Y > y0) & (Y < y0 + h))[..., None]
        pic = q[..., :3] ** 2.2
        if down:
            pic = pic * 0.62 if name != 'music' else pic.mean(-1, keepdims=True) * 0.8
        fill = fill * (1 - al) + pic * al
        fill = fill * (1 - 0.5 * np.exp(-np.clip(inn, 0, 9) / 0.18))[..., None]
        rgb = mix(rgb, fill, sm(-0.03, 0.03, inn))
        rgb = mix(np.zeros_like(rgb), rgb, sm(-0.05, 0.05, out))
        c.save(rgb, 1, 'framed-' + name + ('-pressed' if down else ''), o, 16)


def paint_hand_buttons(o):
    """The wooden buttons for the hands, and the hands shown when they are empty."""
    c = Canvas(21, 21)
    rgb, a = wood(c, 31)
    c.save(rgb, a, 'board-blank', o)
    edge = np.minimum(np.minimum(c.X, c.Y), np.minimum(21 - c.X, 21 - c.Y))
    c.save(rgb * (0.78 * sm(0.3, 1.6, edge))[..., None], a, 'board-blank-pressed', o)
    for name, shape in (('glove-1', hand[0]), ('glove-2', mirror(hand[0]))):
        c, a = form(dist([shape]), lin(0.66, 0.66, 0.67), fill=1.0)
        c, a = knuckles(c, a, name == 'glove-2')
        save(mix(c, c.mean(-1, keepdims=True), np.ones_like(a)), sm(0.5, 0.9, a), name, o)


def paint_dm2(o):
    paint_boards(o)
    paint_hand_buttons(o)
    for n, w in (('music', 13), ('disk', 13), ('sleep', 21), ('close', 13)):
        framed(o, n, w)
    save(eye(7.6, 9.0, 0.35, BROWN, 0.55), 1, 'eye-brown', o)
    save(eye(9.7, 9.5, 1.1, BROWN, 0.55), 1, 'eye-brown-looking', o)
    for n, k in (('mouth-pale-open', 'half'), ('mouth-pale-closed', 'shut')):
        c, a = mouth(k, (0.74, 0.44, 0.37))
        save(c * a[..., None] + lin(0.22, 0.14, 0.10) * (1 - a[..., None]), 1, n, o)


def paint_words(o):
    """FOOD and WATER with the shadow two pixels down and right. The display
    gives them the page's own color, so the letters are grey: 128 is that color."""
    from PIL import ImageDraw, ImageFilter, ImageFont
    font = ImageFont.truetype('DejaVuSerif-Bold.ttf', 400)
    for name, text, wide in (('food', 'FOOD', 32), ('water', 'WATER', 43)):
        c = Canvas(wide + 3, 9)
        left, top, right, bottom = font.getbbox(text)
        im = Image.new('L', (right - left, bottom - top))
        ImageDraw.Draw(im).text((-left, -top), text, 255, font)
        im = im.resize((wide * Q, 7 * Q), Image.LANCZOS)
        letter = np.zeros_like(c.X)
        letter[:7 * Q, :wide * Q] = np.asarray(im) / 255.0
        shadow = np.zeros_like(letter)
        shadow[3 * Q // 2:, 3 * Q // 2:] = letter[:-3 * Q // 2, :-3 * Q // 2]
        depth = Image.fromarray(np.uint8(letter * 255)).filter(ImageFilter.GaussianBlur(Q * 0.28))
        depth = np.asarray(depth) / 255.0
        lift = (np.roll(depth, Q // 5, (0, 1)) - np.roll(depth, -Q // 5, (0, 1))) * 0.35
        grey = np.clip(128 / 255 - lift, 0.3, 0.75) ** 2.2 * letter
        c.save(np.repeat(grey[..., None], 3, 2), np.maximum(letter, 0.8 * shadow), 'word-' + name, o)


def paint_figure(o, name, w, h, put):
    """A champion seen from above, sword and shield ready. Cloth and shield are
    pure grey, which the display turns into the champion's own color. `put`
    takes a place of the picture to its place on the figure that faces up."""
    from PIL import ImageFilter
    q = Q // 2
    yy, xx = (np.mgrid[0:h * q, 0:w * q] + 0.5) / q
    xx, yy = put(xx, yy)

    def soft(a, s):
        im = Image.fromarray(np.uint8(np.clip(a, 0, 1) * 255)).filter(ImageFilter.GaussianBlur(s * q))
        return np.asarray(im) / 255.0

    def line(points, r0, r1):
        """Rounded tube along points, from radius r0 to r1: height, or -1."""
        best = np.full(xx.shape, -1.0)
        n = len(points) - 1
        for k, ((x0, y0), (x1, y1)) in enumerate(zip(points, points[1:])):
            dx, dy = x1 - x0, y1 - y0
            t = np.clip(((xx - x0) * dx + (yy - y0) * dy) / (dx * dx + dy * dy), 0, 1)
            r = r0 + (r1 - r0) * (k + t) / n
            d = np.hypot(xx - x0 - t * dx, yy - y0 - t * dy)
            best = np.maximum(best, np.where(d < r, np.sqrt(np.clip(r * r - d * d, 0, None)), -1))
        return best

    def dome(x, y, rx, ry, top):
        d = ((xx - x) / rx) ** 2 + ((yy - y) / ry) ** 2
        return np.where(d < 1, top * np.sqrt(np.clip(1 - d, 0, None)), -1)
    grain = np.random.default_rng(5).random(xx.shape)
    fine, rough = soft(grain, 0.05), soft(grain, 0.16)
    fine, rough = (fine - 0.5) * 3, (rough - 0.5) * 9
    turn = np.arctan2(yy - 10.1, xx - 9.0) + 0.45 * np.hypot(xx - 9.0, yy - 10.1)
    strand = np.sin(turn * 17 + rough * 5) + 0.6 * np.sin(turn * 41 + rough * 9)
    grey = lambda v: (v, v, v)
    skin, steel, leather, hair = (0.80, 0.55, 0.42), (0.70, 0.74, 0.80), (0.34, 0.19, 0.09), (0.30, 0.15, 0.06)
    arch = [(8.0 + k, 6.5 - 1.5 * math.sin(math.pi * k / 10)) for k in range(11)]
    parts = [  # height, base height, color, roughness of the surface
        (line([(5.2, 3.4), (11.8, 0.3)], 0.62, 0.3), 1.0, steel, 0.2 * fine),
        (line([(3.9, 2.4), (6.0, 5.0)], 0.36, 0.36), 1.3, (0.72, 0.52, 0.16), fine * 0.3),
        (line([(3.0, 9.0), (1.6, 7.6), (3.2, 4.9)], 1.35, 0.95), 0.5, skin, rough * 0.3),
        (line([(3.1, 5.5), (4.0, 4.2)], 1.15, 1.05), 0.8, leather, rough),
        (dome(4.6, 3.9, 1.0, 0.9, 0.9), 1.3, skin, rough * 0.3),
        (line([(15.9, 9.4), (17.0, 8.0), (15.2, 6.6), (13.2, 6.7)], 1.3, 0.85), 0.5, skin, rough * 0.3),
        (line(arch, 0.85, 0.85), 1.2, grey(0.42), fine * 0.5 + np.sin(xx * 6) * 0.12),
        (dome(9.3, 10.4, 7.9, 3.5, 2.0), 1.0, grey(0.40), rough * 1.5 + np.sin(xx * 2.6 + rough * 2) * 0.5),
        (dome(3.2, 9.6, 2.3, 1.9, 1.3), 1.9, grey(0.43), rough * 1.4),
        (dome(15.5, 9.8, 2.2, 1.8, 1.3), 1.9, grey(0.43), rough * 1.4),
        (dome(9.2, 10.5, 2.75, 2.85, 2.4), 3.0, hair, strand * 0.45 + rough * 1.2),
    ]
    rgb = np.zeros(xx.shape + (3,))
    alpha = np.zeros(xx.shape)
    for height, base, color, bump in parts:
        mask = soft((height > 0) * 1.0, 0.03)
        z = np.where(height > 0, height, 0) + base + 0.06 * bump
        gy, gx = np.gradient(z, 1.0 / q)
        n = np.dstack([-gx, -gy, np.full(z.shape, 1.1)])
        n /= np.linalg.norm(n, axis=2, keepdims=True)
        sun = np.clip(n @ (np.array([-0.5, -0.62, 0.60]) / np.linalg.norm([-0.5, -0.62, 0.60])), 0, 1)
        shade = 0.42 + 0.85 * sun + 0.12 * bump * (height > 0)
        glint = sun ** 24 * (0.9 if color is steel else 0.10)
        shadow = soft((height > 0) * 1.0, 0.35)
        shadow = np.pad(shadow, ((q // 2, 0), (2 * q // 5, 0)))[:h * q, :w * q]
        rgb *= (1 - 0.55 * shadow)[..., None]
        piece = np.clip(np.array(color) * shade[..., None] + glint[..., None], 0, 1)
        if color[0] == color[1] == color[2]:
            piece = np.repeat(piece[..., :1], 3, 2)
        else:
            piece[..., 0] = np.minimum(piece[..., 0], 0.96)  # Never pure grey.
        rgb = np.where((mask > 0.5)[..., None], piece, rgb)
        alpha = np.maximum(alpha, mask)
    out = np.dstack([rgb, alpha])
    Image.fromarray(np.uint8(np.clip(out, 0, 1) * 255 + 0.5), 'RGBA').save(o / f'page-{name}.png', optimize=True)



def paint_marchers(o):
    """The champions of DM1 and CSB, facing up, right, down and left."""
    for i, put in enumerate((
        lambda x, y: (x - 0.1, y), lambda x, y: (9.4 + (y - 7.0) / 0.77, 10.5 - (x - 2.9) / 0.77),
        lambda x, y: (18.95 - x, 14.1 - y), lambda x, y: (9.4 - (y - 7.0) / 0.77, 10.5 + (x - 16.1) / 0.77),
    )):
        paint_figure(o, f'champion-{i}', 19, 14, put)


def paint_squad(o):
    """Dungeon Master II's party board: six grounds, the figures that face the
    four ways, and the bubble and the hand in the corners."""
    for i, put in enumerate((
        lambda x, y: (x - 0.3, y - 1.7), lambda x, y: (y + 0.7, 12.0 - x),
        lambda x, y: (17.6 - x, 13.4 - y), lambda x, y: (16.2 - y, x - 3.2),
    )):
        paint_figure(o, f'squad-champion-{i}', 19, 19, put)
    for i, paint in enumerate((cloud_ground, sand_ground, earth_ground, cobble_ground,
                               lambda c: cobble_ground(c, True), grass_ground)):
        c = Canvas(43, 43)
        rgb = paint(c)
        x, y = np.abs(c.X - 21.5), np.abs(c.Y - 21.5)
        cross = np.exp(-(np.minimum(x, y) / 0.35) ** 2) * (i != 0)
        rgb = rgb * (1 - 0.30 * cross)[..., None]
        # A dent in the middle of each side, and worn edges.
        dent = np.minimum(np.hypot(x, 23.0 - y), np.hypot(23.0 - x, y)) - 2.6
        edge = np.minimum(21.5 - np.maximum(x, y) + 0.25 * crumble(c, 0.5, 90 + i), dent)
        if i == 0:
            edge = np.minimum(edge, 8.0 - np.hypot(np.maximum(x - 13.5, 0), np.maximum(y - 13.5, 0))
                              + 0.5 * np.sin(c.X * 1.3) * np.sin(c.Y * 1.3))
        rgb = rgb * (0.35 + 0.65 * sm(0.0, 1.3, edge))[..., None]
        c.save(rgb, sm(0.0, 0.3, edge), f'squad-ground-{i}', o, 8)
    paint_corners(o)


def crumble(c, size, seed):
    """Smooth noise over a canvas, one grain `size` source pixels wide."""
    a = np.random.default_rng(seed).standard_normal(c.X.shape).astype(np.float32)
    a = gf(a, size * Q, mode='wrap')
    return a / a.std()


def sand_ground(c):
    ripple = np.sin(c.Y * 1.5 + c.X * 0.35 + 1.1 * crumble(c, 3.0, 11)) * 0.12
    h = ripple + 0.10 * crumble(c, 1.2, 12) + 0.018 * crumble(c, 0.10, 13) + 0.03 * crumble(c, 0.3, 14)
    tone = lin(0.68, 0.47, 0.20) * (1 + 0.07 * crumble(c, 1.6, 15) + 0.05 * crumble(c, 0.1, 16))[..., None]
    return c.lit(h, tone, 0.05, 12, 0.45)


def stones(c, count, seed, least, most):
    """Scattered pebbles: height and a number for each."""
    r = np.random.default_rng(seed)
    h, n = np.zeros_like(c.X), np.zeros_like(c.X)
    for _ in range(count):
        x, y, size, turn, long = (*r.uniform(1, 42, 2), r.uniform(least, most), r.uniform(0, 3.1), r.uniform(0.6, 1))
        dx, dy = c.X - x, c.Y - y
        u = (dx * math.cos(turn) + dy * math.sin(turn)) / size
        v = (dy * math.cos(turn) - dx * math.sin(turn)) / size / long
        d = 1 - u * u - v * v
        on = d > 0
        h[on] = np.maximum(h[on], size * 0.8 * np.sqrt(d[on]))
        n[on] = r.uniform(0.7, 1.2)
    return h, n


def earth_ground(c):
    h = 0.20 * crumble(c, 1.4, 21) + 0.09 * crumble(c, 0.45, 22) + 0.03 * crumble(c, 0.14, 23)
    tone = lin(0.44, 0.25, 0.10) * (1 + 0.14 * crumble(c, 1.8, 24) + 0.10 * crumble(c, 0.3, 25))[..., None]
    up, n = stones(c, 150, 26, 0.22, 0.75)
    grey = lin(0.46, 0.43, 0.39) * (n * (1 + 0.07 * crumble(c, 0.2, 27)))[..., None]
    tone = np.where((up > 0)[..., None], grey, tone)
    return c.lit(h + up, tone, 0.07, 14, 0.38)


def cobble_ground(c, wet=False):
    """Rounded stones, each around its own point of a jittered grid."""
    r = np.random.default_rng(31)
    points = [(i * 4.9 + (j % 2) * 2.4 + r.uniform(-1, 1), j * 4.4 + r.uniform(-0.9, 0.9))
              for j in range(-1, 11) for i in range(-1, 10)]
    bent = c.X + 0.22 * crumble(c, 0.9, 32), c.Y + 0.22 * crumble(c, 0.9, 33)
    d = np.stack([np.hypot(bent[0] - x, bent[1] - y) for x, y in points])
    order = np.argpartition(d, 1, 0)[:2]
    near, next_ = np.take_along_axis(d, order, 0)
    gap = next_ - near
    shade = r.uniform(0.75, 1.15, len(points))[order[0]]
    h = 1.5 * np.sqrt(np.clip(gap - (0.75 if wet else 0.35), 0, 3) / 3) + 0.06 * crumble(c, 0.5, 34)
    h = h + 0.022 * crumble(c, 0.12, 35)
    tone = lin(0.50, 0.50, 0.50) * (shade * (1 + 0.07 * crumble(c, 0.25, 36)))[..., None]
    joint = 1 - sm(0.3, 0.8, gap) if not wet else 1 - sm(0.65, 1.1, gap)
    if wet:
        wave = 0.12 * np.sin(c.X * 2.1 + 1.4 * crumble(c, 0.9, 37)) * np.sin(c.Y * 1.8 + c.X)
        water = c.lit(wave, lin(0.06, 0.20, 0.50) * (1 + 0.15 * crumble(c, 1.0, 38))[..., None], 0.9, 60, 0.6)
        return mix(c.lit(h, tone, 0.18, 24, 0.38), water, joint)
    return c.lit(h, mix(tone, lin(0.20, 0.19, 0.17), joint), 0.14, 20, 0.38)


def grass_ground(c):
    ground = earth_ground(c)
    r = np.random.default_rng(41)
    thick = crumble(c, 2.4, 42)
    im = Image.fromarray(np.uint8(np.clip(ground, 0, 1) ** (1 / 2.2) * 255))
    d = ImageDraw.Draw(im)
    for _ in range(7500):
        x, y = r.uniform(0, 43, 2)
        t = thick[min(int(y * Q), thick.shape[0] - 1), min(int(x * Q), thick.shape[1] - 1)]
        if t < r.uniform(-1.3, 0.5):
            continue
        turn, long = r.uniform(0, 6.3), r.uniform(0.5, 1.6)
        bx, by = x + long * math.cos(turn), y + long * math.sin(turn)
        v = r.uniform(0.55, 1.15)
        color = tuple(int(255 * v * k) for k in (r.uniform(0.20, 0.38), 0.50, 0.12))
        side = (-math.sin(turn) * 0.13, math.cos(turn) * 0.13)
        d.polygon([((x + side[0] + 0.2) * Q, (y + side[1] + 0.25) * Q), ((x - side[0] + 0.2) * Q, (y - side[1] + 0.25) * Q),
                   ((bx + 0.2) * Q, (by + 0.25) * Q)], fill=(18, 22, 6))
        d.polygon([((x + side[0]) * Q, (y + side[1]) * Q), ((x - side[0]) * Q, (y - side[1]) * Q), (bx * Q, by * Q)],
                  fill=color)
    return (np.asarray(im) / 255.0) ** 2.2


def cloud_ground(c):
    """The world of clouds: puffs in blue and white."""
    r = np.random.default_rng(51)
    h = np.zeros_like(c.X)
    for _ in range(70):
        x, y, size = *r.uniform(2, 41, 2), r.uniform(3, 7)
        d = 1 - ((c.X - x) ** 2 + (c.Y - y) ** 2) / size ** 2 + 0.06 * crumble(c, 0.8, int(r.integers(1 << 30)))
        h = np.maximum(h, np.sqrt(np.clip(d, 0, None)) * size * 0.42 + r.uniform(0, 1.2) * (d > 0))
    h = gf(h, 0.35 * Q)
    high = np.clip((h - h.min()) / (h.max() - h.min()), 0, 1)
    tone = mix(np.broadcast_to(lin(0.08, 0.16, 0.62), c.X.shape + (3,)), lin(0.62, 0.72, 0.92), sm(0.45, 1.0, high))
    return c.lit(h, tone, 0.08, 10, 0.55)


def paint_corners(o):
    """The bubble that casts spells and the hand that leads, above and below.
    The display mirrors them for the other two corners."""
    for low in (0, 1):
        for name in ('ready', 'chosen'):
            c = Canvas(18, 13)
            shape = curve([(0.4, 5.6), (1.6, 1.6), (5.4, 0.4), (9.0, 1.7), (10.9, 5.0), (12.3, 8.1), (14.8, 10.0),
                                (17.6, 10.9), (13.6, 11.5), (9.4, 10.7), (5.4, 11.7), (1.5, 10.0)])
            if low:
                shape = [(x, 13 - y) for x, y in shape]
            d = c.sd([shape])
            q = np.clip(d / 2.2, 0, 1)
            h = 2.0 * np.sqrt(np.clip(1 - (1 - q) ** 2, 0, 1))
            rgb = c.lit(h, np.broadcast_to(lin(0.90, 0.89, 0.85), c.X.shape + (3,)), 0.25, 30, 0.5)
            y = 13 - c.Y if low else c.Y
            if name == 'ready':
                up = (c.Y - 3.0) / 4.6
                mark = np.minimum(0.95 - 0.30 * np.clip(up, 0, 1) - np.abs(c.X - 6.0), 0.5 - np.abs(up - 0.5) - 0.0)
                mark = np.maximum(mark, 0.85 - np.hypot(c.X - 6.0, c.Y - 9.1))
            else:
                dx, dy = c.X - 6.0, y - 6.3
                mark = np.full(c.X.shape, -9.0)
                for k in range(8):
                    a = k * math.pi / 4
                    along, off = dx * math.cos(a) + dy * math.sin(a), np.abs(dy * math.cos(a) - dx * math.sin(a))
                    size = 3.5 if k % 2 == 0 else 2.9
                    mark = np.maximum(mark, np.where((along > 0) & (along < size), 0.62 * (1 - along / size) + 0.08 - off, -9))
            rgb = mix(rgb, lin(0.03, 0.03, 0.05), sm(-0.05, 0.05, mark))
            c.save(rgb, sm(0.0, 0.14, d), f'squad-bubble-{name}-' + ('low' if low else 'high'), o)
        for name in ('hand', 'plain'):
            c = Canvas(24, 19)
            d = c.sd([[(5, 19), (24, 19), (24, 0)] if low else [(5, 0), (24, 0), (24, 19)]])
            h = 0.5 * sm(0, 0.9, d) + 0.02 * crumble(c, 0.12, 61) + 0.03 * crumble(c, 0.7, 62)
            rgb = c.lit(h, lin(0.60, 0.59, 0.57) * (1 + 0.05 * crumble(c, 0.9, 63))[..., None], 0.3, 26, 0.42)
            if name == 'hand':
                # A pointing hand: the finger, its root, the palm, the thumb and three bent fingers.
                tubes = (((9.0, 2.1), (11.5, 3.6), 0.72, 0.95), ((11.5, 3.6), (14.2, 6.2), 1.6, 2.3),
                         ((14.2, 6.2), (16.0, 9.6), 2.1, 1.35), ((11.2, 6.3), (13.0, 6.6), 0.75, 1.0),
                         ((12.6, 8.0), (14.5, 7.8), 0.8, 1.0), ((13.6, 9.5), (15.3, 9.0), 0.75, 0.95),
                         ((14.9, 10.9), (16.2, 10.0), 0.7, 0.9))
                up = np.full(c.X.shape, -1.0)
                near = np.full(c.X.shape, -9.0)
                x, y = c.X - 5, 19 - c.Y if low else c.Y
                for (x0, y0), (x1, y1), r0, r1 in tubes:
                    dx, dy = x1 - x0, y1 - y0
                    t = np.clip(((x - x0) * dx + (y - y0) * dy) / (dx * dx + dy * dy), 0, 1)
                    r, e = r0 + (r1 - r0) * t, np.hypot(x - x0 - t * dx, y - y0 - t * dy)
                    near = np.maximum(near, r - e)
                    up = np.maximum(up, np.sqrt(np.clip(r * r - e * e, 0, None)) + (0.9 if r0 < 0.9 else 0.4))
                shade = np.roll(sm(-0.9, 0.3, near), (Q // 2, Q // 3), (0, 1))
                rgb = rgb * (1 - 0.6 * shade)[..., None]
                flesh = c.lit(gf(up, 0.05 * Q) + 0.015 * crumble(c, 0.15, 64), lin(0.84, 0.58, 0.44)
                              * (1 + 0.05 * crumble(c, 0.6, 65))[..., None], 0.18, 18, 0.45)
                rgb = mix(rgb, flesh, sm(-0.04, 0.06, near))
            c.save(rgb, sm(0.0, 0.1, d), f'squad-card-{name}-' + ('low' if low else 'high'), o)

if __name__ == '__main__':
    target = Path(sys.argv[1])
    paint_face(target)
    paint_places(target)
    paint_controls(target)
    paint_dm2(target)
    paint_words(target)
    paint_marchers(target)
    paint_squad(target)
