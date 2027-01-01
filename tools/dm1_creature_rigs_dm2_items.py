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

# Still figures on walls and the wood of trees, one pixel wide and upright (tables s_figures).
STILL = np.eye(3)
item(210, "Miner's skeleton", "337f30e159e7fd76dbb68cada8207c2b4fa4c068e251e6bf0e645ccecfd31567", STILL, stretch=(1, 1, 0.55))
item(211, "Gargoyle", "4e542dfd2170dee7fb7a0f5d2f03d978a1729bb3b71f1b6d6dedb904a092e786", STILL, stretch=(1, 1, 0.8))
item(212, "Knight on a tomb slab", "026c3fbe2940a81ae2f13a88e9d799ac13f97e179c20b4598e0721fcf4dfe0b4", STILL, stretch=(1.55, 1, 1))
item(213, "Oak with hollows", "e9c024b525c42db11baf3232599880b469b182c7882c3aa2e8eedf4987e57954", STILL, grade=lambda c: c**0.75 * (1.20, 0.95, 0.78))
item(214, "Skull in a wall", "337f30e159e7fd76dbb68cada8207c2b4fa4c068e251e6bf0e645ccecfd31567", turn(Z, 30))
item(215, "Mask of the battlements", "38f56712d45c2e49194d88a08fe0547a30ef47a2f1a371dcea71a582a9f83aea", STILL, stretch=(1, 1, 0.65))
item(216, "Globe plant", "4d1d4cc4454e86a2cb685f37bba2c03d50d84d24faf820ada06de2eda8af67fa", STILL)
item(217, "Star flower", "b11015221d70cc01c4a8d4545ab2f8f260471887027039f875243a4408ec4ad8", STILL, stretch=(1, 1, 0.8))
item(218, "Toadstools", "baae794bb81030cd89b386cb13621eb51164c2c639159fb8a4aba66bd18f80ed", STILL)
item(219, "Entwined tree", "dbddf811fb1a6344a8fc3418dd411f095cf014151f74899c59fc8f0277bbe0f4", STILL, grade=lambda c: c**0.8 * (1.0, 0.94, 0.76))
item(220, "Leg of a stone gate", "2d27b00af470dae2a6c8e63e25938f04c2961bb278acc3c09cf6eb7bd7ca4cf2", STILL, stretch=(1, 0.69, 0.95), grade=lambda c: 1.35 * c**0.85 * (0.97, 1.0, 1.02))
item(221, "Capstone", "5a9ee17279ba985dea05a260fd31fed2814dff188fa5a8b94179e549d0e390d6", turn(Y, 90), stretch=(0.84, 0.43, 0.36), grade=lambda c: 1.35 * c**0.85 * (0.97, 1.0, 1.02))
