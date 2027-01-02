"""Rigs for robed creatures and other two-legged ones. See dm1_creature_rigs.py."""

import numpy as np

from dm1_creature_poses import add_jaw, attitude, between_two, biped, biped_pose, chain, gait, nowhere, pitch, stance
from dm1_joints import turn

RIGS = {}
wave = lambda turns: float(np.sin(2 * np.pi * turns))


def robed(m, reach):
    """A biped whose legs are the two halves of a skirt."""
    joints = biped(m, reach)
    for side, out in ((".L", 1), (".R", -1)):
        x, y, z = m["hem"]
        joints.append(("Skirt" + side, "Pelvis", (0.4 * x * out, m["pelvis"][1], z), (x * out, y, z), reach["skirt"], 1, 1))
    return joints


def arm(forward, out, side, twist=0):
    """Swing a hanging arm forward and outward, in degrees."""
    s = 1 if side == ".L" else -1
    return turn((1, 0, 0), -float(forward)) @ turn((0, 0, 1), s * float(out)) @ turn((0, 1, 0), s * float(twist))


def robed_pose(
    hips=(0, 0, 0), chest=(0, 0, 0), head=(0, 0, 0), left=(0, 0), right=(0, 0), left_fore=(0, 0), right_fore=(0, 0),
    hands=(0, 0), skirt=(0, 0), shift=(0, 0, 0), rock=0
):
    """Arms are given as degrees forward and outward from where they rest."""
    half = attitude(*(0.5 * np.asarray(chest, float)))
    pose = {"shift": {"Pelvis": tuple(shift)}, "Pelvis": attitude(*hips), "Spine": half, "Chest": half}
    pose["Head"] = attitude(*head)
    for side, upper, fore, hand, swing in (
        (".L", left, left_fore, hands[0], skirt[0]),
        (".R", right, right_fore, hands[1], skirt[1]),
    ):
        pose["Shoulder" + side] = arm(*upper, side)
        pose["Elbow" + side] = arm(*fore, side)
        pose["Wrist" + side] = arm(hand, 0, side)
        # the hem stays level while the body leans
        pose["Skirt" + side] = ("world", pitch(-float(swing)) @ turn((0, 0, 1), rock))
    return pose


def robed_walk(t, lean=4, stride=6, sway=3, arms=5):
    """One stride in a loop: the skirt halves swing in turn and the body follows."""
    s = wave(t)
    return robed_pose(
        hips=(0, 3 * s, 0),
        chest=(lean + 1.5 * wave(2 * t), -5 * s, sway * wave(t + 0.25)),
        head=(1.5 * wave(2 * t + 0.2), 4 * s, 0),
        left=(-arms * s, 2),
        right=(arms * s, 2),
        left_fore=(4 * wave(t + 0.1), 0),
        right_fore=(4 * wave(t + 0.6), 0),
        skirt=(stride * s, -stride * s),
        shift=(0.012 * wave(t + 0.25), 0.010 * wave(2 * t), 0),
    )


def sleeve_limits(edge, hem=0.7, top=1.55):
    """edge gives how far out the body ends at each height. Sleeves hang no lower than hem."""
    out = lambda p: np.abs(p[:, 0])
    reach = lambda p: np.interp(p[:, 1], *edge)
    fore = lambda p: (out(p) > reach(p)) & (p[:, 1] > hem) & (p[:, 1] < top)
    upper = lambda p: (out(p) > reach(p) - 0.06) & (p[:, 1] > 1.0) & (p[:, 1] < top)
    body = lambda p: ~fore(p) | (p[:, 1] > 1.35)
    keep = {n: body for n in ("Pelvis", "Spine", "Chest", "Skirt.L", "Skirt.R")}
    for side, s in ((".L", 1), (".R", -1)):
        half = lambda f, s=s: lambda p: f(p) & (s * p[:, 0] > 0)
        keep["Shoulder" + side] = half(upper)
        keep.update({n + side: half(fore) for n in ("Elbow", "Wrist", "Fingers")})
    return keep


# Grey Lord: Tripo text-to-model.
GREY_LORD = dict(
    crown=(0, 1.8, 0.0),
    pelvis=(0, 1.02, -0.02),
    waist=(0, 1.12, -0.02),
    chest=(0, 1.28, -0.03),
    neck=(0, 1.55, 0.0),
    shoulder=(0.20, 1.45, -0.05),
    elbow=(0.34, 1.22, 0.0),
    wrist=(0.47, 1.13, 0.16),
    palm=(0.53, 1.13, 0.25),
    tips=(0.60, 1.13, 0.34),
    hem=(0.22, 0.05, -0.05),
)
ROBE = dict(pelvis=0.20, spine=0.20, chest=0.19, head=0.14, upper=0.11, fore=0.13, hand=0.05, skirt=0.26)

