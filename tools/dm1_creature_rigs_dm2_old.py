"""Rigs for the creatures that the Amiga and FM Towns editions of Dungeon Master II draw
in another way than the PC edition. See dm1_creature_rigs.py.

The keys are 400 plus the GDAT CREATURES type. The sculpts are Tripo text-to-models."""

import numpy as np

from dm1_creature_poses import attitude, between_two, biped, biped_pose, chain, gait, pitch, stance
from dm1_creature_rigs_dm2 import RIGS as PC_RIGS, bright, mirrored, swagger, tall, wave
from dm1_creature_rigs_robed import robed, robed_pose, side_limits, sleeve_limits
from dm1_joints import turn

RIGS = {}


# Ape merchant, for types 34, 67 and 68. Its two arms hang in wide sleeves.
MERCHANT = dict(
    crown=(0, 1.78, 0.10),
    pelvis=(0, 0.98, -0.02),
    waist=(0, 1.08, -0.02),
    chest=(0, 1.28, -0.03),
    neck=(0, 1.48, 0.03),
    shoulder=(0.20, 1.42, -0.06),
    elbow=(0.33, 1.15, -0.05),
    wrist=(0.40, 0.95, 0.03),
    palm=(0.42, 0.86, 0.10),
    tips=(0.41, 0.75, 0.13),
    hem=(0.24, 0.08, 0.0),
)


def snout(p):
    return (p[:, 1] > 1.30) & (np.abs(p[:, 0]) < 0.17) & (p[:, 2] > np.interp(p[:, 1], [1.30, 1.45, 1.6], [0.17, 0.08, -0.2]))


def merchant_limits():
    keep = sleeve_limits(([0.6, 0.75, 0.85, 1.0, 1.1, 1.2, 1.35, 1.5], [0.33, 0.30, 0.27, 0.24, 0.22, 0.20, 0.19, 0.20]), 0.68, 1.52)
    keep.update({n: lambda p, f=keep[n]: f(p) & ~snout(p) for n in ("Pelvis", "Spine", "Chest", "Skirt.L", "Skirt.R")})
    keep["Head"] = lambda p: snout(p) | ((p[:, 1] > 1.48) & (np.abs(p[:, 0]) < 0.2))
    return keep


def merchant_walk(t):
    """Shifts from foot to foot, holds out one hand after the other and looks the customers over."""
    left, right = 0.5 + 0.5 * wave(t), 0.5 - 0.5 * wave(t)
    return robed_pose(
        hips=(0, 4 * wave(t), 0),
        chest=(4 + 1.5 * wave(2 * t), -6 * wave(t), 3 * wave(t + 0.25)),
        head=(3 + 3 * wave(2 * t + 0.2), 12 * wave(t + 0.1), 4 * wave(t + 0.3)),
        left=(6 + 14 * left, 2),
        right=(6 + 14 * right, 2),
        left_fore=(12 + 26 * left, -4),
        right_fore=(12 + 26 * right, -4),
        skirt=(4 * wave(t), -4 * wave(t)),
        shift=(0.025 * wave(t + 0.25), 0, 0),
    )


RIGS[434] = dict(
    name="Ape merchant",
    sha256="05bc93f41ddace1c9b2b57a25faa8fc88c2f9667927156242b071e37c26d2df3",
    joints=robed(MERCHANT, dict(pelvis=0.28, spine=0.28, chest=0.28, head=0.24, upper=0.15, fore=0.17, hand=0.11, skirt=0.34)),
    limits=merchant_limits(),
    relax=6,
    walk=merchant_walk,
    strike=lambda u: robed_pose(
        **between_two(
            dict(chest=(-8, -14, 0), head=(-4, 12, 0), left=(20, 6), right=(-20, 14), left_fore=(50, 0), right_fore=(80, 0), skirt=(4, -4)),
            dict(chest=(14, 18, 0), head=(-10, -16, 0), left=(-6, 10), right=(78, 0), left_fore=(30, 0), right_fore=(10, 0), skirt=(-4, 6)),
        )(u)
    ),
    stretch=(1.25, 1, 1.18),
    grade=bright(1.2),
    **tall(101),
)

RIGS[467] = RIGS[468] = RIGS[434]  # edit_dm1_creature.py dyes them


# Ape fighter: a gray jacket with spiked plates on the shoulders.
FIGHTER = dict(
    crown=(0, 1.75, 0.05),
    pelvis=(0, 0.98, -0.03),
    waist=(0, 1.08, -0.03),
    chest=(0, 1.28, -0.04),
    neck=(0, 1.52, -0.02),
    shoulder=(0.27, 1.42, -0.06),
    elbow=(0.38, 1.15, -0.08),
    wrist=(0.46, 0.95, 0.0),
    palm=(0.48, 0.85, 0.07),
    tips=(0.47, 0.76, 0.10),
    hip=(0.15, 0.90, -0.03),
    knee=(0.27, 0.52, 0.0),
    ankle=(0.35, 0.14, -0.08),
    toe=(0.42, 0.03, 0.12),
)


