"""How each detailed creature is jointed, sized and animated.

Native coordinates: Y up, +Z forward, +X the creature's left, 1.8 high. Joints and poses use
the notation of dm1_joints.py. walk(t) loops over 0 to 1. strike(t) runs from the ready stance
to the blow."""

import numpy as np

import dm1_creature_rigs_beasts as beasts
import dm1_creature_rigs_csb as csb
import dm1_creature_rigs_dm2 as dm2
import dm1_creature_rigs_dm2_items as dm2_items
import dm1_creature_rigs_dm2_old as dm2_old
import dm1_creature_rigs_robed as robed
from dm1_creature_dyes import DYES, dyed
from dm1_creature_poses import attitude, biped, biped_pose, blend, gait, nowhere, pitch, stance
from dm1_joints import turn

RIGS = {**beasts.RIGS, **robed.RIGS, **csb.RIGS, **dm2.RIGS, **dm2_old.RIGS, **dm2_items.ITEMS}

# Mummy: Tripo text-to-model, the second one, wrapped from crown to toe.
MUMMY = dict(
    crown=(0, 1.8, 0.02),
    pelvis=(0, 0.97, -0.03),
    waist=(0, 1.10, -0.03),
    chest=(0, 1.28, -0.04),
    neck=(0, 1.55, -0.02),
    shoulder=(0.225, 1.43, -0.05),
    elbow=(0.33, 1.17, -0.06),
    wrist=(0.375, 0.98, 0.03),
    palm=(0.375, 0.91, 0.06),
    tips=(0.37, 0.79, 0.09),
    hip=(0.10, 0.92, -0.02),
    knee=(0.165, 0.52, -0.02),
    ankle=(0.215, 0.11, -0.07),
    toe=(0.25, 0.03, 0.10),
)


def mummy_walk(t):
    """A slow shamble: one leg drags, the arms grope ahead and the head lolls."""
    left, right = gait(t, 0.15, 0.06)
    s, c = np.sin(2 * np.pi * t), np.cos(2 * np.pi * t)
    d = np.cos(4 * np.pi * t)
    return biped_pose(
        MUMMY,
        stance(
            drop=0.045 + 0.012 * d,
            shift=(0.02 * c, 0),
            hips=(3, 7 * s, 3 * c),
            chest=(13 + 2 * d, -10 * s, 3 * c),
            head=(4, 6 * s, 9 + 3 * s),
            left_arm=((0.34, -0.42 + 0.05 * s, 0.80), (-0.02, 0.05 + 0.06 * s, 1), (0, -0.30 + 0.1 * c, 1)),
            right_arm=((-0.42, -0.72, 0.50 - 0.06 * s), (0.02, -0.22 - 0.07 * s, 1), (0.05, -0.62, 0.85)),
            curl=(18 + 6 * c, 34 - 6 * c),
            left_foot=left[0],
            right_foot=(0.02, 0.3 * right[0][1], 0.75 * right[0][2] - 0.03),
            toes=(left[1], 0.8 * right[1]),
            splay=(10, 24),
        ),
    )


MUMMY_READY = stance(
    drop=0.03,
    hips=(-3, 8, 0),
    chest=(-13, 10, 0),
    head=(2, -6, 6),
    left_arm=((0.62, 0.45, 0.25), (0.05, 0.85, 0.60), (-0.05, 0.45, 0.9)),
    right_arm=((-0.55, 0.62, 0.0), (-0.02, 1.0, 0.25), (0.05, 0.75, 0.65)),
    curl=(10, 10),
    left_foot=(0, 0, 0.10),
    right_foot=(0, 0, -0.16),
    toes=(0, 14),
)
MUMMY_BLOW = stance(
    drop=0.10,
    shift=(0, 0.13),
    hips=(9, -8, 0),
    chest=(30, -10, 0),
    head=(-27, 4, -5),
    left_arm=((0.66, 0.10, 0.70), (0.05, 0.62, 0.78), (-0.12, 0.05, 1.0)),
    right_arm=((-0.62, 0.24, 0.68), (-0.04, 0.72, 0.68), (0.12, 0.10, 1.0)),
    curl=(30, 30),
    left_foot=(0, 0, 0.27),
    right_foot=(0, 0, -0.20),
    toes=(0, 30),
)