RIGS[26] = dict(
    name="Grey Lord",
    sha256="1829640356dab4412e28f6faa38bb5d411871dc3e3683c30498d53ef989b83fe",
    joints=robed(GREY_LORD, ROBE),
    limits=sleeve_limits(([0.7, 1.1, 1.3, 1.5], [0.31, 0.26, 0.24, 0.18])),
    relax=8,
    walk=lambda t: robed_walk(t, lean=2, stride=5, arms=3),
    strike=lambda u: robed_pose(
        **between_two(
            dict(chest=(-9, 0, 0), left=(-6, 16), right=(-6, 16), left_fore=(44, 0), right_fore=(44, 0), hands=(0, 0), head=(4, 0, 0)),
            dict(chest=(13, 0, 0), left=(52, -14), right=(52, -14), left_fore=(6, -10), right_fore=(6, -10), hands=(-20, -20), head=(-6, 0, 0)),
        )(u)
    ),
    span=93 / 64 / 1.8,
    frame=64,
)


# Ghost: Tripo text-to-model. The shroud trails from the chest and nothing touches the floor.
GHOST_TAIL = [
    (0, 1.15, 0.0),
    (0, 0.85, 0.0),
    (0.03, 0.56, 0.02),
    (0.10, 0.34, -0.03),
    (-0.03, 0.15, -0.10),
    (0.04, 0.0, -0.13),
]
GHOST_ARM = ((0.20, 1.45, -0.06), (0.28, 1.20, -0.05), (0.40, 1.00, 0.06), (0.44, 0.75, 0.13))


def ghost_joints():
    joints = [
        ("Chest", None, (0, 1.10, 0), (0, 1.50, 0), 0.20, 1, 1),
        ("Head", "Chest", (0, 1.52, 0), (0, 1.80, 0.05), 0.12, 1, 1),
    ]
    joints += chain("Shroud", "Chest", GHOST_TAIL, [0.22, 0.20, 0.15, 0.10, 0.07])
    for side, out in ((".L", 1), (".R", -1)):
        a, b, c, d = [(x * out, y, z) for x, y, z in GHOST_ARM]
        joints.append(("Shoulder" + side, "Chest", a, b, 0.09, 1, 1))
        joints.append(("Elbow" + side, "Shoulder" + side, b, c, 0.07, 1, 1))
        joints.append(("Wrist" + side, "Elbow" + side, c, d, 0.07, 1, 1))
    return joints


def ghost_limits():
    out = lambda p: np.abs(p[:, 0])
    fore = lambda p: (out(p) > np.interp(p[:, 1], [0.7, 1.1, 1.25], [0.30, 0.28, 0.24])) & (p[:, 1] < 1.32)
    keep = {f"Shroud{i}": lambda p: ~fore(p) & (p[:, 1] < 1.25) for i in range(5)}
    keep["Chest"] = lambda p: ~fore(p) & (p[:, 1] > 0.8)
    for side, s in ((".L", 1), (".R", -1)):
        keep["Shoulder" + side] = lambda p, s=s: (s * p[:, 0] > 0.13) & (p[:, 1] > 1.05)
        keep["Elbow" + side] = keep["Wrist" + side] = lambda p, s=s: fore(p) & (s * p[:, 0] > 0)
    return keep


def ghost_pose(t, chest, head, left, right, fore, hands, trail, lift=0.0, surge=0.0):
    pose = {"shift": {"Chest": (0, 0.06 + 0.03 * wave(t) + lift, surge)}, "Chest": attitude(*chest)}
    pose["Head"] = attitude(*head)
    for i in range(5):
        pose[f"Shroud{i}"] = attitude(trail - 2 + 5 * wave(t - 0.13 * i), 6 * wave(t - 0.1 * i), 5 * wave(t - 0.16 * i))
    for i, (side, upper) in enumerate(((".L", left), (".R", right))):
        pose["Shoulder" + side] = arm(*upper, side)
        pose["Elbow" + side] = arm(fore[i], 0, side)
        pose["Wrist" + side] = arm(hands[i], 0, side)
    return pose


def ghost_walk(t):
    """Drifts with slow, reaching hands. The shroud ripples from the chest down."""
    s = wave(t)
    return ghost_pose(
        t, (6 + 2 * s, 5 * wave(t + 0.3), 3 * wave(t + 0.1)), (4 * wave(t + 0.5), -4 * s, 7 * wave(t + 0.2)),
        (22 + 8 * s, 6), (16 - 8 * s, 6), (38 + 8 * wave(t + 0.2), 34 - 8 * wave(t + 0.2)), (18 * s, -18 * s), 6
    )


RIGS[8] = dict(
    name="Ghost",
    thin=("all", 0.24),
    hem=0.75,
    sha256="413b2334ff794c39aca93bc069d86ed278495a9ac54ac4b7c987b83ca3907dd8",
    joints=ghost_joints(),
    limits=ghost_limits(),
    walk=ghost_walk,
    strike=lambda u: ghost_pose(
        0.1,
        **between_two(
            dict(chest=(-10, 0, 0), head=(-8, 0, 0), left=(95, 42), right=(95, 42), fore=(40, 40), hands=(-10, -10), trail=2, lift=0.08, surge=-0.05),
            dict(chest=(24, 0, 0), head=(-20, 0, 6), left=(62, -4), right=(62, -4), fore=(22, 22), hands=(30, 30), trail=10, lift=0.0, surge=0.20),
        )(u),
    ),
    span=83 / 64 / 1.8,
    frame=64,
    planted=False,
)