def without_cloth(keep, cloth):
    """Hang a cloth between the legs on the pelvis."""
    for n in ("Hip", "Knee", "Ankle"):
        for side in (".L", ".R"):
            keep[n + side] = lambda p, f=keep[n + side]: f(p) & ~cloth(p)
    keep["Pelvis"] = lambda p, f=keep["Pelvis"]: f(p) | cloth(p)
    return keep


def fighter_limits():
    keep = side_limits(0, ([0.64, 0.66, 0.8, 1.0, 1.15, 1.3, 1.5], [5, 0.40, 0.36, 0.30, 0.27, 0.25, 0.24]), 0.94, 0.62, 1.53)
    keep["Head"] = lambda p: ((p[:, 1] > 1.48) & (np.abs(p[:, 0]) < 0.19)) | snout(p) & (p[:, 1] > 1.36)
    return without_cloth(keep, lambda p: (np.abs(p[:, 0]) < 0.10) & (p[:, 1] > 0.48) & (p[:, 1] < 0.95) & (p[:, 2] > 0.06))


GUARD = ((0.42, -0.80, 0.25), (-0.15, 0.05, 1.0), (-0.20, 0.35, 0.9))
KICK = stance(
    drop=0.02, shift=(0.02, 0.02), hips=(-10, -18, 0), chest=(-12, -16, 6), head=(14, 30, 0), curl=(30, 30), splay=(0, 0),
    left_arm=((0.75, -0.30, -0.35), (0.50, -0.20, 0.70), (0.2, 0.1, 0.9)),
    right_arm=((-0.55, 0.80, 0.25), (0.10, 0.95, 0.40), (0.1, 0.8, 0.6)),
    left_foot=(0, 0, 0.0), right_foot=(-0.10, 0.52, 0.62), toes=(0, -40),
)
FIGHTER_READY = stance(
    drop=0.07, shift=(0, -0.05), hips=(-3, -16, 0), chest=(-4, -20, 0), head=(4, 30, 0), curl=(35, 35), splay=(0, 0),
    left_arm=((0.35, -0.55, 0.75), (-0.10, 0.45, 0.90), (-0.1, 0.6, 0.8)),
    right_arm=((-0.85, 0.25, -0.30), (-0.05, 0.85, 0.50), (0.1, 0.7, 0.7)),
    left_foot=(0, 0, 0.10), right_foot=(0, 0, -0.10), toes=(0, 12),
)
def fighter_grade(c):
    """Scarlet trimmings with gold thread, white fur and plates, green-gray cloth."""
    c = bright(1.35)(c)
    mean = c.mean(-1, keepdims=True)
    red = np.clip((c[..., :1] / np.maximum(c[..., 1:2], 1e-3) - 1.35) / 0.4, 0, 1)
    gold = np.clip((c[..., :1] - 0.50) / 0.14, 0, 1) * np.clip((c[..., 1:2] - 0.30) / 0.12, 0, 1)
    gold = gold * np.clip((c[..., :1] / np.maximum(c[..., 2:], 1e-3) - 1.25) / 0.2, 0, 1)
    pale = np.clip((mean - 0.36) / 0.16, 0, 1)
    plain = mean * (1 - pale) * (1.02, 1.16, 1.06) + pale * np.clip(1.35 * mean, 0, 1) * (1.0, 0.99, 0.95)
    dyed = red * np.clip(c * (1.75, 0.42, 0.30), 0, 1) + (1 - red) * plain
    return gold * np.array((0.98, 0.72, 0.10)) + (1 - gold) * dyed


RIGS[444] = dict(
    name="Ape fighter",
    sha256="360e839af01bc38a9b9b5f733a2de1388ce6661f470b43c01499a60599e45249",
    joints=biped(FIGHTER, dict(pelvis=0.24, spine=0.26, chest=0.29, head=0.22, upper=0.17, fore=0.14, hand=0.11, thigh=0.19, shin=0.16, foot=0.13)),
    grade=fighter_grade,
    limits=fighter_limits(),
    relax=6,
    walk=lambda t: swagger(FIGHTER, t, GUARD, mirrored(GUARD), stride=0.11, lift=0.08, lean=5),
    strike=lambda u: biped_pose(FIGHTER, between_two(FIGHTER_READY, KICK)(u)),
    stretch=(1.18, 1, 1.15),
    **tall(103),
)


