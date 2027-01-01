"""Rigs for the six creatures only Chaos Strikes Back has. See dm1_creature_rigs.py.

The keys are 40 plus the CSB creature type, as csb_v22_sculpt_file() looks them up."""

import numpy as np

from dm1_creature_poses import add_jaw, attitude, between_two, biped, biped_pose, chain, gait, nowhere, pitch, stance
from dm1_creature_rigs_beasts import amble, quadruped, quadruped_pose, quadruped_strike
from dm1_creature_rigs_robed import side_limits
from dm1_joints import turn

RIGS = {}
wave = lambda turns: float(np.sin(2 * np.pi * turns))


def ember(colour):
    """Glow where the paint is bright orange or yellow."""
    warm = colour[..., 0] - colour[..., 2]
    return np.clip((warm - 0.28) * 4, 0, 1) * np.clip((colour[..., 0] - 0.45) * 4, 0, 1)


# Slime Devil: Tripo text-to-model. A heap of mud that drags itself along on its spread foot.
SLIME_ARMS = {
    ".L": ((0.42, 1.38, 0.05), (0.68, 1.12, -0.02), (0.78, 0.82, 0.14), (0.79, 0.55, 0.28)),
    ".R": ((-0.42, 1.38, 0.15), (-0.70, 1.14, 0.17), (-0.76, 0.86, 0.38), (-0.76, 0.58, 0.58)),
}


def slime_devil_pose(t, trunk=(0, 0, 0), head=(0, 0, 0), left=(0, 0), right=(0, 0), fore=0.0, sink=0.0, surge=0.0):
    """left and right swing the arms forward and outward, in degrees. fore bends the elbows."""
    pose = {
        "shift": {"Foot": (0, 0, 0), "Trunk": (0.03 * wave(t), -float(sink), float(surge))},
        "Trunk": attitude(*trunk),
        "Head": attitude(*head),
    }
    for side, s, (forward, out) in ((".L", 1, left), (".R", -1, right)):
        pose["Arm" + side] = pitch(-float(forward)) @ turn((0, 0, 1), s * float(out))
        pose["Fore" + side] = pitch(-float(fore) - 5 * wave(t + 0.2 * s))
        pose["Claw" + side] = pitch(-0.4 * float(fore) - 7 * wave(t - 0.1 + 0.2 * s))
    return pose


def slime_devil_walk(t):
    """Heaves up and sags again, the arms trailing the trunk."""
    return slime_devil_pose(
        t,
        trunk=(4 + 4 * wave(2 * t), 7 * wave(t), 5 * wave(t + 0.25)),
        head=(3 * wave(2 * t - 0.15), 9 * wave(t - 0.1), 4 * wave(t + 0.1)),
        left=(12 * wave(t), 5 + 5 * wave(2 * t)),
        right=(-12 * wave(t), 5 + 5 * wave(2 * t)),
        fore=8,
        sink=0.03 + 0.03 * wave(2 * t + 0.25),
    )


def slime_devil_limits():
    out = lambda p: np.abs(p[:, 0])
    arm = lambda p: (out(p) > np.interp(p[:, 1], [0.32, 0.34, 0.46, 0.7, 1.1, 1.3, 1.5], [5, 0.68, 0.58, 0.50, 0.42, 0.46, 0.58])) & (p[:, 1] < 1.52)
    keep = {
        "Foot": lambda p: (p[:, 1] < 0.75) & ~arm(p),
        "Trunk": lambda p: (p[:, 1] > 0.2) & ~arm(p),
        "Head": lambda p: (p[:, 1] > 1.0) & (~arm(p) | (out(p) < 0.6)),
    }
    for side, s in ((".L", 1), (".R", -1)):
        own = lambda p, s=s: arm(p) & (s * p[:, 0] > 0)
        keep["Arm" + side] = lambda p, s=s: (s * p[:, 0] > 0.36) & (p[:, 1] > 0.9) & (p[:, 1] < 1.55)
        keep["Fore" + side] = keep["Claw" + side] = own
    return keep