def mummy_limits():
    out = lambda p: np.abs(p[:, 0])
    arm = lambda p: (p[:, 1] > 0.72) & (out(p) > np.interp(p[:, 1], [0.95, 1.1, 1.25, 1.42], [0.27, 0.235, 0.205, 0.16]))
    body = lambda p: ~arm(p) | (p[:, 1] > 1.3) & (out(p) < 0.22)
    keep = {n: body for n in ("Pelvis", "Spine", "Chest", "Head")}
    for side in (".L", ".R"):
        keep.update({n + side: arm for n in ("Shoulder", "Elbow", "Wrist", "Fingers")})
        keep.update({n + side: lambda p: ~arm(p) & (p[:, 1] < 1.0) for n in ("Hip", "Knee", "Ankle")})
    return keep


RIGS[10] = dict(
    name="Mummy",
    sha256="d400e88aede79852e7af22b37bd4d0d30b676a68997df3f5580850ac94411e1b",
    joints=biped(
        MUMMY,
        dict(
            pelvis=0.19,
            spine=0.19,
            chest=0.20,
            head=0.11,
            upper=0.085,
            fore=0.075,
            hand=0.05,
            thigh=0.12,
            shin=0.10,
            foot=0.08,
        ),
    ),
    limits=mummy_limits(),
    grade=lambda c: c * (0.80, 0.77, 0.70),
    rough=(0.55, 1.0),
    walk=mummy_walk,
    strike=lambda u: biped_pose(MUMMY, blend([(0, MUMMY_READY), (0.45, MUMMY_READY), (1, MUMMY_BLOW)], u)),
    span=82 / 64 / 1.8,
    frame=64,
)


# Stone Golem: Tripo text-to-model, the second one. The right hand and the club are one stiff joint.
GOLEM = {
    "crown": (0.04, 1.8, -0.18),
    "pelvis": (0.04, 0.95, -0.21),
    "waist": (0.04, 1.10, -0.20),
    "chest": (0.04, 1.30, -0.23),
    "neck": (0.04, 1.58, -0.22),
    "shoulder.L": (0.33, 1.47, -0.28),
    "elbow.L": (0.49, 1.20, -0.28),
    "wrist.L": (0.60, 0.98, -0.20),
    "palm.L": (0.62, 0.91, -0.17),
    "tips.L": (0.63, 0.84, -0.15),
    "shoulder.R": (-0.25, 1.47, -0.28),
    "elbow.R": (-0.41, 1.20, -0.28),
    "wrist.R": (-0.51, 0.98, -0.20),
    "palm.R": (-0.65, 0.55, 0.36),
    "tips.R": (-0.66, 0.51, 0.40),
    "hip.L": (0.17, 0.90, -0.22),
    "hip.R": (-0.09, 0.90, -0.22),
    "knee.L": (0.24, 0.56, -0.19),
    "knee.R": (-0.16, 0.56, -0.19),
    "ankle.L": (0.29, 0.14, -0.27),
    "ankle.R": (-0.21, 0.14, -0.27),
    "toe.L": (0.33, 0.04, -0.08),
    "toe.R": (-0.25, 0.04, -0.08),
}


def golem_walk(t):
    """A heavy tread with the club upright and both forearms before the chest, as in the original."""
    left, right = gait(t, 0.13, 0.07)
    s, c = np.sin(2 * np.pi * t), np.cos(2 * np.pi * t)
    d = np.cos(4 * np.pi * t)
    return biped_pose(
        GOLEM,
        stance(
            drop=0.05 + 0.016 * d,
            shift=(-0.03 * c, 0),
            hips=(4, 6 * s, -3 * c),
            chest=(9 + 2 * d, -9 * s, 4 * c),
            head=(-2, 4 * s, -2 * c),
            left_arm=((0.55, -0.80, 0.24 - 0.10 * s), (-0.55, 0.12, 0.80 - 0.06 * s), (-0.80, 0.10, 0.55)),
            right_arm=((-0.55, -0.80, 0.16 + 0.10 * s), (0.10, 0.20, 0.95), (-0.16, 0.90 + 0.04 * d, -0.34)),
            curl=(8, 0),
            left_foot=left[0],
            right_foot=right[0],
            toes=(0.7 * left[1], 0.7 * right[1]),
            splay=(0, 0),
        ),
    )


