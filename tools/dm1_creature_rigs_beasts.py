"""Rigs for four-legged, crawling and flying creatures. See dm1_creature_rigs.py."""

import numpy as np

from dm1_creature_poses import add_jaw, attitude, between_two, chain, heading, leg, pitch, step
from dm1_joints import turn

RIGS = {}
wave = lambda turns: float(np.sin(2 * np.pi * turns))


def quadruped(m, reach):
    """Joints of a four-legged creature. Rump is the root. Legs are FL, FR, HL and HR."""
    joints = [
        ("Rump", None, m["rump"], m["middle"], reach["rump"], 1, 1),
        ("Chest", "Rump", m["middle"], m["neck"], reach["chest"], 1, 1),
        ("Neck", "Chest", m["neck"], m["head"], reach["neck"], 1, 1),
        ("Head", "Neck", m["head"], m["nose"], reach["head"], 1, 1),
    ]
    joints += chain("Tail", "Rump", m["tail"], reach["tail"])
    for n in ("FL", "FR", "HL", "HR"):
        joints += leg(n, "Chest" if n[0] == "F" else "Rump", m[n], reach["leg"])
    return joints


def quadruped_pose(m, rump=(0, 0, 0), chest=(0, 0, 0), neck=(0, 0, 0), head=(0, 0, 0), shift=(0, 0, 0), feet=None, tail=()):
    """Angles are tip, yaw and roll. tail holds a tip and yaw for each link."""
    pose = {"shift": {"Rump": tuple(shift)}, "legs": {}}
    pose.update(Rump=attitude(*rump), Chest=attitude(*chest), Neck=attitude(*neck), Head=attitude(*head))
    for i, (tip, yaw) in enumerate(tail):
        pose[f"Tail{i}"] = turn((0, 1, 0), yaw) @ pitch(tip)
    for n in ("FL", "FR", "HL", "HR"):
        out = 1 if n[1] == "L" else -1
        move = np.asarray((feet or {}).get(n, (0, 0, 0)), float)
        pole = (0.5 * out, 0, -1) if n[0] == "F" else (0.3 * out, 0, 1)
        pose["legs"]["Hip." + n] = (tuple(m[n][2] + move), pole, pitch(140 * float(move[1])))
    return pose


def amble(t, stride, lift, strides=2):
    """Four-beat walk: each hind foot is followed by the front foot of its side."""
    beat = dict(HL=0.0, FL=0.25, HR=0.5, FR=0.75)
    return {n: step(strides * t - b, stride, lift) for n, b in beat.items()}


# Pain Rat: Tripo text-to-model, the second one. The sculpt looks to its left, so the poses
# turn neck and head back (RAT_LOOK).
RAT = dict(
    rump=(0, 0.75, -0.40),
    middle=(0, 0.80, 0.15),
    neck=(0.01, 0.78, 0.72),
    head=(0.06, 0.78, 0.95),
    nose=(0.27, 0.62, 1.38),
    tail=[
        (0.02, 0.84, -0.48),
        (0.10, 0.82, -0.80),
        (0.20, 0.90, -1.06),
        (0.30, 1.08, -1.28),
        (0.31, 1.40, -1.40),
        (0.20, 1.66, -1.32),
        (-0.05, 1.79, -1.20),
        (-0.25, 1.74, -1.07),
    ],
    FL=((0.27, 0.70, 0.60), (0.32, 0.42, 0.60), (0.31, 0.12, 0.78), (0.35, 0.04, 0.96)),
    FR=((-0.24, 0.70, 0.66), (-0.27, 0.42, 0.72), (-0.25, 0.12, 0.90), (-0.27, 0.04, 1.10)),
    HL=((0.36, 0.72, -0.16), (0.42, 0.42, 0.08), (0.42, 0.24, -0.28), (0.50, 0.04, -0.06)),
    HR=((-0.36, 0.72, -0.16), (-0.42, 0.42, 0.08), (-0.42, 0.24, -0.28), (-0.50, 0.04, -0.06)),
)
RAT_LOOK = (-9, -15)


def rat_walk(t):
    """A low scurry, nose testing the air and tail snaking behind."""
    return quadruped_pose(
        RAT,
        rump=(2 * wave(4 * t), 5 * wave(2 * t), 0),
        chest=(3 * wave(4 * t + 0.2), -7 * wave(2 * t), 0),
        neck=(6 * wave(t), RAT_LOOK[0] + 6 * wave(t + 0.2), 0),
        head=(5 * wave(3 * t), RAT_LOOK[1] + 5 * wave(t + 0.3), 4 * wave(2 * t)),
        shift=(0, -0.03 + 0.015 * wave(4 * t), 0),
        feet=amble(t, 0.17, 0.12),
        tail=[(3 * wave(t - 0.1 * i), 9 * wave(t - 0.13 * i)) for i in range(7)],
    )


RAT_READY = dict(
    rump=(-6, 0, 0),
    chest=(-22, 6, 0),
    neck=(-12, RAT_LOOK[0] - 4, 0),
    head=(24, RAT_LOOK[1], 0),
    shift=(0, -0.10, -0.16),
    feet=dict(FL=(0, 0.42, 0.06), FR=(0, 0.02, 0.10), HL=(0, 0, 0.05), HR=(0, 0, -0.10)),
    tail=[(-8, 5)] * 7,
)
RAT_BLOW = dict(
    rump=(8, 0, 0),
    chest=(6, -6, 0),
    neck=(-20, RAT_LOOK[0], 0),
    head=(-24, RAT_LOOK[1], 12),
    shift=(0, 0.02, 0.32),
    feet=dict(FL=(0, 0.04, 0.26), FR=(0, 0.0, 0.24), HL=(0, 0.05, 0.12), HR=(0, 0.03, 0.0)),
    tail=[(8, -8)] * 7,
)


def quadruped_strike(m, ready, blow):
    """Blend two sets of quadruped_pose arguments."""
    legs = ("FL", "FR", "HL", "HR")
    flat = lambda d: {**{k: v for k, v in d.items() if k != "feet"}, **{n: d["feet"][n] for n in legs}}
    ease = between_two(flat(ready), flat(blow))

    def pose(u):
        s = ease(u)
        feet = {n: s.pop(n) for n in legs}
        return quadruped_pose(m, feet=feet, **s)

    return pose


RIGS[4] = dict(
    name="Pain Rat",
    grade=lambda colour: 0.86 * colour ** 1.08,
    sha256="db8a3f94b2e21bfcfc86f687282124fc64dfc9163e56598ba766150d8f210acb",
    joints=quadruped(RAT, dict(rump=0.38, chest=0.38, neck=0.26, head=0.20, tail=0.10, leg=(0.18, 0.11, 0.10))),
    limits={
        **{f"Tail{i}": lambda p: p[:, 2] < -0.46 for i in range(7)},
        **{n: lambda p: (p[:, 1] > 0.30) & (p[:, 2] > -0.75) for n in ("Rump", "Chest")},
        **{n: lambda p: (p[:, 1] > 0.36) & (p[:, 2] > 0.55) for n in ("Neck", "Head")},
        **{j + n: lambda p, s=(1 if n[1] == "L" else -1): (p[:, 1] < 0.74) & (s * p[:, 0] > 0.10) & (p[:, 2] < 1.15) & ((p[:, 1] < 0.36) | (p[:, 2] < 0.80)) for j in ("Hip.", "Knee.", "Foot.") for n in ("FL", "FR", "HL", "HR")},
    },
    grip=7.0,
    walk=rat_walk,
    strike=quadruped_strike(RAT, RAT_READY, RAT_BLOW),
    span=0.56,
    frame=64,
    offset=(0, 0, -0.35),
)
RIGS[4] = add_jaw(
    RIGS[4], "Head", (0.10, 0.56, 1.03), (0.20, 0.42, 1.22),
    line=[(1.00, 0.54), (1.10, 0.545), (1.20, 0.50), (1.30, 0.46), (1.31, 0.30)],
    inside=lambda p: (p[:, 1] > 0.33) & (p[:, 0] > 0.03) & (p[:, 0] < 0.33),
    walk=lambda t: -12 + 6 * max(0.0, wave(4 * t)), strike=(-10, 16), yaw=25,
)


