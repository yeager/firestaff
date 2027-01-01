#!/usr/bin/env python3
"""Render the Modern pictures of the objects that only Theron's Quest carries.

Works as render_dm1_item_pictures.py, which it builds on. Taza's armour and
Shield Defiant are modelled here; the rest reuses DM1's models. A picture is named
theron-ICON; every other object of Theron's Quest uses DM1's picture.

    python3 tools/render_theron_item_pictures.py GLB_DIR OUT_DIR [ICON ...]
"""
import sys
from pathlib import Path

import render_dm1_item_pictures as base
from render_dm1_item_pictures import FRONT, FULL, GOLD, SIDE_ON, TOP, part

WHITE, BLUE, CYAN = (0.80, 0.82, 0.86), (0.015, 0.07, 0.80), (0.05, 0.50, 0.80)
GOLDEN, DARK, IRON = (1.0, 0.62, 0.13), (0.012, 0.012, 0.016), (0.42, 0.44, 0.48)
GRID = 420


def smooth(points, rounds=3):
    """Round the corners of an outline; a point written (x, y, 1) stays sharp."""
    points = [(p[0], p[1], len(p) > 2) for p in points]
    for _ in range(rounds):
        new = []
        for i, p in enumerate(points):
            q = points[(i + 1) % len(points)]
            a, b = (1.0 if p[2] else 0.75), (0.0 if q[2] else 0.25)
            new.append((p[0] * a + q[0] * (1 - a), p[1] * a + q[1] * (1 - a), p[2]))
            if not q[2]:
                new.append((p[0] * b + q[0] * (1 - b), p[1] * b + q[1] * (1 - b), False))
        points = new
    return [(x, y) for x, y, _ in points]


def enamel(name, colour, metal, rough):
    """Painted steel that has seen use: uneven colour, dark hollows, scratches."""
    m = base.worn(base.plain_material(name, colour, metal, rough, 0.3), 0.3, 1.1)
    tree = m.node_tree
    b = next(n for n in tree.nodes if n.type == "BSDF_PRINCIPLED")
    spots = tree.nodes.new("ShaderNodeTexNoise")
    spots.inputs["Scale"].default_value = 0.9
    spots.inputs["Detail"].default_value = 9
    spots.inputs["Roughness"].default_value = 0.72
    spread = tree.nodes.new("ShaderNodeMapRange")
    spread.inputs["From Min"].default_value, spread.inputs["From Max"].default_value = 0.35, 0.65
    spread.inputs["To Min"].default_value, spread.inputs["To Max"].default_value = 0.45, 1.05
    hollow = tree.nodes.new("ShaderNodeAmbientOcclusion")
    hollow.inputs["Distance"].default_value = 2.5
    times = tree.nodes.new("ShaderNodeMath")
    times.operation = "MULTIPLY"
    scale = tree.nodes.new("ShaderNodeVectorMath")
    scale.operation = "SCALE"
    scale.inputs[0].default_value = colour
    tree.links.new(spots.outputs["Fac"], spread.inputs["Value"])
    tree.links.new(spread.outputs[0], times.inputs[0])
    tree.links.new(hollow.outputs["AO"], times.inputs[1])
    tree.links.new(times.outputs[0], scale.inputs["Scale"])
    tree.links.new(scale.outputs["Vector"], b.inputs["Base Color"])
    bump = next(n for n in tree.nodes if n.type == "BUMP")
    bump.inputs["Strength"].default_value, bump.inputs["Distance"].default_value = 0.6, 0.12
    return m