GOLEM_READY = stance(
    drop=0.04,
    hips=(-4, -12, 0),
    chest=(-12, -18, -5),
    head=(8, 22, 4),
    left_arm=((0.70, -0.45, 0.55), (0.0, 0.10, 1), (-0.3, 0.2, 1)),
    right_arm=((-0.72, 0.55, 0.05), (-0.05, 0.95, 0.30), (0.10, 0.86, -0.50)),
    curl=(8, 0),
    left_foot=(0, 0, 0.12),
    right_foot=(0, 0, -0.12),
    toes=(0, 10),
    splay=(0, 0),
)
GOLEM_BLOW = stance(
    drop=0.13,
    shift=(0.02, 0.12),
    hips=(12, 10, 0),
    chest=(30, 20, 4),
    head=(-22, -12, 0),
    left_arm=((0.75, -0.62, -0.25), (0.35, -0.65, 0.65), (0.0, -0.5, 0.8)),
    right_arm=((-0.10, -0.30, 1.0), (0.10, -0.45, 1.0), (0.10, -0.50, 1.0)),
    curl=(8, 0),
    left_foot=(0, 0, 0.26),
    right_foot=(0, 0, -0.16),
    toes=(0, 24),
    splay=(0, 0),
)


def golem_limits():
    out = lambda p: np.abs(p[:, 0] - 0.04)
    arm = lambda p: out(p) > np.interp(p[:, 1], [0.95, 1.10, 1.25, 1.35, 1.45], [0.42, 0.33, 0.30, 0.27, 0.21])
    leg = lambda p: (out(p) < 0.42) & (p[:, 1] < 1.0)
    keep = {n: lambda p: out(p) < 0.42 for n in ("Pelvis", "Spine", "Chest", "Head")}
    for side in (".L", ".R"):
        keep.update({n + side: arm for n in ("Shoulder", "Elbow", "Wrist", "Fingers")})
        keep.update({n + side: leg for n in ("Hip", "Knee", "Ankle")})
    keep["Fingers.R"] = nowhere
    return keep


RIGS[9] = dict(
    name="Stone Golem",
    sha256="eaf508e719d8621de0fc95653a607a63e7157644974f5f66ea1bb54e221f8a3b",
    joints=biped(
        GOLEM,
        dict(
            pelvis=0.20,
            spine=0.22,
            chest=0.24,
            head=0.12,
            upper=0.13,
            fore=0.11,
            hand=0.10,
            thigh=0.14,
            shin=0.12,
            foot=0.11,
        ),
    ),
    limits=golem_limits(),
    grade=lambda c: c * (0.66, 0.67, 0.68),
    walk=golem_walk,
    strike=lambda u: biped_pose(GOLEM, blend([(0, GOLEM_READY), (0.45, GOLEM_READY), (1, GOLEM_BLOW)], u)),
    span=101 / 64 / 1.8,
    frame=64,
)


# Skeleton: Tripo text-to-model. Forearm and shield are one stiff joint, hand and sword another.
SKELETON = {
    "crown": (0, 1.8, 0),
    "pelvis": (0, 0.98, -0.07),
    "waist": (0, 1.09, -0.09),
    "chest": (0, 1.21, -0.11),
    "neck": (0, 1.56, -0.11),
    "shoulder": (0.215, 1.48, -0.12),
    "elbow": (0.345, 1.23, -0.13),
    "wrist.L": (0.52, 1.0, -0.01),
    "palm.L": (0.56, 0.92, 0.01),
    "tips.L": (0.60, 0.88, 0.02),
    "wrist.R": (-0.495, 1.0, -0.075),
    "palm.R": (-0.80, 0.55, 0.25),
    "tips.R": (-0.82, 0.52, 0.27),
    "hip": (0.155, 0.96, -0.06),
    "knee": (0.225, 0.60, 0.03),
    "ankle": (0.30, 0.13, -0.05),
    "toe": (0.37, 0.03, 0.14),
}