# Red Dragon: Tripo text-to-model, the second one. The sculpt stands in mid-stride and looks to its
# left, so the poses set the hind feet side by side (DRAGON_STAND) and turn the head back.
DRAGON = dict(
    rump=(-0.25, 1.15, -0.35),
    middle=(-0.28, 1.15, 0.35),
    neck=(-0.24, 1.25, 1.05),
    head=(-0.14, 1.20, 1.42),
    nose=(0.12, 1.05, 2.15),
    tail=[
        (-0.20, 1.25, -0.50),
        (-0.09, 1.15, -0.88),
        (0.34, 1.08, -1.25),
        (0.85, 1.20, -1.60),
        (1.00, 1.41, -1.86),
        (0.82, 1.60, -2.10),
        (0.50, 1.78, -2.15),
    ],
    FL=((0.10, 1.05, 0.95), (0.28, 0.68, 0.78), (0.34, 0.28, 1.05), (0.42, 0.05, 1.25)),
    FR=((-0.58, 1.05, 0.95), (-0.74, 0.68, 0.80), (-0.72, 0.28, 1.05), (-0.74, 0.05, 1.25)),
    HL=((0.15, 1.05, -0.15), (0.38, 0.62, -0.02), (0.52, 0.28, -0.40), (0.60, 0.05, -0.18)),
    HR=((-0.62, 1.05, -0.35), (-0.78, 0.62, -0.35), (-0.84, 0.28, -0.72), (-0.88, 0.05, -0.50)),
)
DRAGON_STAND = dict(FL=0.0, FR=0.0, HL=-0.12, HR=0.16)


def dragon_stance(neck, head, feet, **rest):
    return rest | dict(
        neck=(neck[0], neck[1] - 6, neck[2]),
        head=(head[0], head[1] - 13, head[2]),
        feet={n: tuple(np.add(feet[n], (0, 0, z))) for n, z in DRAGON_STAND.items()},
    )


def dragon_walk(t):
    """A heavy stalk, one stride in a loop. Head low and swinging, tail curled around the body."""
    return quadruped_pose(DRAGON, **dragon_stance(
        rump=(1.5 * wave(2 * t), 5 * wave(t), 2 * wave(t + 0.25)),
        chest=(-3 + 2 * wave(2 * t + 0.2), -7 * wave(t), -2 * wave(t + 0.25)),
        neck=(3 + 4 * wave(t + 0.1), 9 * wave(t + 0.35), 0),
        head=(4 * wave(2 * t), 8 * wave(t + 0.45), 0),
        shift=(0, -0.05 + 0.02 * wave(2 * t), 0),
        feet=amble(t, 0.22, 0.15, 1),
        tail=[(1.5 * wave(t - 0.1 * i), 4 + 8 * wave(t - 0.12 * i)) for i in range(6)],
    ))


DRAGON_READY = dragon_stance(
    rump=(-8, 0, 0),
    chest=(-15, 6, 0),
    neck=(-14, 6, 0),
    head=(24, 0, 0),
    shift=(0, -0.04, -0.20),
    feet=dict(FL=(0.05, 0.10, 0.05), FR=(0, 0, 0), HL=(0, 0, 0.05), HR=(0, 0, -0.08)),
    tail=[(-3, 4)] * 6,
)
DRAGON_BLOW = dragon_stance(
    rump=(5, 0, 0),
    chest=(4, -4, 0),
    neck=(-2, -4, 0),
    head=(-12, 0, 6),
    shift=(0, -0.06, 0.24),
    feet=dict(FL=(0.05, 0.0, 0.30), FR=(0, 0, 0.05), HL=(0, 0, 0.05), HR=(0, 0.04, 0.05)),
    tail=[(2, 10)] * 6,
)


def dragon_limits():
    out = lambda p: np.abs(p[:, 0] + 0.24)
    keep = {f"Tail{i}": lambda p: p[:, 2] < -0.35 for i in range(6)}
    keep.update({n: lambda p: p[:, 1] > 0.50 for n in ("Rump", "Chest", "Neck", "Head")})
    for n in ("FL", "FR", "HL", "HR"):
        side = 1 if n[1] == "L" else -1
        zone = (lambda p: (p[:, 2] > 0.35) & (p[:, 2] < 1.5)) if n[0] == "F" else (lambda p: p[:, 2] < 0.40)
        leg = lambda p, side=side, zone=zone: zone(p) & (p[:, 1] < 1.1) & (side * (p[:, 0] + 0.24) > 0.15)
        keep.update({j + n: leg for j in ("Hip.", "Knee.", "Foot.")})
    return keep


RIGS[24] = dict(
    name="Red Dragon",
    sha256="b24fa320f0200f4ce557c6cce8c88915252cb94734f3755849efffa682fb3989",
    joints=quadruped(DRAGON, dict(rump=0.55, chest=0.58, neck=0.42, head=0.26, tail=0.24, leg=(0.24, 0.18, 0.16))),
    limits=dragon_limits(),
    grade=lambda c: 0.82 * (0.82 * c + 0.18 * c.mean(-1, keepdims=True)) * (1.0, 0.98, 0.85),
    rough=(0.45, 0.95),
    grip=7.0,
    walk=dragon_walk,
    strike=quadruped_strike(DRAGON, DRAGON_READY, DRAGON_BLOW),
    span=0.43,
    frame=128,
    offset=(0.24, 0, -1.2),
)
RIGS[24] = add_jaw(
    RIGS[24], "Head", (-0.14, 1.08, 1.42), (0.09, 0.68, 2.05),
    line=[(1.38, 1.12), (1.50, 1.06), (1.60, 1.01), (1.80, 0.95), (2.30, 0.90)],
    inside=lambda p: p[:, 1] > 0.55,
    walk=lambda t: -18 + 6 * wave(2 * t + 0.3), strike=(-20, 3), yaw=20,
)


# Magenta Worm: Tripo text-to-model. The front half rears up like a snake.
WORM_FRONT = [
    (0.55, 0.42, 0.30),
    (0.45, 0.42, 0.80),
    (0.20, 0.45, 1.30),
    (-0.15, 0.47, 1.75),
    (-0.40, 0.50, 2.25),
    (-0.47, 0.55, 2.70),
    (-0.47, 0.60, 3.16),
]
WORM_BACK = [
    (0.55, 0.42, 0.30),
    (0.40, 0.42, -0.30),
    (-0.10, 0.40, -0.80),
    (-0.50, 0.40, -1.30),
    (-0.50, 0.40, -1.90),
    (-0.10, 0.42, -2.40),
    (0.50, 0.50, -2.75),
    (0.83, 0.75, -3.00),
    (0.85, 1.10, -3.00),
    (0.55, 1.80, -2.75),
]


def worm_pose(t, rise, surge, sway=1.0):
    """rise holds the climb of each front link. The rear links ripple sideways."""
    pose = {"shift": {"Front0": (-0.55, 0, surge)}}
    for i in range(6):
        pose[f"Front{i}"] = heading(sway * (26 - 7 * i) * wave(2 * t + 0.11 * i), float(rise[i]))
    for i in range(6):
        x, y, z = heading(40 * wave(2 * t - 0.14 * (i + 1)), 0)
        pose[f"Back{i}"] = (-x, y, -z)
    lash = 14 * wave(t)
    for i, up in ((6, 35), (7, 80), (8, 115)):
        x, y, z = heading(lash, up)
        pose[f"Back{i}"] = (-x, y, -z)
    return pose


WORM_READY = dict(rise=(6, 38, 78, 88, 48, 2), surge=-0.35, sway=0.4)
WORM_BLOW = dict(rise=(4, 16, 36, 30, 2, -20), surge=0.10, sway=0.4)