# Gray brute with a long brown beard.
BRUTE = dict(
    crown=(0, 1.78, 0.18),
    pelvis=(0, 0.90, -0.05),
    waist=(0, 1.02, -0.05),
    chest=(0, 1.28, -0.08),
    neck=(0, 1.50, 0.05),
    shoulder=(0.42, 1.42, -0.10),
    elbow=(0.66, 1.02, -0.08),
    wrist=(0.75, 0.70, 0.02),
    palm=(0.75, 0.58, 0.06),
    tips=(0.74, 0.42, 0.08),
    hip=(0.24, 0.80, -0.03),
    knee=(0.32, 0.50, 0.0),
    ankle=(0.35, 0.17, -0.13),
    toe=(0.42, 0.05, 0.18),
)


def brute_limits():
    keep = side_limits(0, ([0.28, 0.30, 0.8, 1.0, 1.2, 1.35, 1.5], [5, 0.58, 0.56, 0.52, 0.45, 0.40, 0.38]), 0.84, 0.70, 1.62)
    beard = lambda p: (p[:, 1] > 1.18) & (np.abs(p[:, 0]) < 0.20) & (p[:, 2] > 0.10)
    keep["Head"] = lambda p: beard(p) | ((p[:, 1] > 1.50) & (np.abs(p[:, 0]) < 0.28) & ((p[:, 2] > -0.10) | (p[:, 1] > 1.62)))
    for n in ("Chest", "Spine", "Pelvis"):
        keep[n] = lambda p, f=keep[n]: f(p) & ~beard(p)
    return without_cloth(keep, lambda p: (p[:, 1] > 0.28) & (p[:, 1] < 0.86) & (np.abs(p[:, 0]) < 0.16) & ((p[:, 2] > 0.06) | (p[:, 2] < -0.15)))


BRUTE_LOW = ((0.34, -0.92, 0.10), (-0.02, -0.92, 0.38), (-0.10, -0.90, 0.35))
BRUTE_READY = stance(
    drop=0.08, hips=(-4, -12, 0), chest=(-8, -22, -6), head=(4, 28, 0), curl=(10, 30), splay=(0, 0),
    left_arm=((0.70, -0.60, 0.40), (0.20, -0.20, 0.95), (0, 0.1, 1)),
    right_arm=((-0.85, 0.40, 0.0), (-0.25, 0.95, 0.15), (0, 0.9, 0.4)),
    left_foot=(0, 0, 0.12), right_foot=(0, 0, -0.08), toes=(0, 10),
)
BRUTE_BLOW = stance(
    drop=0.12, shift=(0, 0.12), hips=(8, 12, 0), chest=(22, 24, 0), head=(-18, -20, 0), curl=(10, 30), splay=(0, 0),
    left_arm=((0.80, -0.60, -0.25), (0.45, -0.70, 0.50), (0.1, -0.8, 0.6)),
    right_arm=((-0.30, -0.25, 0.95), (0.10, -0.45, 1.0), (0.1, -0.7, 0.8)),
    left_foot=(0, 0, 0.22), right_foot=(0, 0, -0.12), toes=(0, 20),
)
RIGS[414] = dict(
    name="Gray brute",
    sha256="ca9f66b4fd3b4105c503e7a7b4ee64a7e2829ef76172f79e61b75662a67610af",
    joints=biped(BRUTE, dict(pelvis=0.32, spine=0.36, chest=0.40, head=0.28, upper=0.21, fore=0.18, hand=0.15, thigh=0.21, shin=0.18, foot=0.18)),
    limits=brute_limits(),
    relax=6,
    walk=lambda t: swagger(BRUTE, t, BRUTE_LOW, mirrored(BRUTE_LOW), stride=0.11, lift=0.08, lean=4),
    strike=lambda u: biped_pose(BRUTE, between_two(BRUTE_READY, BRUTE_BLOW)(u)),
    stretch=(1.0, 1, 1.05),
    grade=bright(1.25),
    **tall(67),
)


# Lord Dragoth in white mail, with a skull on each shoulder.
LORD = dict(
    crown=(0, 1.76, 0.10),
    pelvis=(0, 0.98, 0.0),
    waist=(0, 1.08, 0.0),
    chest=(0, 1.30, 0.0),
    neck=(0, 1.52, 0.02),
    shoulder=(0.27, 1.45, -0.05),
    elbow=(0.43, 1.20, -0.05),
    wrist=(0.53, 1.00, 0.04),
    palm=(0.55, 0.90, 0.08),
    tips=(0.55, 0.78, 0.10),
    hip=(0.17, 0.92, 0.0),
    knee=(0.28, 0.55, -0.02),
    ankle=(0.34, 0.18, -0.10),
    toe=(0.40, 0.04, 0.12),
)


