"""Rigs for the creatures of Dungeon Master II. See dm1_creature_rigs.py.

The keys are 100 plus the GDAT CREATURES type, as m11_dm2_modern.c looks them up."""

import numpy as np

from dm1_creature_poses import attitude, between_two, biped, biped_pose, chain, gait, leg, nowhere, pitch, stance, step
from dm1_creature_rigs_beasts import amble, quadruped, quadruped_pose, quadruped_strike
from dm1_creature_rigs_robed import ROBE, robed, robed_pose, robed_walk, side_limits, sleeve_limits
from dm1_joints import turn

RIGS = {}
wave = lambda turns: float(np.sin(2 * np.pi * turns))


def tall(pixels):
    """The size of a body as high as `pixels` of its front picture one square ahead."""
    return dict(span=pixels / 64 / 1.8, frame=64)


def bright(gain, warm=1.0):
    """Lift a dark colour map. DM2 paints its creatures in clear colours."""
    return lambda c: np.clip(c, 0, 1) ** (1 / gain) * (warm, 1.0, 1 / warm)


# Merchant: Tripo text-to-model. Types 34, 67 and 68 wear other colours.
MERCHANT = dict(
    crown=(0, 1.8, 0.20),
    pelvis=(0, 0.80, -0.03),
    waist=(0, 0.92, -0.03),
    chest=(0, 1.12, -0.03),
    neck=(0, 1.38, 0.08),
    shoulder=(0.33, 1.28, -0.03),
    elbow=(0.50, 0.95, 0.02),
    wrist=(0.38, 0.85, 0.25),
    palm=(0.28, 0.82, 0.33),
    tips=(0.16, 0.84, 0.36),
    hem=(0.24, 0.05, -0.05),
)


def beard(p):
    return (np.abs(p[:, 0]) < 0.27) & (p[:, 1] > 1.02) & (p[:, 2] > np.interp(p[:, 1], [1.02, 1.2, 1.35, 1.45], [0.27, 0.20, 0.10, 0.0]))


def merchant_limits():
    out = lambda p: np.abs(p[:, 0])
    hand = lambda p: (out(p) > 0.09) & (p[:, 2] > 0.26) & (p[:, 1] > 0.68) & (p[:, 1] < 1.0)
    sleeve = lambda p: (p[:, 1] > 0.52) & (p[:, 1] < 1.38) & (out(p) > np.interp(p[:, 1], [0.52, 0.8, 1.0, 1.2, 1.35], [0.43, 0.36, 0.35, 0.36, 0.34]))
    fore = lambda p: (sleeve(p) | hand(p)) & ~beard(p)
    body = lambda p: (~fore(p) | (p[:, 1] > 1.22)) & ~beard(p) & (p[:, 1] < 1.5)
    keep = {n: body for n in ("Pelvis", "Spine", "Chest", "Skirt.L", "Skirt.R")}
    keep["Head"] = lambda p: beard(p) | (p[:, 1] > 1.38)
    for side, s in ((".L", 1), (".R", -1)):
        keep["Shoulder" + side] = lambda p, s=s: (s * p[:, 0] > 0.26) & (p[:, 1] > 0.9) & (p[:, 1] < 1.42) & ~beard(p)
        keep.update({n + side: lambda p, s=s: fore(p) & (s * p[:, 0] > 0) for n in ("Elbow", "Wrist", "Fingers")})
    return keep


def merchant_walk(t):
    """Rubs his hands, looks the customers over and shifts from foot to foot."""
    rub = wave(4 * t)
    return robed_pose(
        hips=(0, 3 * wave(t), 0),
        chest=(3 + 1.5 * wave(2 * t), -4 * wave(t), 3 * wave(t + 0.25)),
        head=(2 + 3 * wave(2 * t + 0.2), 14 * wave(t + 0.1), 4 * wave(t + 0.3)),
        left=(4 + 3 * rub, -3),
        right=(4 - 3 * rub, -3),
        left_fore=(4 + 6 * rub, -8),
        right_fore=(4 - 6 * rub, -8),
        skirt=(3 * wave(t), -3 * wave(t)),
        shift=(0.02 * wave(t + 0.25), 0, 0),
    )


merchant = dict(
    name="Merchant",
    sha256="63b159c0a11e5267dfa6b46ee7da521167c78f761a51cae5c34af24e7b417dcf",
    joints=robed(MERCHANT, dict(pelvis=0.36, spine=0.34, chest=0.32, head=0.34, upper=0.17, fore=0.20, hand=0.10, skirt=0.40)),
    limits=merchant_limits(),
    relax=6,
    walk=merchant_walk,
    strike=lambda u: robed_pose(
        **between_two(
            dict(chest=(-6, 0, 0), left=(-14, 8), right=(-14, 8), left_fore=(24, 0), right_fore=(24, 0), head=(-6, 0, 0)),
            dict(chest=(12, 0, 0), left=(46, 0), right=(46, 0), left_fore=(4, 0), right_fore=(4, 0), head=(-4, 0, 0)),
        )(u)
    ),
    stretch=(1.12, 1, 1.05),
    **tall(86),
)


def merchant_paint(robe, trim, hair, grey=0.36, folds=1.0):
    """Dye the blue robe, its purple trim and the green hair. Each is a colour at that grey.

    Folds below one lift the shadows that are painted into the cloth."""

    def grade(colour):
        r, g, b = np.moveaxis(colour, -1, 0)
        level = colour.mean(-1, keepdims=True) / grey
        soft = lambda x: np.clip(x * 14, 0, 1)[..., None]
        purple = soft(np.minimum(r, b) - g - 0.015)
        blue = soft(b - np.maximum(r, g) - 0.01) * (1 - purple)
        green = soft(g - np.maximum(r, b) - 0.005)
        for share, dye in ((blue, robe), (purple, trim), (green, hair)):
            colour = colour * (1 - share) + share * np.clip(level**folds * np.asarray(dye), 0, 1)
        return colour

    return grade


RIGS[134] = {**merchant, "grade": merchant_paint((0.25, 0.32, 0.66), (0.42, 0.14, 0.50), (0.17, 0.36, 0.18), 0.20, 0.7)}
RIGS[167] = {**merchant, "grade": merchant_paint((0.62, 0.54, 0.40), (0.62, 0.56, 0.14), (0.95, 0.10, 0.05), 0.20, 0.5)}
RIGS[168] = {**merchant, "grade": merchant_paint((0.20, 0.17, 0.21), (0.50, 0.08, 0.08), (0.16, 0.24, 0.52), 0.20, 0.7)}


# Horse-headed fighter: Tripo text-to-model.
HORSE = dict(
    crown=(0, 1.72, 0.12),
    pelvis=(0, 1.02, -0.01),
    waist=(0, 1.10, -0.01),
    chest=(0, 1.28, -0.02),
    neck=(0, 1.50, -0.02),
    shoulder=(0.27, 1.42, -0.02),
    elbow=(0.43, 1.17, 0.0),
    wrist=(0.52, 0.98, 0.09),
    palm=(0.56, 0.86, 0.14),
    tips=(0.54, 0.74, 0.17),
    hem=(0.24, 0.05, 0.0),
)


def horse_head(p):
    return (np.abs(p[:, 0]) < 0.12) & ((p[:, 1] > 1.62) | ((p[:, 1] > 1.36) & (p[:, 2] > np.interp(p[:, 1], [1.36, 1.5, 1.62], [0.20, 0.10, -0.02]))))


def horse_limits():
    keep = sleeve_limits(([0.7, 0.9, 1.05, 1.2, 1.35, 1.5], [0.36, 0.29, 0.23, 0.21, 0.22, 0.24]))
    keep.update({n: lambda p, f=keep[n]: f(p) & ~horse_head(p) for n in ("Pelvis", "Spine", "Chest", "Skirt.L", "Skirt.R")})
    keep["Head"] = lambda p: (p[:, 1] > 1.36) & (np.abs(p[:, 0]) < 0.13)
    return keep


def horse_walk(t):
    """A fighting stance: fists up, weight rocking, head tossing now and then."""
    s = wave(2 * t)
    return robed_pose(
        hips=(0, 8 * wave(t), 0),
        chest=(5 + 2 * wave(4 * t), -10 * wave(t), 4 * wave(t + 0.25)),
        head=(4 + 4 * wave(2 * t + 0.2), 8 * wave(t), 3 * wave(3 * t)),
        left=(30 + 8 * s, -2),
        right=(30 - 8 * s, -2),
        left_fore=(52 + 6 * wave(2 * t + 0.1), -14),
        right_fore=(52 + 6 * wave(2 * t + 0.6), -14),
        hands=(8, 8),
        skirt=(5 * s, -5 * s),
        shift=(0.03 * wave(t + 0.25), 0.012 * wave(4 * t), 0),
    )


RIGS[144] = dict(
    name="Horse-headed fighter",
    sha256="fa6dbe4d72d1ac6b52b0d15961adb1df006ccf17871f0017e45d96e850ee1ed1",
    joints=robed(HORSE, {**ROBE, "head": 0.20, "upper": 0.14, "skirt": 0.30}),
    limits=horse_limits(),
    relax=6,
    walk=horse_walk,
    strike=lambda u: robed_pose(
        **between_two(
            dict(hips=(0, -10, 0), chest=(-6, -22, 0), head=(4, 24, 0), left=(40, 0), right=(-22, 16), left_fore=(40, -8), right_fore=(86, 0), skirt=(8, -8), shift=(0, 0, -0.06)),
            dict(hips=(0, 10, 0), chest=(16, 26, 0), head=(-8, -28, 0), left=(-10, 14), right=(82, -4), left_fore=(60, 0), right_fore=(6, 0), skirt=(-4, 10), shift=(0, -0.02, 0.12)),
        )(u)
    ),
    stretch=(1.15, 1, 1.15),
    grade=merchant_paint((0.24, 0.31, 0.78), (0.46, 0.14, 0.50), (0.17, 0.36, 0.18), folds=0.7),
    **tall(92),
)