RIGS[15] = dict(
    name="Magenta Worm",
    sha256="f86248d198b62e9d331726c61b6114fac760a66f0db968aaa3a1233ea72b2622",
    joints=chain("Front", None, WORM_FRONT, 0.45)
    + chain("Back", "Front0", WORM_BACK, [0.42] * 6 + [0.30, 0.20, 0.15]),
    grip=6.0,
    relax=8,
    walk=lambda t: worm_pose(t, (2, 8, 20, 24, 2 + 5 * wave(t), -12 + 6 * wave(t + 0.2)), 0.05 * wave(2 * t)),
    strike=lambda u: worm_pose(0.05, **between_two(WORM_READY, WORM_BLOW)(u)),
    span=0.43,
    frame=64,
    offset=(0, 0, -0.75),
)


# Couatl: Tripo text-to-model. It hovers just clear of the floor.
COUATL_FANGS = 144  # the last vertices, from edit_dm1_creature.py
COUATL_NECK = [
    (0.05, 0.12, 0.38),
    (0.09, 0.50, 0.38),
    (0.00, 0.75, 0.33),
    (-0.17, 0.95, 0.20),
    (-0.20, 1.20, 0.06),
    (-0.08, 1.36, 0.14),
    (0.10, 1.15, 0.45),
]


def couatl_pose(t, flap, neck, hover=0.10, surge=0.0):
    """flap holds the lift of the inner and outer wing in degrees, neck a tip for each link."""
    pose = {"shift": {"Coil": (0, hover, surge)}, "Coil": attitude(0, 3 * wave(t), 0)}
    for i, tip in enumerate(neck):
        pose[f"Neck{i}"] = attitude(float(tip), 3 * wave(t - 0.1 * i), 0)
    for side, out in (("L", 1), ("R", -1)):
        pose["Wing." + side] = turn((0, 0, 1), out * float(flap[0])) @ turn((0, 1, 0), out * float(flap[2]))
        pose["Tip." + side] = turn((0, 0, 1), out * float(flap[1]))
    for i in range(3):
        pose[f"Tail{i}"] = attitude(4 * wave(t - 0.1 * i), 9 * wave(t - 0.15 * i), 0)
    return pose


def couatl_walk(t):
    """Three wing beats in a loop. The outer wing lags the inner one."""
    beat = lambda lag: float(np.cos(2 * np.pi * (3 * t - lag)))
    neck = [2 * wave(t - 0.12 * i) for i in range(5)] + [4 * wave(t + 0.3)]
    return couatl_pose(t, (-8 + 24 * beat(0), 20 * beat(0.2), 4), neck, 0.12 - 0.05 * beat(0.25))


def couatl_limits():
    away = lambda p: np.abs(p[:, 0] + 0.08)
    fan = lambda p: (p[:, 0] > 0.30) & (p[:, 1] < 1.0) & ((p[:, 0] > 0.66) | (p[:, 1] < 0.45))
    wing = lambda p: (p[:, 2] < 0.02) & (p[:, 1] > 0.66) & (away(p) > 0.10) & ~fan(p)
    keep = {n + s: (lambda out: lambda p: wing(p) & (out * (p[:, 0] + 0.08) > 0))(o)
            for n in ("Wing.", "Tip.") for s, o in (("L", 1), ("R", -1))}
    keep.update({f"Tail{i}": fan for i in range(3)})
    keep["Coil"] = lambda p: p[:, 1] < 0.55
    keep.update({f"Neck{i}": lambda p: (np.abs(p[:, 0] + 0.03) < 0.33) & (p[:, 1] > 0.25) for i in range(6)})
    return keep


RIGS[13] = dict(
    name="Couatl",
    sha256="c9a0012da480d44bf8fb006d4c98015f8336682575132a7383bfe84338017446",
    joints=[("Coil", None, (-0.55, 0.22, 0.0), (0.15, 0.20, 0.10), 0.34, 1, 1)]
    + chain("Neck", "Coil", COUATL_NECK, [0.20, 0.20, 0.17, 0.16, 0.15, 0.14])
    + chain("Tail", "Coil", [(0.35, 0.15, 0.0), (0.75, 0.17, -0.20), (1.0, 0.38, -0.30), (0.85, 0.95, -0.43)], 0.16)
    + [
        ("Wing.L", "Neck3", (0.02, 1.05, -0.10), (0.42, 1.45, -0.25), 0.22, 1, 1),
        ("Tip.L", "Wing.L", (0.42, 1.45, -0.25), (0.98, 1.65, -0.38), 0.26, 1, 1),
        ("Wing.R", "Neck3", (-0.18, 1.05, -0.10), (-0.52, 1.45, -0.25), 0.22, 1, 1),
        ("Tip.R", "Wing.R", (-0.52, 1.45, -0.25), (-1.02, 1.65, -0.40), 0.26, 1, 1),
    ],
    limits=couatl_limits(),
    walk=couatl_walk,
    strike=lambda u: couatl_pose(
        0.1,
        **between_two(
            dict(flap=(26, 24, 0), neck=(-16, -12, -8, 0, 8, 22), hover=0.12, surge=-0.10),
            dict(flap=(-22, -30, 28), neck=(22, 16, 10, 4, -12, -44), hover=0.10, surge=0.12),
        )(u),
    ),
    span=0.62,
    frame=64,
    planted=False,
)
RIGS[13] = add_jaw(
    RIGS[13], "Neck5", (-0.05, 1.28, 0.19), (0.13, 1.16, 0.41),
    line=[(0.19, 1.28), (0.30, 1.245), (0.36, 1.215), (0.40, 1.19), (0.42, 1.19)],
    inside=lambda p: (p[:, 1] > 1.02) & (p[:, 0] > -0.10) & (p[:, 0] < 0.30) & (np.arange(len(p)) < len(p) - COUATL_FANGS),
    walk=lambda t: 3 + 6 * wave(2 * t), strike=(0, 38), yaw=38,
)


# Ruster: Tripo text-to-model, the second one. Short legs under an iron shell. The tail curls over
# the back and ends in a three-pronged fork.
RUSTER = dict(
    rump=(0, 0.78, -0.75),
    middle=(0, 0.80, 0.0),
    neck=(0, 0.62, 0.62),
    head=(0, 0.52, 0.82),
    nose=(0, 0.36, 1.20),
    tail=[
        (-0.08, 1.02, -0.86),
        (-0.28, 1.10, -1.05),
        (-0.46, 1.28, -1.12),
        (-0.47, 1.52, -1.08),
        (-0.32, 1.72, -0.95),
        (-0.08, 1.77, -0.78),
        (0.42, 1.62, -0.50),
    ],
    FL=((0.52, 0.58, 0.25), (0.62, 0.42, 0.22), (0.72, 0.14, 0.30), (0.76, 0.04, 0.46)),
    FR=((-0.52, 0.58, 0.25), (-0.62, 0.42, 0.22), (-0.72, 0.14, 0.30), (-0.76, 0.04, 0.46)),
    HL=((0.36, 0.56, -0.80), (0.42, 0.40, -0.92), (0.41, 0.14, -1.05), (0.40, 0.04, -0.92)),
    HR=((-0.36, 0.56, -0.80), (-0.42, 0.40, -0.92), (-0.41, 0.14, -1.05), (-0.40, 0.04, -0.92)),
)


def feelers(pose, lean, spread):
    """Swing the two antennae forward and apart."""
    pose["Feeler.L"] = pitch(lean[0]) @ turn((0, 0, 1), -spread)
    pose["Feeler.R"] = pitch(lean[1]) @ turn((0, 0, 1), spread)
    return pose


def ruster_walk(t):
    """A trundling walk. The antennae test the way ahead."""
    pose = quadruped_pose(
        RUSTER,
        rump=(1.5 * wave(4 * t), 4 * wave(2 * t), 2.5 * wave(2 * t + 0.25)),
        chest=(0, -5 * wave(2 * t), 0),
        neck=(5 * wave(t), 7 * wave(t + 0.2), 0),
        head=(5 * wave(2 * t), 6 * wave(t + 0.3), 0),
        shift=(0, 0.01 * wave(4 * t), 0),
        feet=amble(t, 0.10, 0.09),
        tail=[(2 * wave(t - 0.1 * i), 7 * wave(t - 0.12 * i)) for i in range(6)],
    )
    return feelers(pose, (12 * wave(2 * t), 12 * wave(2 * t + 0.4)), 6 * wave(t))


