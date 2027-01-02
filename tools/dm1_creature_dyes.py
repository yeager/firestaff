"""Colours of Dungeon Master's creatures, closer to the original graphics.

Each dye moves a share of the surface to the hue that PC 3.4 draws, map palette included,
and keeps the light and shade of the model. Small parts with a colour of their own stay:
eyes, teeth, claws and wounds."""

import numpy as np


def light(c):
    return c @ np.array((0.30, 0.59, 0.11), np.float32)


def dye(c, hue, share, middle=None):
    """hue is the sRGB colour, 0 to 255, that a middle tone of the creature gets. The torch is warm
    and strong, so the hue is darker, and bluer, than what the view shows."""
    l = light(c)
    if middle is None:
        middle = float(np.median(l[l > 0.06]))
    to = (l / middle)[..., None] * np.array(hue, np.float32) / 255
    share = np.broadcast_to(share, l.shape)[..., None]
    return np.clip(c * (1 - share) + np.clip(to, 0, 1) * share, 0, 1)


def spread(c):
    return c.max(-1) - c.min(-1)


def ramp(x):
    return np.clip(x, 0, 1)


def skin(c, low=0.06, high=0.12):
    """Coloured skin, not bone, teeth or claws."""
    return ramp((spread(c) - low) / (high - low))


def not_red(c, edge=0.28):
    return 1 - ramp((c[..., 0] - np.maximum(c[..., 1], c[..., 2]) - edge) / 0.1)


def not_pale(c, edge=0.72):
    return 1 - ramp((light(c) - edge) / 0.12)


def warm(c, low, high):
    """Brown, orange or red, by how much red leads green. Bone, teeth and eye white are low."""
    return ramp((c[..., 0] - c[..., 1] - low) / (high - low))


def green(c, low, high):
    """How much green leads blue, and is not far behind red."""
    return ramp((c[..., 1] - c[..., 2] - low) / (high - low)) * ramp((c[..., 1] - 0.86 * c[..., 0]) / 0.03)


def screamer(c):
    cap = green(c, 0.06, 0.12)
    c = dye(c, (92, 40, 12), 0.72 * (1 - cap) * (1 - ramp((light(c) - 0.42) / 0.1)))
    return dye(c, (26, 84, 12), 0.75 * cap)


def couatl(c):
    """Blue wings as they are, green scales and a yellow belly."""
    wing = ramp((c[..., 2] - c[..., 0] - 0.02) / 0.06)
    belly = ramp((light(c) - 0.42) / 0.14) * (1 - wing)
    c = dye(c, (30, 74, 14), 0.72 * (1 - wing) * (1 - belly) * not_red(c, 0.2))
    return dye(c, (190, 150, 30), 0.60 * belly, 0.6)


DYES = {
    0: lambda c: dye(c, (146, 94, 6), 0.72),
    1: lambda c: dye(c, (20, 78, 14), 0.74 * green(c, 0.03, 0.08)),
    3: lambda c: dye(c, (140, 92, 16), 0.66 * not_red(c, 0.34) * warm(c, 0.09, 0.17)),
    4: lambda c: dye(c, (52, 38, 8), 0.86 * not_red(c, 0.14)),
    5: lambda c: dye(c, (54, 30, 8), 0.84 * warm(c, 0.0, 0.05)),
    6: screamer,
    8: lambda c: dye(c, (84, 150, 80), 0.60),
    9: lambda c: dye(c, (56, 60, 66), 0.86),
    10: lambda c: dye(c, (200, 196, 186), 0.55),
    12: lambda c: dye(c, (150, 144, 130), 0.75 * ramp((light(c) - 0.25) / 0.12), 0.44),
    13: couatl,
    15: lambda c: dye(c, (52, 4, 58), 0.94 * not_pale(c, 0.66) * (0.3 + 0.7 * skin(c, 0.05, 0.10))),
    17: lambda c: dye(c, (170, 108, 6), 0.62 * warm(c, 0.05, 0.12)),
    20: lambda c: dye(c, (10, 44, 124), 0.70 * (1 - ramp((light(c) - 0.45) / 0.2))),
    21: lambda c: dye(c, (128, 60, 4), 0.90 * (light(c) > 0.12)),
    22: lambda c: dye(c, (56, 15, 4), 0.90 * not_pale(c, 0.66)),
    41: lambda c: dye(c, (15, 76, 10), 0.84 * (1 - warm(c, 0.16, 0.24)) * not_pale(c, 0.5)),
    55: lambda c: dye(c, (84, 62, 4), 0.92 * not_pale(c, 0.66) * (0.3 + 0.7 * skin(c, 0.05, 0.10))),
    56: lambda c: dye(c, (3, 17, 118), 0.96 * ramp((c[..., 1] - c[..., 2] - 0.05) / 0.06) * not_pale(c, 0.6)),
    24: lambda c: dye(c, (62, 3, 2), 0.93 * (0.1 + 0.9 * warm(c, 0.06, 0.12))),
}


def dyed(creature, grade):
    """The model's own grading first, then the dye."""
    if creature not in DYES:
        return grade
    return lambda c: DYES[creature](np.clip(grade(c), 0, 1) if grade else c)