def relief(outline, colours, height=1.0, reach=2.0, base_y=0.0, metal=0.7, rough=0.3, which=None, holes=(), dent=None):
    """A beaten plate: an outline in icon pixels (y down) that swells towards
    the eye within `reach` pixels from its edge. `which(x, y)` picks a colour."""
    import bpy
    import numpy as np
    from PIL import Image, ImageDraw
    from scipy.ndimage import distance_transform_edt, gaussian_filter
    k = GRID / 16
    mask = Image.new("L", (GRID, GRID))
    draw = ImageDraw.Draw(mask)
    draw.polygon([(x * k, y * k) for x, y in outline], fill=1)
    for hole in holes:
        draw.polygon([(x * k, y * k) for x, y in hole], fill=0)
    mask = np.asarray(mask) > 0
    d = np.clip(distance_transform_edt(np.pad(mask, 1))[1:-1, 1:-1] / k / reach, 0, 1)
    z = height * np.sqrt(np.clip(1 - (1 - d) ** 2, 0, 1))
    z = np.where(mask, gaussian_filter(z, k * 0.12), 0)
    yy, xx = np.mgrid[0:GRID, 0:GRID] / k
    if dent is not None:
        z = z + dent(xx, yy)
    number = -np.ones(mask.shape, int)
    number[mask] = np.arange(mask.sum())
    points = np.stack([xx[mask] - 8, -(z[mask] + base_y), 8 - yy[mask]], 1)
    full = mask[:-1, :-1] & mask[1:, :-1] & mask[:-1, 1:] & mask[1:, 1:]
    faces = np.stack([number[:-1, :-1][full], number[1:, :-1][full], number[1:, 1:][full], number[:-1, 1:][full]], 1)
    me = bpy.data.meshes.new("plate")
    me.from_pydata(points.tolist(), [], faces.tolist())
    for n, colour in enumerate(colours):
        me.materials.append(enamel(f"c{n}", colour, metal, rough))
    if which is not None:
        me.polygons.foreach_set("material_index", which(xx[:-1, :-1][full], yy[:-1, :-1][full]).astype(int))
    me.polygons.foreach_set("use_smooth", [True] * len(me.polygons))
    o = bpy.data.objects.new("plate", me)
    bpy.context.scene.collection.objects.link(o)
    return o


def mirrored(points):
    return [(16 - p[0], *p[1:]) for p in points]


def gold(outline, at, height=0.35, reach=0.5):
    return relief(outline, [GOLDEN], height, reach, at, 1.0, 0.25)


def diamond(x, y, w, h, at):
    gold([(x, y - h), (x + w, y), (x, y + h), (x - w, y)], at, 0.5, 0.9)


def halves(x, y):
    return x >= 8


def make_shield(o):
    import math
    egg = [(8 + 6.1 * math.sin(t) * (1 + 0.14 * math.cos(t)), 7.6 - 7.4 * math.cos(t)) for t in (i * math.pi / 60 for i in range(120))]
    inner = [(8 + (x - 8) * 0.86, 7.6 + (y - 7.6) * 0.88) for x, y in egg]
    relief(egg, [GOLDEN], 0.7, 0.8, 0.0, 1.0, 0.25)
    relief(inner, [(0.008, 0.008, 0.01)], 2.6, 5.2, 0.35, 0.0, 0.08)


def make_helmet(o):
    import numpy as np
    shell = smooth([(3.2, 8), (3.6, 4.4), (6, 2.2), (10, 2.2), (12.4, 4.4), (12.8, 8), (12.9, 12.5), (11.2, 15.8), (4.8, 15.8), (3.1, 12.5)])
    face = smooth([(5.2, 8.1), (8, 7.3), (10.8, 8.1), (11, 12), (9.8, 15, 1), (6.2, 15, 1), (5, 12)])
    relief(shell, [CYAN, BLUE], 3.0, 4.6, which=halves, holes=[face])

    def rings(x, y):
        return 0.10 * np.abs(np.sin(x * 4.2) * np.sin(y * 4.2))
    relief(face, [(0.05, 0.055, 0.065)], 0.1, 0.5, 1.1, 0.8, 0.4, dent=rings)
    rim = smooth([(4.6, 7.8), (8, 6.7), (11.4, 7.8), (11.7, 12), (10.5, 15.7, 1), (5.5, 15.7, 1), (4.3, 12)])
    relief(rim, [IRON], 0.4, 0.4, 2.5, 0.9, 0.25, holes=[face])
    wing = smooth([(5.9, 6.6), (3.6, 5.6), (1.6, 3.4), (0.3, 0.1, 1), (3.2, 1.2), (5.4, 3.0), (6.8, 5.2)])

    def feathers(x, y):
        x = np.where(x > 8, 16 - x, x)
        return 0.16 * np.abs(np.sin((x + 0.9 * y) * 1.9))
    for side in (wing, mirrored(wing)):
        relief(side, [WHITE], 0.9, 1.2, 2.9, 0.55, 0.35, dent=feathers)
    diamond(8, 5.3, 1.5, 1.9, 3.1)