def ruster_strike(u):
    s = quadruped_strike(
        RUSTER,
        dict(
            rump=(-5, 0, 0), chest=(-8, 0, 0), neck=(-10, 0, 0), head=(-6, 0, 0), shift=(0, 0.02, -0.12),
            feet=dict(FL=(0, 0.05, 0.02), FR=(0, 0, 0), HL=(0, 0, 0), HR=(0, 0, 0)), tail=[(-4, 0)] * 6,
        ),
        dict(
            rump=(-6, 0, 0), chest=(-6, 0, 0), neck=(-8, 0, 0), head=(-4, 0, 0), shift=(0, 0.05, 0.16),
            feet=dict(FL=(0, 0, 0.16), FR=(0, 0, 0.12), HL=(0, 0, 0.06), HR=(0, 0, 0.0)), tail=[(6, 0)] * 6,
        ),
    )(u)
    v = float(between_two(dict(a=-15), dict(a=48))(u)["a"])
    return feelers(s, (v, v), 4)


def ruster_limits():
    out = lambda p: np.abs(p[:, 0])
    feeler = lambda p: (out(p) > np.interp(p[:, 1], [0.5, 0.6, 0.7, 0.8, 1.0], [0.215, 0.28, 0.36, 0.41, 0.44])) & (
        (p[:, 2] > 0.70) & (p[:, 2] < 0.95) & (p[:, 1] > 0.5) | (p[:, 2] > 0.5) & (p[:, 1] > 1.02)
    )
    tail = lambda p: (p[:, 2] < -0.88) & (p[:, 1] > 0.95) | (p[:, 1] > 1.38) & (p[:, 2] < 0)
    fore = lambda p: (p[:, 1] < 0.62) & (p[:, 2] > -0.2) & (p[:, 2] < 0.7) & (out(p) > np.interp(p[:, 1], [0.26, 0.3, 0.5], [0.3, 0.44, 0.48]))
    hind = lambda p: (p[:, 1] < 0.58) & (p[:, 2] < -0.55) & (out(p) > 0.18)
    keep = {j + n: f for j in ("Hip.", "Knee.", "Foot.") for n, f in (("FL", fore), ("FR", fore), ("HL", hind), ("HR", hind))}
    keep.update({f"Tail{i}": tail for i in range(6)})
    keep.update({n: lambda p: ~feeler(p) & (p[:, 1] < 1.45) & (p[:, 1] > 0.25) for n in ("Rump", "Chest", "Neck", "Head")})
    keep["Feeler.L"] = lambda p: feeler(p) & (p[:, 0] > 0)
    keep["Feeler.R"] = lambda p: feeler(p) & (p[:, 0] < 0)
    return keep


RIGS[5] = dict(
    name="Ruster",
    sha256="e23d3a4066df39418df2358c6bca6c787877ef998b1ebd824369e893eea69db0",
    joints=quadruped(RUSTER, dict(rump=0.60, chest=0.60, neck=0.34, head=0.20, tail=0.12, leg=(0.17, 0.14, 0.13)))
    + [
        ("Feeler.L", "Head", (0.20, 0.55, 0.83), (0.90, 1.63, 0.66), 0.2, 1, 1),
        ("Feeler.R", "Head", (-0.20, 0.55, 0.83), (-0.90, 1.63, 0.66), 0.2, 1, 1),
    ],
    limits=ruster_limits(),
    grip=8.0,
    walk=ruster_walk,
    strike=ruster_strike,
    span=0.62,
    frame=48,
)
RIGS[5] = add_jaw(
    RIGS[5], "Head", (0, 0.44, 0.86), (0, 0.33, 1.16),
    line=[(0.86, 0.42), (1.00, 0.405), (1.10, 0.36), (1.22, 0.335)],
    inside=lambda p: (p[:, 1] > 0.25) & (np.abs(p[:, 0]) < 0.17),
    walk=lambda t: 3 + 4 * wave(2 * t), strike=(0, 24), reach=0.2,
)


# Oitu: Tripo text-to-model, the second one. Four stilt legs, their knees above a hanging body.
OITU_LEGS = {
    "FL": ((0.50, 1.10, 0.00), (0.72, 1.34, 0.13), (0.66, 0.32, 0.45), (0.58, 0.05, 0.57)),
    "FR": ((-0.50, 1.10, 0.00), (-0.72, 1.34, 0.13), (-0.66, 0.32, 0.45), (-0.58, 0.05, 0.57)),
    "HL": ((0.43, 1.20, -0.44), (0.60, 1.70, -0.27), (0.90, 0.50, -0.20), (0.93, 0.22, -0.19)),
    "HR": ((-0.43, 1.20, -0.44), (-0.60, 1.70, -0.27), (-0.90, 0.50, -0.20), (-0.93, 0.22, -0.19)),
}


def oitu_pose(feet, body=(0, 0, 0), hooks=(0, 0), arms=(0, 0), shift=(0, 0, 0)):
    """hooks and arms swing forward and outward, in degrees."""
    pose = {"shift": {"Body": tuple(shift)}, "Body": attitude(*body), "legs": {}}
    for n, angles in (("Hook", hooks), ("Arm", arms)):
        pose[n + ".L"], pose[n + ".R"] = attitude(-angles[0], angles[1]), attitude(-angles[0], -angles[1])
    for n, (_, knee, foot, _) in OITU_LEGS.items():
        # The hind claws hang 0.2 above the front ones in the model. They come down and back.
        move = np.asarray(feet.get(n, (0, 0, 0)), float)
        tip = 60 * float(move[1])
        if n[0] == "H":
            move = move + (-0.10 * np.sign(knee[0]), -0.20, -0.22)
        pose["legs"]["Hip." + n] = (tuple(np.add(foot, move)), (np.sign(knee[0]) * 0.6, 1, 0), pitch(tip))
    return pose


def oitu_walk(t):
    """High, wary steps while the body swings below the knees."""
    beat = dict(HL=0.0, FL=0.25, HR=0.5, FR=0.75)
    return oitu_pose(
        {n: step(t * 2 - b, 0.24, 0.24) for n, b in beat.items()},
        body=(-6 + 3 * wave(4 * t), 5 * wave(2 * t), 3 * wave(2 * t + 0.25)),
        hooks=(8 * wave(4 * t), 5 * wave(3 * t)),
        arms=(12 + 12 * wave(3 * t), 8 * wave(3 * t + 0.3)),
        shift=(0.02 * wave(2 * t), -0.06 + 0.02 * wave(4 * t), 0),
    )


OITU_READY = dict(body=(-14, 0, 0), hooks=(20, 10), arms=(50, 10), shift=(0, -0.05, -0.14), left=(0, 0.35, 0.15), right=(0, 0, 0))
OITU_BLOW = dict(body=(6, 0, 0), hooks=(-10, -6), arms=(75, 16), shift=(0, -0.05, 0.20), left=(0.10, 0.42, 0.34), right=(-0.06, 0.05, 0.20))


def oitu_strike(u):
    s = between_two(OITU_READY, OITU_BLOW)(u)
    return oitu_pose(dict(FL=s.pop("left"), FR=s.pop("right")), **s)