# Tree Gorgon: Tripo text-to-model. It never leaves its place.
def tree_joints():
    joints = [
        ("Root", None, (0, 0, 0), (0, 0.30, 0), 0.50, 1, 1),
        ("Trunk", "Root", (0, 0.30, 0), (0, 0.55, 0.02), 0.26, 1, 1),
        ("Face", "Trunk", (0, 0.55, 0.02), (0, 0.85, 0.02), 0.26, 1, 1),
        ("Crown", "Face", (0, 0.88, 0), (0, 1.60, 0), 0.36, 1, 1),
    ]
    for side, s in ((".L", 1), (".R", -1)):
        at = lambda x, y, z, s=s: (s * x, y, z)
        joints += [
            ("Bough" + side, "Face", at(0.12, 0.88, 0), at(0.48, 1.05, 0), 0.34, 1, 1),
            ("Twig" + side, "Bough" + side, at(0.48, 1.05, 0), at(0.90, 1.18, 0), 0.40, 1, 1),
            ("Arm" + side, "Face", at(0.18, 0.66, 0.08), at(0.35, 0.48, 0.12), 0.10, 1, 1),
            ("Fore" + side, "Arm" + side, at(0.35, 0.48, 0.12), at(0.47, 0.34, 0.15), 0.10, 1, 1),
            ("Claw" + side, "Fore" + side, at(0.47, 0.34, 0.15), at(0.50, 0.12, 0.20), 0.14, 1, 1),
        ]
    return joints


def tree_limits():
    out = lambda p: np.abs(p[:, 0])
    arm = lambda p: (
        (p[:, 1] > 0.09)
        & (p[:, 1] < np.interp(out(p), [0.15, 0.30, 0.45, 0.60], [0.75, 0.64, 0.54, 0.50]))
        & (out(p) > np.interp(p[:, 1], [0.09, 0.2, 0.35, 0.5, 0.6, 0.75], [0.48, 0.36, 0.27, 0.22, 0.19, 0.16]))
        & (p[:, 2] > -0.12)
    )
    keep = {
        "Root": lambda p: (p[:, 1] < 0.55) & ~arm(p),
        "Trunk": lambda p: (p[:, 1] > 0.12) & (p[:, 1] < 0.8) & (out(p) < 0.4) & ~arm(p),
        "Face": lambda p: (p[:, 1] > 0.4) & (p[:, 1] < 1.1) & (out(p) < 0.35) & ~arm(p),
        "Crown": lambda p: p[:, 1] > 0.8,
    }
    for side, s in ((".L", 1), (".R", -1)):
        for n in ("Arm", "Fore", "Claw"):
            keep[n + side] = lambda p, s=s: arm(p) & (s * p[:, 0] > 0)
        for n in ("Bough", "Twig"):
            keep[n + side] = lambda p, s=s: (p[:, 1] > 0.58) & (s * p[:, 0] > 0.05) & ~arm(p)
    return keep


def tree_pose(t, lean=(0, 0, 0), left=(0, 0), right=(0, 0), fore=0.0, wind=1.0, raised=0.0):
    """left and right swing the arms forward and outward, in degrees. fore bends the elbows forward, raised up."""
    third = attitude(*(0.34 * np.asarray(lean, float)))
    pose = {"shift": {"Root": (0, 0, 0)}, "Trunk": third, "Face": third, "Crown": attitude(2 * wind * wave(t), 0, 3 * wind * wave(t + 0.2)) @ third}
    for side, s, (forward, out) in ((".L", 1, left), (".R", -1, right)):
        pose["Bough" + side] = turn((0, 0, 1), s * wind * (2 + 3 * wave(2 * t + 0.15 * s))) @ turn((0, 1, 0), 4 * wind * wave(t + 0.2 * s))
        pose["Twig" + side] = turn((0, 0, 1), 5 * wind * wave(2 * t - 0.12 + 0.15 * s)) @ turn((0, 1, 0), 6 * wind * wave(t - 0.1))
        pose["Arm" + side] = turn((0, 1, 0), -s * float(forward)) @ turn((0, 0, 1), s * float(out))
        pose["Fore" + side] = pitch(-float(fore) - 5 * wave(t + 0.2 * s)) @ turn((0, 1, 0), -0.5 * s * float(fore)) @ turn((0, 0, 1), s * float(raised))
        pose["Claw" + side] = pitch(-0.5 * float(fore) - 10 * wave(2 * t - 0.1 + 0.2 * s)) @ turn((0, 0, 1), 1.25 * s * float(raised))
    return pose


RIGS[118] = dict(
    name="Tree Gorgon",
    sha256="6da8abd52b1a06744506c92ed18b66e04473453af08431adabef1b42591e829d",
    joints=tree_joints(),
    limits=tree_limits(),
    relax=6,
    glow=lambda c: np.clip((c[..., 1] - 1.12 * np.maximum(c[..., 0], 1.25 * c[..., 2])) * 5, 0, 1) * np.clip((c[..., 1] - 0.45) * 4, 0, 1),
    walk=lambda t: tree_pose(
        t,
        lean=(2 * wave(2 * t), 5 * wave(t), 4 * wave(t + 0.25)),
        left=(14 + 8 * wave(t), 6 * wave(2 * t)),
        right=(14 - 8 * wave(t), 6 * wave(2 * t + 0.3)),
        fore=8,
    ),
    strike=lambda u: tree_pose(
        0.1,
        **between_two(
            dict(lean=(-6, 0, 0), left=(22, 20), right=(22, 20), fore=10, wind=1, raised=25),
            dict(lean=(5, 0, 0), left=(40, 30), right=(40, 30), fore=-10, wind=1.6, raised=62),
        )(u),
    ),
    grade=bright(1.55, 1.18),
    **tall(128),
)


# Tusk plant: Tripo text-to-model. Two mouths on stalks weave above a heap of stones.
TUSK_STALKS = {
    "L": [(0.20, 0.22, -0.16), (0.25, 0.60, -0.17), (0.31, 0.98, -0.18), (0.38, 1.34, -0.10), (0.47, 1.45, 0.16), (0.50, 1.40, 0.52)],
    "R": [(-0.17, 0.22, -0.16), (-0.23, 0.62, -0.17), (-0.30, 1.04, -0.18), (-0.38, 1.42, -0.10), (-0.45, 1.54, 0.16), (-0.47, 1.50, 0.52)],
}


# Four thick tusks close over each mouth like petals. edit_dm1_creature.py builds them.
TUSK_MOUTHS = {"L": (0.49, 1.42, 0.46), "R": (-0.45, 1.52, 0.42)}
TUSK_ARC = np.array([(0.20, -0.06), (0.275, 0.03), (0.295, 0.13), (0.265, 0.23), (0.19, 0.31), (0.095, 0.35), (0.01, 0.345)])
TUSK_GIRTH = np.array([0.095, 0.120, 0.128, 0.116, 0.090, 0.054, 0.006])


def tusk_out(k):
    """The direction from the middle of a mouth to its tusk k."""
    a = np.radians(45 + 90 * k)
    return np.array((np.cos(a), np.sin(a), 0.0))


def tusk_line(side, k, count=25):
    """Points along tusk k and its radius there."""
    t, at = np.linspace(0, len(TUSK_ARC) - 1, count), np.arange(len(TUSK_ARC))
    out, ahead, girth = (np.interp(t, at, v) for v in (*TUSK_ARC.T, TUSK_GIRTH))
    for v in (out, ahead, girth):
        v[1:-1] = 0.25 * v[:-2] + 0.5 * v[1:-1] + 0.25 * v[2:]
    return np.asarray(TUSK_MOUTHS[side]) + out[:, None] * tusk_out(k) + ahead[:, None] * (0, 0, 1), girth


def tusk_at(side, k):
    """Whether points lie in tusk k and not in its neighbours, which may touch it."""

    def gap(p, n):
        line, girth = tusk_line(side, n, 61)
        return (np.linalg.norm(p[:, None] - line, axis=2) / (girth + 0.008)).min(1)

    return lambda p: (gap(p, k) < 1.4) & (np.argmin([gap(p, n) for n in range(4)], 0) == k)


def tusk_limits():
    tusks = {f"Tusk{side}{k}": tusk_at(side, k) for side in TUSK_MOUTHS for k in range(4)}
    held = lambda p: np.any([(p[:, 2] > 0.30) & f(p) for f in tusks.values()], 0)
    keep = {"Heap": lambda p: p[:, 1] < 0.42}
    for side, s in (("L", 1), ("R", -1)):
        own = lambda p, s=s: (s * (p[:, 0] - 0.02) > 0) & (p[:, 1] > 0.28) & ~held(p)
        keep.update({f"Stalk{side}{i}": own for i in range(5)})
    keep.update({n: lambda p, f=f: (p[:, 2] > 0.30) & f(p) for n, f in tusks.items()})
    return keep


def tusk_pose(t, left=(0, 0), right=(0, 0), wild=1.0, gape=None, up=58):
    """left and right give how far each stalk bows forward and turns inward, gape how far the tusks open
    and up how far the mouths are lifted to the sky, in degrees."""
    pose = {"shift": {"Heap": (0, 0, 0)}}
    share = (0.16, 0.24, 0.24, 0.20, 0.16)
    lift = (0.0, 0.0, -0.10, 0.45, 0.65)
    for side, s, (bow, inward) in (("L", 1, left), ("R", -1, right)):
        for i in range(5):
            lag = t - 0.08 * i + (0.0 if s > 0 else 0.37)
            pose[f"Stalk{side}{i}"] = attitude(
                share[i] * float(bow) - lift[i] * float(up) + 4 * wild * wave(2 * lag), -s * share[i] * float(inward) + 5 * wild * wave(lag), 3 * wild * wave(lag + 0.25)
            )
        for k in range(4):
            x, y, _ = tusk_out(k)
            wide = 7 + 9 * wave(t + (0.0 if s > 0 else 0.45) + 0.03 * k) if gape is None else float(gape)
            pose[f"Tusk{side}{k}"] = turn((-y, x, 0), wide)
    return pose