def skeleton_pose(s, guard):
    """guard turns the shield arm about the upright, tips it back and leans it, in degrees."""
    pose = biped_pose(SKELETON, s)
    pose["Elbow.L"] = ("world", attitude(*guard))
    return pose


def skeleton_walk(t):
    """Quick, jerky steps behind the shield, the head snapping a beat late."""
    left, right = gait(t, 0.15, 0.08)
    s, c = np.sin(2 * np.pi * t), np.cos(2 * np.pi * t)
    d = np.cos(4 * np.pi * t)
    late = np.sin(2 * np.pi * t - 0.9)
    return skeleton_pose(
        stance(
            drop=0.06 + 0.014 * d,
            shift=(-0.015 * c, 0),
            hips=(5, 8 * s, -3 * c),
            chest=(12 + 2 * d, 10 - 9 * s, 3 * c),
            head=(-6 + 3 * d, -8 + 6 * late, 6 * late),
            left_arm=((0.45, -0.80, 0.42 - 0.08 * s), (0, -1, 0), (0, -1, 0)),
            right_arm=((-0.50, -0.80, -0.20 + 0.18 * s), (-0.25, -0.35 + 0.05 * c, 0.9), (-0.10, 0.42 + 0.08 * s, 0.9)),
            curl=(0, 0),
            left_foot=(-0.05, left[0][1], left[0][2]),
            right_foot=(-0.05, right[0][1], right[0][2]),
            toes=(left[1], right[1]),
            splay=(-6, -6),
        ),
        (-16 + 3 * d, -48 + 4 * s, 0),
    )


SKELETON_READY = stance(
    drop=0.05,
    hips=(-3, -14, 0),
    chest=(-8, -22, -4),
    head=(6, 28, -6),
    left_arm=((0.45, -0.70, 0.55), (0, -1, 0), (0, -1, 0)),
    right_arm=((-0.80, 0.50, -0.10), (-0.10, 0.95, 0.10), (0.05, 0.80, -0.60)),
    curl=(0, 0),
    left_foot=(-0.04, 0, 0.14),
    right_foot=(-0.02, 0, -0.14),
    toes=(0, 14),
    splay=(-6, 0),
)
SKELETON_BLOW = stance(
    drop=0.13,
    shift=(0.02, 0.14),
    hips=(10, 10, 0),
    chest=(24, 26, 4),
    head=(-20, -20, 0),
    left_arm=((0.80, -0.58, -0.10), (0, -1, 0), (0, -1, 0)),
    right_arm=((-0.12, -0.12, 1.0), (0.12, -0.25, 1.0), (0.22, -0.35, 1.0)),
    curl=(0, 0),
    left_foot=(-0.04, 0, 0.30),
    right_foot=(-0.02, 0, -0.18),
    toes=(0, 28),
    splay=(-6, 0),
)


def skeleton_limits():
    shield = lambda p: (p[:, 0] > 0.385) & (p[:, 1] > 0.6)
    sword = lambda p: (p[:, 0] < -0.41) & (p[:, 1] > 0.5)
    body = lambda p: ~shield(p) & ~sword(p) & (np.abs(p[:, 0]) < 0.33)
    trunk = lambda p: body(p) & (p[:, 1] > 0.72) & (np.abs(p[:, 0]) < 0.24)
    leg = lambda p: ~shield(p) & ~sword(p) & (p[:, 1] < 1.02)
    keep = dict(Pelvis=trunk, Spine=trunk, Chest=trunk, Head=lambda p: body(p) & (p[:, 1] > 1.5))
    for side in (".L", ".R"):
        keep["Shoulder" + side] = lambda p: ~shield(p) & ~sword(p) & (np.abs(p[:, 0]) > 0.18) & (p[:, 1] > 1.1)
        keep["Fingers" + side] = nowhere
        keep.update({n + side: leg for n in ("Hip", "Knee", "Ankle")})
    fore = lambda p: (np.abs(p[:, 0]) > 0.30) & (p[:, 1] > 0.5)
    keep.update({"Elbow.L": fore, "Elbow.R": fore, "Wrist.R": fore, "Wrist.L": nowhere})
    return keep