# Giggler: Tripo text-to-model, the second one. Head and body are one ball of fur.
GIGGLER = dict(
    crown=(0, 1.75, 0.0),
    pelvis=(0, 0.98, -0.22),
    waist=(0, 1.10, -0.18),
    chest=(0, 1.24, -0.12),
    neck=(0, 1.42, -0.02),
    shoulder=(0.33, 1.42, -0.06),
    elbow=(0.50, 0.99, -0.07),
    wrist=(0.62, 0.60, 0.21),
    palm=(0.64, 0.46, 0.28),
    tips=(0.65, 0.24, 0.30),
    hip=(0.20, 0.86, -0.28),
    knee=(0.27, 0.60, -0.05),
    ankle=(0.29, 0.29, -0.36),
    toe=(0.40, 0.06, -0.08),
)


def giggler_walk(t):
    """A springy tiptoe, two strides in a loop, shaking with laughter."""
    left, right = gait(2 * t, 0.15, 0.13)
    s, d = wave(2 * t), wave(4 * t)
    shake = 1.6 * wave(8 * t)
    return biped_pose(
        GIGGLER,
        stance(
            drop=0.05 - 0.03 * d,
            hips=(6, 7 * s, 3 * wave(2 * t + 0.25)),
            chest=(6 + shake, -9 * s, 4 * s),
            head=(shake, 0, 0),
            left_arm=((0.55, -0.75, 0.20 - 0.15 * s), (0.10, 0.10 + 0.15 * d, 0.95), (-0.10, -0.45 - 0.2 * d, 0.85)),
            right_arm=((-0.55, -0.75, 0.20 + 0.15 * s), (-0.10, 0.10 - 0.15 * d, 0.95), (0.10, -0.45 + 0.2 * d, 0.85)),
            curl=(0, 0),
            left_foot=left[0],
            right_foot=right[0],
            toes=(left[1], right[1]),
            splay=(0, 0),
        ),
    )


GIGGLER_READY = stance(
    drop=0.12, shift=(0, -0.08), hips=(-4, 0, 0), chest=(-8, 0, 0), splay=(0, 0), curl=(0, 0),
    left_arm=((0.85, 0.30, 0.1), (0.35, 0.75, 0.55), (0.0, 0.5, 0.85)),
    right_arm=((-0.85, 0.30, 0.1), (-0.35, 0.75, 0.55), (0.0, 0.5, 0.85)),
)
GIGGLER_BLOW = stance(
    drop=0.02, shift=(0, 0.16), hips=(14, 0, 0), chest=(12, 0, 0), splay=(0, 0), curl=(0, 0),
    left_arm=((0.45, -0.25, 0.85), (-0.15, -0.1, 1.0), (-0.35, -0.35, 0.9)),
    right_arm=((-0.45, -0.25, 0.85), (0.15, -0.1, 1.0), (0.35, -0.35, 0.9)),
    left_foot=(0, 0, 0.22), right_foot=(0, 0, -0.14), toes=(0, 22),
)


def giggler_limits():
    out = lambda p: np.abs(p[:, 0])
    arms = lambda p: (out(p) > np.interp(p[:, 1], [0.1, 0.2, 0.6, 0.85, 1.0, 1.2, 1.35, 1.45], [0.50, 0.39, 0.38, 0.40, 0.36, 0.315, 0.30, 0.30])) & (p[:, 1] < 1.47) & (p[:, 1] > 0.1) & (p[:, 2] > np.interp(p[:, 1], [0.85, 0.95, 1.15, 1.2], [-0.16, -0.22, -0.22, -0.16])) & ((p[:, 1] < 1.1) | (p[:, 2] < 0.09)) & ((p[:, 1] > 0.33) | (p[:, 2] > 0.03))
    legs = lambda p: ~arms(p) & (p[:, 1] < 0.93) & (out(p) > 0.07)
    fur = lambda p: ~arms(p) & (p[:, 1] > 0.76)
    keep = {n: fur for n in ("Pelvis", "Spine", "Chest", "Head")}
    for side, s in ((".L", 1), (".R", -1)):
        keep.update({n + side: lambda p, s=s: arms(p) & (s * p[:, 0] > 0) for n in ("Shoulder", "Elbow", "Wrist", "Fingers")})
        keep.update({n + side: lambda p, s=s: legs(p) & (s * p[:, 0] > 0) for n in ("Hip", "Knee", "Ankle")})
    return keep