def lord_limits():
    keep = side_limits(0, ([0.66, 0.68, 0.8, 1.0, 1.15, 1.3, 1.5, 1.6], [5, 0.46, 0.43, 0.36, 0.30, 0.26, 0.23, 0.22]), 0.95, 0.72, 1.62)
    horns = lambda p: (p[:, 1] > 1.52) & (p[:, 2] > 0.0) & (np.abs(p[:, 0]) < 0.28)
    keep["Head"] = lambda p: horns(p) | ((p[:, 1] > 1.48) & (np.abs(p[:, 0]) < 0.19))
    for side in (".L", ".R"):
        keep["Shoulder" + side] = lambda p, f=keep["Shoulder" + side]: f(p) & ~(horns(p) & (p[:, 2] > 0.06))
    return without_cloth(keep, lambda p: (np.abs(p[:, 0]) < 0.15) & (p[:, 1] > 0.46) & (p[:, 1] < 0.97) & ((p[:, 2] > 0.07) | (p[:, 2] < -0.09)))


LORD_LOW = ((0.50, -0.85, 0.10), (0.15, -0.60, 0.75), (0.0, -0.55, 0.8))
LORD_READY = stance(
    drop=0.06, hips=(-4, -10, 0), chest=(-8, -18, 0), head=(4, 24, 0), curl=(30, 40), splay=(0, 0),
    left_arm=((0.70, -0.55, 0.45), (0.0, 0.10, 1.0), (0, 0.1, 1)),
    right_arm=((-0.90, 0.20, -0.10), (-0.15, 0.95, 0.20), (0, 0.9, 0.4)),
    left_foot=(0, 0, 0.12), right_foot=(0, 0, -0.10), toes=(0, 10),
)
LORD_BLOW = stance(
    drop=0.12, shift=(0, 0.12), hips=(10, 12, 0), chest=(20, 24, 0), head=(-16, -22, 0), curl=(20, 10), splay=(0, 0),
    left_arm=((0.75, -0.62, -0.25), (0.40, -0.65, 0.60), (0.1, -0.7, 0.7)),
    right_arm=((-0.15, -0.10, 1.0), (0.20, -0.25, 1.0), (0.2, -0.4, 0.9)),
    left_foot=(0, 0, 0.24), right_foot=(0, 0, -0.14), toes=(0, 22),
)
def lord_grade(c):
    """Brighter mail, and the limbs as blue as in the pictures."""
    c = bright(1.3)(c)
    blue = np.clip((c[..., 2:] / np.maximum(c[..., :1], 1e-3) - 1.12) / 0.3, 0, 1)
    return c * (1 - blue) + blue * c * (0.75, 0.95, 1.9)


RIGS[423] = dict(
    name="Dragoth in mail",
    sha256="3d1328558fb0fdace6ae481efaa41b664a16a913d6f21362f61f5c8e5bb45507",
    joints=biped(LORD, dict(pelvis=0.24, spine=0.26, chest=0.28, head=0.20, upper=0.18, fore=0.14, hand=0.12, thigh=0.18, shin=0.16, foot=0.14)),
    limits=lord_limits(),
    relax=5,
    walk=lambda t: swagger(LORD, t, LORD_LOW, mirrored(LORD_LOW)),
    strike=lambda u: biped_pose(LORD, between_two(LORD_READY, LORD_BLOW)(u)),
    grade=lord_grade,
    **tall(107),
)


# Banded cave crawler. edit_dm1_creature.py straightens its body first.
BANDED_TAIL = [(0.02, 0.52, 0.45), (0.18, 0.44, 0.0), (0.33, 0.42, -0.50), (0.46, 0.46, -1.0), (0.58, 0.72, -1.52), (0.62, 1.20, -1.76), (0.45, 1.68, -1.84)]
BANDED_LEG = ((0.40, 0.68, 1.30), (0.50, 0.46, 1.46), (0.42, 0.24, 1.74), (0.36, 0.04, 1.95))


def banded_joints():
    joints = [
        ("Body", None, (0, 0.58, 0.45), (0, 0.72, 1.0), 0.62, 1, 1),
        ("Neck", "Body", (0, 0.76, 1.0), (0, 0.86, 1.45), 0.55, 1, 1),
        ("Head", "Neck", (0, 0.92, 1.42), (0, 1.02, 2.1), 0.48, 1, 1),
        ("Jaw", "Neck", (0, 0.72, 1.50), (0, 0.60, 2.1), 0.36, 1, 1),
    ] + chain("Tail", "Body", BANDED_TAIL, [0.50, 0.48, 0.44, 0.40, 0.32, 0.26])
    for n, s in (("L", 1), ("R", -1)):
        a, b, c, d = ((s * x, y, z) for x, y, z in BANDED_LEG)
        joints += [("Hip." + n, "Body", a, b, 0.20, 1, 1), ("Knee." + n, "Hip." + n, b, c, 0.20, 1, 1), ("Foot." + n, "Knee." + n, c, d, 0.20, 1, 1)]
    return joints