def slime_devil_joints():
    joints = [
        ("Foot", None, (0, 0, 0), (0, 0.45, 0), 0.50, 1, 1),
        ("Trunk", "Foot", (0, 0.45, 0), (0, 1.15, 0), 0.36, 1, 1),
        ("Head", "Trunk", (0, 1.15, 0.05), (0, 1.55, 0.20), 0.50, 1, 1),
    ]
    for side, (a, b, c, d) in SLIME_ARMS.items():
        joints.append(("Arm" + side, "Trunk", a, b, 0.20, 1, 1))
        joints.append(("Fore" + side, "Arm" + side, b, c, 0.18, 1, 1))
        joints.append(("Claw" + side, "Fore" + side, c, d, 0.18, 1, 1))
    return joints


RIGS[41] = dict(
    name="Slime Devil",
    sha256="1d813fa9ecc483fbbf0471b761dafa965f441b863e55435cdf86fd2816b1686c",
    joints=slime_devil_joints(),
    limits=slime_devil_limits(),
    relax=6,
    swell=(0.012, 1.1, 2),
    walk=slime_devil_walk,
    strike=lambda u: slime_devil_pose(
        0.1,
        **between_two(
            dict(trunk=(-10, 0, 0), head=(-8, 0, 0), left=(38, 34), right=(38, 34), fore=48, sink=-0.05, surge=-0.08),
            dict(trunk=(20, 0, 0), head=(10, 0, 0), left=(66, -8), right=(66, -8), fore=16, sink=0.10, surge=0.14),
        )(u),
    ),
    span=64 / 53 / 1.8,
    frame=53,
)


# Flying Eye: Tripo text-to-model.
FLYER_TAIL = [
    (0.0, 0.95, -0.10),
    (0.03, 0.75, -0.27),
    (-0.06, 0.58, -0.41),
    (-0.13, 0.40, -0.45),
    (0.0, 0.26, -0.47),
    (0.22, 0.24, -0.43),
    (0.40, 0.18, -0.27),
    (0.30, 0.02, -0.08),
]


def flying_eye_pose(t, beat, look=(0, 0, 0), claws=(0, 0), shift=(0, 0, 0)):
    """beat runs from -1 to 1 through a wing beat. claws lifts the arms and opens the hands."""
    pose = {"shift": {"Ball": tuple(shift)}, "Ball": attitude(*look)}
    for side, s in ((".L", 1), (".R", -1)):
        pose["Wing" + side] = turn((0, 0, 1), s * (24 * beat - 14)) @ turn((0, 1, 0), s * (12 * beat))
        pose["Tip" + side] = turn((0, 0, 1), s * (16 * beat)) @ turn((0, 1, 0), s * 10 * beat)
        pose["Arm" + side] = pitch(-float(claws[0]) - 7 * wave(t + 0.15 * s)) @ turn((0, 0, 1), s * (4 + 4 * wave(t)))
        pose["Hand" + side] = pitch(-float(claws[1]) - 8 * wave(2 * t + 0.15 * s))
    for i in range(7):
        pose[f"Tail{i}"] = attitude(4 * wave(t - 0.1 * i), 5 * wave(t - 0.1 * i), 7 * wave(t - 0.12 * i))
    return pose


def flying_eye_walk(t):
    """Eight wing beats in a loop. The eye looks about and bobs with each beat."""
    beat = float(np.cos(2 * np.pi * 8 * t))
    return flying_eye_pose(
        t,
        beat,
        look=(5 * wave(2 * t + 0.1), 13 * wave(t), 4 * wave(t + 0.3)),
        shift=(0.05 * wave(t + 0.2), -0.04 + 0.04 * wave(2 * t) - 0.025 * beat, 0),
    )