RIGS[12] = dict(
    name="Skeleton",
    sha256="f9b36dbc55766cba3dcf48aae4ad96e255e42a11c586fba537fde96af127d58d",
    joints=biped(
        SKELETON,
        dict(
            pelvis=0.13,
            spine=0.05,
            chest=0.16,
            head=0.10,
            upper=0.06,
            fore=0.06,
            hand=0.06,
            thigh=0.07,
            shin=0.07,
            foot=0.07,
        ),
    ),
    limits=skeleton_limits(),
    grip=12.0,
    relax=2,
    walk=skeleton_walk,
    strike=lambda u: skeleton_pose(
        blend([(0, SKELETON_READY), (0.45, SKELETON_READY), (1, SKELETON_BLOW)], u),
        blend([(0, dict(g=(-20, -30, 0))), (0.45, dict(g=(-20, -30, 0))), (1, dict(g=(10, 25, 0)))], u)["g"],
    ),
    span=80 / 64 / 1.8,
    frame=64,
)


# DM2's skeleton (type 65) is the same one with a sword in each hand, see edit_dm1_creature.py.
SWORDSMAN = {k: v for k, v in SKELETON.items() if k[-2:] not in (".L", ".R")} | dict(
    wrist=(0.495, 1.0, -0.075), palm=(0.80, 0.55, 0.25), tips=(0.82, 0.52, 0.27)
)


def swordsman_walk(t):
    """Jerky steps, both blades held out and low."""
    left, right = gait(t, 0.15, 0.08)
    s, c = np.sin(2 * np.pi * t), np.cos(2 * np.pi * t)
    d = np.cos(4 * np.pi * t)
    late = np.sin(2 * np.pi * t - 0.9)
    return biped_pose(
        SWORDSMAN,
        stance(
            drop=0.06 + 0.014 * d,
            shift=(-0.015 * c, 0),
            hips=(4, 8 * s, -3 * c),
            chest=(7 + 2 * d, -9 * s, 3 * c),
            head=(-3 + 3 * d, 6 * late, 6 * late),
            left_arm=((0.42, -0.88, 0.05 - 0.14 * s), (0.28, -0.85, 0.35 - 0.08 * s), (0.48, -0.66 + 0.06 * c, 0.55)),
            right_arm=((-0.42, -0.88, 0.05 + 0.14 * s), (-0.28, -0.85, 0.35 + 0.08 * s), (-0.48, -0.66 - 0.06 * c, 0.55)),
            curl=(0, 0),
            left_foot=(-0.05, left[0][1], left[0][2]),
            right_foot=(-0.05, right[0][1], right[0][2]),
            toes=(left[1], right[1]),
            splay=(-6, -6),
        ),
    )


SWORDSMAN_READY = {**SKELETON_READY, "left_arm": ((0.75, -0.62, 0.10), (0.70, -0.45, 0.50), (0.90, 0.05, 0.40))}
SWORDSMAN_BLOW = {**SKELETON_BLOW, "left_arm": ((0.70, -0.60, -0.30), (0.75, -0.55, 0.10), (0.95, -0.20, -0.10))}


def swordsman_limits():
    sword = lambda p: (np.abs(p[:, 0]) > 0.41) & (p[:, 1] > 0.20)
    body = lambda p: ~sword(p) & (np.abs(p[:, 0]) < 0.33)
    trunk = lambda p: body(p) & (p[:, 1] > 0.72) & (np.abs(p[:, 0]) < 0.24)
    keep = dict(Pelvis=trunk, Spine=trunk, Chest=trunk, Head=lambda p: body(p) & (p[:, 1] > 1.5))
    for side, s in ((".L", 1), (".R", -1)):
        keep["Shoulder" + side] = lambda p, s=s: ~sword(p) & (s * p[:, 0] > 0.18) & (p[:, 1] > 1.1)
        keep["Fingers" + side] = nowhere
        keep.update({n + side: lambda p: ~sword(p) & (p[:, 1] < 1.02) for n in ("Hip", "Knee", "Ankle")})
        keep.update({n + side: lambda p, s=s: (s * p[:, 0] > 0.30) & (p[:, 1] > 0.20) for n in ("Elbow", "Wrist")})
    return keep


