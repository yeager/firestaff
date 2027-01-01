#!/usr/bin/env python3
"""Render the Modern pictures of carried objects from the item models.

Each picture stands in for one 16x16 object icon of DM1 and CSB in the
hands, the backpack and under the pointer. A row names the model, the side it
is seen from, the turn in the picture, and the footprint of the original icon
(left, top, right, bottom in icon pixels), which the model fills.

Needs Blender's Python module (pip install bpy). The GLB files are not in Git.

    python3 tools/render_dm1_item_pictures.py GLB_DIR OUT_DIR [ICON ...]
"""
import math
import random
import sys
import zlib
from pathlib import Path

SIDE = 192
UNIT = SIDE / 16

# Views: front (from -Y), side (from +X, +Y to the right), top (from +Z).
FRONT, SIDE_ON, TOP = "front", "side", "top"

STEEL = dict(grey=1.0, tint=(0.95, 0.97, 1.0), metal=0.85, rough=0.32)
GOLD = dict(grey=1.0, tint=(1.0, 0.62, 0.13), metal=1.0, rough=0.3)
BROWN = dict(grey=1.0, tint=(0.42, 0.17, 0.05), metal=0.0, rough=0.7)
BLACK = dict(grey=1.0, tint=(0.035, 0.035, 0.04), metal=0.3, rough=0.45)
DARC = dict(grey=1.0, tint=(0.07, 0.07, 0.08), metal=0.8, rough=0.35)
LYTE = dict(grey=1.0, tint=(0.98, 0.98, 0.95), metal=0.55, rough=0.3, lift=0.35)
WOOD = (1.25, 0.98, 0.62)
WORN = (2, 0, 13, 15)
PLATE = dict(grey=1.0, tint=(0.62, 0.64, 0.67), metal=0.7, rough=0.3, lift=0.35)
SILVER = dict(grey=1.0, tint=(1.15, 1.17, 1.2), metal=0.9, rough=0.25)


def part(low, high, **look):
    """Repaint the slice low..high of the model's long side (0 to 1)."""
    return (low, high, look)


def sword(*extra, **options):
    return dict(parts=list(extra), **options)


GRIP = part(0.0, 0.2, **BROWN)
HILT = part(0.2, 0.3, **SILVER)
SLIM = dict(align=True, thick=1.5)
POLE = dict(thick=1.7)
FULL = (0, 0, 15, 15)
CORNER = (1.0, -0.55, 0.5)