def flying_eye_limits():
    out = lambda p: np.abs(p[:, 0])
    ball = lambda p: np.linalg.norm(p - (0, 1.12, 0.17), axis=1) < 0.40
    wing = lambda p: (out(p) > 0.22) & (p[:, 1] > 0.94) & (p[:, 2] < 0.11) & ~ball(p)
    keep = {"Ball": lambda p: np.linalg.norm(p - (0, 1.12, 0.12), axis=1) < 0.46}
    keep.update({f"Tail{i}": lambda p: (p[:, 2] < 0.05) & (p[:, 1] < 1.0) & ((out(p) < 0.2) | (p[:, 1] < 0.4)) for i in range(7)})
    for side, s in ((".L", 1), (".R", -1)):
        own = lambda f, s=s: lambda p: f(p) & (s * p[:, 0] > 0)
        keep["Wing" + side] = keep["Tip" + side] = own(wing)
        keep["Arm" + side] = keep["Hand" + side] = own(lambda p: (p[:, 1] < 0.95) & (p[:, 1] > 0.42) & (p[:, 2] > -0.06) & (out(p) > 0.12) & ~ball(p))
    return keep


def flying_eye_joints():
    joints = [("Ball", None, (0, 1.12, 0.10), (0, 1.12, 0.25), 0.36, 1, 1)] + chain("Tail", "Ball", FLYER_TAIL, 0.08)
    for side, s in ((".L", 1), (".R", -1)):
        at = lambda x, y, z, s=s: (s * x, y, z)
        joints += [
            ("Wing" + side, "Ball", at(0.24, 1.22, -0.05), at(0.42, 1.58, -0.05), 0.20, 1, 1),
            ("Tip" + side, "Wing" + side, at(0.42, 1.58, -0.05), at(0.92, 1.42, -0.34), 0.24, 1, 1),
            ("Arm" + side, "Ball", at(0.18, 0.92, 0.04), at(0.33, 0.74, 0.13), 0.07, 1, 1),
            ("Hand" + side, "Arm" + side, at(0.33, 0.74, 0.13), at(0.31, 0.50, 0.38), 0.12, 1, 1),
        ]
    return joints


RIGS[43] = dict(
    name="Flying Eye",
    sha256="85299c18362bfd3fc39b89dd60c22d0aec5180ece06e8153c7b6f38a363bdfa1",
    joints=flying_eye_joints(),
    limits=flying_eye_limits(),
    grip=6.0,
    frames=64,
    walk=flying_eye_walk,
    strike=lambda u: flying_eye_pose(
        0.1,
        float(np.cos(5 * np.pi * u)),
        **between_two(
            dict(look=(-16, 0, 0), claws=(34, -20), shift=(0, 0.02, -0.16)),
            dict(look=(14, 0, 0), claws=(62, 34), shift=(0, -0.06, 0.24)),
        )(u),
    ),
    span=61 / 64 / 1.8,
    frame=64,
    planted=False,
)


# Hellhound: Tripo text-to-model, the second one. Prepared with --turn -82, since it was made
# standing askew. The sculpt is in mid-stride, so the poses set the hind feet side by side.
HOUND = dict(
    rump=(-0.07, 1.28, -0.60),
    middle=(-0.17, 1.25, 0.10),
    neck=(-0.21, 1.42, 0.95),
    head=(-0.18, 1.52, 1.32),
    nose=(-0.12, 1.45, 1.85),
    tail=[
        (0.00, 1.42, -0.80),
        (0.05, 1.38, -1.05),
        (0.10, 1.22, -1.24),
        (0.20, 0.97, -1.38),
        (0.29, 0.74, -1.54),
        (0.58, 0.57, -1.86),
    ],
    FL=((0.02, 1.08, 0.82), (0.02, 0.62, 0.84), (0.03, 0.18, 0.97), (0.06, 0.04, 1.22)),
    FR=((-0.47, 1.08, 0.82), (-0.48, 0.62, 0.84), (-0.48, 0.18, 0.97), (-0.49, 0.04, 1.22)),
    HL=((0.13, 1.12, -0.55), (0.22, 0.80, -0.45), (0.30, 0.44, -0.72), (0.39, 0.05, -0.42)),
    HR=((-0.27, 1.12, -0.60), (-0.33, 0.80, -0.74), (-0.34, 0.44, -1.08), (-0.43, 0.05, -0.88)),
)


def hound_stance(feet, **rest):
    """Bring the hind feet level, the left one back and the right one forward."""
    stand = dict(FL=0.0, FR=0.0, HL=-0.15, HR=0.17)
    return rest | dict(feet={n: tuple(np.add(feet[n], (0, 0, z))) for n, z in stand.items()})