RIGS[165] = {
    **RIGS[12],
    "name": "Skeleton with two swords",
    "joints": biped(
        SWORDSMAN,
        dict(pelvis=0.13, spine=0.05, chest=0.16, head=0.10, upper=0.06, fore=0.06, hand=0.06, thigh=0.07, shin=0.07, foot=0.07),
    ),
    "limits": swordsman_limits(),
    # Old bone, paler and yellower than DM1's.
    "grade": lambda c: np.clip(0.45 * c + 0.55 * c.mean(-1, keepdims=True) * (1.12, 1.04, 0.80), 0, 1) ** 0.72,
    "walk": swordsman_walk,
    "strike": lambda u: biped_pose(SWORDSMAN, blend([(0, SWORDSMAN_READY), (0.45, SWORDSMAN_READY), (1, SWORDSMAN_BLOW)], u)),
}


# Giant Scorpion: Tripo text-to-model, the second one. Its fourth pair of legs is a copy, see
# edit_dm1_creature.py.
SCORPION_TAIL = [
    (-0.02, 0.52, -1.08),
    (-0.20, 0.67, -1.36),
    (-0.30, 0.93, -1.55),
    (-0.30, 1.22, -1.55),
    (-0.22, 1.50, -1.50),
    (-0.04, 1.70, -1.31),
    (0.12, 1.73, -1.03),
    (0.20, 1.05, -0.83),
]
SCORPION_LEGS = {  # hip, knee and foot
    "L1": ((0.40, 0.47, 0.50), (0.75, 0.68, 0.64), (1.22, 0.04, 1.03)),
    "L2": ((0.40, 0.47, 0.24), (0.76, 0.68, 0.27), (1.33, 0.04, 0.52)),
    "L3": ((0.38, 0.46, -0.03), (0.76, 0.83, -0.10), (1.36, 0.03, 0.01)),
    "L4": ((0.38, 0.46, -0.31), (0.80, 0.92, -0.65), (1.51, 0.04, -0.75)),
}
SCORPION_CLAWS = {"L": ((0.22, 0.50, 0.55), (0.53, 0.58, 0.77), (0.62, 0.60, 1.04), (0.25, 0.42, 1.65))}
for table in (SCORPION_LEGS, SCORPION_CLAWS):
    table.update({n.replace("L", "R"): tuple((-x, y, z) for x, y, z in points) for n, points in list(table.items())})


def scorpion_joints():
    joints = [("Body", None, (-0.05, 0.50, -1.0), (-0.05, 0.50, 0.32), 0.24, 1, 1)]
    up = "Body"
    for i, (a, b) in enumerate(zip(SCORPION_TAIL, SCORPION_TAIL[1:])):
        joints.append((f"Tail{i}", up, a, b, 0.15, 1, 1))
        up = f"Tail{i}"
    for side, (a, b, c, d) in SCORPION_CLAWS.items():
        joints.append(("Arm." + side, "Body", a, b, 0.10, 1, 1))
        joints.append(("Fore." + side, "Arm." + side, b, c, 0.12, 1, 1))
        joints.append(("Claw." + side, "Fore." + side, c, d, 0.16, 1, 1))
    for n, (a, b, c) in SCORPION_LEGS.items():
        joints.append(("Hip." + n, "Body", a, b, 0.08, 1, 1))
        joints.append(("Knee." + n, "Hip." + n, b, c, 0.07, 1, 1))
        joints.append(("Foot." + n, "Knee." + n, c, (c[0], c[1] - 0.05, c[2]), 0, 1, 1))
    return joints