def oitu_limits():
    side = lambda p: np.abs(p[:, 0])
    hook = lambda p: (side(p) < 0.105) & (p[:, 1] < 0.99) & (p[:, 2] > 0.44)
    arm = lambda p: (side(p) > 0.10) & (side(p) < 0.33) & (p[:, 1] < 0.93) & (p[:, 2] > 0.30)
    shell = lambda p: (np.hypot(p[:, 0], p[:, 2] + 0.06) < np.interp(p[:, 1], [1.20, 1.30, 1.50], [0.53, 0.42, 0.20])) & (p[:, 1] > 0.80)
    trunk = lambda p: (p[:, 1] > 0.80) & (np.hypot(p[:, 0], p[:, 2] + 0.06) < np.interp(p[:, 1], [1.20, 1.40, 1.55], [0.68, 0.56, 0.30])) & ~hook(p)
    keep = dict(Body=trunk)
    for end, s in ((".L", 1), (".R", -1)):
        keep["Hook" + end] = lambda p, s=s: hook(p) & (s * p[:, 0] > 0)
        keep["Arm" + end] = lambda p, s=s: arm(p) & (s * p[:, 0] > 0)
    for n in OITU_LEGS:
        s, fore = (1 if n[1] == "L" else -1), n[0] == "F"
        # A front thigh leaves the shell beside its middle, and passes in front of the hind shin.
        front = lambda p: (p[:, 1] < 1.42) & (p[:, 2] > np.interp(side(p), [0.60, 0.68], [-0.24, -0.02]))
        mine = lambda p, s=s, fore=fore: (s * p[:, 0] > 0.36) & (front(p) == fore)
        keep["Hip." + n] = lambda p, m=mine: m(p) & (p[:, 1] > 0.95) & ~shell(p)
        keep["Knee." + n] = lambda p, m=mine: m(p) & ~shell(p)
        keep["Foot." + n] = lambda p, m=mine: m(p) & (p[:, 1] < 0.65)
    return keep


RIGS[21] = dict(
    name="Oitu",
    sha256="030fb0c9ee4cc06b701944e8bd6a2bc6e9af8fdcae1f35d459c537c277e5dbdf",
    grade=lambda c: 0.55 * c + 0.45 * c.mean(-1, keepdims=True) * (1.06, 1.0, 0.90),
    joints=[("Body", None, (0, 1.20, -0.50), (0, 1.18, 0.40), 0.50, 1, 1)]
    + [
        (n + end, "Body", (s * a[0], a[1], a[2]), (s * b[0], b[1], b[2]), reach, 1, 1)
        for n, a, b, reach in (
            ("Hook", (0.05, 0.98, 0.48), (0.05, 0.84, 0.54), 0.05),
            ("Arm", (0.17, 0.92, 0.42), (0.18, 0.60, 0.54), 0.08),
        )
        for end, s in ((".L", 1), (".R", -1))
    ]
    + [j for n, m in OITU_LEGS.items() for j in leg(n, "Body", m, (0.09, 0.12, 0.12))],
    limits=oitu_limits(),
    grip=8.0,
    relax=3,
    walk=oitu_walk,
    strike=oitu_strike,
    span=0.40,
    frame=112,
)


# Giant Wasp: Tripo text-to-model, the second one. It came with five uneven legs. Now the
# right side carries copies of three of them, see edit_dm1_creature.py.
WASP_ABDOMEN = [(0.01, 1.08, -0.12), (0.01, 0.94, -0.22), (0.01, 0.72, -0.29), (0.01, 0.50, -0.29), (0.02, 0.30, -0.31), (0.03, 0.0, -0.37)]
WASP_LEGS = {
    "F": ((0.09, 1.19, 0.19), (0.15, 1.10, 0.29), (0.22, 0.72, 0.36)),
    "M": ((0.13, 1.21, 0.12), (0.29, 1.17, 0.13), (0.42, 0.83, 0.10)),
    "H": ((0.07, 1.07, 0.02), (0.22, 0.99, -0.02), (0.55, 0.32, -0.36)),
}


def wasp_joints():
    joints = [
        ("Thorax", None, (0, 1.28, -0.10), (0, 1.32, 0.15), 0.20, 1, 1),
        ("Head", "Thorax", (0, 1.36, 0.18), (0, 1.32, 0.36), 0.16, 1, 1),
    ]
    joints += chain("Tail", "Thorax", WASP_ABDOMEN, [0.09, 0.13, 0.13, 0.10, 0.06])
    for side, s in ((".L", 1), (".R", -1)):
        at = lambda q, s=s: (s * q[0], q[1], q[2])
        joints.append(("Wing" + side, "Thorax", at((0.15, 1.36, 0.02)), at((0.86, 1.62, 0.02)), 0.2, 1, 1))
        joints.append(("Aft" + side, "Thorax", at((0.15, 1.30, 0.0)), at((0.80, 1.27, 0.0)), 0.2, 1, 1))
        for n, (a, b, c) in WASP_LEGS.items():
            joints.append((f"Hip.{n}{side}", "Thorax", at(a), at(b), 0.05, 1, 1))
            joints.append((f"Knee.{n}{side}", f"Hip.{n}{side}", at(b), at(c), 0.05, 1, 1))
    return joints


def wasp_limits():
    out = lambda p: np.abs(p[:, 0])
    wing = lambda p: (p[:, 2] < 0.13) & (out(p) > 0.165) & (p[:, 1] > np.interp(out(p), [0.17, 0.30, 0.5], [1.255, 1.20, 1.12]))
    fore = lambda p: p[:, 1] > np.interp(out(p), [0.2, 0.5, 0.85], [1.325, 1.365, 1.42])
    abdomen = lambda p: (p[:, 2] < -0.09) & (out(p) < 0.17) & (p[:, 1] < 1.13)
    head = lambda p: (p[:, 2] > 0.17) & (p[:, 1] > 1.16) & ~wing(p) & ((p[:, 1] > 1.23) | (p[:, 2] > 0.30)) | (p[:, 1] > 1.48) & ~wing(p)
    thorax = lambda p: (out(p) < 0.21) & (p[:, 1] > 1.03) & (p[:, 2] < 0.24) & ~wing(p)
    keep = {f"Tail{i}": abdomen for i in range(5)}
    keep["Head"], keep["Thorax"] = head, thorax
    legs = lambda p: ~wing(p) & ~abdomen(p) & ~head(p) & (p[:, 1] < 1.25)
    for side, s in ((".L", 1), (".R", -1)):
        own = lambda f, s=s: lambda p: f(p) & (s * p[:, 0] > 0.03)
        keep["Wing" + side] = own(lambda p: wing(p) & fore(p))
        keep["Aft" + side] = own(lambda p: wing(p) & ~fore(p))
        for n in WASP_LEGS:
            keep[f"Hip.{n}{side}"] = keep[f"Knee.{n}{side}"] = own(legs)
    return keep


def wasp_pose(beat, body=(0, 0, 0), head=(0, 0, 0), tail=0.0, legs=0.0, shift=(0, 0, 0)):
    """beat runs from -1 to 1 through a wing beat. tail and legs are degrees forward."""
    pose = {"shift": {"Thorax": tuple(shift)}, "Thorax": attitude(*body), "Head": attitude(*head)}
    for i in range(5):
        pose[f"Tail{i}"] = pitch(-0.2 * float(tail))
    for side, s in ((".L", 1), (".R", -1)):
        pose["Wing" + side] = turn((0, 0, 1), s * (34 * beat - 12)) @ turn((0, 1, 0), s * 10 * beat)
        pose["Aft" + side] = turn((0, 0, 1), s * (28 * beat + 4))
        for n, share in (("F", 1.0), ("M", 0.7), ("H", 0.4)):
            pose[f"Hip.{n}{side}"] = pitch(-share * float(legs))
            pose[f"Knee.{n}{side}"] = pitch(0.6 * share * float(legs))
    return pose


def wasp_walk(t):
    """Hovers on whirring wings, drifting from side to side with trailing legs."""
    return wasp_pose(
        float(np.cos(2 * np.pi * 21 * t)),
        body=(4 * wave(2 * t), 6 * wave(t), 5 * wave(t + 0.25)),
        head=(4 * wave(2 * t + 0.3), 8 * wave(3 * t), 0),
        tail=8 + 7 * wave(2 * t + 0.1),
        legs=8 * wave(2 * t + 0.4),
        shift=(0.07 * wave(t), 0.10 + 0.05 * wave(2 * t), 0.03 * wave(2 * t + 0.3)),
    )


def wasp_strike(u):
    s = between_two(
        dict(body=(10, 0, 0), head=(-6, 0, 0), tail=-6, legs=10, shift=(0, 0.22, -0.18)),
        dict(body=(-36, 0, 0), head=(26, 0, 0), tail=74, legs=48, shift=(0, 0.16, 0.18)),
    )(u)
    return wasp_pose(float(np.cos(11 * np.pi * u)), **s)