def hound_walk(t):
    """A stiff-legged stalk with the head swinging low."""
    return quadruped_pose(HOUND, **hound_stance(
        rump=(2 * wave(4 * t), 4 * wave(2 * t), 3 * wave(2 * t + 0.25)),
        chest=(2 * wave(4 * t + 0.2), -6 * wave(2 * t), -4 * wave(2 * t + 0.25)),
        neck=(8 + 4 * wave(2 * t), 6 * wave(t), 0),
        head=(-4 + 4 * wave(2 * t - 0.15), 6 * wave(t - 0.1), 0),
        shift=(0, -0.05 + 0.02 * wave(4 * t), 0),
        feet=amble(t, 0.22, 0.15),
        tail=[(4 * wave(t - 0.1 * i), 9 * wave(t - 0.13 * i)) for i in range(5)],
    ))


HOUND_READY = hound_stance(
    rump=(-4, 0, 0),
    chest=(8, 0, 0),
    neck=(-6, 0, 0),
    head=(10, 0, 0),
    shift=(0, -0.16, -0.24),
    feet=dict(FL=(0, 0, 0.05), FR=(0, 0, 0.05), HL=(0, 0, 0), HR=(0, 0, 0)),
    tail=[(-6, 4)] * 5,
)
HOUND_BLOW = hound_stance(
    rump=(-12, 0, 0),
    chest=(-6, 0, 0),
    neck=(16, 0, 0),
    head=(2, 0, 8),
    shift=(0, 0.02, 0.24),
    feet=dict(FL=(0.04, 0.40, 0.42), FR=(-0.04, 0.26, 0.34), HL=(0, 0.02, 0.02), HR=(0, 0, 0)),
    tail=[(6, -6)] * 5,
)

RIGS[44] = dict(
    name="Hellhound",
    sha256="4cea159dfeffaedb56c26910cf9a0da81838750eca0957ba1bfb0137d4f4a9b4",
    joints=quadruped(HOUND, dict(rump=0.38, chest=0.42, neck=0.34, head=0.28, tail=0.08, leg=(0.18, 0.11, 0.12))),
    limits={
        **{f"Tail{i}": lambda p: (p[:, 2] < -0.82) & (p[:, 1] > 0.52) & (p[:, 0] > -0.12) for i in range(5)},
        **{n: lambda p: (p[:, 1] > 0.80) & (p[:, 2] > -0.90) for n in ("Rump", "Chest", "Neck", "Head")},
        **{
            j + n: lambda p, s=1 if n[1] == "L" else -1, c=-0.23 if n[0] == "F" else -0.05: (p[:, 1] < 1.12) & (s * (p[:, 0] - c) > 0.03) & ((p[:, 2] > -0.97) | (p[:, 0] < 0))
            for j in ("Hip.", "Knee.", "Foot.")
            for n in ("FL", "FR", "HL", "HR")
        },
    },
    grade=lambda c: c * np.where(c[..., :1] > 1.3 * c[..., 2:], 1.0, (0.74, 1.0, 1.34)),
    glow=ember,
    walk=hound_walk,
    strike=quadruped_strike(HOUND, HOUND_READY, HOUND_BLOW),
    span=0.60,
    frame=62,
    offset=(0.16, 0, -0.30),
)
RIGS[44] = add_jaw(
    RIGS[44], "Head", (-0.16, 1.36, 1.46), (-0.13, 1.22, 1.68),
    line=[(1.44, 1.38), (1.58, 1.37), (1.68, 1.33), (1.76, 1.32)],
    inside=lambda p: p[:, 1] > 1.10,
    walk=lambda t: -6 + 6 * wave(4 * t), strike=(-16, 10),
)