def make_armour(o):
    half = [(8, 15.8), (5, 15.6), (4.6, 12.2), (3.0, 8.5), (2.9, 5.2), (4.2, 2.2), (6.2, 1.8)]
    plate = smooth(half + [(8, 6.4, 1)] + [(16 - x, y) for x, y in half[:0:-1]], 3)
    neck = smooth([(5.4, 2.2), (8, 1.2), (10.6, 2.2), (8.1, 7.0, 1)])
    relief(neck, [DARK], 0.1, 0.5, 0.2, 0.0, 0.7)
    relief(plate, [CYAN, BLUE], 2.6, 3.4, which=halves)
    pad = smooth([(6.3, 1.9), (5.6, 4.6), (3.9, 6.6), (1.6, 6.8), (0.1, 1.0, 1), (3.0, 1.9)])
    for side in (pad, mirrored(pad)):
        relief(side, [WHITE], 1.5, 1.8, 1.7, 0.55, 0.35)
    lapel = [(6.0, 1.9), (6.7, 1.9), (8, 6.0), (8, 7.4)]
    for side in (lapel, mirrored(lapel)):
        gold(side, 2.2, 0.3, 0.35)
    gold([(4.7, 13.4), (11.3, 13.4), (11.1, 14.4), (4.9, 14.4)], 2.1)
    diamond(8, 9.2, 1.5, 1.9, 2.5)


def make_legs(o):
    for x0 in (0.6, 8.4):
        def at(points):
            return [(x0 + p[0], *p[1:]) for p in points]
        middle = x0 + 3.5
        thigh = smooth(at([(0.3, 0.4, 1), (6.7, 0.4, 1), (6.6, 6), (5.9, 11.5), (1.1, 11.5), (0.4, 6)]))
        relief(thigh, [CYAN, BLUE], 2.4, 3.0, which=lambda x, y, m=middle: x >= m)
        relief(smooth(at([(2.9, 1.2), (4.1, 1.2), (3.9, 11), (3.1, 11)]), 1), [WHITE], 0.35, 0.4, 2.25, 0.55, 0.35)
        relief(smooth(at([(0.1, 0.1, 1), (6.9, 0.1, 1), (6.8, 2.0), (3.5, 2.6), (0.2, 2.0)]), 2), [WHITE], 1.0, 1.0, 1.9, 0.55, 0.35)
        gold(smooth(at([(3.5, 9.2), (6.0, 10.2), (6.5, 12.6), (5.2, 15.2), (3.5, 15.9), (1.8, 15.2), (0.5, 12.6), (1.0, 10.2)])), 1.0, 2.4, 2.9)


def make_boots(o):
    boot = [(2.4, 0.6, 1), (7.4, 0.6, 1), (7.3, 6), (7.5, 9.6), (7.6, 14.2, 1), (0.3, 14.2, 1), (0.2, 12.2), (1.6, 10.4), (2.9, 9), (2.8, 5)]
    sole = [(0.0, 13.7, 1), (7.8, 13.7, 1), (7.8, 15.8, 1), (5.4, 15.8, 1), (5.0, 15.0), (0.2, 15.2)]
    stripe = [(4.5, 1.8), (5.5, 1.8), (5.4, 8.5), (4.5, 11.0), (2.6, 13.5), (1.6, 13.5), (3.6, 10.6), (4.5, 8.0)]
    cuff = [(2.0, 0.1, 1), (7.8, 0.1, 1), (7.6, 2.2), (4.9, 2.9), (2.2, 2.2)]
    for turn in (lambda p: p, mirrored):
        m = 5.0 if turn is not mirrored else 11.0
        relief(smooth(turn(boot)), [CYAN, BLUE], 2.0, 2.4, which=lambda x, y, m=m: x >= m)
        relief(smooth(turn(stripe), 2), [WHITE], 0.35, 0.4, 1.85, 0.55, 0.35)
        relief(smooth(turn(cuff), 2), [WHITE], 1.0, 1.0, 1.5, 0.55, 0.35)
        gold(smooth(turn(sole), 1), 1.4, 0.7, 0.8)