def banded_limits():
    out = lambda p: np.abs(p[:, 0])
    leg = lambda p: (p[:, 2] > 1.22) & (p[:, 1] < 0.72) & (out(p) > np.interp(p[:, 1], [0.0, 0.2, 0.3, 0.5, 0.72], [0.10, 0.16, 0.26, 0.35, 0.41])) & ((p[:, 2] > 1.5) | (out(p) > 0.36))
    jaw = lambda p: (p[:, 2] > 1.58) & (p[:, 1] < 0.79)
    keep = {
        "Body": lambda p: ~leg(p) & (p[:, 2] < 1.35) & (p[:, 2] > -0.1),
        "Neck": lambda p: ~leg(p) & (p[:, 2] > 0.8) & (p[:, 2] < 1.75),
        "Head": lambda p: ~leg(p) & (p[:, 2] > 1.3) & ~jaw(p),
        "Jaw": lambda p: ~leg(p) & jaw(p),
    }
    keep.update({f"Tail{i}": lambda p: p[:, 2] < 0.65 for i in range(6)})
    for n, s in (("L", 1), ("R", -1)):
        keep.update({j + n: lambda p, s=s: leg(p) & (s * p[:, 0] > 0) for j in ("Hip.", "Knee.", "Foot.")})
    return keep


def banded_pose(t, body=(0, 0, 0), neck=(0, 0, 0), head=(0, 0, 0), jaw=0.0, left=(0, 0, 0), right=(0, 0, 0), shift=(0, 0, 0), sweep=1.0, coil=0.0):
    """left and right move the claws out, up and forward. jaw closes the mouth and coil curls the tail to one side."""
    pose = {"shift": {"Body": tuple(shift)}, "Body": attitude(*body), "Neck": attitude(*neck), "Head": attitude(*head), "Jaw": pitch(-float(jaw)), "legs": {}}
    # The body tips about its middle, so the first joint of the tail stays level.
    pose["Tail0"] = attitude(*body).T @ turn((0, 1, 0), 6 * sweep * wave(t))
    for i in range(1, 6):
        pose[f"Tail{i}"] = turn((0, 1, 0), 6 * sweep * wave(t - 0.11 * i) - float(coil)) @ pitch(3 * sweep * wave(2 * t - 0.1 * i))
    for n, s, move in (("L", 1, left), ("R", -1, right)):
        x, y, z = BANDED_LEG[2]
        ankle = (s * (x + float(move[0])), y + float(move[1]), z + float(move[2]))
        pose["legs"]["Hip." + n] = (ankle, (0.8 * s, 0.6, -0.4), pitch(60 * float(move[1])))
    return pose


def banded_walk(t):
    """Drags itself along, one claw at a time, snapping its jaws."""
    reach = lambda b: (0, 0.13 * max(0.0, wave(2 * t + b + 0.25)), 0.16 * wave(2 * t + b))
    return banded_pose(
        t,
        body=(1.5 * wave(4 * t), 5 * wave(2 * t), 2 * wave(2 * t + 0.25)),
        neck=(2 * wave(2 * t), 5 * wave(t), 0),
        head=(3 * wave(3 * t), 3 * wave(t - 0.1), 0),
        jaw=5 + 7 * wave(3 * t + 0.2),
        left=reach(0.0),
        right=reach(0.5),
    )


RIGS[415] = dict(
    name="Banded cave crawler",
    sha256="ff87bc438da3d273864aeb4e006dfc16436fb4e35059cb4a1cc5505541c0acbd",
    joints=banded_joints(),
    limits=banded_limits(),
    relax=8,
    walk=banded_walk,
    strike=lambda u: banded_pose(
        0.1,
        **between_two(
            dict(body=(-24, 0, 0), neck=(-8, 0, 0), head=(18, 0, 0), jaw=-6, left=(0.14, 0.42, -0.10), right=(0.14, 0.42, -0.10), shift=(0, 0.10, -0.10), sweep=0.5, coil=24),
            dict(body=(-4, 0, 0), neck=(4, 0, 0), head=(2, 0, 0), jaw=14, left=(0.10, 0.04, 0.10), right=(0.10, 0.04, 0.10), shift=(0, 0, 0.25), sweep=0.3, coil=14),
        )(u),
    ),
    stretch=(1.18, 1, 0.80),
    offset=(0, 0, -0.30),
    grade=bright(1.25),
    **tall(68),
)


# Tusk plant with two round heads on a trunk of roots.
STALKS = {
    "L": [(0.08, 0.50, -0.14), (0.18, 0.74, -0.05), (0.30, 0.92, 0.08), (0.37, 1.12, 0.30), (0.37, 1.12, 0.72)],
    "R": [(-0.08, 0.55, -0.20), (-0.20, 0.84, -0.32), (-0.28, 1.10, -0.34), (-0.35, 1.46, -0.25), (-0.37, 1.48, 0.20)],
}
HEADS = {"L": (0.36, 1.13, 0.29), "R": (-0.35, 1.46, -0.27)}