RIGS[17] = dict(
    name="Giant Wasp",
    grade=lambda colour: np.clip(1.35 * colour ** (0.92, 0.95, 1.05), 0, 1),
    thin=(("Wing.L", "Wing.R", "Aft.L", "Aft.R"), 0.20),
    sha256="33b43abd418571c2ca8d299d794dff40c505b811414372d26af5722bb8d7a868",
    joints=wasp_joints(),
    limits=wasp_limits(),
    grip=7.0,
    relax=2,
    frames=64,
    walk=wasp_walk,
    strike=wasp_strike,
    span=0.60,
    frame=48,
    planted=False,
)


# Wizard Eye: Tripo text-to-model. A floating ball with eyes on stalks.
EYE_STALKS = [
    ((0.08, 1.24, -0.22), (0.08, 1.75, -0.02)),
    ((-0.13, 1.24, -0.28), (-0.15, 1.60, -0.12)),
    ((0.25, 1.22, 0.02), (0.33, 1.56, 0.12)),
    ((0.33, 1.18, 0.20), (0.50, 1.48, 0.44)),
    ((0.0, 1.24, 0.26), (-0.02, 1.42, 0.62)),
    ((-0.27, 1.20, 0.18), (-0.43, 1.53, 0.57)),
    ((-0.40, 1.12, 0.14), (-0.76, 1.33, 0.30)),
    ((-0.47, 1.05, -0.30), (-0.76, 1.03, -0.26)),
    ((0.42, 1.14, 0.08), (0.73, 1.42, 0.20)),
    ((0.52, 1.02, -0.08), (0.73, 1.05, 0.16)),
]


def eye_pose(t, look=(0, 0, 0), lift=0.0, surge=0.0, reach=0.0, wide=1.0):
    """reach swings every stalk toward the front, in degrees. wide opens the inner eyelids."""
    pose = {"shift": {"Ball": (0.03 * wave(t + 0.2), 0.20 + 0.05 * wave(2 * t) + lift, surge)}, "Ball": attitude(*look)}
    for name, side in (("Shut.L", 1), ("Shut.R", -1)):
        pose[name] = attitude(0, side * 46 * wide, 0)
        pose["shift"][name] = tuple(attitude(*look) @ (-side * 0.045 * wide**2, 0, -0.05 * wide**2))
    for i in range(len(EYE_STALKS)):
        pose[f"Stalk{i}"] = attitude(9 * wave(2 * t + 0.37 * i) + reach, 0, 9 * wave(t + 0.23 * i))
    return pose


def eye_limits():
    off = lambda p: np.linalg.norm(p - (0, 0.63, -0.02), axis=1)
    keep = {f"Stalk{i}": lambda p: (off(p) > 0.655) & (p[:, 1] > 0.9) & ((p[:, 1] > 1.2) | (np.abs(p[:, 0]) > 0.45)) for i in range(10)}
    keep["Ball"] = lambda p: off(p) < 0.74
    return keep


def eyelids(sculpt_limits):
    """The last vertices are the inner eyelids of edit_dm1_creature.py, one joint each."""
    lid = lambda p: np.arange(len(p)) >= len(p) - 2 * EYELID
    first = lambda p: np.arange(len(p)) < len(p) - EYELID
    keep = {name: lambda p, own=own: own(p) & ~lid(p) for name, own in sculpt_limits.items()}
    return keep | {"Shut.L": lambda p: lid(p) & first(p), "Shut.R": lambda p: ~first(p)}


EYELID = 9 * 13


RIGS[3] = dict(
    name="Wizard Eye",
    sha256="605e05330a1317af9a8266a702534d3b30b746e4a576b0c84356c3918479f14e",
    joints=[("Ball", None, (0, 0.62, -0.05), (0, 0.66, 0.05), 0.60, 1, 1)]
    + [(f"Stalk{i}", "Ball", a, b, 0.10, 1, 1) for i, (a, b) in enumerate(EYE_STALKS)]
    + [(name, "Ball", (0, 0.62, 0), (0, 0.72, 0), 0.6, 1, 1) for name in ("Shut.L", "Shut.R")],
    limits=eyelids(eye_limits()),
    grip=4.0,
    walk=lambda t: eye_pose(
        t, (4 * wave(2 * t + 0.1), 16 * wave(t), 3 * wave(t + 0.3)), wide=0.10 + 0.04 * wave(3 * t) + 0.55 * max(0.0, wave(t + 0.55)) ** 6
    ),
    strike=lambda u: eye_pose(
        0.1,
        **between_two(
            dict(look=(-16, 0, 0), lift=0.06, surge=-0.14, reach=-16, wide=0.05),
            dict(look=(12, 0, 0), lift=-0.02, surge=0.26, reach=30, wide=1.0),
        )(u),
    ),
    span=0.56,
    frame=64,
    planted=False,
)


# Rock Pile: Tripo text-to-model. The heap heaves and the arms feel their way out of it.
ROCK_ARMS = [
    [(-0.28, 0.80, 0.30), (-0.62, 0.96, 0.48), (-0.85, 1.20, 0.58), (-1.13, 1.02, 0.80)],
    [(-0.22, 1.00, 0.28), (-0.48, 1.18, 0.45), (-0.65, 1.46, 0.60), (-0.90, 1.52, 0.76)],
    [(0.08, 1.05, 0.22), (-0.08, 1.33, 0.44), (-0.19, 1.62, 0.55), (0.05, 1.77, 0.86)],
    [(0.33, 0.85, 0.30), (0.55, 1.00, 0.52), (0.68, 1.25, 0.66), (0.76, 1.50, 0.94)],
    [(0.40, 0.56, 0.34), (0.64, 0.64, 0.52), (0.78, 0.82, 0.66), (0.87, 1.00, 0.94)],
    [(0.25, 0.87, 0.12), (0.44, 1.12, 0.29), (0.57, 1.38, 0.37), (0.42, 1.51, 0.71)],  # added by edit_dm1_creature.py
]


# The four loose stones: where edit_dm1_creature.py leaves them, where they close the opening, and
# where they end up when the creature bursts out, with their attitude there.
ROCK_LID = [
    ((0.05, 0.84, 0.50), (0.02, 1.30, 0.36), (-50, 0, 8)),
    ((-0.15, 0.40, 0.50), (-0.62, 0.24, 0.72), (-10, -35, 30)),
    ((0.25, 0.37, 0.52), (0.68, 0.24, 0.74), (-10, 40, -25)),
    ((0.06, 0.15, 0.62), (0.12, 0.12, 0.98), (-60, 0, 20)),
]


def rock_pose(t, heap=(0, 0, 0), surge=0.0, whip=0.0, maw=0.0, wild=1.0, gape=0.0, out=1.0, peek=0.0):
    """gape spreads the stones on both sides and lifts the ones on top, in degrees. out goes from 0,
    a plain heap of stones, to 1, with the arms and the jaws in the open. peek lets two arms
    feel their way out of a closed heap."""
    side = [gape + wild * 4 * wave(2 * t + lag) for lag in (0.10, 0.45)]
    top = wild * wave(2 * t + 0.25)
    lean = attitude(*heap)
    shift = {"Heap": (0, 0, surge), "Top": (0, 0.004 * gape + 0.018 * top, 0), "Maw": lean @ (0, 0.03 * (1 - out), -0.42 * (1 - out))}
    pose = {
        "Heap": lean,
        "Maw": pitch(float(maw)),
        "Flank.L": attitude(0, 0, -side[0]),
        "Flank.R": attitude(0, 0, side[1]),
        "Top": attitude(-0.5 * gape + 4 * top, 0, wild * 4 * wave(t + 0.1)),
    }
    for i, (shut, flung, tilt) in enumerate(ROCK_LID):
        at = (1 - out) * np.array(shut) + out * np.array(flung) + (0, 0.5 * out * (1 - out), 0)
        at[2] += wild * 0.012 * wave(2 * t + 0.3 * i)
        shift[f"Lid{i}"] = lean @ (at - (0, 0.5, 3 + i))
        pose[f"Lid{i}"] = attitude(*(out * a + wild * 2.5 * wave(2 * t + 0.27 * i + 0.1 * k) for k, a in enumerate(tilt)))
    for i, arm in enumerate(ROCK_ARMS):
        seen = max(out, peek * (i in (1, 4)))
        root = np.array(arm[0])
        shift[f"Arm{i}0"] = lean @ ((1 - seen) * (root * (0.4, 0.75, 0) + (0, 0, -0.35) - root))
        for k in range(3):
            if k:
                shift[f"Arm{i}{k}"] = lean @ (-0.9 * (1 - seen) * (np.array(arm[k]) - arm[k - 1]))
            pose[f"Arm{i}{k}"] = attitude(
                seen * whip * (0.5, 0.8, 0.7)[k] + wild * 10 * wave(2 * t + 0.21 * i - 0.15 * k),
                wild * 11 * wave(t + 0.31 * i - 0.12 * k),
                wild * 9 * wave(2 * t + 0.4 * i - 0.15 * k),
            )
    return pose | {"shift": {n: tuple(v) for n, v in shift.items()}}