def tusk_joints():
    joints = [("Heap", None, (0, 0, -0.1), (0, 0.22, -0.1), 0.60, 1, 1)] + chain("StalkL", "Heap", TUSK_STALKS["L"], 0.27) + chain("StalkR", "Heap", TUSK_STALKS["R"], 0.27)
    for side in TUSK_MOUTHS:
        for k in range(4):
            line, _ = tusk_line(side, k)
            joints.append((f"Tusk{side}{k}", f"Stalk{side}4", tuple(line[0]), tuple(line[16]), 0.20, 1, 1))
    return joints


RIGS[156] = dict(
    name="Tusk plant",
    sha256="80ab9b72c1bcdddbe024a1ddecad9f5f585cc9d1fed7aeec066375ce2db47d25",
    joints=tusk_joints(),
    limits=tusk_limits(),
    relax=8,
    walk=tusk_pose,
    strike=lambda u: tusk_pose(
        0.1, **between_two(dict(left=(-26, 0), right=(-26, 0), wild=0.5, gape=4, up=66), dict(left=(20, 14), right=(20, 14), wild=0.5, gape=52, up=6))(u)
    ),
    stretch=(1.15, 0.72, 1.15),
    **tall(94),
)


# Cave crawler: Tripo text-to-model, the third one.
CRAWLER_TAIL = [(0.0, 0.82, -0.25), (0.12, 0.84, -0.55), (0.38, 0.92, -0.82), (0.66, 1.06, -1.08), (0.84, 1.28, -1.28), (0.90, 1.72, -1.55)]
CRAWLER_LEGS = {
    "FL": ((0.58, 0.72, 0.38), (0.86, 0.54, 0.60), (0.82, 0.32, 1.02), (0.80, 0.06, 1.34)),
    "FR": ((-0.58, 0.72, 0.38), (-0.86, 0.54, 0.60), (-0.82, 0.32, 1.02), (-0.80, 0.06, 1.34)),
}


def crawler_joints():
    joints = [
        ("Body", None, (0, 0.80, -0.20), (0, 0.85, 0.40), 0.70, 1, 1),
        ("Neck", "Body", (0, 0.85, 0.40), (0, 0.88, 0.85), 0.65, 1, 1),
        ("Head", "Neck", (0, 0.95, 0.80), (0, 1.10, 1.55), 0.60, 1, 1),
        ("Jaw", "Neck", (0, 0.80, 0.85), (0, 0.50, 1.55), 0.55, 1, 1),
    ] + chain("Tail", "Body", CRAWLER_TAIL, [0.55, 0.50, 0.42, 0.34, 0.28])
    for n, (a, b, c, d) in CRAWLER_LEGS.items():
        joints += [("Hip." + n, "Body", a, b, 0.28, 1, 1), ("Knee." + n, "Hip." + n, b, c, 0.24, 1, 1), ("Foot." + n, "Knee." + n, c, d, 0.24, 1, 1)]
    return joints


def crawler_limits():
    out = lambda p: np.abs(p[:, 0])
    leg = lambda p: (p[:, 2] > 0.12) & (p[:, 1] < 0.92) & (out(p) > np.interp(p[:, 1], [0.0, 0.2, 0.3, 0.5, 0.7, 0.85, 0.92], [0.0, 0.0, 0.42, 0.56, 0.69, 0.79, 0.84]))
    mouth = lambda p: np.interp(p[:, 2], [0.7, 0.9, 1.1, 1.3, 1.6], [0.86, 0.85, 0.82, 0.80, 0.79])
    keep = {
        "Body": lambda p: ~leg(p) & (p[:, 2] < 0.75) & (p[:, 2] > -0.8),
        "Neck": lambda p: ~leg(p) & (p[:, 2] > 0.2) & (p[:, 2] < 1.1),
        "Head": lambda p: ~leg(p) & (p[:, 2] > 0.65) & (p[:, 1] > mouth(p)),
        "Jaw": lambda p: ~leg(p) & (p[:, 2] > 0.80) & (p[:, 1] <= mouth(p)),
    }
    keep.update({f"Tail{i}": lambda p: p[:, 2] < -0.10 for i in range(5)})
    for n, s in (("FL", 1), ("FR", -1)):
        for j in ("Hip.", "Knee.", "Foot."):
            keep[j + n] = lambda p, s=s: leg(p) & (s * p[:, 0] > 0)
    return keep


def crawler_pose(t, body=(0, 0, 0), neck=(0, 0, 0), head=(0, 0, 0), jaw=0.0, left=(0, 0, 0), right=(0, 0, 0), shift=(0, 0, 0), sweep=1.0):
    """left and right move the claws out, up and forward. jaw closes the mouth."""
    # The belly rests on the floor, lower than the sculpt holds it over the claws.
    pose = {"shift": {"Body": (shift[0], shift[1] - 0.27, shift[2])}, "Body": attitude(*body), "Neck": attitude(*neck), "Head": attitude(*head), "Jaw": pitch(-float(jaw)), "legs": {}}
    for i in range(5):
        pose[f"Tail{i}"] = turn((0, 1, 0), 8 * sweep * wave(t - 0.12 * i)) @ pitch(3 * sweep * wave(2 * t - 0.1 * i))
    for n, s, move in (("FL", 1, left), ("FR", -1, right)):
        ankle = np.asarray(CRAWLER_LEGS[n][2]) + (s * float(move[0]), float(move[1]), float(move[2]))
        pose["legs"]["Hip." + n] = (tuple(ankle), (0.8 * s, 0.6, -0.4), pitch(60 * float(move[1])))
    return pose


def crawler_walk(t):
    """Drags itself along, one claw at a time, snapping its jaws."""
    reach = lambda b: (0, 0.14 * max(0.0, wave(2 * t + b + 0.25)), 0.17 * wave(2 * t + b))
    return crawler_pose(
        t,
        body=(1.5 * wave(4 * t) - 10, 5 * wave(2 * t), 2 * wave(2 * t + 0.25)),
        neck=(2 * wave(2 * t), 5 * wave(t), 0),
        head=(3 * wave(3 * t), 3 * wave(t - 0.1), 0),
        jaw=3 + 4 * wave(3 * t + 0.2),
        left=reach(0.0),
        right=reach(0.5),
    )


RIGS[115] = dict(
    name="Cave crawler",
    sha256="b38517a7405f68710b292c4a5e6ad44bb9532d2054a5c6a1bfdef22c80436f31",
    joints=crawler_joints(),
    limits=crawler_limits(),
    relax=6,
    walk=crawler_walk,
    strike=lambda u: crawler_pose(
        0.1,
        **between_two(
            dict(body=(-16, 0, 0), neck=(-10, 0, 0), head=(-8, 0, 0), jaw=-9, left=(0, 0.04, -0.05), right=(0, 0.04, -0.05), shift=(0, 0, -0.22), sweep=1.0),
            dict(body=(-7, 0, 0), neck=(4, 0, 0), head=(4, 0, 0), jaw=9, left=(0, 0.02, 0.10), right=(0, 0.02, 0.10), shift=(0, 0, 0.30), sweep=0.3),
        )(u),
    ),
    grade=bright(1.25),
    **tall(62),
)


# Slime: Tripo text-to-model.
SLIME_CORE = [(0, 0.30, 0), (0, 0.62, 0), (0, 0.95, 0), (0, 1.28, 0), (0, 1.60, 0)]


def slime_pose(t, bow=0.0, surge=0.0, sink=0.0, wild=1.0):
    pose = {"shift": {"Foot": (0, 0, 0), "Core0": (0, -float(sink), 0)}}
    for i in range(4):
        lag = t - 0.10 * i
        pose["shift"][f"Core{i}"] = (0.035 * wild * wave(lag), -0.25 * float(sink) + 0.012 * wild * wave(2 * lag), 0.25 * float(surge) + 0.03 * wild * wave(lag + 0.25))
        pose[f"Core{i}"] = attitude(0.25 * float(bow) + 3 * wild * wave(2 * lag), 5 * wild * wave(lag + 0.1), 5 * wild * wave(lag + 0.2))
    pose["Drop"] = attitude(14 * wild * wave(3 * t), 0, 16 * wild * wave(2 * t + 0.2))
    return pose


RIGS[109] = dict(
    name="Slime",
    sha256="76307288431a40be917bc06420fa5268fe7112573e59cc46d171316f234d0e36",
    joints=[("Foot", None, (0, 0, 0), (0, 0.26, 0), 0.55, 1, 1)] + chain("Core", "Foot", SLIME_CORE, 0.50) + [("Drop", "Core3", (0.01, 1.63, 0.03), (0.04, 1.78, 0.14), 0.12, 1, 1)],
    limits={
        "Foot": lambda p: p[:, 1] < 0.60,
        "Drop": lambda p: (p[:, 1] > 1.60) & (np.hypot(p[:, 0], p[:, 2] - 0.06) < 0.16),
        **{f"Core{i}": lambda p: p[:, 1] > 0.18 for i in range(4)},
    },
    relax=10,
    walk=lambda t: slime_pose(t, sink=0.05 + 0.05 * wave(2 * t)),
    strike=lambda u: slime_pose(0.1, **between_two(dict(bow=-26, surge=-0.14, sink=-0.10, wild=0.6), dict(bow=50, surge=0.34, sink=0.16, wild=0.6))(u)),
    stretch=(1.1, 0.84, 1.1),
    glow=lambda c: np.clip((c[..., 0] - 1.7 * c[..., 2] - 0.12) * 5, 0, 1),
    **tall(83),
)


