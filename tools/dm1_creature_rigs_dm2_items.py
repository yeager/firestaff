"""Items of Dungeon Master II that DM1 has no model of. They use the creatures' file format with
one stiff joint. The keys are 200 and up, as m11_dm2_modern.c looks them up.

Each turn lays the model the way DM2's floor picture shows it. "unit" makes it one pixel wide."""

import numpy as np

from dm1_joints import turn

ITEMS = {}


def item(key, name, sha256, lie, **more):
    ITEMS[key] = dict(
        name=name,
        sha256=sha256,
        joints=[("Whole", None, (0, 0, 0), (0, 1, 0), 9, 1, 1)],
        frames=1,
        walk=lambda t: {"shift": {"Whole": (0, 0, 0)}, "Whole": lie},
        strike=lambda u: {"shift": {"Whole": (0, 0, 0)}, "Whole": lie},
        unit=True,
        span=1.0 / 64,
        frame=64,
        **more,
    )


X, Y, Z = (1, 0, 0), (0, 1, 0), (0, 0, 1)


def pale_back(colour):
    """The leather inside the shield becomes painted wood, so that a tint shows on it."""
    level = colour.mean(-1, keepdims=True)
    warm = np.clip((colour[..., :1] - colour[..., 2:] - 0.02) * 14, 0, 1)
    return colour * (1 - warm) + warm * np.clip(0.60 + 1.6 * level, 0, 0.97)


item(201, "Kite shield", "f83e734a8c4e4c8a9388fddb22adad68c9938f8f16eddd65b810fa33bb410bd7", turn(X, 30) @ np.array([(0, -1, 0), (0, 0, -1), (1, 0, 0)], float), grade=pale_back, shade=0.35)
item(202, "Visored helmet", "16112f9a73f54b585e5b9d589f712fb8940400a71d676c1b921045197cc9b292", turn(Y, -24), grade=lambda c: c**0.8)
item(203, "Horned helmet", "08a021c7c475b8085edbf2122bade4ce4cb5551e6caedab42c630f034d2d17b8", turn(Y, 18), grade=lambda c: c**0.8)
item(204, "Spiked club", "0cf891154302a8cbaba5f24ef6bb5629ec58de1e941c406500ce47aada3607f2", turn(Z, 128))
item(205, "Ring mail", "b69a69aa12b4f7ba51a18eda5e44a121892ea4ec6f7cec1da5c149fe47ce60c4", turn(X, -52), grade=lambda c: 1.15 * c**0.55)
item(206, "Dragon staff", "a9cf26af371ea15bcc5ca55d517c8521273cbf347fbd26c5a10e20286b370f5e", turn(X, 30) @ turn(Z, -90) @ turn(Y, -90), grade=lambda c: c**0.85)