base.MADE.update({"made-shield": make_shield, "made-helmet": make_helmet, "made-armour": make_armour,
                  "made-legs": make_legs, "made-boots": make_boots})

PICTURES = {
    # Retaliator: a black blade, a gold hilt and an orange stone.
    41: ("longsword", SIDE_ON, 45, FULL, dict(align=True, thick=1.9, parts=[
        part(0, 1, grey=1.0, tint=(0.035, 0.035, 0.045), metal=0.8, rough=0.22),
        part(0.05, 0.3, **GOLD), part(0, 0.05, grey=1.0, tint=(1.0, 0.28, 0.01), rough=0.1)])),
    # Shield Defiant: black, with a gold edge.
    110: ("made-shield", FRONT, 0, (1, 0, 14, 15), {}),
    # Soul Cage: a grey chain and a glowing red stone.
    124: ("moonstone-necklace", TOP, -90, (2, 0, 13, 15), dict(axis=0, swell=2.0, grey=1, gain=1.5, halo=(0.5, 0.82, (1.0, 0.45, 0.08), 0.4),
         parts=[part(0.8, 1, grey=1.0, tint=(0.9, 0.03, 0.01), metal=0.0, rough=0.1)])),
    # Taza's armour: white, blue and cyan, with gold.
    140: ("made-helmet", FRONT, 0, FULL, {}),
    141: ("made-armour", FRONT, 0, FULL, {}),
    142: ("made-legs", FRONT, 0, FULL, {}),
    194: ("made-boots", FRONT, 0, FULL, {}),
    # Sarmon's bones.
    146: ("bone-heap", TOP, 180, (1, 0, 15, 15), dict(gain=1.5, pile=True)),
}


def theron_effects(image, options, icon):
    import numpy as np
    from PIL import Image
    n = image.shape[0]
    if "pile" in options:
        # The skeleton falls into a heap with its skull on top.
        whole = Image.fromarray((np.clip(image, 0, 1) * 255).astype(np.uint8), "RGBA")
        whole = whole.crop(whole.getchannel("A").getbbox())
        w, h = whole.size
        body, head = whole.crop((0, int(h * 0.15), w, h)), whole.crop((int(w * 0.3), 0, int(w * 0.85), int(h * 0.148)))
        heap = Image.new("RGBA", (n, n))
        for turn, wide, x, y, shade in ((78, 0.94, 0.50, 0.66, 0.5), (-102, 0.90, 0.50, 0.74, 0.7), (64, 0.72, 0.34, 0.76, 0.85),
                                        (-66, 0.72, 0.66, 0.78, 0.9), (96, 0.92, 0.50, 0.85, 1.0)):
            b = body.rotate(turn, Image.BICUBIC, expand=True)
            b = b.crop(b.getchannel("A").getbbox())
            k = wide * n / b.width
            b = b.resize((int(wide * n), int(min(b.height * k, 0.27 * n))), Image.LANCZOS)
            dark = np.asarray(b, np.float32).copy()
            dark[..., :3] *= shade
            b = Image.fromarray(dark.astype(np.uint8), "RGBA")
            heap.alpha_composite(b, (int(max(0, min(n - b.width, x * n - b.width / 2))), int(min(n - b.height, y * n - b.height / 2))))
        head = head.crop(head.getchannel("A").getbbox())
        head = head.resize((int(head.width * 0.5 * n / head.height), int(0.5 * n)), Image.LANCZOS)
        heap.alpha_composite(head, (int(n / 2 - head.width / 2), int(0.14 * n)))
        image = np.asarray(heap, np.float32) / 255
    return image


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    glbs, out = Path(sys.argv[1]), Path(sys.argv[2])
    base.EFFECTS.append(theron_effects)
    out.mkdir(parents=True, exist_ok=True)
    for icon in [int(a) for a in sys.argv[3:]] or sorted(PICTURES):
        name = f"theron-{icon:03d}"
        base.PICTURES[name] = PICTURES[icon]
        base.render(name, glbs, out)
        print(name, PICTURES[icon][0], flush=True)


if __name__ == "__main__":
    main()