# Thorn Demon: Tripo text-to-model. The head was made turned to its left and is brought ahead.
THORN = dict(
    rump=(0, 0.85, -0.55),
    middle=(0, 0.90, 0.0),
    neck=(0.05, 0.92, 0.62),
    head=(0.14, 0.74, 0.90),
    nose=(0.33, 0.56, 1.30),
    tail=[(0, 0.96, -0.92), (0, 0.90, -1.14), (0, 0.86, -1.36)],
    FL=((0.30, 0.78, 0.28), (0.38, 0.44, 0.20), (0.36, 0.14, 0.36), (0.42, 0.04, 0.55)),
    FR=((-0.32, 0.78, 0.44), (-0.40, 0.44, 0.44), (-0.36, 0.14, 0.62), (-0.38, 0.04, 0.82)),
    HL=((0.26, 0.74, -0.62), (0.34, 0.52, -0.50), (0.38, 0.28, -0.82), (0.44, 0.05, -0.60)),
    HR=((-0.26, 0.74, -0.62), (-0.32, 0.52, -0.48), (-0.34, 0.28, -0.80), (-0.40, 0.05, -0.58)),
)


def thorn_walk(t):
    """A heavy tread, the head swinging low from side to side."""
    return quadruped_pose(
        THORN,
        rump=(1.5 * wave(4 * t), 3 * wave(2 * t), 3 * wave(2 * t + 0.25)),
        chest=(1.5 * wave(4 * t + 0.2), -4 * wave(2 * t), -3 * wave(2 * t + 0.25)),
        neck=(3 * wave(2 * t), -11 + 6 * wave(t), 0),
        head=(3 * wave(2 * t - 0.15), -11 + 5 * wave(t - 0.1), 3 * wave(t)),
        shift=(0, -0.03 + 0.015 * wave(4 * t), 0),
        feet=amble(t, 0.14, 0.10),
        tail=[(4 * wave(t - 0.1 * i), 12 * wave(2 * t - 0.13 * i)) for i in range(2)],
    )


THORN_READY = dict(
    rump=(3, 0, 0), chest=(5, 0, 0), neck=(16, -11, 0), head=(10, -11, 0), shift=(0, -0.08, -0.20),
    feet=dict(FL=(0, 0, 0.04), FR=(0, 0.16, -0.02), HL=(0, 0, 0), HR=(0, 0, -0.05)), tail=[(-6, 6)] * 2,
)
THORN_BLOW = dict(
    rump=(-6, 0, 0), chest=(-8, 0, 0), neck=(-22, -11, 0), head=(-24, -11, 8), shift=(0, 0.0, 0.26),
    feet=dict(FL=(0, 0.02, 0.24), FR=(0, 0.0, 0.18), HL=(0, 0.03, 0.12), HR=(0, 0, 0.02)), tail=[(8, -6)] * 2,
)


def thorn_limits():
    mid = lambda p: p[:, 1] > np.where(np.abs(p[:, 2]) < 0.15, 0.30, 0.46)
    keep = {n: mid for n in ("Rump", "Chest")}
    keep["Neck"] = lambda p: (p[:, 2] > 0.35) & (p[:, 1] > 0.38)
    keep["Head"] = lambda p: (p[:, 2] > 0.74) & (p[:, 1] > 0.36)
    keep.update({f"Tail{i}": lambda p: (p[:, 2] < -0.88) & (p[:, 1] > 0.8) for i in range(2)})
    for n in ("FL", "FR", "HL", "HR"):
        s = 1 if n[1] == "L" else -1
        zone = (lambda p: (p[:, 2] > 0.02) & ((p[:, 2] < 0.72) | (p[:, 1] < 0.34))) if n[0] == "F" else (lambda p: p[:, 2] < -0.15)
        for j in ("Hip.", "Knee.", "Foot."):
            keep[j + n] = lambda p, s=s, zone=zone: (p[:, 1] < 0.86) & (s * p[:, 0] > 0.06) & zone(p)
    return keep


RIGS[100] = dict(
    name="Thorn Demon",
    sha256="6ba637d34e434644b9809d07fdffc0f8730888eb8c279d772ad92af08cc5613c",
    joints=quadruped(THORN, dict(rump=0.42, chest=0.44, neck=0.34, head=0.30, tail=0.10, leg=(0.22, 0.16, 0.15))),
    limits=thorn_limits(),
    relax=6,
    walk=thorn_walk,
    strike=quadruped_strike(THORN, THORN_READY, THORN_BLOW),
    stretch=(1.25, 1, 1.05),
    grade=lambda c: bright(1.3)(c) * (1.06, 1.0, 0.72),
    **tall(84),
)


# Barbarian: Tripo text-to-model, the second one. The right hand and the cleaver are one stiff joint.
BARBARIAN = dict(
    crown=(0, 1.8, -0.02),
    pelvis=(0, 0.85, -0.14),
    waist=(0, 1.00, -0.13),
    chest=(0, 1.25, -0.16),
    neck=(0, 1.50, -0.14),
    shoulder=(0.42, 1.40, -0.24),
    elbow=(0.57, 1.00, -0.18),
    wrist=(0.62, 0.74, -0.08),
    palm=(0.60, 0.60, -0.02),
    tips=(0.58, 0.48, 0.0),
    hip=(0.20, 0.78, -0.15),
    knee=(0.26, 0.48, -0.15),
    ankle=(0.27, 0.14, -0.22),
    toe=(0.33, 0.04, 0.05),
)


def loincloth(p):
    return (p[:, 1] > 0.32) & (p[:, 1] < 0.92) & (((p[:, 2] > -0.02) & (np.abs(p[:, 0]) < 0.15)) | ((p[:, 2] < -0.33) & (np.abs(p[:, 0]) < 0.40)))


def barbarian_limits():
    keep = side_limits(0, ([0.2, 0.38, 0.41, 0.6, 0.8, 1.0, 1.15, 1.35, 1.5], [5, 5, 0.42, 0.43, 0.43, 0.39, 0.38, 0.39, 0.38]), 0.82, 0.72, 1.60,
                       lambda p: (p[:, 0] < -0.31) & (p[:, 1] < 0.62) & (p[:, 1] > 0.22) & (p[:, 2] > -0.01))
    for n in ("Hip", "Knee", "Ankle"):
        for side in (".L", ".R"):
            keep[n + side] = lambda p, f=keep[n + side]: f(p) & ~loincloth(p)
    keep["Pelvis"] = lambda p, f=keep["Pelvis"]: f(p) | loincloth(p)
    beard = lambda p: (p[:, 1] > 1.28) & (np.abs(p[:, 0]) < 0.19) & (p[:, 2] > 0.02)
    keep["Head"] = lambda p: beard(p) | (p[:, 1] > 1.48) & (np.abs(p[:, 0]) < 0.34) & ((p[:, 2] > -0.20) | (p[:, 1] > 1.60))
    keep["Fingers.R"] = nowhere
    return keep


def barbarian_walk(t):
    """Stomps on the spot, swinging the cleaver and glaring about."""
    left, right = gait(2 * t, 0.12, 0.09)
    s, c = np.sin(4 * np.pi * t), np.cos(4 * np.pi * t)
    d = np.cos(8 * np.pi * t)
    return biped_pose(
        BARBARIAN,
        stance(
            drop=0.05 + 0.015 * d,
            shift=(-0.03 * c, 0),
            hips=(3, 7 * s, -3 * c),
            chest=(6 + 2 * d, -11 * s, 5 * c),
            head=(-3, 12 * wave(t) + 6 * s, 4 * wave(t + 0.2)),
            left_arm=((0.50, -0.86, 0.05 - 0.25 * s), (0.25, -0.80, 0.45 - 0.2 * s), (0.05, -0.90, 0.35)),
            right_arm=((-0.50, -0.85, 0.10 + 0.2 * s), (-0.20, -0.65, 0.70), (-0.05, -0.55 + 0.1 * d, 0.80)),
            curl=(0, 0),
            left_foot=left[0],
            right_foot=right[0],
            toes=(0.6 * left[1], 0.6 * right[1]),
            splay=(0, 0),
        ),
    )


BARBARIAN_READY = stance(
    drop=0.13, hips=(-4, -12, 0), chest=(-4, -20, -10), head=(4, 28, 4), curl=(0, 0), splay=(0, 0),
    left_arm=((0.95, -0.20, 0.25), (0.75, 0.0, 0.65), (0.7, 0.1, 0.7)),
    right_arm=((-0.85, 0.35, 0.10), (-0.10, 0.95, 0.20), (0.05, 0.90, 0.40)),
    left_foot=(0.16, 0, 0.12), right_foot=(-0.14, 0, -0.06), toes=(0, 10),
)
BARBARIAN_BLOW = stance(
    drop=0.12, shift=(0, 0.13), hips=(10, 10, 0), chest=(22, 20, 4), head=(-20, -14, 0), curl=(0, 0), splay=(0, 0),
    left_arm=((0.75, -0.62, -0.25), (0.40, -0.65, 0.60), (0.1, -0.7, 0.7)),
    right_arm=((-0.20, -0.25, 1.0), (0.10, -0.45, 1.0), (0.12, -0.95, 0.35)),
    left_foot=(0.12, 0, 0.24), right_foot=(-0.10, 0, -0.14), toes=(0, 22),
)

RIGS[114] = dict(
    name="Barbarian",
    sha256="72f0e795a3cd1eb385bed6d76cf983838f5569cf0f76ccabe13551399916e6bd",
    joints=biped(BARBARIAN, dict(pelvis=0.32, spine=0.34, chest=0.38, head=0.28, upper=0.19, fore=0.16, hand=0.16, thigh=0.19, shin=0.16, foot=0.16)),
    limits=barbarian_limits(),
    walk=barbarian_walk,
    strike=lambda u: biped_pose(BARBARIAN, between_two(BARBARIAN_READY, BARBARIAN_BLOW)(u)),
    rough=(0.55, 1.0),
    stretch=(1.10, 1, 1.10),
    grade=bright(1.35),
    **tall(51),
)