# icon: (model, view, turn, (left, top, right, bottom), options)
# A turn of 45 points a model's +Y end to the upper right.
PICTURES = {
    0: ("compass", TOP, 90, (0, 0, 15, 15), dict(needle=0)),
    1: ("compass", TOP, 90, (0, 0, 15, 15), dict(needle=90)),
    2: ("compass", TOP, 90, (0, 0, 15, 15), dict(needle=180)),
    3: ("compass", TOP, 90, (0, 0, 15, 15), dict(needle=270)),
    4: ("torch", SIDE_ON, 45, (1, 3, 12, 15), dict(thick=1.5, gain=1.5)),
    5: ("torch", SIDE_ON, 45, (1, 3, 12, 15), dict(thick=1.5, gain=1.5, flame=0.3)),
    6: ("torch", SIDE_ON, 45, (1, 3, 12, 15), dict(thick=1.5, gain=1.5, flame=0.65)),
    7: ("torch", SIDE_ON, 45, (1, 3, 12, 15), dict(thick=1.5, gain=1.5, flame=1.0)),
    8: ("waterskin", TOP, 145, FULL, dict(thick=0.62, tint=(0.95, 0.68, 0.48), drop=True)),
    9: ("waterskin", TOP, 145, FULL, dict(size=1.1, tint=(1.35, 1.0, 0.75))),
    10: ("gold-necklace", TOP, -90, (2, 0, 13, 15), dict(swell=1.5, gain=1.6, swap=(0.62, 1.3))),
    11: ("gold-necklace", TOP, -90, (2, 0, 13, 15), dict(swell=1.5, gain=1.6)),
    12: ("moonstone-necklace", TOP, -90, (2, 0, 13, 15), dict(axis=0, swell=2.2, grey=1, gain=0.9, parts=[part(0.86, 1, grey=1.0, tint=(0.3, 0.3, 0.32), metal=0.8, rough=0.35)])),
    13: ("moonstone-necklace", TOP, -90, (2, 0, 13, 15), dict(axis=0, swell=2.2, grey=1, gain=1.2, parts=[part(0.86, 1, **LYTE)], halo=(0.5, 0.80, (1.0, 1.0, 0.92), 0.36))),
    14: ("flamitt", SIDE_ON, 145, (1, 1, 14, 14), dict(gain=1.4)),
    15: ("flamitt", SIDE_ON, 145, (1, 1, 14, 14), dict(gain=1.3, aura=(1.0, 0.35, 0.05))),
    16: ("made-ring", FRONT, 0, (1, 3, 11, 11), dict(metal=(1.0, 0.62, 0.13), stone=(0.01, 0.01, 0.012))),
    17: ("made-ring", FRONT, 0, (1, 3, 11, 11), dict(metal=(1.0, 0.62, 0.13), stone=(0.8, 0.01, 0.01), halo=(0.36, 0.36, (1.0, 0.1, 0.05)))),
    18: ("made-ring", FRONT, 0, (3, 2, 12, 11), dict(metal=(0.5, 0.51, 0.53), stone=(0.12, 0.12, 0.13), tall=True)),
    19: ("made-ring", FRONT, 0, (3, 2, 12, 11), dict(metal=(1.0, 0.62, 0.13), stone=(0.0, 0.35, 0.9), tall=True, halo=(0.47, 0.3, (0.2, 0.85, 1.0)))),
    20: ("dragon-spit-single", SIDE_ON, 45, (1, 1, 15, 15), dict(thick=2.4, parts=[part(0, 0.86, **BROWN), part(0.86, 1, **SILVER)])),
    21: ("dragon-spit-single", SIDE_ON, 45, (1, 1, 15, 15), dict(thick=2.4, parts=[part(0, 0.86, **BROWN), part(0.86, 1, grey=1.0, tint=(1.0, 0.12, 0.02), metal=0.2, rough=0.3)], diagonal=True, halo=(0.88, 0.14, (1.0, 0.45, 0.05)))),
    22: ("dragon-spit-single", SIDE_ON, 45, (1, 1, 15, 15), dict(thick=2.4, parts=[part(0, 0.86, **BROWN), part(0.86, 1, **GOLD)], diagonal=True, halo=(0.88, 0.14, (1.0, 0.85, 0.2)))),
    23: ("sword", SIDE_ON, 45, FULL, sword(GRIP, HILT, thick=1.3)),
    24: ("sword", SIDE_ON, 45, FULL, sword(GRIP, HILT, thick=1.3, sparks=(0.2, 0.95, 1.0))),
    25: ("longsword", SIDE_ON, 45, FULL, dict(align=True, thick=2.0, gain=1.2, parts=[part(0.23, 0.3, **GOLD), part(0.0, 0.05, **GOLD)])),
    26: ("longsword", SIDE_ON, 45, FULL, dict(align=True, thick=2.0, parts=[part(0.3, 1, grey=1.0, tint=(1.0, 0.02, 0.01), metal=0.3, rough=0.3), part(0.23, 0.3, **GOLD)], glow=(1.0, 0.1, 0.02))),
    27: ("firestaff", SIDE_ON, 45, (0, 2, 13, 15), dict(thick=1.6, gain=1.5)),
    28: ("firestaff-complete", SIDE_ON, 45, FULL, dict(thick=1.6, gain=1.5, diagonal=True, halo=(0.9, 0.09, (0.3, 0.95, 1.0)), sidefire=0.78)),
    30: ("open-scroll", SIDE_ON, 0, FULL, dict(gain=1.3)),
    31: ("parchment-scroll", SIDE_ON, 0, (0, 4, 15, 11), dict(thick=1.5, gain=1.35)),
    32: ("dagger", SIDE_ON, 45, (1, 6, 9, 14), dict(size=1.25, gain=1.2, parts=[part(0.28, 0.37, **SILVER)])),
    33: ("sword", SIDE_ON, 45, FULL, sword(GRIP, HILT, widen=1.9, thick=1.15)),
    34: ("longsword", SIDE_ON, 45, FULL, dict(SLIM, parts=[part(0.0, 0.23, **BROWN), part(0.23, 0.3, **SILVER)])),
    35: ("longsword", SIDE_ON, 45, FULL, dict(align=True, thick=0.85, parts=[part(0.05, 0.23, **BROWN), part(0.0, 0.05, **GOLD), part(0.23, 0.3, **GOLD)])),
    36: ("sword", SIDE_ON, 45, FULL, sword(part(0, 0.3, **GOLD), bend=0.42, widen=1.5, thick=1.4, bend_from=0.2)),
    37: ("sword", SIDE_ON, 45, FULL, sword(part(0, 0.25, **BLACK), part(0.25, 0.3, **SILVER), bend=0.36, widen=1.4, thick=1.4, bend_from=0.2)),
    38: ("sword", SIDE_ON, 45, FULL, sword(part(0.04, 0.2, **BROWN), part(0, 0.04, **GOLD), part(0.2, 0.3, **GOLD), thick=1.25)),
    39: ("sword", SIDE_ON, 45, FULL, sword(GRIP, HILT, part(0.3, 1.0, grey=1.0, tint=(0.35, 0.85, 1.0), metal=0.7, rough=0.15), thick=1.3)),
    40: ("vorpal-blade", SIDE_ON, 45, (1, 1, 15, 15), dict(gain=1.5, thick=1.2)),
    41: ("longsword", SIDE_ON, 45, FULL, dict(align=True, thick=1.9, parts=[part(0.0, 0.23, **BLACK), part(0.23, 0.3, **SILVER)])),
    42: ("axe", SIDE_ON, 225, (1, 0, 14, 15), dict(thick=1.5, parts=[part(0, 0.27, **SILVER), part(0.27, 0.97, **BROWN)])),
    43: ("axe", SIDE_ON, 225, (0, 0, 14, 15), dict(thick=1.5, parts=[part(0, 0.27, **BLACK), part(0.27, 0.97, **BROWN)])),
    44: ("mace", SIDE_ON, 45, FULL, dict(tint=WOOD, gain=1.4)),
    45: ("mace", SIDE_ON, 45, FULL, dict(parts=[part(0.66, 1, **SILVER), part(0, 0.62, **BROWN)])),
    46: ("morning-star", SIDE_ON, 45, (0, 0, 14, 15), dict(gain=1.5, thick=1.25)),
    47: ("club", SIDE_ON, 45, FULL, dict(tint=WOOD, gain=1.7, thick=1.3)),
    48: ("stone-club", SIDE_ON, 225, FULL, dict(gain=1.3)),
    49: ("bow", SIDE_ON, 45, FULL, dict(tint=WOOD, gain=1.7)),
    50: ("crossbow", TOP, 180, FULL, dict(thick=1.5, tint=WOOD, gain=1.5)),
    51: ("arrow", SIDE_ON, 45, (1, 3, 12, 14), dict(thick=1.5, gain=1.4)),
    52: ("slayer", SIDE_ON, 225, (1, 2, 13, 15), dict(thick=1.3, gain=1.3)),
    53: ("made-sling", FRONT, 0, (1, 2, 14, 15), {}),
    54: ("rock", SIDE_ON, 180, (2, 6, 13, 13), dict(size=1.05, gain=1.3)),
    55: ("poison-dart", SIDE_ON, 45, (1, 1, 14, 15), dict(gain=1.2)),
    56: ("throwing-star", SIDE_ON, 0, FULL, dict(gain=1.2)),
    57: ("stick", SIDE_ON, 45, (1, 1, 14, 15), dict(tint=WOOD, thick=1.6, gain=1.9)),
    58: ("staff", SIDE_ON, 45, FULL, dict(POLE, tint=WOOD, gain=1.7, wave=0.03)),
    59: ("wand", SIDE_ON, 45, (4, 4, 11, 12), dict(gain=1.5)),
    60: ("wand", SIDE_ON, 45, (4, 4, 11, 12), dict(parts=[part(0.1, 0.9, **LYTE), part(0.9, 1, grey=1.0, tint=(0, 0.8, 0.95), rough=0.2), part(0, 0.1, grey=1.0, tint=(0, 0.8, 0.95), rough=0.2)])),
    61: ("staff", SIDE_ON, 45, FULL, dict(POLE, tint=WOOD, gain=1.7, parts=[part(0, 0.11, **SILVER)])),
    62: ("staff", SIDE_ON, 45, FULL, dict(POLE, tint=WOOD, gain=1.7, parts=[part(0.9, 1, **GOLD), part(0.72, 0.8, **GOLD)])),
    63: ("staff", SIDE_ON, 45, FULL, dict(POLE, tint=WOOD, gain=1.7, wave=0.075, waves=2.2)),
    64: ("conduit", SIDE_ON, 45, FULL, dict(thick=1.4, gain=1.4)),
    65: ("dragon-spit-single", SIDE_ON, 45, (1, 3, 12, 14), dict(thick=2.4, parts=[part(0.86, 1, grey=1.0, tint=(1.0, 0.2, 0.02), metal=0.2, rough=0.3)])),
    66: ("sceptre-of-lyf", SIDE_ON, 45, (1, 1, 14, 14), dict(thick=1.35, gain=1.5)),
    67: ("wrap-robe-top", SIDE_ON, 0, FULL, dict(grey=1, tint=(0.8, 0.8, 0.82), gain=1.1)),
    68: ("wrap-robe-top", SIDE_ON, 0, FULL, dict(grey=1, tint=(1.25, 1.2, 1.1), gain=1.3)),
    69: ("wrap-robe-top", SIDE_ON, 0, FULL, dict(grey=1, tint=(0.05, 0.12, 0.75), gain=2.2)),
    70: ("linen-tunic", SIDE_ON, 0, FULL, dict(grey=1, tint=(1.3, 1.3, 1.25), gain=1.1)),
    71: ("leather-jerkin", SIDE_ON, 0, FULL, dict(grey=1, tint=(0.18, 0.75, 0.10), gain=3.2)),
    72: ("leather-jerkin", SIDE_ON, 0, FULL, dict(gain=1.5)),
    73: ("linen-tunic", SIDE_ON, 0, FULL, dict(grey=1, tint=(0.04, 0.2, 1.0), gain=1.1)),
    74: ("wrap-robe-top", SIDE_ON, 0, FULL, dict(grey=1, tint=(1.0, 1.0, 1.0), gain=1.9)),
    75: ("mail-shirt", SIDE_ON, 0, FULL, dict(gain=1.2)),
    76: ("mail-shirt", SIDE_ON, 0, FULL, dict(parts=[part(0, 1, **LYTE)])),
    77: ("torso-plate", TOP, 0, (2, 0, 13, 15), dict()),
    78: ("torso-plate", TOP, 0, (2, 0, 13, 15), dict(parts=[part(0, 1, **LYTE)])),
    79: ("torso-plate", TOP, 0, (2, 0, 13, 15), dict(parts=[part(0, 1, **DARC)])),
    80: ("fur-cape", SIDE_ON, 0, FULL, dict(gain=1.5)),
    81: ("fur-cape", SIDE_ON, 0, FULL, dict(grey=1, tint=(0.16, 0.15, 0.17), gain=1.2)),
    82: ("hide-loincloth", SIDE_ON, 0, (1, 0, 14, 9), dict(gain=1.5)),
    83: ("robe-skirt", SIDE_ON, 0, (1, 0, 14, 15), dict(grey=1, tint=(0.8, 0.8, 0.82), gain=1.1)),
    84: ("robe-skirt", SIDE_ON, 0, (1, 0, 14, 15), dict(grey=1, tint=(1.25, 1.2, 1.1), gain=1.3, axis=2, parts=[part(0, 0.09, **GOLD)])),
    85: ("robe-skirt", SIDE_ON, 0, (1, 0, 14, 15), dict(grey=1, tint=(1.0, 1.0, 1.0), gain=3.2)),
    86: ("robe-skirt", SIDE_ON, 0, (1, 0, 14, 15), dict(grey=1, tint=(0.04, 0.12, 0.8), gain=2.0, axis=2, parts=[part(0, 0.07, **GOLD)])),
    87: ("cloth-trousers", SIDE_ON, 0, (1, 0, 14, 15), dict(grey=1, tint=(0.08, 0.55, 0.06), gain=1.2)),
    88: ("cloth-trousers", SIDE_ON, 0, (1, 0, 14, 15), dict(grey=1, tint=(0.42, 0.18, 0.06), gain=1.1)),
    89: ("cloth-trousers", SIDE_ON, 0, (1, 0, 14, 15), dict(grey=1, tint=(0.04, 0.16, 0.8), gain=1.1)),
    90: ("cloth-trousers", SIDE_ON, 0, (1, 0, 14, 15), dict(grey=1, tint=(1.0, 1.0, 1.0), gain=1.5, axis=2, parts=[part(0.9, 1, grey=1.0, tint=(0.8, 0.02, 0.02), rough=0.6)])),
    91: ("mail-leggings", SIDE_ON, 0, (1, 0, 14, 15), dict(gain=1.2)),
    92: ("mail-leggings", SIDE_ON, 0, (1, 0, 14, 15), dict(parts=[part(0, 1, **LYTE)])),
    93: ("plate-legs", SIDE_ON, 0, (1, 0, 14, 15), dict(parts=[part(0, 1, **PLATE)], crop=0.2)),
    94: ("plate-legs", SIDE_ON, 0, (1, 0, 14, 15), dict(crop=0.2, parts=[part(0, 1, **LYTE)])),
    95: ("plate-legs", SIDE_ON, 0, (1, 0, 14, 15), dict(crop=0.2, parts=[part(0, 1, **DARC)])),
    96: ("horned-helmet", SIDE_ON, 0, (1, 0, 14, 14), dict(gain=1.2)),
    97: ("barbute-helmet", SIDE_ON, 0, (1, 0, 14, 15), dict(gain=1.1)),
    98: ("barbute-helmet", SIDE_ON, 0, (1, 0, 14, 15), dict(parts=[part(0, 1, **LYTE)])),
    99: ("mail-curtain-helmet", SIDE_ON, 0, (1, 0, 14, 15), dict(gain=1.2)),
    100: ("closed-helmet", SIDE_ON, 0, (1, 0, 14, 15), {}),
    101: ("crested-helm", SIDE_ON, 0, (1, 0, 14, 15), dict(axis=2, parts=[part(0, 1, **LYTE), part(0.82, 1, grey=1.0, tint=(0.0, 0.7, 0.85), rough=0.3)])),
    102: ("crested-helm", SIDE_ON, 0, (1, 0, 14, 15), dict(axis=2, parts=[part(0, 1, **DARC), part(0.82, 1, grey=1.0, tint=(0.8, 0.01, 0.01), rough=0.3)])),
    103: ("jewel-crown", FRONT, 0, (1, 3, 14, 11), dict(size=1.25, gain=1.4, swap=(0.36, 0.9))),
    104: ("jewel-crown", FRONT, 0, (1, 3, 14, 11), dict(size=1.25, gain=1.4)),
    105: ("round-shield", SIDE_ON, 0, (4, 4, 11, 11), dict(parts=[part(0, 1, **SILVER)])),
    106: ("round-shield", SIDE_ON, 0, (1, 1, 14, 14), dict(gain=1.9)),
    107: ("round-shield", SIDE_ON, 0, (1, 1, 14, 14), dict(parts=[part(0, 1, **STEEL)])),
    108: ("heater-shield", SIDE_ON, 0, (1, 0, 14, 15), dict(parts=[part(0, 1, **BROWN)], planks=True)),
    109: ("heater-shield", SIDE_ON, 0, (1, 0, 14, 15), dict(parts=[part(0, 1, **PLATE)])),
    110: ("heater-shield", SIDE_ON, 0, (1, 0, 14, 15), dict(parts=[part(0, 0.5, **LYTE), part(0.5, 1, grey=1.0, tint=(0.0, 0.55, 0.75), metal=0.3, rough=0.25)])),
    111: ("heater-shield", SIDE_ON, 0, (1, 0, 14, 15), dict(parts=[part(0, 1, **DARC)], mark=(0.85, 0.02, 0.02))),
    112: ("sandals", (0.1, -0.5, 1.0), 0, (0, 5, 15, 15), dict(gain=1.7, size=1.15)),
    113: ("tall-leather-boots", SIDE_ON, 0, FULL, dict(gain=1.5)),
    114: ("tall-leather-boots", SIDE_ON, 0, FULL, dict(grey=1, tint=(0.14, 0.14, 0.15), gain=1.2)),
    115: ("mail-leggings", SIDE_ON, 0, FULL, dict(grey=1, gain=0.75)),
    116: ("plate-boots", SIDE_ON, 0, FULL, dict(parts=[part(0, 1, **PLATE)])),
    117: ("plate-boots", SIDE_ON, 0, FULL, dict(parts=[part(0, 1, **LYTE)])),
    118: ("plate-boots", SIDE_ON, 0, FULL, dict(parts=[part(0, 1, **DARC)])),
    119: ("elven-boots", FRONT, 0, (1, 4, 14, 15), dict(gain=1.6)),
    120: ("gold-necklace", TOP, -90, (2, 0, 13, 15), dict(swell=1.5, gain=1.6, swap=(0.0, 0.0))),
    121: ("gold-necklace", TOP, -90, (2, 0, 13, 15), dict(gain=1.6, cross=True)),
    122: ("moonstone-necklace", TOP, -90, (2, 0, 13, 15), dict(axis=0, swell=2.0, grey=1, gain=1.5, parts=[part(0.86, 1, grey=1.0, tint=(0.02, 0.5, 0.06), metal=0.0, rough=0.1)])),
    123: ("gold-necklace", TOP, -90, (2, 0, 13, 15), dict(swell=1.5, keep=True, tint=(0.05, 0.05, 0.055), grey=1, gain=1.3)),
    124: ("cord-pendant", TOP, -90, (2, 0, 13, 15), dict(swell=1.5, tint=(1.0, 0.45, 0.35), gain=1.5)),
    125: ("coin", SIDE_ON, 0, (3, 3, 12, 12), dict(parts=[part(0, 1, grey=1.0, tint=(1.0, 0.42, 0.14), metal=0.9, rough=0.35, lift=0.25)])),
    126: ("coin", SIDE_ON, 0, (3, 3, 12, 12), dict(parts=[part(0, 1, grey=1.0, tint=(0.95, 0.96, 1.0), metal=0.9, rough=0.35, lift=0.25)])),
    127: ("coin", SIDE_ON, 0, (3, 3, 12, 12), dict(parts=[part(0, 1, grey=1.0, tint=(1.0, 0.78, 0.18), metal=0.9, rough=0.35, lift=0.25)])),
    128: ("boulder", FRONT, 0, (0, 2, 15, 14), dict(gain=1.2)),
    129: ("made-gem", FRONT, 0, (1, 2, 14, 13), dict(stone=(0.0, 0.25, 0.95))),
    130: ("made-gem", FRONT, 0, (1, 2, 14, 13), dict(stone=(1.0, 0.3, 0.0))),
    131: ("made-gem", FRONT, 0, (1, 2, 14, 13), dict(stone=(0.0, 0.6, 0.06))),
    132: ("jewel-box", CORNER, 0, (1, 0, 14, 15), dict(tint=(0.10, 0.34, 1.0), gain=1.5)),
    133: ("jewel-box", CORNER, 0, (1, 0, 14, 15), dict(tint=(0.10, 0.75, 0.13), gain=1.5)),
    134: ("dawn-mirror", TOP, -40, FULL, dict(gain=1.6)),
    135: ("horn-of-fear", SIDE_ON, 28, (1, 2, 15, 13), dict(gain=1.9, mirror=True)),
    136: ("rope-coil", TOP, 0, (1, 1, 14, 15), dict(gain=1.4)),
    137: ("rabbit-foot", TOP, 30, (1, 1, 14, 15), dict(gain=1.1)),
    138: ("ember-stone", FRONT, 0, (3, 2, 12, 12), dict(gain=2.2, halo=(0.5, 0.47, (0.25, 0.9, 1.0), 0.5))),
    139: ("choker", (1.0, 0.0, 0.35), 0, (1, 2, 14, 10), dict(gain=1.2, size=1.1)),
    140: ("crested-helm", SIDE_ON, 0, (1, 0, 14, 15), dict(axis=2, parts=[part(0.82, 1, **GOLD)])),
    141: ("mail-shirt", SIDE_ON, 0, FULL, dict(axis=2, parts=[part(0, 1, **LYTE), part(0.3, 0.62, grey=0.9, tint=(0.25, 0.75, 1.0), metal=0.4, rough=0.3)])),
    142: ("plate-legs", SIDE_ON, 0, (1, 0, 14, 15), dict(crop=0.2, axis=2, parts=[part(0, 1, **PLATE), part(0.34, 0.44, grey=1.0, tint=(0.8, 0.03, 0.02), metal=0.3, rough=0.3), part(0.66, 0.74, grey=1.0, tint=(0.8, 0.03, 0.02), metal=0.3, rough=0.3)])),
    143: ("crossbow", TOP, 180, FULL, dict(thick=1.5, parts=[part(0.0, 1.0, grey=0.8, tint=(1.0, 0.72, 0.25), metal=0.5, rough=0.3)])),
    144: ("chest", (1.0, -0.4, 0.5), 0, (0, 3, 15, 15), dict(gain=1.5)),
    145: ("chest", (1.0, -0.4, 0.5), 0, (0, 0, 15, 15), dict(gain=1.5, lid=True)),
    146: ("ash-heap", FRONT, 0, (1, 8, 14, 14), dict(gain=1.3, size=1.1)),
    147: ("bone-heap", TOP, 180, (1, 0, 15, 15), dict(gain=1.1)),
    151: ("round-flask", FRONT, 0, (2, 0, 13, 15), dict(glass=(0.01, 0.42, 0.03), ink=(0.02, 0.02, 0.02), rune="##### .#.#. ..#.. .#.#. #####")),
    163: ("tall-flask", FRONT, 0, (1, 0, 14, 15), dict(glass=(0.01, 0.10, 0.85))),
    167: ("round-flask", FRONT, 0, (2, 0, 13, 15), dict(glass=(0.85, 0.02, 0.01), ink=(0.02, 0.02, 0.02), rune="#...# #..## #.#.# ##..# #...#")),
    168: ("apple", FRONT, 0, (1, 0, 14, 15), dict(tint=(1.15, 0.7, 0.62), gain=1.35)),
    169: ("corn", TOP, -45, (1, 0, 14, 15), dict(gain=1.15)),
    170: ("bread", (0.75, -0.85, 0.5), 0, (0, 1, 15, 14), dict(gain=1.5)),
    171: ("cheese", (0.2, -1.0, 1.0), 0, (1, 2, 14, 13), dict(tint=(1.35, 0.72, 0.36), gain=1.5)),
    172: ("fungus-slice", (0.7, 0.75, 0.15), 0, (1, 1, 14, 14), dict(gain=1.9, tint=(0.75, 1.3, 0.8))),
    173: ("worm-slice", (0.2, -1.0, 1.0), 0, (1, 1, 14, 14), dict(gain=1.6)),
    174: ("drumstick", TOP, 135, (1, 0, 14, 15), dict(gain=1.4)),
    175: ("raw-steak", TOP, 180, (2, 2, 14, 14), dict(gain=1.2)),
    192: ("lock-picks", TOP, -45, FULL, dict(gain=1.5)),
    193: ("magnifier", TOP, 225, (0, 1, 14, 15), dict(gain=1.1)),
    194: ("boot-of-speed", (0.75, -0.65, 0.1), 0, (0, 4, 8, 15), dict(twin=True)),
    195: ("tall-flask", FRONT, 0, (1, 0, 14, 15), dict(glass=(0.62, 0.68, 0.70), empty=True)),
    196: ("gold-halter", TOP, -90, (1, 0, 14, 10), dict(gain=1.5)),
    197: ("ember-stone", FRONT, 0, (4, 4, 11, 11), dict(parts=[part(0, 1, grey=1.0, tint=(1.0, 0.8, 0.1), metal=0.2, rough=0.4)], halo=(0.5, 0.5, (1.0, 0.85, 0.15), 0.5))),
}
PICTURES[198] = PICTURES[147]
RUNES = (
    ".###. #.#.# .###. .#.#. ..#..", "#...# #..## #.#.# ##..# #...#",
    "..#.. ..... #...# #...# .###.", "....# ...#. #.#.. .#... #.#..",
    ".#..# ..#.. ..##. .#..# .#...", "..#.. ##### ..#.. ..#.. .###.",
    "##### .#.#. ..#.. .#.#. #####", "....# ...## ..#.# .#..# #####",
    "##### #.#.# ##### #.#.# #####", "####. ....# #...# #.... .####",
    ".##.# #..#. ..... .##.# #..#.")