def round_limits():
    ball = {n: (lambda p, c=c: np.linalg.norm((p - c) / (1, 1, 1.05), axis=1) < np.where(p[:, 2] > c[2] + 0.25, 0.60, 0.37)) for n, c in HEADS.items()}
    heads = lambda p: (ball["L"](p) & (p[:, 0] > 0.0)) | (ball["R"](p) & (p[:, 0] < 0.02))
    keep = {"Roots": lambda p: p[:, 1] < 0.72}
    for side, s in (("L", 1), ("R", -1)):
        own = lambda p, s=s: (s * (p[:, 0] + 0.03) > -0.04) & (p[:, 1] > 0.42) & ~heads(p)
        keep.update({f"Stalk{side}{i}": own for i in range(2)})
        keep[f"Stalk{side}2"] = lambda p, own=own: own(p) & (p[:, 1] > 0.75)
        keep[f"Stalk{side}3"] = lambda p, b=ball[side], s=s: b(p) & (s * (p[:, 0] - 0.01) > 0)
    return keep


def round_pose(t, left=(0, 0, 0), right=(0, 0, 0), wild=1.0):
    """left and right give how far each stalk bows, how far its head then tips and how far it turns inward."""
    pose = {"shift": {"Roots": (0, 0, 0)}}
    for side, s, (bow, tip, inward) in (("L", 1, left), ("R", -1, right)):
        for i in range(4):
            lag = t - 0.09 * i + (0.0 if s > 0 else 0.37)
            ahead = float(bow) / 3 if i < 3 else float(tip)
            pose[f"Stalk{side}{i}"] = attitude(ahead + 3.5 * wild * wave(2 * lag), -s * 0.25 * float(inward) + 4 * wild * wave(lag), 3 * wild * wave(lag + 0.25))
    return pose


def round_grade(c):
    """Red-brown bark with moss in patches, and pale tusks."""
    c = bright(1.25)(c)
    mean = c.mean(-1, keepdims=True)
    gray = c[..., 2:] / np.maximum(c[..., :1], 1e-3)
    tusk = np.clip((gray - 0.66) / 0.12, 0, 1) * np.clip((mean - 0.42) / 0.14, 0, 1)
    down, across = np.mgrid[0:c.shape[0], 0:c.shape[1]] / c.shape[1]
    patch = sum(np.sin(a * down + b * across + d) for a, b, d in ((61, 23, 0), (-37, 71, 2), (97, 88, 4), (-149, 113, 1)))
    moss = 0.85 * np.clip((patch[..., None] + 1.2 * np.sin(23 * mean) + 0.1) / 0.8, 0, 1)
    bark = mean * ((1 - moss) * (1.22, 0.66, 0.28) + moss * (0.42, 1.0, 0.24))
    return np.clip((1 - tusk) * bark + tusk * 1.3 * mean, 0, 1)


RIGS[456] = dict(
    name="Round-headed tusk plant",
    sha256="56dcbb0d68f0826094b53bb679f768ac847725612e287cb3948f983f57a53dee",
    joints=[("Roots", None, (0, 0, -0.1), (0, 0.45, -0.1), 0.90, 1, 1)] + chain("StalkL", "Roots", STALKS["L"], [0.26, 0.24, 0.24, 0.5]) + chain("StalkR", "Roots", STALKS["R"], [0.26, 0.24, 0.24, 0.5]),
    limits=round_limits(),
    relax=6,
    walk=round_pose,
    strike=lambda u: round_pose(
        0.1, **between_two(dict(left=(-26, 6, 0), right=(-22, 4, 0), wild=0.5), dict(left=(38, -22, 16), right=(52, -30, 26), wild=0.5))(u)
    ),
    stretch=(1.10, 0.92, 1.10),
    grade=round_grade,
    **tall(84),
)


# The lion man is a gray beast with quills there. edit_dm1_creature.py makes it from the same sculpt.
RIGS[482] = {**PC_RIGS[182], "name": "Quilled beast", "grade": bright(1.3), **tall(113)}


# Snake warrior, for type 29. edit_dm1_creature.py turns its head ahead, adds two horns and puts a bow in the left hand.
SNAKE_BODY = [(-0.04, 0.24, 0.40), (-0.12, 0.50, 0.36), (-0.07, 0.78, 0.22), (0, 1.02, 0.07)]
SNAKE_TAIL = [(0.00, 0.15, 0.42), (0.34, 0.13, 0.20), (0.29, 0.13, -0.20), (0.24, 0.10, -0.55), (0.42, 0.07, -0.88), (0.75, 0.05, -0.92), (0.96, 0.03, -0.55)]
SNAKE_ARM = ((0.25, 1.38, 0.04), (0.33, 1.10, 0.08), (0.44, 0.95, 0.18), (0.50, 0.78, 0.26))
BOW = (0.49, 0.86, 0.23)