# Ant Man: Tripo text-to-model. The right hand and the club are one stiff joint.
ANT = {
    "crown": (0.03, 1.72, 0.05),
    "pelvis": (0.03, 0.95, -0.19),
    "waist": (0.03, 1.10, -0.18),
    "chest": (0.03, 1.28, -0.17),
    "neck": (0.03, 1.52, -0.12),
    "shoulder.L": (0.25, 1.45, -0.24),
    "elbow.L": (0.34, 1.20, -0.26),
    "wrist.L": (0.47, 0.98, -0.20),
    "palm.L": (0.50, 0.86, -0.12),
    "tips.L": (0.47, 0.65, -0.05),
    "shoulder.R": (-0.18, 1.45, -0.24),
    "elbow.R": (-0.26, 1.14, -0.24),
    "wrist.R": (-0.36, 1.02, 0.06),
    "palm.R": (-0.44, 1.38, 0.27),
    "tips.R": (-0.50, 1.75, 0.38),
    "hip.L": (0.15, 0.94, -0.17),
    "hip.R": (-0.12, 0.94, -0.17),
    "knee.L": (0.26, 0.60, -0.06),
    "knee.R": (-0.19, 0.60, -0.14),
    "ankle.L": (0.32, 0.22, -0.17),
    "ankle.R": (-0.21, 0.26, -0.33),
    "toe.L": (0.40, 0.04, 0.10),
    "toe.R": (-0.31, 0.04, -0.10),
}


def ant_walk(t):
    """Quick jerky steps, the head ticking from side to side and the club at the ready."""
    left, right = gait(2 * t, 0.13, 0.10)
    s, c = np.sin(4 * np.pi * t), np.cos(4 * np.pi * t)
    d = np.cos(8 * np.pi * t)
    return biped_pose(
        ANT,
        stance(
            drop=0.04 + 0.015 * d,
            shift=(-0.02 * c, 0),
            hips=(3, 7 * s, -3 * c),
            chest=(5 + 2 * d, -10 * s, 4 * c),
            head=(-3 + 3 * d, 10 * wave(t) + 4 * wave(3 * t), 5 * wave(t + 0.2)),
            left_arm=((0.40, -0.88, 0.05 - 0.25 * s), (0.35, -0.70, 0.55 - 0.2 * s), (0.0, -0.72, 0.70)),
            right_arm=((-0.35, -0.90, 0.0 + 0.15 * s), (-0.30, -0.25, 0.92), (-0.18, 0.88 + 0.05 * d, 0.42)),
            curl=(6, 0),
            left_foot=left[0],
            right_foot=np.add(right[0], (0, 0, 0.10)),
            toes=(0.6 * left[1], 0.6 * right[1]),
            splay=(0, 0),
        ),
    )


ANT_READY = stance(
    drop=0.06, hips=(-4, -12, 0), chest=(-10, -20, -4), head=(8, 26, 0), curl=(6, 0), splay=(0, 0),
    left_arm=((0.70, -0.45, 0.55), (0.1, 0.10, 1), (-0.2, 0.0, 1)),
    right_arm=((-0.80, 0.45, 0.0), (-0.15, 0.95, 0.20), (0.05, 0.70, -0.70)),
    left_foot=(0, 0, 0.12), right_foot=(0, 0, 0.0), toes=(0, 8),
)
ANT_BLOW = stance(
    drop=0.12, shift=(0, 0.14), hips=(12, 10, 0), chest=(22, 20, 4), head=(-20, -14, 0), curl=(6, 0), splay=(0, 0),
    left_arm=((0.70, -0.65, -0.30), (0.40, -0.65, 0.60), (0.0, -0.6, 0.8)),
    right_arm=((-0.20, -0.25, 1.0), (0.10, -0.40, 1.0), (0.12, -0.35, 1.0)),
    left_foot=(0, 0, 0.26), right_foot=(0, 0, -0.04), toes=(0, 22),
)