for n, rune in enumerate(RUNES):
    PICTURES[152 + n] = ("tall-flask", FRONT, 0, (1, 0, 14, 15), dict(glass=(0.01, 0.10, 0.85), rune=rune))
IRON_KEY, GOLD_KEY = (0.52, 0.53, 0.55), (1.0, 0.64, 0.14)
for n, (bow, stone) in enumerate((
        ("round", None), ("barred", None), ("solid", None), ("square", None), ("stone", (0.0, 0.5, 0.75)),
        ("cross", None), ("half", (0.01, 0.01, 0.012)), ("skull", None),
        ("letter", None), ("wings", None), ("stone", (0.05, 0.55, 0.6)), ("stone", (0.01, 0.05, 0.8)),
        ("stone", (0.0, 0.45, 0.04)), ("star", (0.8, 0.01, 0.01)), ("sun", None), ("master", (0.01, 0.01, 0.012)))):
    PICTURES[176 + n] = ("made-key", FRONT, 0, (0, 3, 15, 11),
                         dict(metal=IRON_KEY if n < 8 else GOLD_KEY, bow=bow, stone=stone, cut=n))


def scene_for(samples):
    import bpy
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s = bpy.context.scene
    s.render.engine = "CYCLES"
    s.cycles.device = "CPU"
    s.cycles.samples = samples
    s.cycles.use_denoising = True
    s.cycles.seed = 1
    s.render.film_transparent = True
    s.render.resolution_x = s.render.resolution_y = SIDE * 2
    s.render.image_settings.file_format = "PNG"
    s.render.image_settings.color_mode = "RGBA"
    s.view_settings.view_transform = "Standard"
    s.view_settings.exposure = 0.22
    world = bpy.data.worlds.new("w")
    s.world = world
    world.use_nodes = True
    # A soft room with a bright upper left, so that metal has something to mirror.
    nodes, links = world.node_tree.nodes, world.node_tree.links
    back = nodes["Background"]
    coord = nodes.new("ShaderNodeTexCoord")
    dot = nodes.new("ShaderNodeVectorMath")
    dot.operation = "DOT_PRODUCT"
    dot.inputs[1].default_value = (-0.55, 0.62, 0.56)
    ramp = nodes.new("ShaderNodeValToRGB")
    ramp.color_ramp.elements[0].position = 0.0
    ramp.color_ramp.elements[0].color = (0.10, 0.11, 0.13, 1)
    ramp.color_ramp.elements[1].position = 1.0
    ramp.color_ramp.elements[1].color = (1.9, 1.85, 1.75, 1)
    middle = ramp.color_ramp.elements.new(0.55)
    middle.color = (0.45, 0.46, 0.48, 1)
    links.new(coord.outputs["Generated"], dot.inputs[0])
    links.new(dot.outputs["Value"], ramp.inputs[0])
    links.new(ramp.outputs[0], back.inputs[0])
    return s