def snake_joints():
    joints = [("Base", None, SNAKE_BODY[0], SNAKE_BODY[1], 0.30, 1, 1)]
    joints += [("Loin", "Base", SNAKE_BODY[1], SNAKE_BODY[2], 0.27, 1, 1), ("Waist", "Loin", SNAKE_BODY[2], SNAKE_BODY[3], 0.24, 1, 1)]
    joints += [("Chest", "Waist", SNAKE_BODY[3], (0, 1.42, 0.06), 0.28, 1, 1), ("Head", "Chest", (0, 1.44, 0.07), (0, 1.66, 0.14), 0.20, 1, 1)]
    joints += chain("Tail", None, SNAKE_TAIL, [0.24, 0.20, 0.17, 0.15, 0.12, 0.08])
    for side, s in (("L", 1), ("R", -1)):
        joints += chain("Arm" + side, "Chest", [(s * x, y, z) for x, y, z in SNAKE_ARM], [0.14, 0.11, 0.14])
    return joints


def snake_limits():
    out = lambda p: np.abs(p[:, 0])
    bow = lambda p: (np.abs(p[:, 0] - BOW[0]) < 0.03) & (p[:, 1] > BOW[1] - 0.05) & (p[:, 1] < 1.10)
    quiver = lambda p: ~bow(p) & (((p[:, 2] < -0.045) & (p[:, 1] > 1.0)) | ((p[:, 1] > 1.44) & (out(p) > 0.175) & (p[:, 2] < 0.11)))
    arm = lambda p: bow(p) | (
        ~quiver(p) & (p[:, 1] > 0.68) & (p[:, 1] < 1.47) & (out(p) > np.interp(p[:, 1], [0.7, 0.9, 1.0, 1.1, 1.2, 1.3, 1.45], [0.34, 0.33, 0.27, 0.24, 0.225, 0.21, 0.19]))
    )
    body = lambda p: ~arm(p) & ~quiver(p)
    keep = {
        "Base": lambda p: body(p) & (p[:, 1] < 0.62) & (p[:, 2] > 0.02),
        "Loin": lambda p: body(p) & (p[:, 1] > 0.34) & (p[:, 1] < 0.90),
        "Waist": lambda p: body(p) & (p[:, 1] > 0.62) & (p[:, 1] < 1.20),
        "Chest": lambda p: quiver(p) | (~arm(p) & (p[:, 1] > 0.92) & (p[:, 1] < 1.56)),
        "Head": lambda p: body(p) & (p[:, 1] > 1.42),
    }
    keep.update({f"Tail{i}": lambda p: body(p) & (p[:, 1] < 0.36) for i in range(6)})
    for side, s in (("L", 1), ("R", -1)):
        mine = lambda p, s=s: arm(p) & (s * p[:, 0] > 0)
        keep.update({f"Arm{side}{i}": (lambda p, f=mine: f(p) & ~bow(p)) if side == "L" and i < 2 else mine for i in range(3)})
    return keep


def snake_pose(t, loin=(0, 0, 0), waist=(0, 0, 0), chest=(0, 0, 0), head=(0, 0, 0), left=(0, 0, 0), right=(0, 0, 0), hand=(0, 0, 0), rise=0.0, wild=1.0):
    """left and right lift the arms forward and out and bend the elbows, hand turns the one with the bow. In degrees."""
    pose = {"shift": {"Base": (0, float(rise), 0)}, "Loin": attitude(*loin), "Waist": attitude(*waist), "Chest": attitude(*chest), "Head": attitude(*head)}
    for i in range(1, 6):
        pose[f"Tail{i}"] = turn((0, 1, 0), 7 * wild * wave(t - 0.14 * i))
    for side, s, (forward, out, bend) in (("L", 1, left), ("R", -1, right)):
        pose[f"Arm{side}0"] = turn((0, 1, 0), s * 0.5 * float(out)) @ pitch(-float(forward)) @ turn((0, 0, 1), s * float(out))
        pose[f"Arm{side}1"] = pitch(-float(bend))
        pose[f"Arm{side}2"] = attitude(*hand) if side == "L" else pitch(-0.3 * float(bend))
    return pose


def snake_walk(t):
    """Sways on its coil with the bow low beside it."""
    s = wave(t)
    return snake_pose(
        t, loin=(1 * wave(2 * t), 0, 4 * s), waist=(1 * wave(2 * t + 0.1), 4 * s, -5 * wave(t - 0.1)), chest=(2 * wave(2 * t + 0.2), 4 * s, -3 * wave(t - 0.2)),
        head=(4 + 3 * wave(2 * t), 8 * wave(t + 0.2), 3 * s), left=(6 + 6 * s, 3, 8), right=(6 - 8 * s, 3, 12 - 6 * s), hand=(14, 52, 0),
    )