def swagger(m, t, left_arm, right_arm, stride=0.12, lift=0.09, lean=6, rest=((0, 0, 0), (0, 0, 0)), drop=0.05, swing=1.0):
    """Two strides in a loop for a heavy fighter. The arms follow the shoulders; rest moves the feet."""
    left, right = gait(2 * t, stride, lift)
    s, c, d = wave(2 * t), wave(2 * t + 0.25), wave(4 * t + 0.25)
    sway = lambda arm, k: tuple((x, y + 0.08 * d, z + k * 0.25 * swing * s) for x, y, z in arm)
    return biped_pose(
        m,
        stance(
            drop=drop + 0.015 * d,
            shift=(-0.03 * c, 0),
            hips=(3, 7 * s, -3 * c),
            chest=(lean + 2 * d, -11 * s, 4 * c),
            head=(-0.5 * lean, 10 * wave(t) + 6 * s, 3 * wave(t + 0.2)),
            left_arm=sway(left_arm, -1),
            right_arm=sway(right_arm, 1),
            curl=(0, 0),
            left_foot=np.add(left[0], rest[0]),
            right_foot=np.add(right[0], rest[1]),
            toes=(0.6 * left[1], 0.6 * right[1]),
            splay=(0, 0),
        ),
    )


def mirrored(arm):
    return tuple((-x, y, z) for x, y, z in arm)


# Axe warrior: Tripo text-to-model, the second one. Types 66 and 72. Hands and axes are one stiff joint.
AXES = dict(
    crown=(0, 1.8, 0.16),
    pelvis=(0, 0.90, -0.08),
    waist=(0, 1.02, -0.08),
    chest=(0, 1.25, -0.10),
    neck=(0, 1.52, 0.02),
    shoulder=(0.40, 1.42, -0.10),
    elbow=(0.56, 1.08, -0.08),
    wrist=(0.60, 0.82, -0.02),
    palm=(0.62, 0.70, 0.05),
    tips=(0.67, 0.42, 0.20),
    hip=(0.20, 0.82, -0.08),
    knee=(0.29, 0.48, -0.10),
    ankle=(0.33, 0.14, -0.12),
    toe=(0.41, 0.05, 0.10),
)


def axe_limits():
    keep = side_limits(0, ([0.0, 0.19, 0.21, 0.5, 0.65, 0.8, 1.0, 1.2, 1.35, 1.5], [5, 5, 0.48, 0.48, 0.47, 0.45, 0.44, 0.42, 0.38, 0.36]), 0.86, 0.74, 1.62)
    for side in (".L", ".R"):
        for n in ("Shoulder", "Elbow"):
            keep[n + side] = lambda p, f=keep[n + side]: f(p) & (p[:, 1] > 0.78)
        keep["Fingers" + side] = nowhere
    return keep


AXE_LOW = ((0.50, -0.85, 0.10), (0.05, -0.80, 0.60), (-0.62, -0.62, 0.48))
# One axe is raised and the other held out. Two raised ones went through the ceiling.
AXE_READY = stance(
    drop=0.13, hips=(0, -8, 0), chest=(2, -14, 0), head=(0, 18, 0), curl=(0, 0), splay=(0, 0),
    left_arm=((0.85, -0.50, 0.20), (0.50, -0.30, 0.80), (0.15, -0.20, 0.95)),
    right_arm=((-0.90, -0.10, 0.10), (-0.05, 0.85, 0.45), (-0.25, 0.45, 0.85)),
    left_foot=(0, 0, 0.14), right_foot=(0, 0, -0.10), toes=(0, 10),
)
AXE_BLOW = stance(
    drop=0.13, shift=(0, 0.12), hips=(8, 10, 0), chest=(18, 22, 0), head=(-16, -18, 0), curl=(0, 0), splay=(0, 0),
    left_arm=((0.70, -0.65, -0.15), (0.40, -0.70, 0.40), (0.30, -0.45, 0.85)),
    right_arm=((-0.25, -0.35, 0.9), (0.15, -0.40, 1.0), (0.35, -0.55, 0.85)),
    left_foot=(0, 0, 0.20), right_foot=(0, 0, -0.14), toes=(0, 22),
)
RIGS[166] = dict(
    name="Axe warrior",
    sha256="59cd618a59656075ba8e5e6bbb9766c470a4a3a33e7d9314e1498a5d6dc2cb6b",
    joints=biped(AXES, dict(pelvis=0.32, spine=0.34, chest=0.38, head=0.26, upper=0.20, fore=0.16, hand=0.20, thigh=0.20, shin=0.17, foot=0.16)),
    limits=axe_limits(),
    walk=lambda t: swagger(AXES, t, AXE_LOW, mirrored(AXE_LOW)),
    strike=lambda u: biped_pose(AXES, between_two(AXE_READY, AXE_BLOW)(u)),
    rough=(0.45, 1.0),
    stretch=(1.15, 1, 1.15),
    grade=bright(1.5),
    **tall(102),
)


# Lord Dragoth: Tripo text-to-model.
HORNED = dict(
    crown=(0, 1.75, 0.10),
    pelvis=(0, 0.96, 0.0),
    waist=(0, 1.08, -0.02),
    chest=(0, 1.28, -0.02),
    neck=(0, 1.50, 0.02),
    shoulder=(0.30, 1.42, -0.05),
    elbow=(0.43, 1.15, -0.06),
    wrist=(0.55, 0.90, 0.03),
    palm=(0.58, 0.81, 0.06),
    tips=(0.55, 0.68, 0.10),
    hip=(0.17, 0.92, 0.0),
    knee=(0.25, 0.55, 0.0),
    ankle=(0.29, 0.14, -0.10),
    toe=(0.36, 0.05, 0.10),
)


def horned_limits():
    keep = side_limits(0, ([0.6, 0.62, 0.8, 1.0, 1.2, 1.35, 1.5, 1.6], [5, 0.42, 0.40, 0.32, 0.27, 0.25, 0.20, 0.20]), 0.93, 0.70, 1.66)
    cloth = lambda p: (np.abs(p[:, 0]) < 0.13) & (p[:, 1] > 0.55) & (p[:, 1] < 0.95) & ((p[:, 2] > 0.09) | (p[:, 2] < -0.09))
    for n in ("Hip", "Knee", "Ankle"):
        for side in (".L", ".R"):
            keep[n + side] = lambda p, f=keep[n + side]: f(p) & ~cloth(p)
    keep["Pelvis"] = lambda p, f=keep["Pelvis"]: f(p) | cloth(p)
    keep["Head"] = lambda p: (p[:, 1] > 1.46) & (np.abs(p[:, 0]) < 0.19)
    return keep


HORNED_LOW = ((0.55, -0.85, 0.05), (0.30, -0.70, 0.60), (0.10, -0.70, 0.70))
HORNED_READY = stance(
    drop=0.06, hips=(-4, -12, 0), chest=(-8, -22, 0), head=(4, 28, 0), curl=(30, 40), splay=(0, 0),
    left_arm=((0.70, -0.55, 0.45), (0.05, 0.10, 1.0), (0, 0.1, 1)),
    right_arm=((-0.85, 0.10, -0.45), (-0.30, 0.90, 0.30), (0, 0.8, 0.5)),
    left_foot=(0, 0, 0.12), right_foot=(0, 0, -0.10), toes=(0, 10),
)
HORNED_BLOW = stance(
    drop=0.12, shift=(0, 0.12), hips=(10, 12, 0), chest=(22, 26, 0), head=(-18, -24, 0), curl=(20, 10), splay=(0, 0),
    left_arm=((0.75, -0.62, -0.25), (0.40, -0.65, 0.60), (0.1, -0.7, 0.7)),
    right_arm=((-0.15, -0.10, 1.0), (0.25, -0.30, 1.0), (0.2, -0.5, 0.9)),
    left_foot=(0, 0, 0.24), right_foot=(0, 0, -0.14), toes=(0, 22),
)
RIGS[123] = dict(
    name="Dragoth",
    sha256="5a4231f25c51cc69fd796738858c674123f41d98f11736a62f3d2612ff67a46f",
    joints=biped(HORNED, dict(pelvis=0.22, spine=0.24, chest=0.27, head=0.19, upper=0.17, fore=0.13, hand=0.12, thigh=0.17, shin=0.15, foot=0.13)),
    limits=horned_limits(),
    walk=lambda t: swagger(HORNED, t, HORNED_LOW, mirrored(HORNED_LOW)),
    strike=lambda u: biped_pose(HORNED, between_two(HORNED_READY, HORNED_BLOW)(u)),
    grade=bright(1.35),
    glow=lambda c: np.clip((c[..., 0] - 4.0 * np.maximum(c[..., 1], c[..., 2]) - 0.35) * 8, 0, 1),
    **tall(102),
)


# Lion man: Tripo text-to-model. It was made in mid-stride, so the feet are brought together.
LION = {
    "crown": (0, 1.75, 0.20),
    "pelvis": (0, 0.84, -0.16),
    "waist": (0, 0.98, -0.14),
    "chest": (0, 1.24, -0.10),
    "neck": (0, 1.48, 0.05),
    "shoulder": (0.42, 1.35, -0.10),
    "elbow": (0.55, 1.08, -0.04),
    "wrist": (0.67, 0.85, 0.20),
    "palm": (0.71, 0.76, 0.28),
    "tips": (0.74, 0.60, 0.36),
    "hip.L": (0.19, 0.82, -0.10),
    "knee.L": (0.33, 0.50, 0.18),
    "ankle.L": (0.42, 0.22, -0.10),
    "toe.L": (0.46, 0.05, 0.25),
    "hip.R": (-0.19, 0.82, -0.16),
    "knee.R": (-0.32, 0.46, -0.03),
    "ankle.R": (-0.22, 0.34, -0.45),
    "toe.R": (-0.35, 0.05, -0.25),
}
LION_FEET = ((0, 0, -0.10), (-0.10, -0.08, 0.24))