def repaint(mesh_object, parts, axis=1):
    """Change colour and finish along the long side through vertex colours."""
    import bpy
    me = mesh_object.data
    ys = [v.co[axis] for v in me.vertices]
    low, high = min(ys), max(ys)
    for slot in me.materials:
        tree = slot.node_tree
        bsdf = next(n for n in tree.nodes if n.type == "BSDF_PRINCIPLED")
        geo = tree.nodes.new("ShaderNodeAttribute")
        geo.attribute_name = "along"
        source = bsdf.inputs["Base Color"].links[0].from_socket if bsdf.inputs["Base Color"].links else None
        if source is None:
            continue
        for a, b, look in parts:
            inside = tree.nodes.new("ShaderNodeMath")
            inside.operation = "COMPARE"
            inside.inputs[1].default_value = (a + b) / 2
            inside.inputs[2].default_value = (b - a) / 2
            tree.links.new(geo.outputs["Fac"], inside.inputs[0])
            grey = tree.nodes.new("ShaderNodeHueSaturation")
            grey.inputs["Saturation"].default_value = 1 - look.get("grey", 0)
            tree.links.new(source, grey.inputs["Color"])
            # Lift the grey picture to mid level, keeping its grain.
            lift = tree.nodes.new("ShaderNodeMixRGB")
            lift.inputs[0].default_value = look.get("lift", 0.6)
            lift.inputs[2].default_value = (0.75, 0.75, 0.75, 1)
            tree.links.new(grey.outputs[0], lift.inputs[1])
            tint = tree.nodes.new("ShaderNodeMixRGB")
            tint.blend_type = "MULTIPLY"
            tint.inputs[0].default_value = 1
            tint.inputs[2].default_value = (*look.get("tint", (1, 1, 1)), 1)
            tree.links.new(lift.outputs[0], tint.inputs[1])
            mix = tree.nodes.new("ShaderNodeMixRGB")
            tree.links.new(inside.outputs[0], mix.inputs[0])
            tree.links.new(source, mix.inputs[1])
            tree.links.new(tint.outputs[0], mix.inputs[2])
            source = mix.outputs[0]
            for key, name in (("metal", "Metallic"), ("rough", "Roughness")):
                if key not in look:
                    continue
                socket = bsdf.inputs[name]
                old = socket.links[0].from_socket if socket.links else None
                m = tree.nodes.new("ShaderNodeMixRGB")
                tree.links.new(inside.outputs[0], m.inputs[0])
                if old:
                    tree.links.new(old, m.inputs[1])
                else:
                    m.inputs[1].default_value = (socket.default_value,) * 3 + (1,)
                m.inputs[2].default_value = (look[key],) * 3 + (1,)
                tree.links.new(m.outputs[0], socket)
        tree.links.new(source, bsdf.inputs["Base Color"])
    along = me.attributes.new("along", "FLOAT", "POINT")
    span = (high - low) or 1
    along.data.foreach_set("value", [(y - low) / span for y in ys])