RIGS[56] = dict(
    name="Ant Man",
    sha256="90ed6ec56196e6013716da481335cb77aec85247e6065c1486f87ef6f4e06915",
    joints=biped(ANT, dict(pelvis=0.18, spine=0.18, chest=0.21, head=0.18, upper=0.11, fore=0.09, hand=0.13, thigh=0.13, shin=0.11, foot=0.12)),
    limits={
        **side_limits(0.03, ([0.56, 0.58, 0.8, 0.95, 1.05, 1.2, 1.35, 1.5], [5, 0.33, 0.33, 0.29, 0.22, 0.18, 0.18, 0.20]), 1.0, 0.72, 1.56,
                      lambda p: (p[:, 0] < -0.27) & (p[:, 2] > 0.03) & (p[:, 1] > 0.70)),
        "Fingers.R": nowhere,
    },
    walk=ant_walk,
    strike=lambda u: biped_pose(ANT, between_two(ANT_READY, ANT_BLOW)(u)),
    span=80 / 63 / 1.8,
    frame=63,
)


# Muncher: Tripo text-to-model. It swims through the air, a mouth at the end of every limb.
MUNCHER_TAIL = [
    (0.05, 1.42, -0.22),
    (0.05, 1.14, -0.58),
    (-0.18, 0.90, -0.68),
    (-0.38, 0.70, -0.62),
    (-0.15, 0.52, -0.56),
    (0.18, 0.47, -0.56),
    (0.32, 0.28, -0.65),
    (0.22, 0.05, -0.70),
]
MUNCHER_ARMS = {
    ".L": ((0.20, 1.50, 0.20), (0.48, 1.42, 0.22), (0.66, 1.26, 0.28), (0.65, 0.98, 0.44)),
    ".R": ((-0.20, 1.52, 0.18), (-0.48, 1.54, 0.17), (-0.67, 1.32, 0.20), (-0.64, 1.00, 0.38)),
}


def muncher_pose(t, body=(0, 0, 0), head=(0, 0, 0), arms=(0, 0), lift=0.0, tail=0.0, shift=(0, 0, 0)):
    """arms swings both arms forward and inward, in degrees. lift raises them. tail tucks the tail forward."""
    pose = {"shift": {"Body": tuple(shift)}, "Body": attitude(*body), "Head": attitude(*head)}
    for side, s in ((".L", 1), (".R", -1)):
        snake = [8 * wave(2 * t - 0.12 * i + 0.25 * s) for i in range(3)]
        pose["Arm" + side] = turn((0, 1, 0), -s * (float(arms[0]) + snake[0])) @ turn((0, 0, 1), s * (float(lift) + snake[1]))
        pose["Fore" + side] = pitch(-0.5 * float(arms[1]) + snake[1])
        pose["Maw" + side] = pitch(-0.5 * float(arms[1]) + snake[2])
    for i in range(7):
        pose[f"Tail{i}"] = attitude(-float(tail) / 7 + 5 * wave(2 * t - 0.12 * i), 6 * wave(t - 0.1 * i), 9 * wave(t - 0.13 * i))
    return pose


def muncher_walk(t):
    return muncher_pose(
        t,
        body=(4 * wave(2 * t), 6 * wave(t), 6 * wave(t + 0.25)),
        head=(6 * wave(2 * t + 0.2), 10 * wave(t - 0.1), 5 * wave(t)),
        shift=(0.05 * wave(t), 0.05 * wave(2 * t), 0),
    )


def muncher_limits():
    out = lambda p: np.abs(p[:, 0])
    arm = lambda p: (p[:, 2] > -0.02) & (out(p) > np.where(p[:, 2] > 0.36, 0.40, 0.24))
    keep = {
        "Body": lambda p: (p[:, 1] > 0.95) & (p[:, 2] > -0.6) & (out(p) < 0.34),
        "Head": lambda p: (p[:, 2] > 0.18) & ~((out(p) > 0.30) & (p[:, 2] < 0.36)) & (out(p) < 0.40),
    }
    keep.update({f"Tail{i}": lambda p: p[:, 2] < -0.15 for i in range(7)})
    for side, s in ((".L", 1), (".R", -1)):
        for n in ("Arm", "Fore", "Maw"):
            keep[n + side] = lambda p, s=s: arm(p) & (s * p[:, 0] > 0)
    return keep