RIGS[2] = dict(
    name="Giggler",
    sha256="f2cb2800551840fdd0971eb0dc6c43fe438cdc368cd3f5ec27dbdd4252936a2b",
    joints=biped(GIGGLER, dict(pelvis=0.30, spine=0.33, chest=0.36, head=0.36, upper=0.10, fore=0.09, hand=0.09, thigh=0.12, shin=0.09, foot=0.10)),
    limits=giggler_limits(),
    relax=2,
    walk=giggler_walk,
    strike=lambda u: biped_pose(GIGGLER, between_two(GIGGLER_READY, GIGGLER_BLOW)(u)),
    span=48 / 48 / 1.8,
    frame=48,
)
RIGS[2] = add_jaw(
    RIGS[2], "Head", (0, 1.31, 0.26), (0, 1.17, 0.40),
    line=[(0.24, 1.33), (0.33, 1.31), (0.40, 1.275), (0.52, 1.275)],
    inside=lambda p: (p[:, 1] > 1.10) & (np.abs(p[:, 0]) < 0.17),
    walk=lambda t: -14 + 6 * wave(8 * t), strike=(-8, 10), reach=0.2,
)


# Vexirk: Tripo text-to-model.
VEXIRK = dict(
    crown=(0, 1.72, 0.40),
    pelvis=(0, 1.03, -0.08),
    waist=(0, 1.12, -0.08),
    chest=(0, 1.30, -0.05),
    neck=(0, 1.52, 0.10),
    shoulder=(0.28, 1.50, -0.05),
    elbow=(0.42, 1.20, 0.08),
    wrist=(0.50, 1.00, 0.30),
    palm=(0.51, 0.92, 0.37),
    tips=(0.50, 0.80, 0.43),
    hem=(0.25, 0.05, -0.10),
)

def vexirk_walk(t):
    """Short steps with the hands held together before the body."""
    s = wave(2 * t)
    return robed_pose(
        hips=(0, 3 * s, 0),
        chest=(-8 + 1.5 * wave(4 * t), -4 * s, 3 * wave(2 * t + 0.25)),
        head=(1.5 * wave(4 * t + 0.2), 4 * s, 0),
        left=(6 - 5 * s, -14),
        right=(6 + 5 * s, -14),
        left_fore=(20 + 4 * wave(2 * t + 0.1), -12),
        right_fore=(20 + 4 * wave(2 * t + 0.6), -12),
        skirt=(7 * s, -7 * s),
        shift=(0.012 * wave(2 * t + 0.25), 0.010 * wave(4 * t), 0),
    )


RIGS[14] = dict(
    name="Vexirk",
    sha256="6e0aa3f2839f2df2914bed011ee370723756964494f1a48764d719cd166214be",
    joints=robed(VEXIRK, {**ROBE, "pelvis": 0.24, "spine": 0.24, "chest": 0.24, "head": 0.18, "skirt": 0.32}),
    limits=sleeve_limits(([0.6, 0.9, 1.1, 1.3, 1.5], [0.36, 0.33, 0.27, 0.29, 0.26]), 0.6, 1.62),
    relax=8,
    stretch=(1.14, 0.84, 1.05),
    walk=vexirk_walk,
    strike=lambda u: robed_pose(
        **between_two(
            dict(chest=(8, 0, 0), left=(24, 4), right=(24, 4), left_fore=(20, 0), right_fore=(20, 0), hands=(20, 20), head=(4, 0, 0)),
            dict(chest=(-9, 0, 0), left=(34, 34), right=(34, 34), left_fore=(66, 0), right_fore=(66, 0), hands=(6, 6), head=(-14, 0, 0)),
        )(u)
    ),
    glow=lambda c: np.clip((c[..., 2] - c[..., 0] - 0.45) * 3, 0, 1),
    span=57 / 64 / 1.8,
    frame=64,
)


# Lord Chaos: Tripo text-to-model, the second one. A horned beast's head on a closed cloak.
CHAOS = dict(
    crown=(0, 1.70, 0.36),
    pelvis=(0, 1.00, 0.12),
    waist=(0, 1.12, 0.12),
    chest=(0, 1.30, 0.12),
    neck=(0, 1.56, 0.16),
    shoulder=(0.28, 1.43, 0.12),
    elbow=(0.41, 1.15, 0.15),
    wrist=(0.46, 0.98, 0.22),
    palm=(0.47, 0.90, 0.26),
    tips=(0.48, 0.78, 0.31),
    hem=(0.40, 0.05, 0.10),
)

def chaos_paint(c):
    """Cold charcoal cloth, which torchlight would turn brown. The amber eyes keep their colour."""
    eyes = np.clip((c[..., :1] - 1.3 * c[..., 2:] - 0.10) * 8, 0, 1)
    return eyes * c + (1 - eyes) * c.mean(-1, keepdims=True) * (1.10, 1.20, 1.45)


