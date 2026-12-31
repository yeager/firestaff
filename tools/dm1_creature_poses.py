"""Building blocks for the creature rigs: joints, stances, gaits and easing."""

import numpy as np

from dm1_joints import turn


def nowhere(p):
    return np.zeros(len(p), bool)


def chain(name, up, points, reach):
    """Joints name0, name1 and so on through the points. reach is one radius or one per joint."""
    reach = np.broadcast_to(reach, len(points) - 1)
    joints = []
    for i, (a, b) in enumerate(zip(points, points[1:])):
        joints.append((f"{name}{i}", up, a, b, float(reach[i]), 1, 1))
        up = f"{name}{i}"
    return joints


def leg(name, up, points, reach):
    """Hip, Knee and Foot joints through hip, knee, ankle and toe."""
    a, b, c, d = points
    return [
        ("Hip." + name, up, a, b, reach[0], 1, 1),
        ("Knee." + name, "Hip." + name, b, c, reach[1], 1, 1),
        ("Foot." + name, "Knee." + name, c, d, reach[2], 1, 1),
    ]


def between_two(a, b):
    """Hold a until 0.45 of the strike, then swing to b."""
    return lambda u: blend([(0, a), (0.45, a), (1, b)], u)


def heading(yaw, rise):
    """Direction turned yaw degrees to the creature's left of ahead and raised by rise degrees."""
    y, r = np.radians(yaw), np.radians(rise)
    return (float(np.sin(y) * np.cos(r)), float(np.sin(r)), float(np.cos(y) * np.cos(r)))


def step(phase, stride, lift):
    """Offset of a foot that steps when phase, in turns, is near a whole number."""
    a = 2 * np.pi * phase
    return np.array((0, lift * max(0.0, np.cos(a)), stride * np.sin(a)))


def pitch(t):
    """Tip forward by t degrees."""
    return turn((1, 0, 0), t)


def attitude(tip=0, yaw=0, roll=0):
    """Tip forward, look to the creature's left and lean to its left, in degrees."""
    return turn((0, 1, 0), yaw) @ turn((1, 0, 0), tip) @ turn((0, 0, 1), -roll)


def blend(keys, t):
    """Ease between (time, stance) keys. A stance maps names to numbers or vectors."""
    times = [k[0] for k in keys]
    i = int(np.clip(np.searchsorted(times, t, "right") - 1, 0, len(keys) - 2))
    q = np.clip((t - times[i]) / (times[i + 1] - times[i]), 0, 1)
    q = q * q * (3 - 2 * q)
    a, b = keys[i][1], keys[i + 1][1]
    return {k: (1 - q) * np.asarray(a[k], float) + q * np.asarray(b[k], float) for k in a}


# A two-legged stance. Arms are directions: upper arm, forearm and hand.
STANCE = dict(
    drop=0.0,
    shift=(0, 0),  # hips to the left and forward
    hips=(0, 0, 0),  # tip, yaw, roll
    chest=(0, 0, 0),
    head=(0, 0, 0),
    left_arm=((0.35, -0.9, 0.0), (0.2, -0.9, 0.25), (0.1, -0.95, 0.2)),
    right_arm=((-0.35, -0.9, 0.0), (-0.2, -0.9, 0.25), (-0.1, -0.95, 0.2)),
    curl=(25, 25),
    left_foot=(0, 0, 0),  # from its rest: out, up and forward
    right_foot=(0, 0, 0),
    toes=(0, 0),  # degrees the heels lift
    splay=(12, 12),
)


def stance(base=STANCE, **change):
    return {**base, **change}