def muncher_joints():
    joints = [
        ("Body", None, (0.02, 1.46, -0.15), (0, 1.52, 0.30), 0.30, 1, 1),
        ("Head", "Body", (0, 1.52, 0.32), (-0.03, 1.44, 0.85), 0.28, 1, 1),
    ] + chain("Tail", "Body", MUNCHER_TAIL, [0.26, 0.20, 0.17, 0.15, 0.13, 0.11, 0.12])
    for side, (a, b, c, d) in MUNCHER_ARMS.items():
        joints.append(("Arm" + side, "Body", a, b, 0.15, 1, 1))
        joints.append(("Fore" + side, "Arm" + side, b, c, 0.15, 1, 1))
        joints.append(("Maw" + side, "Fore" + side, c, d, 0.14, 1, 1))
    return joints


RIGS[57] = dict(
    name="Muncher",
    sha256="472e0519f2b12f413bb5e14057e7938aa70a29ed29a92ccdb0d5d9e81a87f26a",
    joints=muncher_joints(),
    limits=muncher_limits(),
    grip=6.0,
    relax=3,
    walk=muncher_walk,
    strike=lambda u: muncher_pose(
        0.1,
        **between_two(
            dict(body=(-22, 0, 0), head=(-16, 0, 0), arms=(-26, -20), lift=-10, tail=-20, shift=(0, 0.02, -0.18)),
            dict(body=(-4, 0, 0), head=(4, 0, 0), arms=(10, 45), lift=42, tail=30, shift=(0, 0, 0.18)),
        )(u),
    ),
    span=52 / 46 / 1.8,
    frame=46,
    planted=False,
)


# Viper Demon: Tripo text-to-model. The trunk rises from a coil and the tail carries a spiked ball.
VIPER_TRUNK = [(0.05, 0.22, 0.24), (0.0, 0.50, 0.28), (-0.04, 0.80, 0.25), (0.0, 1.08, 0.18), (0.0, 1.52, 0.15)]
VIPER_TAIL = [(0.40, 0.16, -0.25), (0.50, 0.36, -0.30), (0.48, 0.58, -0.32), (0.50, 0.85, -0.36)]


def viper_pose(t, trunk=0.0, sway=0.0, head=(0, 0, 0), left=None, right=None, tail=(0, 0), surge=0.0):
    """trunk tips the four links forward and sway turns them. Arms are directions."""
    pose = {"shift": {"Coil": (0, 0, 0)}, "Coil": attitude(0, 3 * wave(t), 0), "Head": attitude(*head)}
    share = (0.15, 0.25, 0.30, 0.30)
    for i in range(4):
        lag = t - 0.09 * i
        pose[f"Trunk{i}"] = attitude(share[i] * float(trunk) + surge * (18, 6, -8, -10)[i], 4 * sway * wave(lag), 8 * sway * wave(lag + 0.25))
    for side, arm in ((".L", left), (".R", right)):
        for n, along in zip(("Shoulder", "Elbow", "Hand"), arm):
            pose[n + side] = tuple(along)
    for i in range(3):
        pose[f"Tail{i}"] = pitch(float(tail[0]) / 3) @ turn((0, 0, 1), float(tail[1]) / 3 + 9 * wave(t - 0.12 * i))
    return pose


def viper_walk(t):
    """The trunk weaves like a snake before a charmer."""
    s = wave(t)
    return viper_pose(
        t,
        trunk=4 + 3 * wave(2 * t),
        sway=0.6,
        head=(4 * wave(2 * t), 9 * wave(t - 0.3), -5 * wave(t - 0.1)),
        left=((0.72, -0.66, 0.15 + 0.2 * s), (0.62, -0.45, 0.62 + 0.1 * s), (0.35, -0.55, 0.70)),
        right=((-0.72, -0.66, 0.15 - 0.2 * s), (-0.62, -0.45, 0.62 - 0.1 * s), (-0.35, -0.55, 0.70)),
    )


VIPER_READY = dict(
    trunk=-22, sway=0, head=(16, 0, 0), tail=(-20, 10), surge=-0.6,
    left=((0.80, 0.45, 0.05), (0.40, 0.88, 0.25), (0.0, 0.75, 0.65)),
    right=((-0.80, 0.45, 0.05), (-0.40, 0.88, 0.25), (0.0, 0.75, 0.65)),
)
VIPER_BLOW = dict(
    trunk=34, sway=0, head=(-24, 0, 0), tail=(35, -10), surge=0.6,
    left=((0.55, -0.20, 0.80), (-0.05, -0.30, 1.0), (-0.35, -0.55, 0.80)),
    right=((-0.55, -0.30, 0.75), (0.05, -0.45, 0.95), (0.35, -0.60, 0.75)),
)