RIGS[23] = dict(
    name="Lord Chaos",
    sha256="ba6be866a2e46ee1b1165f3e3bfd47e5e680be7a53965a30627e76bb4c740adf",
    joints=robed(CHAOS, {**ROBE, "pelvis": 0.26, "spine": 0.26, "chest": 0.27, "head": 0.16, "fore": 0.13}),
    limits=sleeve_limits(([0.3, 0.7, 0.9, 1.1, 1.25, 1.4], [0.50, 0.46, 0.41, 0.36, 0.32, 0.25]), 0.74, 1.50),
    grade=chaos_paint,
    glow=lambda c: np.clip((c[..., 0] - 1.2 * c[..., 2] - 0.12) * 6, 0, 1),
    rough=(0.5, 0.95),
    stretch=(0.86, 1, 0.92),
    relax=16,
    walk=lambda t: robed_walk(t, lean=4, stride=8, sway=4, arms=9),
    strike=lambda u: robed_pose(
        **between_two(
            dict(chest=(-7, 0, 0), left=(4, 34), right=(4, 34), left_fore=(14, 14), right_fore=(14, 14), head=(-8, 0, 0)),
            dict(chest=(9, 0, 0), left=(44, 12), right=(44, 12), left_fore=(26, 0), right_fore=(26, 0), head=(4, 0, 0)),
        )(u)
    ),
    span=96 / 64 / 1.8,
    frame=64,
)


# Lord Order: Tripo text-to-model. The arms stay under the cape.
ORDER = dict(
    crown=(0.02, 1.8, 0.03),
    pelvis=(0.01, 1.00, 0.0),
    waist=(0.01, 1.12, 0.0),
    chest=(0.01, 1.30, 0.0),
    neck=(0.02, 1.57, 0.02),
    shoulder=(0.18, 1.45, 0.0),
    elbow=(0.24, 1.20, 0.0),
    wrist=(0.24, 1.00, 0.05),
    palm=(0.24, 0.92, 0.06),
    tips=(0.24, 0.85, 0.07),
    hem=(0.22, 0.05, 0.0),
)

RIGS[25] = dict(
    name="Lord Order",
    sha256="674de0fd9c4c6585cfdd3ec69ec4f978168879f5e51968ac07dba2a529de1419",
    joints=robed(ORDER, ROBE),
    limits=sleeve_limits(([0, 2], [2, 2])),
    relax=8,
    walk=lambda t: robed_walk(t, lean=1, stride=6, sway=2.5),
    strike=lambda u: robed_pose(
        **between_two(dict(chest=(-7, 0, 0), head=(-8, 0, 0)), dict(chest=(17, -8, 0), head=(-4, 4, 0), shift=(0, 0, 0.14)))(u)
    ),
    span=93 / 64 / 1.8,
    frame=64,
)


# Animated Armour: Tripo text-to-model. Each hand and its sword are one stiff joint.
ARMOUR = dict(
    crown=(0, 1.8, 0.02),
    pelvis=(0, 1.00, -0.04),
    waist=(0, 1.12, -0.03),
    chest=(0, 1.28, -0.02),
    neck=(0, 1.54, 0.0),
    shoulder=(0.25, 1.47, -0.09),
    elbow=(0.36, 1.22, -0.09),
    wrist=(0.475, 1.00, -0.04),
    palm=(0.83, 0.19, 0.19),
    tips=(0.84, 0.15, 0.20),
    hip=(0.15, 0.93, -0.03),
    knee=(0.24, 0.58, -0.03),
    ankle=(0.35, 0.14, -0.10),
    toe=(0.42, 0.04, 0.12),
)


def armour_walk(t):
    """A stiff march with both blades levelled and the visor turning slowly."""
    left, right = gait(t, 0.14, 0.07)
    s, c = np.sin(2 * np.pi * t), np.cos(2 * np.pi * t)
    d = np.cos(4 * np.pi * t)
    return biped_pose(
        ARMOUR,
        stance(
            drop=0.04 + 0.012 * d,
            shift=(-0.02 * c, 0),
            hips=(3, 6 * s, -2 * c),
            chest=(5 + d, -9 * s, 2 * c),
            head=(2, 12 * wave(t + 0.3), 0),
            left_arm=((0.50, -0.85, -0.10 - 0.12 * s), (0.05, -0.30, 0.95), (-0.22, 0.42 + 0.06 * s, 0.90)),
            right_arm=((-0.50, -0.85, -0.10 + 0.12 * s), (-0.05, -0.30, 0.95), (0.05, 0.75 - 0.06 * s, 0.66)),
            curl=(0, 0),
            left_foot=left[0],
            right_foot=right[0],
            toes=(0.7 * left[1], 0.7 * right[1]),
            splay=(0, 0),
        ),
    )


ARMOUR_READY = stance(
    drop=0.05,
    hips=(-4, -14, 0),
    chest=(-10, -18, 0),
    head=(6, 26, 0),
    left_arm=((0.55, -0.70, 0.35), (-0.10, -0.05, 1.0), (-0.55, 0.45, 0.70)),
    right_arm=((-0.70, 0.60, 0.0), (-0.15, 0.95, 0.10), (0.15, 0.55, -0.80)),
    curl=(0, 0),
    left_foot=(0, 0, 0.14),
    right_foot=(0, 0, -0.14),
    toes=(0, 12),
    splay=(0, 0),
)
ARMOUR_BLOW = stance(
    drop=0.13,
    shift=(0, 0.14),
    hips=(10, 12, 0),
    chest=(22, 20, 0),
    head=(-16, -16, 0),
    left_arm=((0.75, -0.60, -0.25), (0.45, -0.45, 0.75), (0.60, -0.10, 0.80)),
    right_arm=((-0.15, -0.20, 1.0), (0.10, -0.30, 1.0), (0.28, -0.45, 0.85)),
    curl=(0, 0),
    left_foot=(0, 0, 0.28),
    right_foot=(0, 0, -0.18),
    toes=(0, 28),
    splay=(0, 0),
)