def lion_limits():
    keep = side_limits(0, ([0.45, 0.48, 0.8, 1.0, 1.2, 1.3, 1.45], [5, 0.50, 0.44, 0.36, 0.35, 0.38, 0.42]), 0.88, 0.78, 1.46)
    cloth = lambda p: (np.abs(p[:, 0]) < 0.11) & (p[:, 1] > 0.33) & (p[:, 1] < 0.88) & ((p[:, 2] > 0.0) | (p[:, 2] < -0.28))
    for n in ("Hip", "Knee", "Ankle"):
        for side in (".L", ".R"):
            keep[n + side] = lambda p, f=keep[n + side]: f(p) & ~cloth(p)
    keep["Pelvis"] = lambda p, f=keep["Pelvis"]: f(p) | cloth(p)
    keep["Head"] = lambda p: (p[:, 1] > 1.18) & ((p[:, 2] > 0.18) | (p[:, 1] > 1.5)) & (np.abs(p[:, 0]) < 0.36)
    return keep


def lion_fur(c):
    """The red mane and loins become brown, and the skin more yellow."""
    c = bright(1.45)(c) * (1.0, 1.0, 0.66)
    red = np.clip((c[..., :1] / np.maximum(c[..., 1:2], 1e-4) - 1.35) / 0.5, 0, 1)
    fur = c[..., :1] * (0.92, 0.56, 0.24)
    return c * (1 - red) * (1.0, 1.06, 0.90) + fur * red


LION_LOW = ((0.50, -0.85, 0.10), (0.35, -0.65, 0.65), (0.10, -0.65, 0.75))
LION_READY = stance(
    drop=0.04, shift=(0, -0.06), hips=(-2, 0, 0), chest=(-10, 0, 0), head=(-4, 0, 0), curl=(0, 0), splay=(0, 0),
    left_arm=((0.80, 0.50, 0.05), (0.0, 1.0, 0.15), (-0.45, 0.85, 0.3)),
    right_arm=((-0.80, 0.50, 0.05), (0.0, 1.0, 0.15), (0.45, 0.85, 0.3)),
    left_foot=LION_FEET[0], right_foot=LION_FEET[1], toes=(0, 0),
)
LION_BLOW = stance(
    drop=0.13, shift=(0, 0.16), hips=(8, 0, 0), chest=(18, 0, 0), head=(-20, 0, 0), curl=(0, 0), splay=(0, 0),
    left_arm=((0.85, 0.05, 0.50), (0.45, 0.25, 0.85), (0.35, 0.5, 0.8)),
    right_arm=((-0.85, 0.05, 0.50), (-0.45, 0.25, 0.85), (-0.35, 0.5, 0.8)),
    left_foot=(0, 0, 0.10), right_foot=(-0.10, -0.08, 0.10), toes=(0, 12),
)
RIGS[182] = dict(
    name="Lion man",
    sha256="c1ac1eaeff1311c9aa7c7c13efc26bf3b081114332cfa65982ea185f8fbcd08e",
    joints=biped(LION, dict(pelvis=0.24, spine=0.28, chest=0.34, head=0.28, upper=0.16, fore=0.14, hand=0.13, thigh=0.19, shin=0.14, foot=0.13)),
    limits=lion_limits(),
    relax=8,
    walk=lambda t: swagger(LION, t, LION_LOW, mirrored(LION_LOW), stride=0.13, lift=0.10, lean=8, rest=LION_FEET),
    strike=lambda u: biped_pose(LION, between_two(LION_READY, LION_BLOW)(u)),
    stretch=(1.25, 1, 1.2),
    grade=lion_fur,
    **tall(92),
)


# Trident mage: Tripo text-to-model. It floats, a trident in each hand.
TRIDENTS = dict(
    crown=(0, 1.8, -0.05),
    pelvis=(0, 0.98, -0.04),
    waist=(0, 1.08, -0.04),
    chest=(0, 1.24, -0.04),
    neck=(0, 1.44, -0.03),
    shoulder=(0.17, 1.39, -0.05),
    elbow=(0.31, 1.20, 0.02),
    wrist=(0.42, 1.10, 0.10),
    palm=(0.48, 1.08, 0.13),
    tips=(0.86, 1.08, 0.14),
    hem=(0.10, 0.10, -0.04),
)


def trident_limits():
    keep = sleeve_limits(([0.5, 0.7, 0.9, 1.0, 1.2, 1.35, 1.5], [0.235, 0.235, 0.22, 0.20, 0.18, 0.165, 0.17]), 0.5, 1.5)
    held = lambda p: (np.abs(p[:, 0]) > 0.455) | ((np.abs(p[:, 0]) > 0.35) & (p[:, 2] > 0.105) & (p[:, 1] < 1.12) & (p[:, 1] > 1.02))
    for side in (".L", ".R"):
        keep["Elbow" + side] = lambda p, f=keep["Elbow" + side]: f(p) & ~held(p)
        keep["Shoulder" + side] = lambda p, f=keep["Shoulder" + side]: f(p) & ~held(p)
        keep["Fingers" + side] = nowhere
    keep["Head"] = lambda p: (p[:, 1] > 1.38) & (np.abs(p[:, 0]) < 0.16)
    return keep


def trident_walk(t):
    """Drifts up and down, the tridents circling slowly at its sides."""
    return robed_pose(
        hips=(3 * wave(t), 0, 0),
        chest=(4 + 2 * wave(2 * t), -5 * wave(t), 3 * wave(t + 0.25)),
        head=(4 * wave(t + 0.1), 9 * wave(t + 0.2), 0),
        left=(18 + 8 * wave(t), 4 * wave(2 * t)),
        right=(18 + 8 * wave(t + 0.4), 4 * wave(2 * t + 0.4)),
        left_fore=(12 + 6 * wave(2 * t), 0),
        right_fore=(12 + 6 * wave(2 * t + 0.4), 0),
        skirt=(8 * wave(t - 0.15), 8 * wave(t - 0.3)),
        shift=(0.02 * wave(t + 0.25), 0.05 * wave(2 * t), 0),
    )


RIGS[131] = dict(
    name="Trident mage",
    sha256="a479d7f1acce1f8bfa73355e880a87f3042ae8650c4e46d775193485590c20a7",
    joints=robed(TRIDENTS, {**ROBE, "head": 0.18, "hand": 0.14, "skirt": 0.24}),
    limits=trident_limits(),
    relax=6,
    planted=False,
    offset=(0, 0.06, 0),
    walk=trident_walk,
    strike=lambda u: robed_pose(
        **between_two(
            dict(chest=(0, 0, 0), left=(6, 20), right=(6, 20), left_fore=(8, 6), right_fore=(8, 6), head=(-4, 0, 0), shift=(0, 0.04, 0), skirt=(-4, -4)),
            dict(chest=(-6, 0, 0), left=(10, 62), right=(10, 62), left_fore=(6, 30), right_fore=(6, 30), head=(-12, 0, 0), shift=(0, 0.12, 0), skirt=(-10, -10)),
        )(u)
    ),
    # red eyes, and a hem and tridents that shine faintly in the dark
    glow=lambda c: np.clip((c[..., 0] - 3.2 * np.maximum(c[..., 1], c[..., 2]) - 0.25) * 6, 0, 1) + 0.45 * np.clip((c[..., 1] - 2 * c[..., 2] - 0.10) * 6, 0, 1),
    grade=bright(1.25),
    **tall(62),
)


# Bat: Tripo text-to-model. Types 28 and 35.
def bat_joints():
    joints = [
        ("Body", None, (0, 0.62, -0.22), (0, 1.05, 0.12), 0.42, 1, 1),
        ("Head", "Body", (0, 1.14, 0.25), (0, 1.16, 0.70), 0.36, 1, 1),
        ("Jaw", "Head", (0, 1.00, 0.42), (0, 0.86, 0.64), 0.14, 1, 1),
    ]
    for side, s in ((".L", 1), (".R", -1)):
        at = lambda x, y, z, s=s: (s * x, y, z)
        joints += [
            ("Wing" + side, "Body", at(0.34, 1.12, -0.24), at(1.05, 1.42, -0.28), 0.50, 1, 1),
            ("Tip" + side, "Wing" + side, at(1.05, 1.42, -0.28), at(1.56, 1.40, -0.62), 0.50, 1, 1),
            ("Leg" + side, "Body", at(0.24, 0.52, -0.33), at(0.48, 0.10, -0.34), 0.16, 1, 1),
        ]
    return joints


def bat_limits():
    out = lambda p: np.abs(p[:, 0])
    leg = lambda p: (p[:, 1] < 0.50) & (out(p) > 0.14) & (out(p) < 0.62)
    wing = lambda p: ~leg(p) & (((out(p) > 0.33) & (p[:, 2] < -0.06)) | (out(p) > 0.56))
    jaw = lambda p: (p[:, 2] > 0.42) & (p[:, 1] < np.interp(p[:, 2], [0.42, 0.60, 0.7], [1.02, 0.94, 0.90])) & (out(p) < 0.12)
    keep = {
        "Body": lambda p: ~leg(p) & (~wing(p) | (out(p) < 0.42)) & (p[:, 2] < 0.48),
        "Head": lambda p: (p[:, 2] > 0.14) & (p[:, 1] > 0.85) & ~jaw(p) & (out(p) < 0.56),
        "Jaw": jaw,
    }
    for side, s in ((".L", 1), (".R", -1)):
        own = lambda f, s=s: lambda p: f(p) & (s * p[:, 0] > 0)
        keep["Wing" + side] = own(wing)
        keep["Tip" + side] = own(lambda p: wing(p) & (out(p) > 0.85))
        keep["Leg" + side] = own(leg)
    return keep


def bat_pose(beat, lag, body=(0, 0, 0), head=(0, 0, 0), jaw=0.0, legs=0.0, shift=(0, 0, 0)):
    """beat and lag run from -1 to 1 through a wing beat; the wing tips follow the arms."""
    pose = {"shift": {"Body": tuple(shift)}, "Body": attitude(*body), "Head": attitude(*head), "Jaw": pitch(-float(jaw))}
    for side, s in ((".L", 1), (".R", -1)):
        pose["Wing" + side] = turn((0, 0, 1), s * (30 * float(beat) - 12)) @ turn((0, 1, 0), -s * 8 * float(beat))
        pose["Tip" + side] = turn((0, 0, 1), s * (34 * float(lag) - 8)) @ turn((0, 1, 0), s * 10)
        pose["Leg" + side] = pitch(float(legs))
    return pose