def rock_limits():
    eye = lambda p: np.linalg.norm(p - (0.055, 0.81, 0.49), axis=1) < 0.13
    fang = lambda p: (np.abs(p[:, 0] - 0.04) < 0.30) & (p[:, 2] > 0.44) & (p[:, 1] > 0.2) & (p[:, 1] < 0.65)
    clear = lambda p: ((p[:, 2] < 0.38) | (p[:, 1] < 0.6)) & ~fang(p) & ~((np.abs(p[:, 0] - 0.04) < 0.30) & (p[:, 2] > 0.15) & (p[:, 1] < 0.95))
    keep = {
        "Flank.L": lambda p: clear(p) & (p[:, 0] > 0.36),
        "Flank.R": lambda p: clear(p) & (p[:, 0] < -0.36),
        "Top": lambda p: clear(p) & (p[:, 1] > 0.98) & (np.abs(p[:, 0]) < 0.6),
        "Heap": lambda p: ((p[:, 2] < 0.5) | (p[:, 1] < 0.6)) & ~eye(p) & ~fang(p),
        "Maw": lambda p: ((np.abs(p[:, 0] - 0.04) < 0.24) & (p[:, 2] > 0.20) & (p[:, 1] < 0.84) & (p[:, 1] > 0.27)) | eye(p) | fang(p),
    }
    keep |= {f"Arm{i}{k}": lambda p: (p[:, 2] > 0.26) & (p[:, 1] > 0.52) & ~eye(p) for i in range(len(ROCK_ARMS)) for k in range(3)}
    keep = {name: lambda p, own=own: own(p) & (p[:, 2] < 2) for name, own in keep.items()}
    return keep | {f"Lid{i}": lambda p, i=i: np.abs(p[:, 2] - 3 - i) < 0.5 for i in range(len(ROCK_LID))}


RIGS[7] = dict(
    name="Rock Pile",
    sha256="402943259a614d75e2af0aef58ed7571c9c1b1f646b948acc7dbfd29c9daa7d9",
    joints=[
        ("Heap", None, (0, 0.10, -0.15), (0, 1.0, -0.2), 0.55, 1, 1),
        ("Maw", "Heap", (0.04, 0.78, 0.30), (0.04, 0.45, 0.46), 0.15, 1, 1),
        ("Flank.L", "Heap", (0.50, 0.05, -0.05), (0.62, 0.70, -0.05), 0.95, 1, 1),
        ("Flank.R", "Heap", (-0.50, 0.05, -0.05), (-0.62, 0.70, -0.05), 0.95, 1, 1),
        ("Top", "Heap", (0.0, 0.95, -0.10), (0.0, 1.45, -0.10), 0.95, 1, 1),
    ]
    + [j for i, points in enumerate(ROCK_ARMS) for j in chain(f"Arm{i}", "Heap", points, 0.10)]
    + [(f"Lid{i}", "Heap", (0, 0.5, 3 + i), (0, 0.6, 3 + i), 0.3, 1, 1) for i in range(len(ROCK_LID))],
    limits=rock_limits(),
    grip=7.0,
    relax=3,
    walk=lambda t: rock_pose(
        t, (1.2 * wave(2 * t), 2 * wave(t), 1.5 * wave(t + 0.25)), 0.03 * wave(2 * t), wild=0.6, out=0.0, peek=0.75 * max(0.0, wave(t)) ** 2
    ),
    strike=lambda u: rock_pose(
        0.0,
        **between_two(
            dict(heap=(-9, 0, 0), surge=-0.10, whip=-26, maw=-16, wild=0.4, gape=-3, out=0.25),
            dict(heap=(11, 0, 0), surge=0.14, whip=40, maw=14, wild=0.4, gape=9, out=1.0),
        )(u),
    ),
    span=0.43,
    frame=64,
)


# Screamer: Tripo text-to-model, the second one. The roots hold still under a swaying, pulsing cap.
def screamer_pose(t, stem=(0, 0, 0), cap=(0, 0, 0), lift=0.0):
    return {"Stem": attitude(*stem), "Cap": attitude(*cap), "shift": {"Cap": (0, lift, 0)}}


RIGS[6] = dict(
    name="Screamer",
    sha256="950880128180296735e4a577d8a5c8d72a04809f6e5c722db1f513bdbcb97af4",
    joints=[
        ("Root", None, (0, 0.0, 0), (0, 0.35, 0), 0.45, 1, 1),
        ("Stem", "Root", (0, 0.35, 0), (0, 0.95, 0), 0.25, 1, 1),
        ("Cap", "Stem", (0, 0.98, 0), (0, 1.60, 0), 0.55, 1, 1),
    ],
    limits=dict(
        Root=lambda p: p[:, 1] < 0.55,
        Stem=lambda p: (np.hypot(p[:, 0], p[:, 2]) < 0.50) & (p[:, 1] < 1.12),
        Cap=lambda p: p[:, 1] > np.interp(np.hypot(p[:, 0], p[:, 2]), [0.33, 0.40], [1.00, 0.80]),
    ),
    relax=6,
    walk=lambda t: screamer_pose(
        t, (5 * wave(t), 8 * wave(t + 0.2), 6 * wave(t + 0.3)), (7 * wave(2 * t), 9 * wave(t + 0.35), 8 * wave(t + 0.45)), 0.04 * wave(2 * t)
    ),
    swell=(0.014, 0.35, 2),
    strike=lambda u: screamer_pose(
        0,
        **between_two(
            dict(stem=(-8, 0, 0), cap=(-15, 0, 0), lift=-0.06),
            dict(stem=(9, 0, 3), cap=(12, 0, 4), lift=0.03),
        )(u),
    ),
    span=0.53,
    frame=64,
)


# Swamp Slime: Tripo text-to-model, the second one. Eight tentacles hang from mouths in the crown.
SLIME_ARMS = [
    [(-0.40, 1.58, 0.08), (-0.52, 1.45, 0.08), (-0.52, 1.34, 0.07), (-0.60, 1.23, 0.04)],
    [(-0.30, 1.58, 0.25), (-0.36, 1.42, 0.33), (-0.41, 1.28, 0.34), (-0.39, 1.15, 0.32)],
    [(-0.15, 1.60, 0.37), (-0.21, 1.46, 0.50), (-0.17, 1.34, 0.52), (-0.22, 1.23, 0.54)],
    [(-0.16, 1.60, -0.38), (-0.17, 1.46, -0.52), (-0.13, 1.32, -0.53), (-0.15, 1.21, -0.58)],
    [(0.05, 1.60, -0.38), (0.12, 1.46, -0.53), (0.16, 1.32, -0.55), (0.19, 1.21, -0.61)],
    [(0.06, 1.60, 0.38), (0.08, 1.46, 0.54), (0.07, 1.36, 0.56), (0.09, 1.25, 0.62)],
    [(0.24, 1.60, 0.31), (0.27, 1.47, 0.41), (0.32, 1.38, 0.46), (0.35, 1.29, 0.49)],
    [(0.36, 1.60, 0.18), (0.49, 1.46, 0.24), (0.52, 1.34, 0.25), (0.60, 1.22, 0.24)],
]