def armour_limits():
    out = lambda p: np.abs(p[:, 0])
    sword = lambda p: (p[:, 1] < 1.08) & (out(p) > np.interp(p[:, 1], [0.0, 0.5, 0.8, 0.9, 1.05], [0.60, 0.50, 0.44, 0.40, 0.41]))
    fore = lambda p: (out(p) > np.interp(p[:, 1], [0.95, 1.1, 1.25, 1.35], [0.40, 0.36, 0.31, 0.27])) & (p[:, 1] > 0.95) & (p[:, 1] < 1.35)
    upper = lambda p: (out(p) > np.interp(p[:, 1], [1.1, 1.3, 1.5], [0.32, 0.22, 0.13])) & (p[:, 1] > 1.10)
    body = lambda p: ~sword(p) & ~fore(p) & (out(p) < 0.34)
    keep = {n: body for n in ("Pelvis", "Spine", "Chest")}
    keep["Head"] = lambda p: (p[:, 1] > 1.48) & (out(p) < 0.16)
    legs = lambda p: ~sword(p) & (p[:, 1] < 0.97)
    for side in (".L", ".R"):
        keep.update({"Shoulder" + side: upper, "Elbow" + side: fore, "Wrist" + side: sword, "Fingers" + side: nowhere})
        keep.update({n + side: legs for n in ("Hip", "Knee", "Ankle")})
    return keep


RIGS[18] = dict(
    name="Animated Armour",
    sha256="f6b15f29b693b41eeac28228847eec132827eee332f80502f644b6f2cf52fd96",
    joints=biped(ARMOUR, dict(pelvis=0.20, spine=0.20, chest=0.19, head=0.12, upper=0.11, fore=0.09, hand=0.05, thigh=0.13, shin=0.11, foot=0.10)),
    limits=armour_limits(),
    grip=9.0,
    relax=2,
    walk=armour_walk,
    strike=lambda u: biped_pose(ARMOUR, between_two(ARMOUR_READY, ARMOUR_BLOW)(u)),
    span=89 / 64 / 1.8,
    frame=64,
)


# Demon: Tripo text-to-model, the second one. Below the elbow each arm is a tentacle: Wrist and
# Fingers carry its thick upper part.
DEMON = dict(
    crown=(0, 1.42, 0.46),
    pelvis=(0, 0.95, -0.25),
    waist=(0, 1.08, -0.18),
    chest=(0, 1.25, -0.12),
    neck=(0, 1.48, 0.05),
    shoulder=(0.40, 1.42, -0.08),
    elbow=(0.50, 1.14, -0.06),
    wrist=(0.60, 0.92, 0.0),
    palm=(0.595, 0.72, 0.05),
    tips=(0.58, 0.54, 0.09),
    hip=(0.22, 0.92, -0.25),
    knee=(0.37, 0.63, -0.02),
    ankle=(0.33, 0.33, -0.40),
    toe=(0.48, 0.06, -0.05),
)
DEMON_COIL = [(0.58, 0.54, 0.09), (0.60, 0.42, 0.13), (0.65, 0.30, 0.14), (0.74, 0.28, 0.08), (0.78, 0.36, 0.0)]


def demon_pose(s, coil=(0, 0), sway=(0, 0), ripple=None):
    """coil bends each tentacle joint up and in, sway bends it aside. ripple(k, side) adds to coil."""
    pose = biped_pose(DEMON, s, (0.35, 0, 1))
    for i, (side, out) in enumerate((("L", 1), ("R", -1))):
        for k in range(-1, 4):
            more = ripple(k, i) if ripple else 0
            name = f"Coil{side}{k}" if k >= 0 else f"Fingers.{side}"
            pose[name] = attitude(-float(coil[i]) - more, 0, out * float(sway[i]))
    return pose


def demon_walk(t):
    """A prowl with rolling shoulders, tentacles trailing and the head thrust out."""
    left, right = gait(t, 0.17, 0.10)
    s, c = np.sin(2 * np.pi * t), np.cos(2 * np.pi * t)
    d = np.cos(4 * np.pi * t)
    return demon_pose(
        stance(
            drop=0.03 + 0.016 * d,
            shift=(-0.02 * c, 0),
            hips=(2, 8 * s, -3 * c),
            chest=(2 + 2 * d, -12 * s, 4 * c),
            head=(-4 + 3 * d, 9 * s, 3 * c),
            left_arm=((0.62, -0.72, 0.05 - 0.25 * s), (0.35, -0.70, 0.62 - 0.2 * s), (0.0, -0.80, 0.60)),
            right_arm=((-0.62, -0.72, 0.05 + 0.25 * s), (-0.35, -0.70, 0.62 + 0.2 * s), (0.0, -0.80, 0.60)),
            curl=(0, 0),
            left_foot=np.add(left[0], (0, 0, 0.16)),
            right_foot=np.add(right[0], (0, 0, -0.08)),
            toes=(left[1], right[1]),
            splay=(-18, 0),
        ),
        sway=(6 * s, 6 * s),
        ripple=lambda k, i: 11 * wave(2 * t + 0.5 * i - 0.14 * k) + 5 * wave(t + 0.3 * i),
    )