def bat_walk(t):
    """Eight wing beats in a loop. The body sinks as the wings rise."""
    a = 8 * t
    return bat_pose(
        wave(a), wave(a - 0.16), body=(6 + 4 * wave(2 * t), 5 * wave(t), 6 * wave(t + 0.25)), head=(4 * wave(3 * t), 9 * wave(t + 0.1), 0),
        jaw=10 + 10 * wave(3 * t), legs=10 + 8 * wave(a), shift=(0.10 * wave(t), 0.05 * wave(2 * t) - 0.06 * wave(a), 0),
    )


RIGS[128] = dict(
    name="Bat",
    sha256="291a538589c6073b368a80ebfb4bf3d1a433747e80e26c4ba4111fb5d794607c",
    joints=bat_joints(),
    limits=bat_limits(),
    relax=8,
    planted=False,
    frames=64,
    walk=bat_walk,
    strike=lambda u: bat_pose(
        **between_two(
            dict(beat=1.1, lag=0.9, body=(-24, 0, 0), head=(-6, 0, 0), jaw=0, legs=-10, shift=(0, 0.12, -0.20)),
            dict(beat=-0.7, lag=-0.2, body=(20, 0, 0), head=(-10, 0, 0), jaw=-16, legs=-55, shift=(0, -0.06, 0.45)),
        )(u)
    ),
    grade=lambda c: bright(1.45)(c) * (1.12, 0.95, 0.62),
    **tall(58),
)


# Beaked plant: Tripo text-to-model. A pumpkin body on legs with two knees each.
BEAK_LEG = ((0.21, 0.68, 0.06), (0.30, 0.44, 0.14), (0.18, 0.25, -0.15), (0.46, 0.05, 0.24))
BEAK_ARM = ((0.45, 1.16, -0.23), (0.60, 0.90, -0.29), (0.70, 0.71, -0.08), (0.82, 0.42, -0.04))


def beak_joints():
    joints = [("Body", None, (0, 0.75, -0.05), (0, 1.35, -0.05), 0.60, 1, 1), ("Leaves", "Body", (0, 1.46, 0.12), (-0.02, 1.76, 0.02), 0.22, 1, 1)]
    for side, s in (("L", 1), ("R", -1)):
        joints += leg(side, "Body", [(s * x, y, z) for x, y, z in BEAK_LEG], (0.13, 0.12, 0.14))
        joints += chain("Arm" + side, "Body", [(s * x, y, z) for x, y, z in BEAK_ARM], [0.10, 0.10, 0.16])
    return joints


def beak_limits():
    out = lambda p: np.abs(p[:, 0])
    arm = lambda p: (p[:, 1] > 0.29) & (p[:, 1] < 1.23) & (out(p) > np.interp(p[:, 1], [0.3, 0.6, 0.8, 0.9, 1.0, 1.1, 1.23], [0.50, 0.46, 0.46, 0.49, 0.50, 0.48, 0.455]))
    keep = {
        "Body": lambda p: ~arm(p) & (p[:, 1] > 0.62) & ((p[:, 1] < 1.52) | (p[:, 2] < -0.05)),
        "Leaves": lambda p: (p[:, 1] > 1.44) & (p[:, 2] > -0.05) & (out(p) < 0.32),
    }
    for side, s in (("L", 1), ("R", -1)):
        own = lambda f, s=s: lambda p: f(p) & (s * p[:, 0] > 0)
        keep.update({n + side: own(lambda p: ~arm(p) & (p[:, 1] < 0.70)) for n in ("Hip.", "Knee.", "Foot.")})
        keep.update({f"Arm{side}{i}": own(arm) for i in range(3)})
    return keep


def beak_pose(t, feet, body=(0, 0, 0), shift=(0, 0, 0), left=(0, 0, 0), right=(0, 0, 0), wild=1.0):
    """left and right lift the arms forward and out and bend the elbows, in degrees."""
    pose = {"shift": {"Body": tuple(shift)}, "Body": attitude(*body), "Leaves": attitude(8 * wild * wave(4 * t), 0, 7 * wild * wave(2 * t)), "legs": {}}
    for i, (side, s, (forward, out, bend)) in enumerate((("L", 1, left), ("R", -1, right))):
        pose[f"Arm{side}0"] = pitch(-float(forward)) @ turn((0, 0, 1), s * float(out))
        pose[f"Arm{side}1"] = pitch(-float(bend))
        pose[f"Arm{side}2"] = pitch(-0.4 * float(bend) - 8 * wild * wave(4 * t + 0.3 * i))
        x, y, z = np.add(BEAK_LEG[2], feet[i]) * (s, 1, 1)
        pose["legs"]["Hip." + side] = ((x, y, z), (0.3 * s, 0, 1), pitch(120 * float(feet[i][1])))
    return pose


def beak_walk(t):
    """A bouncing strut on curled toes, the claws opening and closing."""
    feet = [step(2 * t + k, 0.12, 0.11) for k in (0, 0.5)]
    s = wave(2 * t)
    return beak_pose(
        t, feet, body=(4 * wave(4 * t), 7 * s, 5 * wave(2 * t + 0.25)), shift=(-0.03 * wave(2 * t + 0.25), 0.03 * wave(4 * t + 0.25) - 0.02, 0),
        left=(24 - 14 * s, 8, 34 + 8 * wave(4 * t)), right=(24 + 14 * s, 8, 34 - 8 * wave(4 * t)),
    )


RIGS[113] = dict(
    name="Beaked plant",
    sha256="c70c0a1d7846ed907ad05b87d211b134c70325feecd3be727d701886b3b6c6e1",
    joints=beak_joints(),
    limits=beak_limits(),
    relax=5,
    walk=beak_walk,
    strike=lambda u: beak_pose(
        0.1,
        **between_two(
            dict(feet=((0, 0, 0), (0, 0, 0)), body=(-20, 0, 0), shift=(0, -0.05, -0.12), left=(60, 40, 40), right=(60, 40, 40), wild=0.3),
            dict(feet=((0, 0, 0.10), (0, 0, -0.04)), body=(30, 0, 0), shift=(0, -0.06, 0.20), left=(74, -8, 14), right=(74, -8, 14), wild=0.3),
        )(u),
    ),
    **tall(60),
)


# Archer larva: Tripo text-to-model. The body lies along its way and the chest stands up.
LARVA_TAIL = [(0, 0.30, 0.55), (0, 0.30, 0.15), (-0.02, 0.28, -0.30), (-0.08, 0.24, -0.75), (-0.18, 0.17, -1.20), (-0.27, 0.06, -1.62)]
LARVA_ARM = ((0.37, 1.30, 1.08), (0.44, 1.02, 1.14), (0.43, 0.86, 1.42), (0.38, 0.66, 1.60))


def larva_joints():
    joints = [
        ("Base", None, (0, 0.25, 0.60), (0, 0.40, 0.92), 0.50, 1, 1),
        ("Waist", "Base", (0, 0.45, 0.95), (0, 0.90, 1.00), 0.42, 1, 1),
        ("Chest", "Waist", (0, 0.90, 1.00), (0, 1.38, 0.96), 0.42, 1, 1),
        ("Head", "Chest", (0, 1.42, 1.02), (0, 1.58, 1.42), 0.32, 1, 1),
    ] + chain("Tail", "Base", LARVA_TAIL, [0.46, 0.44, 0.40, 0.34, 0.28])
    for side, s in (("L", 1), ("R", -1)):
        joints += chain("Arm" + side, "Chest", [(s * x, y, z) for x, y, z in LARVA_ARM], [0.17, 0.15, 0.17])
    return joints


def larva_limits():
    out = lambda p: np.abs(p[:, 0])
    quiver = lambda p: (p[:, 2] < 0.87) & (p[:, 1] > 0.82)
    arm = lambda p: ~quiver(p) & (((p[:, 2] > 1.32) & (p[:, 1] < 1.10)) | ((p[:, 2] > 0.92) & (p[:, 1] > 0.75) & (p[:, 1] < 1.44) & (out(p) > np.interp(p[:, 1], [0.8, 1.0, 1.2, 1.4], [0.33, 0.31, 0.30, 0.27]))))
    keep = {
        "Base": lambda p: (p[:, 1] < 0.72) & (p[:, 2] > 0.25) & ~arm(p),
        "Waist": lambda p: (p[:, 1] > 0.25) & (p[:, 1] < 1.10) & (p[:, 2] > 0.60) & ~arm(p) & ~quiver(p),
        "Chest": lambda p: quiver(p) | ((p[:, 1] > 0.72) & (p[:, 2] > 0.60) & ~arm(p)),
        "Head": lambda p: ~quiver(p) & (p[:, 1] > 1.32) & (out(p) < 0.24) & (p[:, 2] > 0.86) & ((p[:, 2] > 1.1) | (p[:, 1] > 1.45)),
    }
    keep.update({f"Tail{i}": lambda p: (p[:, 2] < 0.62) & (p[:, 1] < 0.82) for i in range(5)})
    for side, s in (("L", 1), ("R", -1)):
        keep.update({f"Arm{side}{i}": lambda p, s=s: arm(p) & (s * p[:, 0] > 0) for i in range(3)})
    return keep