# It lifts the bow with a straight left arm, draws the string to the cheek and lets go.
RIGS[429] = dict(
    name="Snake warrior",
    sha256="e94ce78ee915902e68874dfa9e3c9f3a63f1acd061401aaa80dbfd3bb9ffacc5",
    joints=snake_joints(),
    limits=snake_limits(),
    relax=8,
    walk=snake_walk,
    strike=lambda u: snake_pose(
        0.1,
        **between_two(
            dict(loin=(0, 0, 0), waist=(-2, -14, 0), chest=(0, -26, 0), head=(4, 38, 0), left=(66, 0, 8), right=(40, 46, 105), hand=(-30, 30, 0), rise=0.0, wild=0.4),
            dict(loin=(3, 0, 0), waist=(4, -10, 0), chest=(2, -18, 0), head=(2, 26, 0), left=(72, 0, 4), right=(20, 60, 70), hand=(-34, 22, 0), rise=0.0, wild=0.4),
        )(u),
    ),
    stretch=(1.15, 1, 0.75),
    offset=(0, 0, 0.05),
    **tall(110),
)


# One-eyed stone giant, for type 12: a stump for a head and fists of rock.
CYCLOPS = dict(
    crown=(0, 1.78, 0.08),
    pelvis=(0, 0.80, 0.0),
    waist=(0, 0.95, 0.0),
    chest=(0, 1.16, 0.0),
    neck=(0, 1.54, 0.04),
    shoulder=(0.40, 1.42, -0.02),
    elbow=(0.56, 1.08, 0.0),
    wrist=(0.68, 0.78, 0.05),
    palm=(0.70, 0.62, 0.08),
    tips=(0.70, 0.46, 0.10),
    hip=(0.22, 0.80, -0.02),
    knee=(0.29, 0.47, -0.02),
    ankle=(0.34, 0.14, -0.08),
    toe=(0.42, 0.03, 0.18),
)


def cyclops_walk(t):
    """Shifts its weight from one foot to the other with the fists before the belly."""
    left, right = gait(t, 0.10, 0.06)
    s, c, d = wave(t), wave(t + 0.25), wave(2 * t + 0.25)
    return biped_pose(
        CYCLOPS,
        stance(
            drop=0.05 + 0.014 * d,
            shift=(-0.04 * c, 0),
            hips=(3, 5 * s, -4 * c),
            chest=(8 + 2 * d, -9 * s, 5 * c),
            head=(-6, 8 * s, -3 * c),
            left_arm=((0.42, -0.86, 0.16 - 0.14 * s), (0.10, -0.90, 0.42 - 0.08 * s), (0.02, -0.92, 0.38)),
            right_arm=((-0.42, -0.86, 0.16 + 0.14 * s), (-0.10, -0.90, 0.42 + 0.08 * s), (-0.02, -0.92, 0.38)),
            curl=(0, 0),
            left_foot=left[0],
            right_foot=right[0],
            toes=(0.6 * left[1], 0.6 * right[1]),
            splay=(4, 4),
        ),
    )


# It lifts a fist as if it threw a boulder and lunges with both arms ahead.
RIGS[412] = dict(
    name="One-eyed stone giant",
    sha256="2dc19ba57b0e60833b02374e1d57ae4a0facd77dada443b54d2e0b1922304214",
    joints=biped(CYCLOPS, dict(pelvis=0.26, spine=0.26, chest=0.30, head=0.16, upper=0.19, fore=0.19, hand=0.20, thigh=0.19, shin=0.17, foot=0.16)),
    limits=side_limits(0, ([0.30, 0.38, 0.6, 0.8, 1.0, 1.1, 1.2, 1.3, 1.4, 1.55], [5, 0.50, 0.50, 0.46, 0.41, 0.37, 0.35, 0.36, 0.35, 0.33]), 0.84, 0.60, 1.56),
    relax=6,
    walk=cyclops_walk,
    strike=lambda u: biped_pose(
        CYCLOPS,
        between_two(
            stance(drop=0.03, hips=(-3, -12, 0), chest=(-8, -16, -6), head=(4, 22, 4), left_arm=((0.80, -0.20, 0.50), (0.30, 0.30, 0.90), (0.1, 0.5, 0.8)),
                   right_arm=((-0.85, 0.40, -0.10), (-0.20, 0.97, 0.05), (0.10, 0.99, -0.05)), curl=(0, 0), left_foot=(0, 0, 0.10), right_foot=(0, 0, -0.10), toes=(0, 8), splay=(4, 4)),
            stance(drop=0.14, shift=(0.0, 0.10), hips=(10, 8, 0), chest=(22, 14, 2), head=(-24, -8, 0), left_arm=((0.62, -0.25, 0.75), (0.25, 0.05, 0.97), (0.1, 0.1, 1)),
                   right_arm=((-0.55, -0.10, 0.85), (-0.10, 0.0, 1), (0, -0.1, 1)), curl=(0, 0), left_foot=(0.04, 0, 0.22), right_foot=(0.04, 0, -0.14), toes=(0, 16), splay=(4, 4)),
        )(u),
    ),
    grade=lambda c: c * (0.95, 0.90, 0.88),
    **tall(59),
)