DEMON_READY = stance(
    drop=0.08, shift=(0, -0.08), hips=(-8, 0, 0), chest=(-16, 0, 0), head=(14, 0, 0), curl=(0, 0), splay=(-18, 0),
    left_arm=((0.80, -0.05, 0.10), (0.35, 0.30, 0.70), (0.10, 0.20, 0.90)),
    right_arm=((-0.80, 0.0, 0.10), (-0.35, 0.40, 0.70), (-0.10, 0.30, 0.90)),
    left_foot=(0, 0, 0.22), right_foot=(0, 0, -0.12), toes=(0, 0),
)
DEMON_BLOW = stance(
    drop=0.12, shift=(0, 0.16), hips=(12, 0, 0), chest=(20, 0, 0), head=(-24, 0, 6), curl=(0, 0), splay=(-18, 0),
    left_arm=((0.52, -0.72, 0.46), (0.0, 0.0, 1.0), (-0.05, 0.50, 0.85)),
    right_arm=((-0.52, -0.76, 0.46), (0.0, -0.12, 1.0), (0.05, 0.38, 0.90)),
    left_foot=(0, 0, 0.42), right_foot=(0, 0, -0.10), toes=(0, 22),
)


def side_limits(centre, arm_edge, leg_top, trunk_floor, shoulder_top, tool=nowhere):
    """Keep arms, legs and trunk of a broad biped apart. arm_edge is heights and distances out.
    tool marks what the right hand holds."""
    out = lambda p: np.abs(p[:, 0] - centre)
    arms = lambda p: tool(p) | (out(p) > np.interp(p[:, 1], *arm_edge)) & (p[:, 1] < shoulder_top)
    legs = lambda p: ~arms(p) & (p[:, 1] < leg_top)
    keep = {n: lambda p: ~arms(p) & (p[:, 1] > trunk_floor) for n in ("Pelvis", "Spine", "Chest", "Head")}
    for side, s in ((".L", 1), (".R", -1)):
        own = lambda f, s=s: lambda p: f(p) & (s * (p[:, 0] - centre) > 0)
        keep["Shoulder" + side] = own(lambda p: (out(p) > np.interp(p[:, 1], *arm_edge) - 0.10) & (p[:, 1] < shoulder_top))
        keep.update({n + side: own(arms) for n in ("Elbow", "Wrist", "Fingers")})
        keep.update({n + side: own(legs) for n in ("Hip", "Knee", "Ankle")})
    return keep


def demon_limits(arm_edge, *rest):
    keep = side_limits(0, arm_edge, *rest)
    ahead = lambda f: lambda p: f(p) & ((p[:, 1] > 0.5) | (p[:, 2] > -0.08))  # not the heels
    coil = {f"Coil{s}{k}": ahead(keep[f"Fingers.{s}"]) for s in "LR" for k in range(4)}
    keep.update({n + s: ahead(keep[n + s]) for n in ("Elbow", "Wrist", "Fingers") for s in (".L", ".R")})
    return keep | coil


RIGS[22] = dict(
    name="Demon",
    rough=(0.42, 0.85),
    sha256="7d5b3af3120a4f41198fc63a7be68dca4d1854ef2929a4e40b082621885a2255",
    joints=biped(DEMON, dict(pelvis=0.22, spine=0.24, chest=0.26, head=0.17, upper=0.13, fore=0.11, hand=0.10, thigh=0.16, shin=0.12, foot=0.11))
    + [j for i, side in ((1, "L"), (-1, "R")) for j in chain(f"Coil{side}", f"Fingers.{side}", [(i * x, y, z) for x, y, z in DEMON_COIL], 0.09)],
    limits=demon_limits(([0.14, 0.16, 0.28, 0.32, 0.6, 0.8, 1.0, 1.1, 1.25, 1.4], [9, 0.62, 0.57, 0.53, 0.49, 0.48, 0.44, 0.36, 0.30, 0.30]), 1.0, 0.80, 1.56),
    walk=demon_walk,
    strike=lambda u: demon_pose(between_two(DEMON_READY, DEMON_BLOW)(u), **between_two(dict(coil=(24, 24), sway=(0, 0)), dict(coil=(26, 20), sway=(-8, -8)))(u)),
    span=87 / 64 / 1.8,
    frame=64,
)
RIGS[22] = add_jaw(
    RIGS[22], "Head", (0, 1.40, 0.30), (0, 1.27, 0.42),
    line=[(0.32, 1.40), (0.37, 1.37), (0.41, 1.34), (0.52, 1.33)],
    inside=lambda p: (p[:, 1] > 1.21) & (np.abs(p[:, 0]) < 0.10),
    walk=lambda t: -20 + 4 * wave(2 * t), strike=(-14, 4), reach=0.2,
)