def biped(m, reach):
    """Joints of a two-legged creature. m maps names to rest positions on its left (+X), or
    on both sides as name.L and name.R. reach gives each bone's radius of influence."""

    def at(name, side):
        if name + side in m:
            return m[name + side]
        x, y, z = m[name]
        return (x if side == ".L" else -x, y, z)

    top = m["crown"]
    joints = [
        ("Pelvis", None, m["pelvis"], m["waist"], reach["pelvis"], 1, 1),
        ("Spine", "Pelvis", m["waist"], m["chest"], reach["spine"], 1, 1),
        ("Chest", "Spine", m["chest"], m["neck"], reach["chest"], 1, 1),
        ("Head", "Chest", m["neck"], top, reach["head"], 1, 1),
    ]
    limbs = [
        ("Shoulder", "Chest", "shoulder", "elbow", "upper"),
        ("Elbow", "Shoulder", "elbow", "wrist", "fore"),
        ("Wrist", "Elbow", "wrist", "palm", "hand"),
        ("Fingers", "Wrist", "palm", "tips", "hand"),
        ("Hip", "Pelvis", "hip", "knee", "thigh"),
        ("Knee", "Hip", "knee", "ankle", "shin"),
        ("Ankle", "Knee", "ankle", "toe", "foot"),
    ]
    if "hip" not in m and "hip.L" not in m:
        limbs = limbs[:4]
    for side in (".L", ".R"):
        for name, up, head, tail, bone in limbs:
            up = up if up in ("Chest", "Pelvis") else up + side
            joints.append((name + side, up, at(head, side), at(tail, side), reach[bone], 1, 1))
    return joints


def biped_pose(m, s, knees=(0.12, 0, 1)):
    """Turn a stance into joint rotations. Feet are solved from where they stand."""

    def at(name, side):
        x, y, z = m.get(name + side) or m[name]
        return np.array((x if side == ".L" or name + side in m else -x, y, z), float)

    half = attitude(*(0.5 * np.asarray(s["chest"], float)))
    pose = {
        "shift": {"Pelvis": (s["shift"][0], -float(s["drop"]), s["shift"][1])},
        "Pelvis": attitude(*s["hips"]),
        "Spine": half,
        "Chest": half,
        "Head": attitude(*s["head"]),
        "legs": {},
    }
    for i, (side, out) in enumerate(((".L", 1), (".R", -1))):
        arm = s[("left_arm", "right_arm")[i]]
        for name, along in zip(("Shoulder", "Elbow", "Wrist"), arm):
            pose[name + side] = tuple(along)
        # palms face the thighs at rest, so the fingers close about the forward axis
        pose["Fingers" + side] = turn((0, 0, 1), -out * float(s["curl"][i]))
        foot = s[("left_foot", "right_foot")[i]]
        where = at("ankle", side) + (out * foot[0], foot[1], foot[2])
        turned = turn((0, 1, 0), out * float(s["splay"][i])) @ pitch(float(s["toes"][i]))
        pose["legs"]["Hip" + side] = (tuple(where), (out * knees[0], knees[1], knees[2]), turned)
    return pose


def gait(t, stride, lift):
    """Ankle offsets and heel lift for left and right while walking on the spot."""
    feet = []
    for side in (0.0, 0.5):
        a = 2 * np.pi * (t + side)
        swing = max(0.0, np.cos(a))
        feet.append(((0, lift * swing, stride * np.sin(a)), 25 * swing))
    return feet


def add_jaw(spec, parent, hinge, tip, line, inside, walk, strike, yaw=0.0, reach=0.3):
    """Give a rig a lower jaw. line holds (z, y) points along the mouth: what lies below it and
    inside belongs to the jaw. walk gives the opening in degrees at each time, strike the opening
    before and in the bite. yaw is the way the head faces in the sculpt."""
    z, y = np.array(line, float).T
    below = lambda p: inside(p) & (p[:, 2] > z[0]) & (p[:, 1] < np.interp(p[:, 2], z, y))
    old = spec.get("limits", {})
    anywhere = lambda p: np.ones(len(p), bool)
    limits = {j[0]: lambda p, own=old.get(j[0], anywhere): own(p) & ~below(p) for j in spec["joints"]}
    face = turn((0, 1, 0), yaw)
    drop = lambda a: {"Jaw": face @ pitch(float(a)) @ face.T}
    stride, blow = spec["walk"], spec["strike"]
    bite = between_two(dict(a=strike[0]), dict(a=strike[1]))
    return spec | dict(
        joints=spec["joints"] + [("Jaw", parent, hinge, tip, reach, 1, 1)],
        limits=limits | {"Jaw": below},
        walk=lambda t: stride(t) | drop(walk(t)),
        strike=lambda u: blow(u) | drop(bite(u)["a"]),
    )