def larva_pose(t, waist=(0, 0, 0), chest=(0, 0, 0), head=(0, 0, 0), left=(0, 0, 0), right=(0, 0, 0), surge=0.0, wild=1.0):
    """left and right lift the arms forward and out and bend the elbows, in degrees."""
    pose = {"shift": {"Base": (0, 0, float(surge))}, "Waist": attitude(*waist), "Chest": attitude(*chest), "Head": attitude(*head)}
    pose["Base"] = attitude(0, 3 * wild * wave(t), 0)
    for i in range(5):
        pose[f"Tail{i}"] = turn((0, 1, 0), 9 * wild * wave(2 * t - 0.16 * i))
        pose["shift"][f"Tail{i}"] = (0, 0.035 * wild * max(0.0, wave(2 * t - 0.2 * i)), 0)
    for side, s, (forward, out, bend) in (("L", 1, left), ("R", -1, right)):
        pose[f"Arm{side}0"] = turn((0, 1, 0), s * 0.5 * float(out)) @ pitch(-float(forward)) @ turn((0, 0, 1), s * float(out))
        pose[f"Arm{side}1"] = pitch(-float(bend))
        pose[f"Arm{side}2"] = pitch(-0.3 * float(bend))
    return pose


def larva_walk(t):
    """Crawls: a wave runs down the tail while the chest sways and the claws grope ahead."""
    s = wave(2 * t)
    return larva_pose(
        t, waist=(3 * wave(2 * t + 0.1), 5 * s, 4 * wave(t)), chest=(3 * wave(2 * t + 0.3), 5 * s, -3 * wave(t)), head=(4 * wave(2 * t), 14 * wave(t + 0.1), 0),
        left=(12 + 14 * s, 4, 10 + 12 * wave(2 * t + 0.2)), right=(12 - 14 * s, 4, 10 - 12 * wave(2 * t + 0.2)), surge=0.03 * s,
    )


# It draws an arrow with the right hand and looses it.
RIGS[129] = dict(
    name="Archer larva",
    sha256="7794e58a8538d71682540bf4a5e117d4f8bf31fd1d0755510abf905face6a90d",
    joints=larva_joints(),
    limits=larva_limits(),
    relax=8,
    walk=larva_walk,
    strike=lambda u: larva_pose(
        0.1,
        **between_two(
            dict(waist=(-8, -14, 0), chest=(-8, -20, 0), head=(6, 32, 0), left=(66, -14, 0), right=(30, 30, 70), surge=-0.06, wild=0.4),
            dict(waist=(8, 6, 0), chest=(8, 10, 0), head=(-4, -14, 0), left=(66, 0, -6), right=(76, 6, 0), surge=0.06, wild=0.4),
        )(u),
    ),
    stretch=(1.1, 1, 0.62),
    offset=(0, 0, -0.30),
    grade=bright(1.2),
    **tall(81),
)


# Hovering skeleton: Tripo text-to-model. Type 73, half a body in a torn shroud.
def wraith_joints():
    joints = [
        ("Chest", None, (0, 0.95, -0.17), (0, 1.38, -0.20), 0.34, 1, 1),
        ("Head", "Chest", (0, 1.40, -0.13), (0, 1.72, -0.07), 0.24, 1, 1),
        ("Jaw", "Head", (0, 1.50, -0.04), (0, 1.41, 0.05), 0.12, 1, 1),
        ("Shroud", "Chest", (0, 1.00, -0.33), (0, 0.66, -0.33), 0.40, 1, 1),
        ("Train", "Shroud", (0, 0.66, -0.33), (0, 0.34, -0.33), 0.40, 1, 1),
        ("Tail", "Train", (0, 0.34, -0.33), (0, 0.00, -0.33), 0.40, 1, 1),
    ]
    for side, s in ((".L", 1), (".R", -1)):
        at = lambda x, y, z, s=s: (s * x, y, z)
        joints += [
            ("Arm" + side, "Chest", at(0.29, 1.30, -0.20), at(0.60, 0.95, 0.06), 0.12, 1, 1),
            ("Fore" + side, "Arm" + side, at(0.60, 0.95, 0.06), at(0.70, 1.26, 0.22), 0.12, 1, 1),
            ("Hand" + side, "Fore" + side, at(0.70, 1.26, 0.22), at(0.56, 1.46, 0.29), 0.24, 1, 1),
            ("Rag" + side, "Shroud", at(0.36, 0.86, -0.26), at(0.46, 0.45, -0.28), 0.16, 1, 1),
        ]
    return joints


def wraith_limits():
    out = lambda p: np.abs(p[:, 0])

    def bone(p):
        """The upper arm runs in front of the cloth on the shoulder."""
        a, b = np.array((0.29, 1.30, -0.20)), np.array((0.60, 0.95, 0.06))
        q = np.stack([out(p), p[:, 1], p[:, 2]], 1) - a
        t = np.clip(q @ (b - a) / ((b - a) @ (b - a)), 0, 1)
        return (np.linalg.norm(q - t[:, None] * (b - a), axis=1) < 0.075) & (t > 0.06)

    arm = lambda p: (out(p) > 0.44) & (p[:, 1] > 0.90) | (out(p) > 0.36) & (p[:, 2] > 0.10) | bone(p)
    spine = lambda p: (out(p) < 0.075) & (p[:, 2] > -0.255) & (p[:, 1] > 0.60)
    cage = lambda p: (p[:, 2] > -0.20) & (p[:, 1] > 0.82)
    cloth = lambda p: ~arm(p) & ~spine(p) & ~cage(p) & (p[:, 1] < 1.18)
    jaw = lambda p: (p[:, 2] > -0.06) & (out(p) < 0.10) & (p[:, 1] > 1.36) & (p[:, 1] < np.interp(p[:, 2], [-0.06, 0.02, 0.10], [1.53, 1.485, 1.475]))
    keep = {
        "Chest": lambda p: ~arm(p) & (p[:, 1] < 1.52) & ~jaw(p) & (spine(p) | cage(p) | (p[:, 1] > 0.80)),
        "Head": lambda p: ~arm(p) & (p[:, 1] > 1.40) & ~jaw(p),
        "Jaw": jaw,
        "Shroud": cloth,
        "Train": lambda p: cloth(p) & (p[:, 1] < 0.85),
        "Tail": lambda p: cloth(p) & (p[:, 1] < 0.52),
    }
    for side, s in ((".L", 1), (".R", -1)):
        own = lambda f, s=s: lambda p: f(p) & (s * p[:, 0] > 0)
        keep["Arm" + side] = own(lambda p: arm(p) & (p[:, 1] < 1.33) & (p[:, 2] < 0.12))
        keep["Fore" + side] = own(lambda p: arm(p) & (out(p) > 0.52) & (p[:, 1] < 1.32))
        keep["Hand" + side] = own(lambda p: arm(p) & (p[:, 1] > 1.21) & (out(p) > 0.38))
        keep["Rag" + side] = own(lambda p: cloth(p) & (out(p) > 0.26) & (p[:, 1] < 0.95))
    return keep


def wraith_pose(t, chest=(0, 0, 0), head=(0, 0, 0), jaw=0.0, left=(0, 0, 0), right=(0, 0, 0), claws=0.0, trail=0.0, shift=(0, 0, 0), wild=1.0):
    """left and right turn the upper arm forward and outward and the forearm forward.
    trail lifts the shroud backward. It follows in waves that run down the cloth."""
    drift = lambda late, size: float(trail) + float(wild) * size * wave(2 * t - late)
    pose = {
        "shift": {"Chest": tuple(shift)},
        "Chest": attitude(*chest),
        "Head": attitude(*head),
        "Jaw": pitch(float(jaw)),
        "Shroud": attitude(drift(0.10, 4), 0, float(wild) * 3 * wave(t)),
        "Train": attitude(drift(0.28, 8), 0, float(wild) * 6 * wave(t - 0.12)),
        "Tail": attitude(drift(0.46, 12), 0, float(wild) * 9 * wave(t - 0.24)),
    }
    for side, s, (fore, out, elbow), late in ((".L", 1, left, 0.0), (".R", -1, right, 0.4)):
        pose["Arm" + side] = turn((0, 0, 1), s * float(out)) @ pitch(float(fore))
        pose["Fore" + side] = pitch(float(elbow))
        pose["Hand" + side] = turn((0, 1, 0), s * float(claws)) @ pitch(0.6 * float(elbow))
        pose["Rag" + side] = attitude(drift(0.2 + late, 9), 0, s * (26 + float(wild) * 8 * wave(2 * t - late)))
    return pose


def wraith_walk(t):
    """Hangs in the air, rises and sinks, and weaves its hands in turn."""
    return wraith_pose(
        t, chest=(4 + 3 * wave(t), 6 * wave(t + 0.2), 5 * wave(t)), head=(3 * wave(2 * t), 10 * wave(t + 0.35), -4 * wave(t)),
        jaw=7 + 7 * wave(2 * t + 0.3),
        left=(8 * wave(t), 14 + 8 * wave(t + 0.25), 10 * wave(t + 0.1)),
        right=(8 * wave(t + 0.5), 14 + 8 * wave(t + 0.6), 10 * wave(t + 0.55)),
        claws=8 * wave(2 * t), trail=3, shift=(0.05 * wave(t), 0.05 * wave(2 * t), 0),
    )


RIGS[173] = dict(
    name="Hovering skeleton",
    sha256="b5abb303ff76076533e55a4aac37bdffc04838ed026dca33c95e64d4eba7f7ff",
    joints=wraith_joints(),
    limits=wraith_limits(),
    relax=3,
    planted=False,
    offset=(0, 0.08, 0.10),
    stretch=(1.08, 0.90, 1.08),
    walk=wraith_walk,
    strike=lambda u: wraith_pose(
        0.0,
        **between_two(
            dict(chest=(-14, 0, 0), head=(-8, 0, 0), jaw=4, left=(-10, 46, -14), right=(-10, 46, -14), claws=-12, trail=2, shift=(0, 0.10, -0.12)),
            dict(chest=(22, 0, 0), head=(-18, 0, 0), jaw=34, left=(-52, 22, 16), right=(-52, 22, 16), claws=-6, trail=4, shift=(0, 0.00, 0.44)),
        )(u),
    ),
    glow=lambda c: np.clip((c[..., 0] - 2.6 * np.maximum(c[..., 1], c[..., 2]) - 0.08) * 8, 0, 1),
    grade=lambda c: bright(1.15)(c) * (1.0, 1.02, 1.10),
    **tall(130),
)