def recolour(mesh_object, options):
    """Edit the colour picture itself: gain, tint, grey, and one hue for another."""
    import numpy as np
    names = ("gain", "tint", "grey", "swap")
    if not any(k in options for k in names):
        return
    for slot in mesh_object.data.materials:
        bsdf = next(n for n in slot.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
        links = bsdf.inputs["Base Color"].links
        node = links[0].from_node if links else None
        while node is not None and node.type != "TEX_IMAGE":
            node = next((i.links[0].from_node for i in node.inputs if i.links), None)
        if node is None:
            continue
        picture = node.image
        flat = np.empty(len(picture.pixels), np.float32)
        picture.pixels.foreach_get(flat)
        q = flat.reshape(-1, 4)
        c = q[:, :3] ** 2.2
        big, small = c.max(1), c.min(1)
        centre, reach = options.get("swap_from", (0.0, 0.07))
        r, g, b = c.T
        d = np.maximum(big - small, 1e-6)
        hue = np.where(big == r, ((g - b) / d) % 6, np.where(big == g, (b - r) / d + 2, (r - g) / d + 4)) / 6
        near = np.abs((hue - centre + 0.5) % 1 - 0.5) < reach
        strong = near & (d / np.maximum(big, 1e-6) > (0.06 if "swap_from" in options else 0.75)) & (big > 0.02)
        out = c.copy()
        if "swap" in options:
            to, level = options["swap"]
            k = np.array([5, 3, 1]) + to * 6
            pure = 1 - np.clip(np.minimum(k % 6, 4 - k % 6), 0, 1)
            pure = pure * 0.94 + 0.03
            out[strong] = np.clip(big[strong, None] * level * pure, 0, 1)
        rest = ~strong if options.get("keep") or "swap" in options else np.ones(len(c), bool)
        part_ = out[rest]
        grey = options.get("grey", 0)
        part_ = part_ * (1 - grey) + part_.mean(1, keepdims=True) * grey
        if "tint" in options:
            part_ = part_ * np.array(options["tint"])
        out[rest] = part_ * options.get("gain", 1)
        q[:, :3] = np.clip(out, 0, 1) ** (1 / 2.2)
        picture.pixels.foreach_set(flat)
        picture.update()


def plain_material(name, colour, metal=0.0, rough=0.3, coat=0.0):
    import bpy
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    b = next(n for n in m.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    b.inputs["Base Color"].default_value = (*colour, 1)
    b.inputs["Metallic"].default_value = metal
    b.inputs["Roughness"].default_value = rough
    b.inputs["Coat Weight"].default_value = coat
    return m


def worn(material, amount=0.25, scale=9.0):
    """Uneven finish and fine dents for the models made here."""
    tree = material.node_tree
    b = next(n for n in tree.nodes if n.type == "BSDF_PRINCIPLED")
    noise = tree.nodes.new("ShaderNodeTexNoise")
    noise.inputs["Scale"].default_value = scale
    noise.inputs["Detail"].default_value = 6
    shade = tree.nodes.new("ShaderNodeMapRange")
    shade.inputs["To Min"].default_value = b.inputs["Roughness"].default_value - amount / 2
    shade.inputs["To Max"].default_value = b.inputs["Roughness"].default_value + amount
    tree.links.new(noise.outputs["Fac"], shade.inputs["Value"])
    tree.links.new(shade.outputs[0], b.inputs["Roughness"])
    bump = tree.nodes.new("ShaderNodeBump")
    bump.inputs["Strength"].default_value = 0.25
    bump.inputs["Distance"].default_value = 0.02
    tree.links.new(noise.outputs["Fac"], bump.inputs["Height"])
    tree.links.new(bump.outputs[0], b.inputs["Normal"])
    return material


def outline_solid(name, points, holes, depth, material, bevel=0.02):
    """A flat shape in the XZ plane with rounded edges, `holes` cut out."""
    import bpy
    curve = bpy.data.curves.new(name, "CURVE")
    curve.dimensions = "2D"
    curve.fill_mode = "BOTH"
    curve.extrude = depth / 2
    curve.bevel_depth = bevel
    curve.bevel_resolution = 3
    for ring in [points, *holes]:
        line = curve.splines.new("POLY")
        line.points.add(len(ring) - 1)
        for at, (x, y) in zip(line.points, ring):
            at.co = (x, y, 0, 1)
        line.use_cyclic_u = True
    o = bpy.data.objects.new(name, curve)
    o.rotation_euler = (math.pi / 2, 0, 0)
    o.data.materials.append(material)
    bpy.context.scene.collection.objects.link(o)
    return o


def circle(x, y, r, n=40, squash=1.0):
    return [(x + r * math.cos(2 * math.pi * i / n), y + squash * r * math.sin(2 * math.pi * i / n)) for i in range(n)]


def cut_stone(x, z, r, colour, lift=0.1, sides=8, squash=1.0):
    """A faceted stone set in the front of a key or a ring."""
    import bpy
    import bmesh
    bm = bmesh.new()
    rings = []
    for rr, y in ((r, 0.0), (r * 0.95, -lift * 0.6), (r * 0.6, -lift)):
        rings.append([bm.verts.new((x + rr * math.cos(2 * math.pi * (i + 0.5) / sides), y,
                                    z + squash * rr * math.sin(2 * math.pi * (i + 0.5) / sides))) for i in range(sides)])
    for low, high in zip(rings, rings[1:]):
        for i in range(sides):
            bm.faces.new((low[i], low[(i + 1) % sides], high[(i + 1) % sides], high[i]))
    bm.faces.new(rings[-1])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new("stone")
    bm.to_mesh(me)
    o = bpy.data.objects.new("stone", me)
    me.materials.append(plain_material("stone", colour, 0.0, 0.06, 1.0))
    bpy.context.scene.collection.objects.link(o)
    o.location.y = -0.05
    return o


def make_key(o):
    metal = worn(plain_material("metal", o["metal"], 1.0, 0.3))
    bow, stone = o["bow"], o["stone"]
    dark = plain_material("dark", (0.01, 0.01, 0.012), 0.0, 0.5)

    def box(x0, x1, z0, z1, depth=0.14, material=metal):
        return outline_solid("box", [(x0, z0), (x1, z0), (x1, z1), (x0, z1)], [], depth, material, 0.03)
    shaft = outline_solid("shaft", circle(0, 0, 0.19), [], 0.0, metal, 0.0)
    shaft.rotation_euler = (0, math.pi / 2, 0)
    shaft.data.extrude = 1.95
    shaft.location = (0.85, 0, 0)
    left = -1.7
    if bow in ("round", "barred"):
        outline_solid("bow", circle(left, 0, 0.78), [circle(left, 0, 0.50)], 0.14, metal, 0.05)
        if bow == "barred":
            box(left - 0.6, left + 0.6, -0.09, 0.09)
            box(left - 0.09, left + 0.09, -0.6, 0.6)
    elif bow == "solid":
        outline_solid("bow", circle(left, 0, 0.78), [], 0.2, metal, 0.08)
        outline_solid("boss", circle(left, 0, 0.35), [], 0.42, metal, 0.08)
    elif bow == "square":
        outline_solid("bow", [(left - .75, -.75), (left + .75, -.75), (left + .75, .75), (left - .75, .75)],
                      [[(left - .45, -.45), (left + .45, -.45), (left + .45, .45), (left - .45, .45)]], 0.16, metal, 0.05)
    elif bow == "letter":
        outline_solid("bow", [(left - .75, -.75), (left + .75, -.75), (left + .75, .75), (left - .75, .75)],
                      [[(left - .48, .11), (left + .45, .11), (left + .45, .48), (left - .48, .48)],
                       [(left - .48, -.48), (left + .45, -.48), (left + .45, -.11), (left - .48, -.11)]], 0.16, metal, 0.05)
    elif bow == "stone":
        outline_solid("bow", circle(left, 0, 0.8), [], 0.2, metal, 0.07)
        cut_stone(left, 0, 0.58, stone, 0.3).location.y = -0.14
    elif bow == "cross":
        for dx, dz in ((-.55, .55), (.35, .55), (-.55, -.55), (.35, -.55)):
            outline_solid("lobe", circle(left + dx, dz, 0.3), [], 0.18, metal, 0.05)
        outline_solid("centre", circle(left - 0.1, 0, 0.55), [], 0.26, metal, 0.08)
    elif bow == "half":
        ring = [(left + 1.2 * math.cos(t), 1.2 * math.sin(t)) for t in
                [(-math.pi / 2) + math.pi * i / 30 for i in range(31)]]
        outline_solid("bow", ring, [], 0.2, metal, 0.06)
        inner = [(left + 0.16 + 0.82 * math.cos(t), 0.82 * math.sin(t)) for t in
                 [(-math.pi / 2) + math.pi * i / 30 for i in range(31)]]
        outline_solid("face", inner, [], 0.34, plain_material("onyx", stone, 0.0, 0.08, 1.0), 0.05)
    elif bow == "skull":
        outline_solid("skull", circle(left, 0.15, 0.85), [], 0.3, metal, 0.12)
        box(left - 0.45, left + 0.45, -1.15, -0.4, 0.26)
        for dx in (-0.34, 0.34):
            outline_solid("eye", circle(left + dx, 0.12, 0.22), [], 0.66, dark, 0.0)
        for dx in (-0.2, 0.0, 0.2):
            box(left + dx - 0.025, left + dx + 0.025, -1.1, -0.62, 0.34, dark)
    elif bow == "wings":
        for z in (1, -1):
            wing = [(left + 0.9, 0.0), (left + 0.1, 0.35 * z), (left - 0.55, 1.15 * z), (left - 0.25, 1.2 * z),
                    (left + 0.1, 1.05 * z), (left + 0.75, 0.55 * z)]
            outline_solid("wing", wing if z < 0 else wing[::-1], [], 0.14, metal, 0.05)
        outline_solid("centre", circle(left + 0.3, 0, 0.42), [], 0.26, metal, 0.08)
    elif bow == "star":
        points = [(left + (1.15 if i % 2 == 0 else 0.72) * math.cos(math.pi * i / 4),
                   (1.15 if i % 2 == 0 else 0.72) * math.sin(math.pi * i / 4)) for i in range(8)]
        outline_solid("bow", points, [], 0.2, metal, 0.06)
        cut_stone(left, 0, 0.55, stone, 0.3, 4).location.y = -0.14
    elif bow == "sun":
        points = [(left + (1.1 if i % 2 == 0 else 0.5) * math.cos(math.pi * (i + 1) / 6),
                   (1.1 if i % 2 == 0 else 0.5) * math.sin(math.pi * (i + 1) / 6)) for i in range(12)]
        outline_solid("bow", points, [], 0.18, metal, 0.04)
        outline_solid("boss", circle(left, 0, 0.4), [], 0.4, metal, 0.08)
    elif bow == "master":
        outline_solid("bow", circle(left, 0, 0.85), [], 0.2, metal, 0.07)
        onyx = plain_material("onyx", stone, 0.0, 0.1, 1.0)
        box(left - 0.5, left + 0.5, -0.15, 0.15, 0.36, onyx)
        box(left - 0.15, left + 0.15, -0.5, 0.5, 0.36, onyx)
        box(1.15, 2.85, -0.42, 0.42, 0.1, plain_material("blue", (0.0, 0.5, 0.7), 0.3, 0.15, 1.0))
        box(1.1, 2.9, -0.12, 0.12, 0.3)
        return
    # Collar and bit. Every key has its own teeth.
    outline_solid("collar", circle(0, 0, 0.24), [], 0.0, metal, 0.02)
    box(-0.72, -0.54, -0.33, 0.33, 0.3)
    way = 1 if bow == "skull" else -1
    teeth = ((0.55, 1), (0.9, 1), (0.75, 1), (0.5, 0.8), (0.7, 1), (0.6, 0.6), (0.5, 1), (0.9, 0.7),
             (0.6, 1), (1.0, 0.7), (0.7, 1), (0.45, 1), (1.0, 0.85), (0.7, 1), (0.55, 0.55), (0.8, 1))[o["cut"]]
    for k, tall in enumerate((teeth[0], 0.35, teeth[1])):
        x = 1.05 + 0.60 * k - 0.1 * (o["cut"] % 3)
        z0, z1 = sorted((0.05 * way, (0.35 + 0.6 * tall) * way))
        box(x, x + 0.38, z0, z1, 0.1)
        if bow in ("cross", "sun"):
            box(x, x + 0.38, -z1, -z0, 0.1)


def make_ring(o):
    import bpy
    metal = worn(plain_material("metal", o["metal"], 1.0, 0.25))
    bpy.ops.mesh.primitive_torus_add(major_radius=1.0, minor_radius=0.17, major_segments=96, minor_segments=24)
    band = bpy.context.object
    band.scale = (1, 1, 1.5)
    band.rotation_euler = (math.radians(38), math.radians(-14), 0)
    band.data.materials.append(metal)
    bpy.ops.object.shade_smooth()
    x, z = (-0.45, 0.62) if not o.get("tall") else (-0.1, 0.85)
    wide, high = (0.62, 0.48) if not o.get("tall") else (0.34, 0.75)
    outline_solid("seat", circle(x, z, wide + 0.1, squash=high / wide), [], 0.3, metal, 0.06).location.y = -0.75
    cut_stone(x, z, wide, o["stone"], 0.3, 10, high / wide).location.y = -0.95


def make_gem(o):
    """A brilliant cut seen from the side: table, crown, girdle and point."""
    import bmesh
    import bpy
    bm = bmesh.new()
    n = 8
    rings = [[bm.verts.new((r * math.cos(2 * math.pi * (i + s) / n), r * math.sin(2 * math.pi * (i + s) / n), z))
              for i in range(n)] for r, z, s in ((0.62, 0.42, 0.25), (1.0, 0.1, 0.75), (1.0, 0.02, 0.75), (0.45, -0.55, 0.25))]
    for low, high in zip(rings, rings[1:]):
        for i in range(n):
            quad = (low[i], low[(i + 1) % n], high[(i + 1) % n], high[i])
            bm.faces.new(quad[:3])
            bm.faces.new((quad[0], quad[2], quad[3]))
    bm.faces.new(rings[0])
    tip = bm.verts.new((0, 0, -1.0))
    for i in range(n):
        bm.faces.new((rings[-1][i], rings[-1][(i + 1) % n], tip))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new("gem")
    bm.to_mesh(me)
    gem = bpy.data.objects.new("gem", me)
    gem.rotation_euler = (math.radians(24), 0, 0)
    bpy.context.scene.collection.objects.link(gem)
    # Facets of light and dark make an opaque stone look deep.
    for k, level in enumerate((0.25, 0.6, 1.0, 1.7)):
        c = [min(1.0, v * level + (0.10 if level > 1.5 else 0)) for v in o["stone"]]
        me.materials.append(plain_material(f"facet{k}", c, 0.0, 0.05, 1.0))
    rng = random.Random(3)
    for face in me.polygons:
        face.material_index = rng.randrange(4)


def make_sling(o):
    """A wooden handle with a leather strap and pouch."""
    import bpy
    wood = worn(plain_material("wood", (0.30, 0.13, 0.045), 0.0, 0.7))
    hide = worn(plain_material("hide", (0.62, 0.34, 0.20), 0.0, 0.75))

    def rope(points, r, material, cyclic=False):
        c = bpy.data.curves.new("rope", "CURVE")
        c.dimensions = "3D"
        c.bevel_depth = r
        c.bevel_resolution = 6
        line = c.splines.new("NURBS")
        line.points.add(len(points) - 1)
        for at, q in zip(line.points, points):
            at.co = (*q, 1)
        line.use_endpoint_u = not cyclic
        line.use_cyclic_u = cyclic
        line.order_u = 4
        ob = bpy.data.objects.new("rope", c)
        c.materials.append(material)
        bpy.context.scene.collection.objects.link(ob)
    rope([(-1.2, 0, -1.3), (-0.5, 0, -0.45), (0.15, 0, 0.35), (0.85, 0, 1.25)], 0.13, wood)
    rope([(0.85, -0.05, 1.2), (1.15, 0, 0.7), (1.35, 0.05, 0.0), (1.3, 0, -0.7), (1.0, 0, -0.95), (0.75, 0, -0.6),
          (0.72, 0, 0.1), (0.78, 0, 0.8)], 0.055, hide, True)
    outline_solid("pouch", circle(1.03, -0.72, 0.34, squash=0.75), [], 0.08, hide, 0.05).location.y = -0.08


# More painters may join: each takes the picture, the options and the icon.
EFFECTS = []
MADE = {"made-sling": make_sling, "made-key": make_key, "made-ring": make_ring, "made-gem": make_gem}


def made_points():
    """World points of everything in the scene, for the framing."""
    import bpy
    import numpy as np
    bpy.context.view_layer.update()
    deps = bpy.context.evaluated_depsgraph_get()
    points = []
    for o in bpy.context.scene.objects:
        if o.type not in ("MESH", "CURVE"):
            continue
        e = o.evaluated_get(deps)
        me = e.to_mesh()
        points += [tuple(e.matrix_world @ v.co) for v in me.vertices]
        e.to_mesh_clear()
    return np.array(points)


def glass(mesh_object, colour, empty, full_to=0.50):
    """Coloured contents below the neck, a glossy coat, and the cork as it was."""
    import numpy as np
    me = mesh_object.data
    for slot in me.materials:
        tree = slot.node_tree
        b = next(n for n in tree.nodes if n.type == "BSDF_PRINCIPLED")
        old = b.inputs["Base Color"].links[0].from_socket
        height = tree.nodes.new("ShaderNodeAttribute")
        height.attribute_name = "height"
        full = tree.nodes.new("ShaderNodeValToRGB")
        e = full.color_ramp.elements
        level = 2.0 if empty else full_to
        e[0].position, e[0].color = 0.0, (*[c * 0.35 for c in colour], 1)
        e[1].position, e[1].color = min(level, 0.99), (*colour, 1)
        if not empty:
            clear = full.color_ramp.elements.new(level + 0.02)
            clear.color = (0.50, 0.56, 0.58, 1)
        cork = tree.nodes.new("ShaderNodeMath")
        cork.operation = "GREATER_THAN"
        cork.inputs[1].default_value = 0.915
        tree.links.new(height.outputs["Fac"], full.inputs[0])
        tree.links.new(height.outputs["Fac"], cork.inputs[0])
        mix = tree.nodes.new("ShaderNodeMixRGB")
        tree.links.new(cork.outputs[0], mix.inputs[0])
        tree.links.new(full.outputs[0], mix.inputs[1])
        tree.links.new(old, mix.inputs[2])
        tree.links.new(mix.outputs[0], b.inputs["Base Color"])
        solid = tree.nodes.new("ShaderNodeValToRGB")
        solid.color_ramp.interpolation = "CONSTANT"
        e = solid.color_ramp.elements
        e[0].position, e[0].color = 0.0, ((0.5,) * 3 if empty else (1,) * 3) + (1,)
        e[1].position, e[1].color = 0.915, (1, 1, 1, 1)
        if not empty:
            solid.color_ramp.elements.new(level + 0.01).color = (0.5, 0.5, 0.5, 1)
        tree.links.new(height.outputs["Fac"], solid.inputs[0])
        tree.links.new(solid.outputs[0], b.inputs["Alpha"])
        for name in ("Roughness", "Metallic", "Normal"):
            for link in list(b.inputs[name].links):
                tree.links.remove(link)
        b.inputs["Roughness"].default_value = 0.08
        b.inputs["Metallic"].default_value = 0.0
        b.inputs["Coat Weight"].default_value = 1.0
        b.inputs["Coat Roughness"].default_value = 0.03
    z = np.array([v.co.z for v in me.vertices])
    me.attributes.new("height", "FLOAT", "POINT").data.foreach_set("value", (z - z.min()) / np.ptp(z))


def cut(mesh_object, p, options):
    """Drop faces: between chest and lid, below a height, or a pendant."""
    import bmesh
    import numpy as np
    me = mesh_object.data
    me.vertices.foreach_set("co", p.ravel())
    z = p[:, 2]
    if "lid" in options:
        line = z.min() + 0.60 * np.ptp(z)
        side = z > line
    elif "crop" in options:
        side = z > z.min() + options["crop"] * np.ptp(z)
    else:
        side = p[:, 0] < p[:, 0].min() + 0.86 * np.ptp(p[:, 0])
    bm = bmesh.new()
    bm.from_mesh(me)
    bm.verts.ensure_lookup_table()
    mixed = [f for f in bm.faces if len({bool(side[v.index]) for v in f.verts}) == 2]
    if "lid" in options:
        for v in bm.verts:
            if side[v.index]:
                x, h = v.co.x - p[:, 0].min(), v.co.z - line
                a = math.radians(78)
                v.co.x = p[:, 0].min() + x * math.cos(a) - h * math.sin(a)
                v.co.z = line + x * math.sin(a) + h * math.cos(a)
        bmesh.ops.delete(bm, geom=mixed, context="FACES")
    else:
        bmesh.ops.delete(bm, geom=[v for v in bm.verts if not side[v.index]], context="VERTS")
    bm.to_mesh(me)
    bm.free()
    q = np.empty(3 * len(me.vertices), np.float32)
    me.vertices.foreach_get("co", q)
    q = q.reshape(-1, 3)
    if "lid" in options:
        for material in me.materials:
            material.use_backface_culling = False
        floor = plain_material("dark", (0.012, 0.008, 0.006), 0.0, 0.9)
        import bpy
        bpy.ops.mesh.primitive_cube_add(size=1)
        inside = bpy.context.object
        inside.scale = (np.ptp(p[:, 0]) * 0.82, np.ptp(p[:, 1]) * 0.86, 0.02)
        inside.location = (0, 0, line - 0.07)
        inside.data.materials.append(floor)
    if "cross" in options:
        gold = worn(plain_material("gold", (1.0, 0.64, 0.14), 1.0, 0.25))
        x0, w = float(q[:, 0].max()), 0.055
        arms = [(0, w), (0.14, w), (0.14, 3.4 * w), (0.14 + 2 * w, 3.4 * w), (0.14 + 2 * w, w), (0.46, w)]
        ring = [(x0 - 0.02 + x, y) for x, y in arms] + [(x0 - 0.02 + x, -y) for x, y in reversed(arms)]
        c = outline_solid("cross", ring, [], 0.05, gold, 0.012)
        c.rotation_euler = (0, 0, 0)
        stone = cut_stone(0, 0, 0.06, (0.0, 0.6, 0.85), 0.04)
        stone.rotation_euler = (-math.pi / 2, 0, 0)
        stone.location = (x0 - 0.02 + 0.14 + w, 0, 0.035)
        q = np.vstack([q, [(x, y, 0) for x, y in ring]])
    return q


def load(path, options):
    """One mesh, centred, its long side along Y."""
    import bpy
    import numpy as np
    bpy.ops.import_scene.gltf(filepath=str(path))
    meshes = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    bpy.ops.object.select_all(action="DESELECT")
    for o in meshes:
        o.select_set(True)
    bpy.context.view_layer.objects.active = meshes[0]
    if len(meshes) > 1:
        bpy.ops.object.join()
    bpy.ops.object.parent_clear(type="CLEAR_KEEP_TRANSFORM")
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    o = bpy.context.view_layer.objects.active
    n = len(o.data.vertices)
    p = np.empty(3 * n, np.float32)
    o.data.vertices.foreach_get("co", p)
    p = p.reshape(-1, 3)
    p -= (p.min(0) + p.max(0)) / 2
    if options.get("align"):
        # Turn the long axis, which leans in the YZ plane, onto Y.
        w, v = np.linalg.eigh(np.cov(p[:, 1:].T))
        long = v[:, 1] * (1 if options.get("flip_long") is None else -1)
        if long[0] < 0:
            long = -long
        across = np.array([-long[1], long[0]])
        p[:, 1:] = np.stack([p[:, 1:] @ long, p[:, 1:] @ across], 1)
        p -= (p.min(0) + p.max(0)) / 2
    if "widen" in options:
        low, high = options.get("blade", (0.32, 1.0))
        t = (p[:, 1] - p[:, 1].min()) / np.ptp(p[:, 1])
        f = np.clip((t - low) / 0.03, 0, 1) * (t <= high)
        p[:, 2] *= 1 + f * (options["widen"] - 1)
    if "bend" in options:
        low = options.get("bend_from", 0.25)
        t = (p[:, 1] - p[:, 1].min()) / np.ptp(p[:, 1])
        p[:, 2] += options["bend"] * np.ptp(p[:, 1]) * np.clip(t - low, 0, 1) ** 2
    if "wave" in options:
        t = (p[:, 1] - p[:, 1].min()) / np.ptp(p[:, 1])
        p[:, 2] += options["wave"] * np.ptp(p[:, 1]) * np.sin(2 * math.pi * options.get("waves", 1.3) * t) * np.sqrt(np.clip(np.sin(math.pi * t), 0, 1))
    if "thick" in options:
        for k in (0, 2):
            middle = np.zeros(len(p))
            if k == 2 and "wave" in options:
                t = (p[:, 1] - p[:, 1].min()) / np.ptp(p[:, 1])
                middle = options["wave"] * np.ptp(p[:, 1]) * np.sin(2 * math.pi * options.get("waves", 1.3) * t) * np.sqrt(np.clip(np.sin(math.pi * t), 0, 1))
            p[:, k] = middle + (p[:, k] - middle) * options["thick"]
    if "swell" in options:
        # A larger pendant: it hangs at the +X end.
        t = (p[:, 0] - p[:, 0].min()) / np.ptp(p[:, 0])
        jewel = t > 0.86
        root = np.array([p[jewel, 0].min(), 0, 0])
        p[jewel] = root + (p[jewel] - root) * options["swell"]
    if "lid" in options or "crop" in options or "cross" in options:
        p = cut(o, p, options)
    if options.get("mirror"):
        p[:, 1] *= -1
    if not {"lid", "crop", "cross"} & set(options):
        o.data.vertices.foreach_set("co", p.ravel())
    o.data.update()
    return o, p


def view_axes(view):
    """Right, up and towards the eye, as unit vectors."""
    import numpy as np
    if view == FRONT:
        eye, up = (0, -1, 0), (0, 0, 1)
    elif view == SIDE_ON:
        eye, up = (1, 0, 0), (0, 0, 1)
    elif view == TOP:
        eye, up = (0, 0, 1), (0, 1, 0)
    else:
        eye, up = view, (0, 0, 1)
    eye = np.array(eye, float)
    eye /= np.linalg.norm(eye)
    right = np.cross(up, eye)
    right /= np.linalg.norm(right)
    return right, np.cross(eye, right), eye


def render(icon, glbs, out, samples=64):
    import bpy
    import mathutils
    import numpy as np
    from PIL import Image
    model, view, turn, box, options = PICTURES[icon]
    s = scene_for(samples)
    if model in MADE:
        MADE[model](options)
        p = made_points()
    else:
        o, p = load(glbs / f"{model}-plain.glb", options)
        for material in o.data.materials:
            material.use_backface_culling = False
        recolour(o, options)
        if options.get("parts"):
            repaint(o, options["parts"], options.get("axis", 1))
        if "glass" in options:
            glass(o, options["glass"], options.get("empty"), options.get("level", 0.50))
    right, up, eye = view_axes(view)
    a = math.radians(turn)
    # Turning the picture counterclockwise turns the camera clockwise.
    r2 = math.cos(a) * right - math.sin(a) * up
    u2 = math.sin(a) * right + math.cos(a) * up
    x, y = p @ r2, p @ u2
    l, t, r, b = box
    wide, high = (r - l + 1) * UNIT, (b - t + 1) * UNIT
    scale = min(wide / np.ptp(x), high / np.ptp(y)) * options.get("size", 1)
    camera = bpy.data.objects.new("c", bpy.data.cameras.new("c"))
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = SIDE / scale
    camera.data.clip_end = 100
    cx = (x.min() + x.max()) / 2 - ((l + r + 1) / 2 * UNIT - SIDE / 2) / scale
    cy = (y.min() + y.max()) / 2 + ((t + b + 1) / 2 * UNIT - SIDE / 2) / scale
    place = r2 * cx + u2 * cy + eye * 10
    m = mathutils.Matrix([[*(v[i] for v in (r2, u2, eye)), place[i]] for i in range(3)] + [[0, 0, 0, 1]])
    camera.matrix_world = m
    s.collection.objects.link(camera)
    s.camera = camera
    # The room turns with the picture: the light always comes from the upper left.
    nodes = s.world.node_tree.nodes
    dot = next(n for n in nodes if n.type == "VECT_MATH")
    light = -0.5 * r2 + 0.62 * u2 + 0.6 * eye
    dot.inputs[1].default_value = tuple(light)
    lamp = bpy.data.objects.new("l", bpy.data.lights.new("l", "SUN"))
    lamp.data.energy = 2.4
    lamp.data.angle = 0.25
    lamp.matrix_world = mathutils.Vector(tuple(light)).to_track_quat("Z", "Y").to_matrix().to_4x4()
    s.collection.objects.link(lamp)
    path = out / (f"{icon}.png" if isinstance(icon, str) else f"{icon:03d}.png")
    s.render.filepath = str(path)
    bpy.ops.render.render(write_still=True)
    image = np.asarray(Image.open(path).convert("RGBA"), np.float32) / 255
    image = effects(image, options, icon)
    flat = Image.fromarray((np.clip(image, 0, 1) * 255 + 0.5).astype(np.uint8), "RGBA")
    flat = flat.convert("RGBa").resize((SIDE, SIDE), Image.LANCZOS).convert("RGBA")
    flat.save(path, optimize=True)


def over(top, alpha, base):
    import numpy as np
    a = alpha + base[..., 3] * (1 - alpha)
    c = (top * alpha[..., None] + base[..., :3] * (base[..., 3] * (1 - alpha))[..., None]) / np.maximum(a, 1e-5)[..., None]
    return np.dstack([c, a])


def effects(image, options, icon):
    import numpy as np
    from PIL import Image, ImageDraw, ImageFilter
    n = image.shape[0]

    def soft(a, radius):
        return np.asarray(Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8)).filter(
            ImageFilter.GaussianBlur(radius)), np.float32) / 255
    if "aura" in options:
        # A hot glow that hugs the object and lights its edges.
        colour = np.array(options["aura"])
        a = image[..., 3]
        glow = np.clip(soft(a, n / 30) * 1.3, 0, 1) * (1 - a)
        image = image.copy()
        image[..., :3] = image[..., :3] * (0.6 + 0.4 * colour) + colour * (0.9 * (1 - soft(a, n / 24)) + 0.08)[..., None]
        image = over(np.broadcast_to(colour, image[..., :3].shape), 0.9 * glow, image)
    if "sparks" in options:
        colour = np.array(options["sparks"])
        rng = random.Random(icon)
        arc = Image.new("L", (n, n))
        d = ImageDraw.Draw(arc)
        for side in (-1, 1, -1, 1):
            at, points = options.get("sparks_from", 0.3), []
            while at < 1.02:
                off = side * rng.uniform(0.05, 0.14)
                points.append((n * (at + off * 0.7), n * (1 - at + off * 0.7)))
                at += rng.uniform(0.04, 0.09)
            d.line(points, fill=255, width=max(2, n // 130))
        line = np.asarray(arc, np.float32) / 255
        halo = np.clip(soft(line, n / 60) * 2.2, 0, 1)
        image = over(np.broadcast_to(colour, image[..., :3].shape), 0.75 * halo, image)
        image = over(np.broadcast_to(0.4 * colour + 0.6, image[..., :3].shape), np.clip(soft(line, 1), 0, 1), image)
    if "halo" in options:
        # Light around one spot: along the diagonal, or at (x, y, colour).
        spot = options["halo"]
        if options.get("diagonal"):
            x, y, colour, reach = spot[0], 1 - spot[0], np.array(spot[2]), spot[1]
        else:
            x, y, colour, reach = spot[0], spot[1], np.array(spot[2]), spot[3] if len(spot) > 3 else 0.3
        yy, xx = np.mgrid[0:n, 0:n] / n
        far = np.hypot(xx - x, yy - y) / reach
        rays = 0.75 + 0.25 * np.cos(12 * np.arctan2(yy - y, xx - x))
        light = np.clip(1 - far, 0, 1) ** 1.6 * rays
        inside = image[..., 3] > 0.5
        image = image.copy()
        image[..., :3] += (light * inside * (0.8 if reach < 0.4 else 0.15))[..., None] * colour
        image = over_behind(np.broadcast_to(colour, image[..., :3].shape), 0.85 * light, image)
    if "glow" in options:
        # The blade burns; the hilt stays as it was.
        colour = np.array(options["glow"])
        yy, xx = np.mgrid[0:n, 0:n] / n
        blade = (xx + 1 - yy) / 2 > 0.33
        a = image[..., 3] * blade
        halo = np.clip(soft(a, n / 28) * 2.0, 0, 1)
        image = image.copy()
        image[..., :3] += (a * 0.35)[..., None] * colour
        image = over_behind(np.broadcast_to(colour, image[..., :3].shape), 0.9 * halo, image)
        rng = random.Random(icon)
        sparks = Image.new("L", (n, n))
        d = ImageDraw.Draw(sparks)
        for _ in range(26):
            t, off = rng.uniform(0.35, 1.0), rng.uniform(-0.16, 0.16)
            x, y, r = n * (t + off), n * (1 - t + off), rng.uniform(0.004, 0.011) * n
            d.ellipse((x - r, y - r, x + r, y + r), fill=255)
        image = over(np.broadcast_to(np.array([1.0, 0.45, 0.12]), image[..., :3].shape), soft(np.asarray(sparks) / 255, 1), image)
    if "sidefire" in options:
        image = flame(image, 0.45, icon, (options["sidefire"] - 0.08, 1 - options["sidefire"]))
    if "drop" in options:
        d = Image.new("L", (n, n))
        ImageDraw.Draw(d).ellipse((0.06 * n, 0.80 * n, 0.13 * n, 0.89 * n), fill=255)
        ImageDraw.Draw(d).polygon([(0.095 * n, 0.70 * n), (0.066 * n, 0.83 * n), (0.124 * n, 0.83 * n)], fill=255)
        m = soft(np.asarray(d) / 255, 1)
        image = over(np.broadcast_to(np.array([0.25, 0.55, 1.0]), image[..., :3].shape), m, image)
    if "rune" in options:
        image = paint_rune(image, options["rune"], options.get("ink", (0.93, 0.95, 1.0)))
    if "twin" in options:
        image = over(image[..., :3], image[..., 3], image[:, ::-1])
    if "mark" in options:
        d = Image.new("L", (n, n))
        bolt = [(.50, .30), (.60, .30), (.54, .44), (.66, .42), (.47, .68), (.51, .52), (.39, .55)]
        ImageDraw.Draw(d).polygon([(x * n, y * n) for x, y in bolt], fill=255)
        shade = 0.6 + 0.8 * image[..., :3].mean(2, keepdims=True)
        image = over(np.array(options["mark"]) * shade, soft(np.asarray(d) / 255, 1) * image[..., 3], image)
    if "planks" in options:
        yy, xx = np.mgrid[0:n, 0:n] / n
        gap = np.minimum(np.abs((xx * 6.2) % 1 - 0.5) * 16, 1)
        image = image.copy()
        inner = soft(image[..., 3], n / 24) > 0.93
        image[..., :3] *= np.where(inner, 0.35 + 0.65 * gap, 1)[..., None]
        image[..., :3][~inner] = image[..., :3][~inner].mean(1, keepdims=True) * 1.5
    if "needle" in options:
        image = needle(image, options["needle"])
    if "flame" in options:
        image = flame(image, options["flame"], icon)
    for extra in EFFECTS:
        image = extra(image, options, icon)
    return image


def over_behind(colour, alpha, image):
    import numpy as np
    return over(image[..., :3], image[..., 3], np.dstack([colour, alpha]))


def paint_rune(image, rune, ink):
    """The sign that names a potion, painted as joined strokes on the belly."""
    import numpy as np
    from PIL import Image, ImageDraw, ImageFilter
    n = image.shape[0]
    rows = rune.split()
    dots = {(x, y) for y, r in enumerate(rows) for x, c in enumerate(r) if c == "#"}
    step, left, top, w = 0.064 * n, 0.5 * n - 2 * 0.064 * n, 0.585 * n, 0.045 * n
    sheet = Image.new("L", (n, n))
    d = ImageDraw.Draw(sheet)

    def at(x, y):
        return left + x * step, top + y * step
    for x, y in dots:
        cx, cy = at(x, y)
        d.ellipse((cx - w / 2, cy - w / 2, cx + w / 2, cy + w / 2), fill=255)
        for dx, dy in ((1, 0), (0, 1), (1, 1), (-1, 1)):
            q = (x + dx, y + dy)
            if q not in dots or (dx and dy and ((x + dx, y) in dots or (x, y + dy) in dots)):
                continue
            d.line((at(x, y), at(*q)), fill=255, width=int(w))
    m = np.asarray(sheet.filter(ImageFilter.GaussianBlur(n / 300)), np.float32) / 255
    shade = np.clip(image[..., :3].mean(2), 0, 1)
    ink = np.array(ink) * (0.85 + 0.15 * shade[..., None])
    return over(np.broadcast_to(ink, image[..., :3].shape), m * 0.96, image)


def needle(image, degrees):
    """The compass needle, red towards the north."""
    import numpy as np
    from PIL import Image, ImageDraw
    n = image.shape[0]
    rows, cols = np.nonzero(image[..., 3] > 0.5)
    wide = cols.max() - cols.min()
    cx, cy, r = (cols.min() + cols.max()) / 2, rows.max() - wide / 2, wide * 0.36
    a = math.radians(degrees)
    north, side = (-math.sin(a), -math.cos(a)), (math.cos(a), -math.sin(a))
    face = Image.fromarray((np.clip(image, 0, 1) * 255).astype(np.uint8), "RGBA")
    d = ImageDraw.Draw(face)
    d.ellipse((cx - r * 1.08, cy - r * 1.08, cx + r * 1.08, cy + r * 1.08), fill=(226, 221, 203, 255), outline=(70, 55, 30, 255), width=3)
    for k in range(16):
        t = math.pi * k / 8
        d.line([(cx + q * r * math.cos(t), cy + q * r * math.sin(t)) for q in (0.88 if k % 4 else 0.78, 1.0)], fill=(60, 50, 40, 255), width=3)
    for sign, colour in ((1, (205, 22, 16, 255)), (-1, (28, 28, 32, 255))):
        d.polygon([(cx + sign * r * 0.95 * north[0], cy + sign * r * 0.95 * north[1]),
                   (cx + r * 0.16 * side[0], cy + r * 0.16 * side[1]), (cx - r * 0.16 * side[0], cy - r * 0.16 * side[1])], fill=colour)
    d.ellipse((cx - 5, cy - 5, cx + 5, cy + 5), fill=(190, 150, 70, 255))
    return np.asarray(face, np.float32) / 255


def flame(image, size, icon, where=None):
    """A fire on the torch's head, licking upwards."""
    import numpy as np
    n = image.shape[0]
    yy, xx = np.mgrid[0:n, 0:n] / n
    a = image[..., 3] > 0.5
    rows, cols = np.nonzero(a)
    far = (cols - rows).argmax()
    hx, hy = where or (cols[far] / n - 0.05, rows[far] / n + 0.06)
    tall, wide = 0.20 + 0.32 * size, 0.07 + 0.08 * size
    rng = np.random.default_rng(zlib.crc32(icon.encode()) if isinstance(icon, str) else icon)
    out = np.zeros((n, n))
    for k in range(7):
        ph, sh = rng.uniform(0, 6.3), rng.uniform(-0.6, 0.6) * wide
        h = tall * rng.uniform(0.55, 1.0)
        v = (hy + 0.04 - yy) / h
        c = hx + sh * (1 - 0.3 * v) + 0.03 * np.sin(9 * v + ph) * v
        w = wide * 0.62 * np.sqrt(np.clip(v * 3, 0, 1)) * np.clip(1 - v, 0, 1) ** 0.8
        out = np.maximum(out, np.clip(1 - np.abs(xx - c) / np.maximum(w, 1e-4), 0, 1) * (v > 0) * (v < 1))
    heat = np.clip(out * 1.25, 0, 1)
    stops = np.array([[0.7, 0.05, 0.0], [1.0, 0.25, 0.01], [1.0, 0.55, 0.05], [1.0, 0.88, 0.35]])
    at = heat * 3
    i = np.minimum(at.astype(int), 2)
    f = (at - i)[..., None]
    colour = stops[i] * (1 - f) + stops[i + 1] * f
    return over(colour, np.clip(heat * 2.2, 0, 1) * 0.96, image)


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    glbs, out = Path(sys.argv[1]), Path(sys.argv[2])
    out.mkdir(parents=True, exist_ok=True)
    wanted = [int(a) for a in sys.argv[3:]] or sorted(PICTURES)
    for icon in wanted:
        render(icon, glbs, out)
        print(icon, PICTURES[icon][0], flush=True)


if __name__ == "__main__":
    main()