def slime_pose(t, stem=(0, 0, 0), cap=(0, 0, 0), throw=(0, 0), wild=1.0):
    """throw swings the tentacles forward and outward, in degrees."""
    pose = {"Stem": attitude(*stem), "Cap": attitude(*cap)}
    for i, arm in enumerate(SLIME_ARMS):
        x, _, z = arm[0]
        for k in range(3):
            share = (1.0, 0.7, 0.5)[k]
            pose[f"Arm{i}{k}"] = (
                pitch(-share * (throw[0] + throw[1] * z / 0.4) + wild * 9 * wave(2 * t + 0.27 * i - 0.17 * k))
                @ turn((0, 0, 1), share * throw[1] * x / 0.4 + wild * 9 * wave(t + 0.19 * i - 0.17 * k))
            )
    return pose


def slime_limits():
    r = lambda p: np.hypot(p[:, 0], p[:, 2])
    arm = lambda p: (r(p) > np.interp(p[:, 1], [1.1, 1.3, 1.45, 1.5, 1.6], [0.36, 0.375, 0.415, 0.47, 0.50])) & (p[:, 1] < 1.60) & (p[:, 1] > 1.08)
    keep = {f"Arm{i}{k}": arm for i in range(8) for k in range(3)}
    keep["Cap"] = lambda p: ~arm(p) & (p[:, 1] > 1.25)
    keep["Stem"] = lambda p: ~arm(p) & (p[:, 1] > 0.2) & (p[:, 1] < 1.6)
    keep["Foot"] = lambda p: p[:, 1] < 0.72
    return keep


def slime_paint(colour):
    """Pale film turned into green slime. The blue tentacles keep their colour."""
    r, g, b = np.moveaxis(colour, -1, 0)
    blue = np.clip((b - g) * 12 + 0.3, 0, 1)[..., None]
    light = colour.mean(-1, keepdims=True)
    light = 1.15 * light / (1 + 1.2 * light)
    green = np.concatenate([light * 0.62, light * 1.0, light * 0.26], -1)
    return colour * blue * (0.75, 1.0, 1.25) + (0.35 * colour + 0.65 * green) * (1 - blue)


RIGS[1] = dict(
    name="Swamp Slime",
    grade=slime_paint,
    rough=(0.42, 0.80),
    relief=0.75,
    swell=(0.012, 1.4, 3),
    sha256="5d3a563df2272105002faa92437d9ac18591cdc128c014b9747643df8660cfd1",
    joints=[
        ("Foot", None, (0, 0.0, 0), (0, 0.45, 0), 0.32, 1, 1),
        ("Stem", "Foot", (0, 0.45, 0), (0, 1.35, 0), 0.30, 1, 1),
        ("Cap", "Stem", (0, 1.40, 0), (0, 1.75, 0), 0.40, 1, 1),
    ]
    + [j for i, points in enumerate(SLIME_ARMS) for j in chain(f"Arm{i}", "Cap", points, 0.05)],
    limits=slime_limits(),
    relax=2,
    walk=lambda t: slime_pose(t, (4 * wave(t), 4 * wave(t), 5 * wave(t + 0.25)), (4 * wave(t - 0.1), 6 * wave(t + 0.1), 5 * wave(t + 0.1))),
    strike=lambda u: slime_pose(
        0.1,
        **between_two(
            dict(stem=(-9, 0, 0), cap=(-10, 0, 0), throw=(-8, 10), wild=0.6),
            dict(stem=(11, 0, 0), cap=(9, 0, 0), throw=(34, 16), wild=0.6),
        )(u),
    ),
    span=67 / 64 / 1.8,
    frame=64,
)


# Water Elemental: Tripo text-to-model, painted as deep water with pale foam. It lies low in
# its pool and surges up to strike.
WATER_JETS = [
    [(-0.05, 1.10, 0.10), (-0.22, 1.50, 0.20), (-0.38, 1.78, 0.28), (-0.50, 1.62, 0.30)],
    [(-0.20, 1.10, 0.0), (-0.34, 1.38, 0.0), (-0.50, 1.46, 0.0), (-0.57, 1.28, 0.0)],
    [(0.15, 1.10, 0.0), (0.22, 1.40, 0.0), (0.33, 1.62, 0.0), (0.41, 1.50, 0.02)],
    [(0.32, 1.0, 0.10), (0.42, 1.18, 0.10), (0.53, 1.34, 0.10), (0.57, 1.28, 0.10)],
    [(0.45, 0.85, 0.25), (0.50, 1.02, 0.32), (0.58, 1.14, 0.40), (0.63, 1.02, 0.43)],
]


def water_paint(colour):
    light = colour.max(-1, keepdims=True)
    light = np.clip((light - 0.12) / 0.62, 0, 1)
    deep, mid, foam = (np.array(c, np.float32) for c in ((0.01, 0.05, 0.10), (0.06, 0.27, 0.38), (0.72, 0.88, 0.92)))
    k = np.clip(light * 1.6, 0, 1)
    top = np.clip((light - 0.62) / 0.38, 0, 1) ** 2
    return (deep * (1 - k) + mid * k) * (1 - top) + foam * top


def water_pose(t, rise, lean=0.0, throw=0.0):
    """rise goes from 0, a restless pool, to 1, the whole pillar. The column and the jets slide
    into themselves like a telescope, so that nothing has to pass through the floor."""
    low = 1 - float(rise)
    shift = {f"Column{k}": (0, -low * (0.10, 0.27, 0.27)[k], 0) for k in range(3)}
    pose = {f"Column{k}": attitude(lean / 3 + wave(t - 0.1 * k), 2 * wave(t + 0.2), 1.5 * wave(t + 0.4 - 0.1 * k)) for k in range(3)}
    pose["Pool"] = turn((0, 1, 0), 3 * wave(t))
    for i, jet in enumerate(WATER_JETS):
        spread = np.array(jet[0]) * (1, 0, 1)
        fall = -20 * np.sign(jet[3][0])
        for k in range(3):
            slide = -0.3 * (np.array(jet[k]) - jet[k - 1]) if k else (0, -0.05, 0) + 0.2 * spread
            shift[f"Jet{i}{k}"] = tuple(low * slide)
            pose[f"Jet{i}{k}"] = attitude(
                throw + (6 + 6 * low) * wave(2 * t + 0.3 * i - 0.2 * k), 0, low * fall + (8 + 4 * low) * wave(2 * t + 0.21 * i - 0.2 * k)
            )
    return pose | {"shift": shift}


RIGS[20] = dict(
    name="Water Elemental",
    sha256="33539b04b7cd935d8714c9001c160405e37ed1ead2e32f19831d91b45e862b10",
    joints=[
        ("Pool", None, (0, 0.0, 0), (0, 0.12, 0), 0.9, 1, 1),
        ("Column0", "Pool", (0, 0.25, 0), (0, 0.52, 0.02), 0.40, 1, 1),
        ("Column1", "Column0", (0, 0.52, 0.02), (0, 0.80, 0.03), 0.40, 1, 1),
        ("Column2", "Column1", (0, 0.80, 0.03), (0, 1.10, 0.05), 0.40, 1, 1),
    ]
    + [j for i, points in enumerate(WATER_JETS) for j in chain(f"Jet{i}", "Column2", points, 0.12)],
    limits={
        "Pool": lambda p: p[:, 1] < 0.34,
        **{f"Column{k}": lambda p: p[:, 1] > 0.10 for k in range(3)},
        **{f"Jet{i}{k}": lambda p: p[:, 1] > 0.95 for i in range(5) for k in range(3)},
    },
    grip=4.0,
    relax=8,
    walk=lambda t: water_pose(t, 0.02 + 0.20 * max(0.0, wave(t)) ** 2),
    strike=lambda u: water_pose(
        0.1, **between_two(dict(rise=0.02, lean=-6, throw=-8), dict(rise=1.08, lean=14, throw=16))(u)
    ),
    grade=water_paint,
    rough=(0.05, 0.22),
    thin=("all", 0.70),
    swell=(0.012, 2.2, 6),
    planted=False,
    span=0.42,
    frame=112,
)