# Trolin: Tripo text-to-model, the second one. The right hand and the club are one stiff joint.
TROLIN = {
    "crown": (0.08, 1.68, 0.25),
    "pelvis": (0.07, 0.90, -0.08),
    "waist": (0.07, 1.05, -0.05),
    "chest": (0.07, 1.28, -0.05),
    "neck": (0.08, 1.55, 0.08),
    "shoulder.L": (0.46, 1.47, -0.08),
    "elbow.L": (0.65, 1.17, -0.10),
    "wrist.L": (0.76, 0.90, -0.02),
    "palm.L": (0.78, 0.78, 0.0),
    "tips.L": (0.77, 0.58, 0.0),
    "shoulder.R": (-0.30, 1.47, -0.08),
    "elbow.R": (-0.50, 1.15, -0.10),
    "wrist.R": (-0.60, 0.93, -0.05),
    "palm.R": (-0.77, 0.20, 0.33),
    "tips.R": (-0.78, 0.15, 0.36),
    "hip.L": (0.30, 0.80, -0.03),
    "hip.R": (-0.15, 0.80, -0.03),
    "knee.L": (0.41, 0.52, 0.03),
    "knee.R": (-0.24, 0.52, 0.03),
    "ankle.L": (0.46, 0.17, -0.12),
    "ankle.R": (-0.30, 0.17, -0.12),
    "toe.L": (0.52, 0.04, 0.15),
    "toe.R": (-0.33, 0.04, 0.15),
}


def trolin_walk(t):
    """A bow-legged swagger with the club carried low and ready."""
    left, right = gait(t, 0.15, 0.09)
    s, c = np.sin(2 * np.pi * t), np.cos(2 * np.pi * t)
    d = np.cos(4 * np.pi * t)
    return biped_pose(
        TROLIN,
        stance(
            drop=0.05 + 0.02 * d,
            shift=(-0.04 * c, 0),
            hips=(4, 8 * s, -4 * c),
            chest=(7 + 2 * d, -12 * s, 6 * c),
            head=(-4, 7 * s, -3 * c),
            left_arm=((0.55, -0.82, 0.05 - 0.28 * s), (0.25, -0.82, 0.48 - 0.2 * s), (0.0, -0.85, 0.5)),
            right_arm=((-0.55, -0.82, 0.0 + 0.2 * s), (-0.20, -0.45, 0.85), (-0.25, 0.40 + 0.07 * d, 0.88)),
            curl=(8, 0),
            left_foot=left[0],
            right_foot=right[0],
            toes=(0.7 * left[1], 0.7 * right[1]),
            splay=(0, 0),
        ),
    )


TROLIN_READY = stance(
    drop=0.05, hips=(-4, -12, 0), chest=(-10, -20, -5), head=(8, 26, 4), curl=(8, 0), splay=(0, 0),
    left_arm=((0.70, -0.45, 0.55), (0.0, 0.10, 1), (-0.3, 0.1, 1)),
    right_arm=((-0.75, 0.55, 0.05), (-0.10, 0.95, 0.25), (0.10, 0.80, -0.60)),
    left_foot=(0, 0, 0.14), right_foot=(0, 0, -0.12), toes=(0, 10),
)
TROLIN_BLOW = stance(
    drop=0.13, shift=(0, 0.14), hips=(12, 10, 0), chest=(26, 22, 4), head=(-22, -14, 0), curl=(8, 0), splay=(0, 0),
    left_arm=((0.75, -0.62, -0.25), (0.35, -0.65, 0.65), (0.0, -0.5, 0.8)),
    right_arm=((-0.15, -0.30, 1.0), (0.10, -0.45, 1.0), (0.12, -0.50, 1.0)),
    left_foot=(0, 0, 0.27), right_foot=(0, 0, -0.16), toes=(0, 24),
)

RIGS[16] = dict(
    name="Trolin",
    sha256="5e42c3356fdb55f6997f1b51f476c27293af2c1617fa7e40965eda11aaaba9ba",
    joints=biped(TROLIN, dict(pelvis=0.24, spine=0.26, chest=0.28, head=0.20, upper=0.15, fore=0.13, hand=0.12, thigh=0.17, shin=0.15, foot=0.13)),
    limits={
        **side_limits(0.075, ([0.13, 0.2, 0.35, 0.5, 0.8, 1.0, 1.2, 1.35, 1.5], [5, 0.52, 0.48, 0.46, 0.46, 0.43, 0.38, 0.33, 0.28]), 0.92, 0.68, 1.60,
                      lambda p: (p[:, 0] < -0.58) & (p[:, 1] < 0.8)),
        "Fingers.R": nowhere,
    },
    walk=trolin_walk,
    strike=lambda u: biped_pose(TROLIN, between_two(TROLIN_READY, TROLIN_BLOW)(u)),
    span=83 / 64 / 1.8,
    frame=64,
)