def scorpion_limits():
    out = lambda p: np.abs(p[:, 0])
    tail = lambda p: (out(p) < 0.55) & ((p[:, 2] < -1.12) | (p[:, 2] < -0.6) & (p[:, 1] > 0.80))
    front = lambda p: 0.50 + 0.65 * (out(p) - 0.40)  # the first leg, from hip to foot
    claw = lambda p: (out(p) > 0.17) & (out(p) < 0.80) & (p[:, 2] > np.maximum(front(p) + 0.09, 0.55))
    leg = lambda p: ~tail(p) & ~claw(p) & (out(p) > 0.36)
    keep = {f"Tail{i}": tail for i in range(7)}
    keep["Body"] = lambda p: (p[:, 1] < 0.86) & (p[:, 2] > -1.2) & (out(p) < 0.5) & (p[:, 2] < 0.95)
    for side, s in (("L", 1), ("R", -1)):
        for n in ("Arm.", "Fore.", "Claw."):
            keep[n + side] = lambda p, s=s: claw(p) & (s * p[:, 0] > 0)
        for i in range(1, 5):
            keep[f"Hip.{side}{i}"] = keep[f"Knee.{side}{i}"] = lambda p, s=s: leg(p) & (s * p[:, 0] > 0)
    return keep


def scorpion_pose(lift=0.0, tip=0.0, yaw=0.0, surge=0.0, feet=None, tail=(0,) * 7, sway=0.0, arms=(0, 0), claws=(0, 0)):
    """tail tips each link forward. arms swing the claws outward and claws turn them, in degrees."""
    pose = {"shift": {"Body": (0, lift, surge)}, "Body": attitude(tip, yaw), "legs": {}}
    for i, t in enumerate(tail):
        pose[f"Tail{i}"] = attitude(t, 0, sway if i < 4 else 0)
    for side, out in (("L", 1), ("R", -1)):
        pose["Arm." + side] = turn((0, 1, 0), out * arms[0]) @ pitch(-arms[1])
        pose["Claw." + side] = turn((0, 1, 0), out * claws[0]) @ pitch(claws[1])
    for n, (_, _, foot) in SCORPION_LEGS.items():
        move = (feet or {}).get(n, (0, 0, 0))
        out = 1 if n[0] == "L" else -1
        pose["legs"]["Hip." + n] = (tuple(np.add(foot, move)), (0.35 * out, 1, 0), np.eye(3))
    return pose


def scorpion_walk(t):
    """Four legs carry while four step, twice in a loop. The tail weaves above."""
    a, slow = 4 * np.pi * t, 2 * np.pi * t
    feet = {}
    for n in SCORPION_LEGS:
        b = a + (0 if n in ("L1", "R2", "L3", "R4") else np.pi)
        feet[n] = (0, 0.13 * max(0.0, np.cos(b)), 0.12 * np.sin(b))
    w = np.sin(slow)
    return scorpion_pose(
        lift=0.02 * np.cos(2 * a),
        yaw=2.5 * np.sin(a),
        feet=feet,
        tail=(2 * w, 2 * w, 3 * w, 2, 2 * w, 3 * w, 8 * np.sin(slow - 0.8)),
        sway=4 * np.sin(slow + 0.6),
        arms=(4 * np.sin(a), 4 + 3 * w),
        claws=(7 * np.sin(slow + 1.2), -3 * w),
    )


SCORPION_READY = dict(
    lift=0.05, tip=-7, surge=-0.12, tail=(-10, -8, -6, 4, 8, 10, 14), arms=(16, 14), claws=(18, -10)
)
SCORPION_BLOW = dict(
    lift=0.0, tip=4, surge=0.22, tail=(46, -7, -3, -13, -4, -4, -26), arms=(-6, 2), claws=(-14, 6)
)

RIGS[0] = dict(
    name="Giant Scorpion",
    sha256="7c0ac9931af11a4674e003ba6769d5da65ecf74b3a91327eef12cbe6bab56ffb",
    joints=scorpion_joints(),
    limits=scorpion_limits(),
    grip=9.0,
    relax=3,
    walk=scorpion_walk,
    strike=lambda u: scorpion_pose(**blend([(0, SCORPION_READY), (0.45, SCORPION_READY), (1, SCORPION_BLOW)], u)),
    span=0.39,
    frame=112,
    planted=False,
)

# CSB paints these two otherwise: its own Vexirk, and a worm in the ochre of the Scorpion, which its
# only level with worms lists last (DUNVIEW.C F0093).
RIGS[54] = dict(RIGS[14], name="Vexirk of CSB")
RIGS[55] = dict(RIGS[15], name="Worm of CSB")

for _creature in DYES:
    RIGS[_creature] = dict(RIGS[_creature], grade=dyed(_creature, RIGS[_creature].get("grade")))