def viper_strike(u):
    flat = lambda d: {**{k: v for k, v in d.items() if k not in ("left", "right")}, **{s + str(i): d[s][i] for s in ("left", "right") for i in range(3)}}
    s = between_two(flat(VIPER_READY), flat(VIPER_BLOW))(u)
    arms = {side: [s.pop(side + str(i)) for i in range(3)] for side in ("left", "right")}
    return viper_pose(0.1, **s, **arms)


def viper_limits():
    out = lambda p: np.abs(p[:, 0])
    arm = lambda p: (p[:, 1] > 0.86) & (p[:, 1] < 1.54) & (out(p) > np.interp(p[:, 1], [0.9, 1.1, 1.25, 1.4, 1.5], [0.40, 0.34, 0.30, 0.26, 0.30]))
    tail = lambda p: (p[:, 0] > 0.33) & (p[:, 2] < -0.10) & (p[:, 1] < 0.95)
    keep = {"Coil": lambda p: (p[:, 1] < 0.36) & ~(tail(p) & (p[:, 1] > 0.3)), "Head": lambda p: (p[:, 1] > 1.44) & (out(p) < 0.29)}
    keep.update({f"Trunk{i}": lambda p: (p[:, 2] > -0.10) & (p[:, 1] > 0.17) & (~arm(p) | (out(p) < 0.34)) & (out(p) < 0.42) for i in range(4)})
    keep.update({f"Tail{i}": tail for i in range(3)})
    for side, s in ((".L", 1), (".R", -1)):
        for n in ("Shoulder", "Elbow", "Hand"):
            keep[n + side] = lambda p, s=s: arm(p) & (s * p[:, 0] > 0)
    return keep


def viper_joints():
    joints = [("Coil", None, (-0.25, 0.12, -0.15), (0.25, 0.12, -0.10), 0.40, 1, 1)]
    joints += chain("Trunk", "Coil", VIPER_TRUNK, [0.24, 0.24, 0.23, 0.30])
    joints.append(("Head", "Trunk3", (0, 1.54, 0.18), (0, 1.68, 0.32), 0.20, 1, 1))
    joints += chain("Tail", "Coil", VIPER_TAIL, [0.12, 0.09, 0.13])
    for side, s in ((".L", 1), (".R", -1)):
        at = lambda x, y, z, s=s: (s * x, y, z)
        joints += [
            ("Shoulder" + side, "Trunk3", at(0.30, 1.42, 0.08), at(0.46, 1.23, 0.10), 0.15, 1, 1),
            ("Elbow" + side, "Shoulder" + side, at(0.46, 1.23, 0.10), at(0.62, 1.10, 0.22), 0.11, 1, 1),
            ("Hand" + side, "Elbow" + side, at(0.62, 1.10, 0.22), at(0.74, 0.98, 0.36), 0.13, 1, 1),
        ]
    return joints


RIGS[62] = dict(
    name="Viper Demon",
    sha256="222e502b3c7304d2a9b0022e197d4dde68549f3f6a60bae3dd7b90d69ded05da",
    joints=viper_joints(),
    limits=viper_limits(),
    relax=3,
    walk=viper_walk,
    strike=viper_strike,
    span=87 / 64 / 1.8,
    frame=64,
)
RIGS[62] = add_jaw(
    RIGS[62], "Head", (0, 1.55, 0.27), (0, 1.48, 0.38),
    line=[(0.26, 1.56), (0.34, 1.555), (0.37, 1.515), (0.46, 1.505)],
    inside=lambda p: (p[:, 1] > 1.44) & (np.abs(p[:, 0] + 0.02) < 0.09),
    walk=lambda t: -10 + 4 * wave(2 * t), strike=(-12, 14), reach=0.2,
)
