#!/usr/bin/env python3
"""Render the Modern pictures of the objects that DM2 carries.

Works as render_dm1_item_pictures.py, which it builds on. A picture is named
dm2-CATEGORY-TYPE-FRAME: 0 weapons, 1 clothes, 2 scrolls, 3 potions,
4 containers, 5 other things; the type number; the frame of the animation.
A frame without a picture of its own shows the nearest one before it. Objects
that look as in DM1 use its pictures (src/engine/m11_modern_item_pictures.c).

    python3 tools/render_dm2_item_pictures.py GLB_DIR OUT_DIR [NAME ...]
"""
import math
import random
import sys
import zlib
from pathlib import Path

import render_dm1_item_pictures as base
from render_dm1_item_pictures import (
    BLACK, BROWN, CORNER, DARC, FRONT, FULL, GOLD, GRIP, HILT, LYTE, PLATE, SIDE_ON, SILVER, STEEL, TOP, WOOD,
    circle, cut_stone, outline_solid, over, part, plain_material, worn)

# Where each object lies in its 16x16 icon: type:left top right bottom.
BOXES = [
    "0:30c7 1:22bb 2:03cf 3:00ff 4:00ff 5:00ff 6:00ff 7:00ff 8:06af 9:00ff 15:01ef 16:00ff 17:069f 19:00ff 20:00ff "
    "21:01ef 24:00ff 27:22ee 31:21fe 33:10df 35:44bb 36:00ff 37:00ff 38:00ff 39:00ff 41:10fe 42:00ff 43:00ee 45:00ef",
    "2:20ef 5:30ef 6:10ee 9:11ef 10:23ef 11:20ef 12:21ef 13:00ff 14:10ff 15:00ff 17:00ff 19:00ff 21:10ef 22:10ef "
    "23:13fd 24:20ef 27:20ee 28:10ef 29:10ef 31:10ed 32:00ff 37:00ff 43:20ef 44:20ef 45:20ef 46:00ff 47:10ef 49:20df "
    "50:10ef 52:00ef 53:20ef 54:10ef 55:20ef 56:00ff",
    "", "",
    "1:00ff 2:17ff 3:00ff 8:10ef 9:00ff 10:00ee 11:00ff",
    "7:25eb 10:04fa 12:03ec 17:15e9 18:15e9 19:22cc 20:21ee 21:22cc 22:22cc 24:05e9 27:35cc 28:15bc 30:00ef 33:05fa "
    "34:00ff 37:00ff 38:00ff 39:00ff 40:10ef 41:00ff 44:01fe 47:00ff 48:03fd 49:01ff 50:00ef 51:00ff 53:13ed 54:11ee "
    "55:01ff 58:04fc 59:10df 60:01cf 61:14df 62:13dc 63:21ed 64:21ed 66:00ff"]
BOX = {(c, int(t)): tuple(int(v, 16) for v in b) for c, row in enumerate(BOXES)
       for t, b in (e.split(":") for e in row.split())}

RED = dict(grey=1.0, tint=(0.80, 0.03, 0.02), metal=0.35, rough=0.3)
IRON = dict(grey=1.0, tint=(0.30, 0.31, 0.33), metal=0.85, rough=0.4)
CYAN = (0.25, 0.9, 1.0)
LEATHER = dict(grey=1.0, tint=(0.45, 0.20, 0.07), metal=0.0, rough=0.65)


def paint(*colour, metal=0.0, rough=0.5):
    return dict(grey=1.0, tint=colour, metal=metal, rough=rough)


def whole(look):
    return [part(0, 1, **look)]


P = {}


def add(category, kind, frame, model, view, turn, box=None, **options):
    box = box or BOX.get((category, kind), FULL)
    P[f"dm2-{category}-{kind}-{frame}"] = (model, view, turn, box, options)


def blade(kind, frame, model="sword", **options):
    options.setdefault("align", model == "longsword")
    add(0, kind, frame, model, SIDE_ON, 45, **options)


# Weapons
add(0, 3, 1, "flamitt", SIDE_ON, 145, parts=whole(LYTE), aura=(0.85, 0.95, 1.0))
add(0, 4, 0, "dragon-spit-single", SIDE_ON, 45, thick=2.4, diagonal=True,
    parts=[part(0, 0.86, **BROWN), part(0.86, 1, **paint(0.01, 0.06, 0.9, rough=0.1))], halo=(0.88, 0.12, CYAN))
TEMPEST = dict(model="longsword", thick=2.0, gain=1.2, parts=[part(0.05, 0.23, **BROWN), part(0.23, 0.3, **GOLD), part(0, 0.05, **BLACK)])
blade(5, 0, **TEMPEST)
for k in range(1, 5):
    blade(5, k, **TEMPEST, sparks=(0.2, 0.9, 1.0))
blade(6, 0, thick=1.3, parts=[part(0, 0.3, **BLACK)])
for k in range(1, 5):
    blade(6, k, thick=1.3, parts=[part(0, 0.3, **BLACK), part(0.3, 1, **paint(1.0, 0.03, 0.01, metal=0.3, rough=0.3))],
          glow=(1.0, 0.16, 0.02), licks=k)
add(0, 7, 0, "scythe", SIDE_ON, -38, gain=1.4, mirror=True)
add(0, 8, 0, "dagger", SIDE_ON, 45, size=1.15, gain=1.2, parts=[part(0.28, 0.37, **GOLD), part(0, 0.28, **RED)])
blade(15, 0, thick=1.35, parts=[part(0, 0.3, **paint(0.02, 0.30, 0.05, metal=0.3)), part(0.3, 1, **paint(0.03, 0.22, 1.0, metal=0.7, rough=0.18))])
blade(16, 0, "longsword", thick=1.1, parts=[part(0, 0.23, **BROWN), part(0.23, 1, **IRON)])
for k in range(2):
    blade(17, k, "vorpal-blade", align=False, box=(0, 6, 9, 15) if not k else (0, 0, 15, 15), thick=1.3,
          parts=[part(0.1, 1, **DARC), part(0, 0.1, **paint(0.05, 0.12, 0.6))])
add(0, 19, 0, "axe", SIDE_ON, 225, thick=1.5, parts=[part(0, 0.27, **SILVER), part(0.27, 1, **RED), part(0.10, 0.17, **RED)])
add(0, 20, 0, "mace", SIDE_ON, 45, parts=whole(IRON))
for k in range(5):
    add(0, 21, k, "mace", SIDE_ON, 45, parts=[part(0.66, 1, **SILVER), part(0.3, 0.62, **SILVER), part(0, 0.3, **BROWN)],
        **(dict(sparks=(0.2, 0.9, 1.0), sparks_from=0.62) if k else {}))
add(0, 24, 0, "item-dm2-16-24", SIDE_ON, 0, gain=1.3, thick=1.2)
add(0, 27, 0, "arrow", SIDE_ON, 45, thick=1.5, gain=1.4, parts=[part(0, 0.22, **paint(0.05, 0.4, 0.15))])
add(0, 31, 0, "poison-dart", SIDE_ON, 45, gain=1.2, parts=[part(0.62, 1, **paint(0.85, 0.02, 0.02))])
add(0, 33, 0, "made-branch", FRONT, 0)
for k in range(6):
    add(0, 35, k, "wand", SIDE_ON, 45, parts=whole(LYTE), rainbow=k / 6)
add(0, 36, 0, "staff", SIDE_ON, 45, thick=1.5, parts=[part(0, 1, **LYTE)] + [part(i / 14, i / 14 + 0.022, **BLACK) for i in range(14)])
add(0, 37, 0, "dragon-spit-single", SIDE_ON, 45, thick=2.4, diagonal=True,
    parts=[part(0, 0.86, **GOLD), part(0.86, 1, **paint(0.01, 0.45, 0.06, rough=0.1))], halo=(0.88, 0.13, (0.3, 1.0, 0.3)))
add(0, 38, 0, "item-dm2-16-38", SIDE_ON, -45, gain=1.4, thick=1.2)
add(0, 39, 0, "sceptre-of-lyf", SIDE_ON, 45, thick=1.35, parts=whole(GOLD))
add(0, 41, 0, "made-bloom", FRONT, 0)
add(0, 42, 0, "made-numen", FRONT, 0)
add(0, 43, 0, "scarab", SIDE_ON, -35, gain=1.5)
blade(45, 0, thick=1.2, parts=[part(0, 0.3, **BLACK), part(0.3, 1, **IRON)])

# Clothes
W = dict(view=SIDE_ON, turn=0)
add(1, 0, 0, "fur-cape", **W, grey=1, tint=(1.0, 0.45, 0.08), gain=1.9)
add(1, 2, 0, "cloth-trousers", **W, grey=1, tint=(0.05, 0.22, 0.45), gain=1.1, axis=2, parts=[part(0.9, 1, **LEATHER)])
add(1, 5, 0, "leather-jerkin", **W, grey=1, tint=(0.10, 0.10, 0.11), gain=1.3)
add(1, 6, 0, "robe-skirt", **W, grey=1, tint=(0.10, 0.10, 0.11), gain=1.3, axis=2, parts=[part(0.93, 1, **GOLD)])
add(1, 9, 0, "torso-plate", TOP, 0, axis=1, parts=[part(0, 1, **RED), part(0.86, 1, **GOLD)])
add(1, 10, 0, "torso-plate", TOP, 0, parts=[part(0, 1, **LYTE), part(0.9, 1, **paint(0.1, 0.6, 0.7))])
add(1, 11, 0, "wrap-robe-top", **W, grey=1, tint=(1.0, 1.0, 1.0), gain=1.9, axis=2, parts=[part(0, 0.12, **paint(0.05, 0.6, 0.75))])
add(1, 12, 0, "wrap-robe-top", **W, grey=1, tint=(0.04, 0.08, 0.8), gain=2.2, axis=2, parts=[part(0.9, 1, **GOLD)])
add(1, 13, 0, "leather-jerkin", **W, grey=1, tint=(0.85, 0.05, 0.04), gain=3.0)
add(1, 14, 0, "robe-skirt", **W, grey=1, tint=(0.75, 0.04, 0.03), gain=2.0, axis=2, parts=[part(0.93, 1, **GOLD)])
add(1, 15, 0, "mail-leggings", **W, parts=whole(PLATE))
add(1, 17, 0, "cloth-trousers", **W, grey=1, tint=(0.48, 0.20, 0.07), gain=1.0, axis=2, parts=[part(0.9, 1, **BROWN)])
add(1, 19, 0, "leather-jerkin", **W, grey=1, tint=(0.62, 0.30, 0.12), gain=2.2, studs=(0.85, 0.83, 0.78))
add(1, 21, 0, "mail-shirt", **W, grey=1, tint=(1.0, 0.98, 0.95), gain=2.0)
add(1, 22, 0, "mail-shirt", **W, grey=1, tint=(1.0, 0.78, 0.58), gain=2.4)
add(1, 23, 0, "made-bandana", FRONT, 0)
add(1, 24, 0, "barbute-helmet", **W, parts=whole(PLATE), bars=(0.95, 0.62, 0.08))
add(1, 25, 0, "item-dm2-17-25", **W, gain=1.2)
add(1, 27, 0, "item-dm2-17-27", **W, gain=1.2)
add(1, 28, 0, "heater-shield", **W, parts=whole(RED))
for k in range(1, 5):
    add(1, 28, k, "heater-shield", **W, parts=whole(RED), burning=k, aura=(1.0, 0.35, 0.05))
for k in range(3):
    add(1, 29, k, "heater-shield", **W, parts=whole(paint(0.05, 0.62, 0.80, metal=0.1, rough=0.08)), rim=(1.0, 0.55, 0.1),
        **(dict(crystal=k) if k else {}))
add(1, 32, 0, "torso-plate", TOP, 0, parts=[part(0, 1, **PLATE), part(0.9, 1, **LEATHER)])
add(1, 37, 0, "plate-boots", **W, axis=2, parts=[part(0, 1, **PLATE), part(0, 0.2, **LEATHER)])
add(1, 43, 0, "crested-helm", **W, parts=whole(DARC), swirl=1)
add(1, 44, 0, "torso-plate", TOP, 0, parts=whole(DARC), swirl=2)
add(1, 45, 0, "plate-legs", **W, crop=0.2, parts=whole(DARC), swirl=3)
add(1, 46, 0, "plate-boots", **W, parts=whole(DARC), swirl=4)
add(1, 47, 0, "round-shield", **W, parts=whole(DARC), swirl=5)
add(1, 48, 0, "barbute-helmet", **W, parts=whole(LYTE))
for k in range(5):
    add(1, 49, k, "torso-plate", TOP, 0, parts=whole(LYTE), sign="triangle", lamp=(1.0, 0.45, 0.02), **(dict(crackle=k) if k else {}))
for k in range(5):
    add(1, 50, k, "plate-legs", **W, crop=0.2, axis=2, parts=[part(0, 1, **LYTE), part(0.34, 0.42, **paint(0.05, 0.25, 0.8, rough=0.2)),
        part(0.68, 0.74, **paint(0.95, 0.75, 0.1, rough=0.2))], lights=k)
add(1, 51, 0, "plate-boots", **W, axis=2, parts=[part(0, 1, **LYTE), part(0.86, 1, **GOLD), part(0.3, 0.38, **GOLD)])
for k in range(5):
    add(1, 52, k, "round-shield", **W, axis=2, parts=[part(0, 1, **LYTE), part(0.58, 0.82, **paint(0.05, 0.55, 0.8, metal=0.3, rough=0.2)),
        part(0.15, 0.46, **paint(1.0, 0.8, 0.05, metal=0.3, rough=0.25))], **(dict(sign="ring", lamp=(1.0, 0.05, 0.02), pulse=k) if k else {}))
add(1, 53, 0, "crested-helm", **W, axis=2, parts=[part(0, 1, **RED), part(0.82, 1, **GOLD)])
add(1, 54, 0, "torso-plate", TOP, 0, parts=[part(0, 1, **RED), part(0.9, 1, **GOLD)], sign="diamond", lamp=(0.05, 0.25, 0.7))
add(1, 55, 0, "plate-legs", **W, crop=0.2, axis=2, parts=[part(0, 1, **RED), part(0.92, 1, **GOLD)])
add(1, 56, 0, "plate-boots", **W, axis=2, parts=[part(0, 1, **RED), part(0.84, 1, **GOLD)])

# Potions: colour, how full, colour of the bubbles, frames
for kind, colour, level, bubble, frames in (
        (6, (0.01, 0.55, 0.03), 0.30, (0.5, 1.0, 0.5), 4), (7, (0.75, 0.01, 0.01), 0.50, (1.0, 0.4, 0.3), 4),
        (8, (0.35, 0.55, 0.60), 0.44, (0.2, 0.95, 1.0), 4), (9, (0.72, 0.73, 0.74), 0.36, (1.0, 1.0, 1.0), 4),
        (10, (0.18, 0.45, 0.18), 0.40, (0.7, 1.0, 0.7), 4), (11, (0.30, 0.11, 0.02), 0.50, None, 1),
        (12, (0.95, 0.45, 0.02), 0.46, (0.95, 0.08, 0.02), 4), (13, (0.80, 0.78, 0.02), 0.50, (1.0, 1.0, 0.7), 4),
        (14, (0.01, 0.05, 0.85), 0.34, (0.2, 0.75, 1.0), 4)):
    for k in range(frames):
        add(3, kind, k, "tall-flask", FRONT, 0, (1, 0, 14, 15), glass=colour, level=level, **(dict(bubbles=(bubble, k, level)) if bubble else {}))

# Containers
add(4, 1, 0, "cloth-sack", SIDE_ON, 0, gain=1.5)
add(4, 1, 1, "made-sack", (0, -1, 0.75), 0)
for k in range(2):
    add(4, 2, k, "made-box", (0.35, -1, 0.75), 0, open=k, box=(1, 7, 15, 15) if not k else (1, 0, 15, 15))
add(4, 3, 0, "quiver", SIDE_ON, 45, gain=1.5)
for kind, colour in ((8, (0.03, 0.32, 0.55)), (9, (0.22, 0.11, 0.04)), (10, (0.55, 0.02, 0.02)), (11, (0.42, 0.43, 0.44))):
    add(4, kind, 0, "made-map", FRONT, 0, colour=colour, side=kind == 11)

# Other things
for k, glow in enumerate((0.0, 0.25, 0.5, 0.75, 1.0)):
    add(5, 37, k, "moonstone-necklace", TOP, -90, axis=0, swell=2.2, grey=1, gain=1.1,
        parts=[part(0.86, 1, **paint(0.20 + 0.45 * glow, 0.02 + 0.1 * glow, 0.35 + 0.5 * glow, rough=0.1))],
        **(dict(halo=(0.5, 0.80, (0.75, 0.3, 1.0), 0.16 + 0.14 * glow)) if glow else {}))
add(5, 38, 0, "gold-necklace", TOP, -90, swell=1.9, gain=1.6, swap=(0.62, 1.3))
add(5, 39, 0, "moonstone-necklace", TOP, -90, axis=0, swell=1.6, grey=1, gain=1.5)
add(5, 40, 0, "cord-pendant", TOP, -90, swell=1.5, tint=(1.0, 0.75, 0.6), gain=1.6, axis=0, parts=[part(0.8, 1, **IRON)])
add(5, 41, 0, "gold-necklace", TOP, -90, swell=2.3, gain=1.1, tint=(0.6, 0.55, 0.5))
KEY = dict(view=FRONT, turn=0)
SILVERY, GOLDEN = (0.72, 0.73, 0.75), (1.0, 0.64, 0.14)
add(5, 10, 0, "made-key", **KEY, metal=SILVERY, bow="stone", stone=(0.75, 0.01, 0.02), cut=4)
add(5, 12, 0, "made-moon-key", **KEY, metal=GOLDEN)
add(5, 17, 0, "made-key", **KEY, metal=GOLDEN, bow="round", stone=None, cut=0)
add(5, 18, 0, "made-key", **KEY, metal=GOLDEN, bow="solid", stone=None, cut=3)
add(5, 24, 0, "made-key", **KEY, metal=GOLDEN, bow="barred", stone=None, cut=6)
for kind, sign in ((19, "f"), (20, "h"), (21, "g"), (22, "i")):
    add(5, kind, 0, "made-plate-key", **KEY, plate=sign)
add(5, 7, 0, "made-planks", FRONT, 0, small=True)
add(5, 53, 0, "made-planks", FRONT, 0)
add(5, 27, 0, "made-gem", FRONT, 0, stone=(0.85, 0.01, 0.02))
add(5, 28, 0, "made-crystal", FRONT, 0, stone=(0.0, 0.65, 0.05))
add(5, 30, 0, "jicama", SIDE_ON, 0, gain=0.95)
add(5, 33, 0, "made-fuse", FRONT, 0)
add(5, 34, 0, "dm2-toadstool", SIDE_ON, 0, gain=1.3)
add(5, 44, 0, "made-gear", FRONT, 0)
add(5, 47, 0, "made-blossom", FRONT, 0)
add(5, 48, 0, "made-sun", FRONT, 0)
add(5, 49, 0, "made-piece", FRONT, 0)
add(5, 50, 0, "made-palmapple", FRONT, 0)
add(5, 51, 0, "brown-mushroom", SIDE_ON, 0, gain=1.4)
add(5, 54, 0, "made-cover", FRONT, 0)
add(5, 55, 0, "made-tapestry", FRONT, 0)
add(5, 58, 0, "ore-lump", FRONT, 0, parts=whole(paint(0.65, 0.02, 0.02, rough=0.45)))
add(5, 59, 0, "dead-bat", TOP, 200, gain=1.5, tint=(1.15, 0.9, 0.7))
add(5, 60, 0, "tankard", SIDE_ON, 0, gain=1.3, mirror=True)
add(5, 61, 0, "made-bone", FRONT, 0)
add(5, 62, 0, "made-shell", FRONT, 0)
add(5, 63, 0, "made-orb", FRONT, 0, eye=(0.95, 0.02, 0.01))
add(5, 64, 0, "made-orb", FRONT, 0, eye=(0.02, 0.08, 0.95))
add(5, 66, 0, "made-orb", FRONT, 0, eye=(0.85, 0.01, 0.01), large=True)


# Shapes made here. They face -Y, with X to the right and Z up.
def solid(name, mesh, material, smooth=False):
    import bpy
    o = bpy.data.objects.new(name, mesh)
    mesh.materials.append(material)
    bpy.context.scene.collection.objects.link(o)
    if smooth:
        for f in mesh.polygons:
            f.use_smooth = True
    return o


def ball(x, y, z, rx, ry, rz, material):
    import bpy
    bpy.ops.mesh.primitive_uv_sphere_add(segments=48, ring_count=24, location=(x, y, z))
    o = bpy.context.object
    o.scale = (rx, ry, rz)
    o.data.materials.append(material)
    bpy.ops.object.shade_smooth()
    return o


def lathe(profile, material, n=64, open_top=False):
    """Turn (radius, height) pairs around the Z axis."""
    import bpy
    verts = [(r * math.cos(2 * math.pi * i / n), r * math.sin(2 * math.pi * i / n), z) for r, z in profile for i in range(n)]
    faces = [(j * n + i, j * n + (i + 1) % n, (j + 1) * n + (i + 1) % n, (j + 1) * n + i)
             for j in range(len(profile) - 1) for i in range(n)]
    me = bpy.data.meshes.new("lathe")
    me.from_pydata(verts, [], faces)
    return solid("lathe", me, material, True)


def block(x0, x1, y0, y1, z0, z1, material, round_=0.03):
    import bpy
    bpy.ops.mesh.primitive_cube_add(size=1, location=((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2))
    o = bpy.context.object
    o.scale = (x1 - x0, y1 - y0, z1 - z0)
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    m = o.modifiers.new("b", "BEVEL")
    m.width, m.segments = round_, 3
    o.data.materials.append(material)
    return o


def tube(points, r, material, cyclic=False):
    import bpy
    c = bpy.data.curves.new("tube", "CURVE")
    c.dimensions = "3D"
    c.bevel_depth = 1.0
    c.bevel_resolution = 6
    c.use_fill_caps = True
    line = c.splines.new("NURBS")
    line.points.add(len(points) - 1)
    for i, (at, q) in enumerate(zip(line.points, points)):
        at.co = (*q, 1)
        at.radius = r[i] if isinstance(r, (list, tuple)) else r
    line.use_endpoint_u, line.use_cyclic_u, line.order_u = not cyclic, cyclic, 4
    c.materials.append(material)
    o = bpy.data.objects.new("tube", c)
    bpy.context.scene.collection.objects.link(o)
    return o


def grain(colour, across=14.0, rough=0.7):
    """Wood with long grain along X."""
    m = plain_material("wood", colour, 0.0, rough)
    tree = m.node_tree
    b = next(n for n in tree.nodes if n.type == "BSDF_PRINCIPLED")
    coord, size = tree.nodes.new("ShaderNodeTexCoord"), tree.nodes.new("ShaderNodeMapping")
    size.inputs["Scale"].default_value = (1.2, across, across)
    noise = tree.nodes.new("ShaderNodeTexNoise")
    noise.inputs["Detail"].default_value = 8
    ramp = tree.nodes.new("ShaderNodeValToRGB")
    ramp.color_ramp.elements[0].position, ramp.color_ramp.elements[1].position = 0.3, 0.7
    ramp.color_ramp.elements[0].color = (*[c * 0.35 for c in colour], 1)
    ramp.color_ramp.elements[1].color = (*[min(1, c * 1.5) for c in colour], 1)
    bump = tree.nodes.new("ShaderNodeBump")
    bump.inputs["Strength"].default_value = 0.4
    bump.inputs["Distance"].default_value = 0.03
    link = tree.links.new
    link(coord.outputs["Object"], size.inputs[0])
    link(size.outputs[0], noise.inputs["Vector"])
    link(noise.outputs["Fac"], ramp.inputs[0])
    link(ramp.outputs[0], b.inputs["Base Color"])
    link(noise.outputs["Fac"], bump.inputs["Height"])
    link(bump.outputs[0], b.inputs["Normal"])
    return m


def mottled(colour, other, scale=4.0, rough=0.6, metal=0.0, coat=0.0, bump_=0.3):
    m = plain_material("mottled", colour, metal, rough, coat)
    tree = m.node_tree
    b = next(n for n in tree.nodes if n.type == "BSDF_PRINCIPLED")
    coord = tree.nodes.new("ShaderNodeTexCoord")
    noise = tree.nodes.new("ShaderNodeTexNoise")
    noise.inputs["Scale"].default_value, noise.inputs["Detail"].default_value = scale, 8
    ramp = tree.nodes.new("ShaderNodeValToRGB")
    ramp.color_ramp.elements[0].position, ramp.color_ramp.elements[1].position = 0.38, 0.62
    ramp.color_ramp.elements[0].color, ramp.color_ramp.elements[1].color = (*colour, 1), (*other, 1)
    bump = tree.nodes.new("ShaderNodeBump")
    bump.inputs["Strength"].default_value, bump.inputs["Distance"].default_value = bump_, 0.03
    tree.links.new(coord.outputs["Object"], noise.inputs["Vector"])
    tree.links.new(noise.outputs["Fac"], ramp.inputs[0])
    tree.links.new(ramp.outputs[0], b.inputs["Base Color"])
    tree.links.new(noise.outputs["Fac"], bump.inputs["Height"])
    tree.links.new(bump.outputs[0], b.inputs["Normal"])
    return m


def gold(rough=0.28):
    return worn(plain_material("gold", (1.0, 0.64, 0.14), 1.0, rough))


def make_branch(o):
    bark, leaf = mottled((0.16, 0.07, 0.03), (0.34, 0.17, 0.07), 9), mottled((0.03, 0.18, 0.03), (0.08, 0.34, 0.06), 5)
    tube([(-1.5, 0, -1.9), (-0.8, 0, -1.0), (-0.5, 0, -0.4), (0.2, 0, 0.3), (0.3, 0, 0.9), (1.0, 0, 1.7)], [0.2, 0.18, 0.16, 0.14, 0.11, 0.07], bark)
    tube([(-0.5, 0, -0.5), (-1.1, 0, -0.1), (-1.5, 0, 0.1)], [0.12, 0.09, 0.05], bark)
    tube([(0.2, 0, 0.3), (0.9, 0, 0.4), (1.4, 0, 0.2)], [0.1, 0.08, 0.05], bark)
    rng = random.Random(4)
    for cx, cz, count in ((0.8, 1.4, 16), (-1.5, 0.1, 7), (1.4, 0.3, 7)):
        for _ in range(count):
            b = ball(cx + rng.uniform(-.55, .55), rng.uniform(-.3, .2), cz + rng.uniform(-.4, .4), 0.30, 0.03, 0.14, leaf)
            b.rotation_euler = (rng.uniform(-.7, .7), rng.uniform(0, 3.1), rng.uniform(-.5, .5))


def make_bloom(o):
    bark = mottled((0.20, 0.09, 0.03), (0.38, 0.20, 0.08), 8)
    leaf = mottled((0.02, 0.22, 0.03), (0.06, 0.42, 0.06), 5)
    petal = mottled((0.01, 0.03, 0.45), (0.05, 0.15, 0.95), 3, 0.35)
    eye = plain_material("eye", (1.0, 0.8, 0.1), 0.0, 0.5)
    tube([(-1.1, 0, -1.9), (-0.9, 0, -0.9), (-0.2, 0, -0.1), (0.3, 0, 0.9)], [0.2, 0.17, 0.13, 0.08], bark)
    tube([(-0.2, 0, -0.1), (0.8, 0, 0.0), (1.2, 0, -0.1)], 0.08, bark)
    tube([(-0.7, 0, -0.6), (-1.2, 0, 0.2), (-1.1, 0, 0.7)], 0.08, bark)
    for x, z, a in ((-1.5, -0.6, 0.5), (0.2, -0.9, -0.5), (0.5, 0.5, 0.9)):
        ball(x, 0, z, 0.42, 0.05, 0.17, leaf).rotation_euler = (0.3, a, 0)
    for x, z, r in ((0.3, 1.2, 0.72), (1.35, -0.1, 0.62), (-1.1, 0.95, 0.55)):
        for k in range(6):
            a = math.pi * k / 3 + x
            ball(x + r * 0.55 * math.cos(a), -0.2, z + r * 0.55 * math.sin(a), r * 0.5, 0.09, r * 0.3, petal).rotation_euler = (0.25, -a, 0)
        ball(x, -0.3, z, r * 0.24, 0.12, r * 0.24, eye)


def make_blossom(o):
    petal = mottled((0.85, 0.85, 0.88), (1.0, 1.0, 1.0), 3, 0.4)
    for ring, n, length in ((0, 6, 1.0), (1, 6, 0.72)):
        for k in range(n):
            a = 2 * math.pi * (k + 0.5 * ring) / n + 0.3
            b = ball(length * 0.85 * math.cos(a), -0.15 * ring, length * 0.85 * math.sin(a), length * 0.85, 0.10, 0.26, petal)
            b.rotation_euler = (0.3, -a, 0)
    ball(0, -0.3, 0, 0.3, 0.2, 0.3, mottled((0.9, 0.7, 0.05), (1.0, 0.9, 0.3), 12))


def make_numen(o):
    metal = gold()
    tube([(-1.0, 0, -1.0), (-0.3, 0, -0.3), (0.3, 0, 0.3), (1.0, 0, 1.0)], 0.17, metal)
    for i in range(7):
        t = -0.75 + 0.25 * i
        ball(t, 0, t, 0.24, 0.24, 0.24, metal)
    for s in (1, -1):
        ball(s * 1.05, 0, s * 1.05, 0.38, 0.3, 0.38, metal)
        for a in (0.05, math.pi / 4, math.pi / 2 - 0.05):
            tube([(s * 1.05, 0, s * 1.05), (s * (1.05 + 0.6 * math.cos(a)), 0, s * (1.05 + 0.6 * math.sin(a))),
                  (s * (1.35 + 0.75 * math.cos(math.pi / 4 + (a - math.pi / 4) * 0.5)), 0, s * (1.35 + 0.75 * math.sin(math.pi / 4 + (a - math.pi / 4) * 0.5)))],
                 [0.15, 0.13, 0.03], metal)


def make_bandana(o):
    cloth = mottled((0.55, 0.02, 0.02), (0.85, 0.05, 0.03), 2.5, 0.75)
    trim = mottled((0.9, 0.5, 0.05), (1.0, 0.7, 0.15), 4, 0.6)
    tube([(-1.7, 0, 0.1), (-0.8, -0.3, 0.45), (0.2, -0.4, 0.2), (0.9, -0.1, 0.0)], [0.3, 0.46, 0.44, 0.2], cloth).scale = (1, 0.5, 1)
    tube([(-1.7, -0.3, 0.3), (-0.8, -0.55, 0.72), (0.2, -0.55, 0.45), (0.9, -0.3, 0.1)], 0.07, trim)
    tube([(-1.7, -0.3, -0.1), (-0.8, -0.55, 0.15), (0.2, -0.55, -0.1), (0.9, -0.3, -0.1)], 0.07, trim)
    ball(0.95, -0.15, 0.0, 0.26, 0.24, 0.26, cloth)
    outline_solid("tail", [(1.0, 0.1), (1.9, 0.75), (1.75, 0.2), (1.15, -0.1)], [], 0.06, cloth, 0.04)
    outline_solid("tail", [(1.0, 0.0), (1.85, -0.35), (1.55, -0.75), (0.95, -0.2)], [], 0.06, trim, 0.04)


def make_sack(o):
    """An open leather sack that leans, with folds running down from the cord."""
    import bpy
    hide = mottled((0.20, 0.085, 0.045), (0.33, 0.15, 0.08), 2.5, 0.6)
    dark = plain_material("dark", (0.012, 0.007, 0.004), 0, 0.9)
    body = lathe([(0.02, -1.0), (0.55, -1.0), (0.98, -0.86), (1.2, -0.5), (1.22, -0.1), (1.02, 0.3), (0.74, 0.55), (0.62, 0.66),
                  (0.68, 0.8), (0.9, 1.02), (0.98, 1.1), (0.9, 1.08), (0.6, 0.8), (0.56, 0.6), (0.5, 0.3), (0.0, 0.25)], hide, 160)
    for v in body.data.vertices:
        a, z = math.atan2(v.co.y, v.co.x), v.co.z
        near = math.exp(-((z - 0.72) / 0.42) ** 2)
        fold = 1 + near * (0.075 * math.sin(11 * a + 0.6 * math.sin(3 * a)) + 0.04 * math.sin(23 * a)) + 0.05 * math.sin(2 * a + 1) * (1 - near)
        v.co.x, v.co.y = v.co.x * fold, v.co.y * fold
        v.co.z += 0.10 * near * math.sin(3 * a + 0.5) * (z > 0.7)
    inside = lathe([(0.60, 0.80), (0.0, 0.62)], dark)
    cord = tube([(0.70 * math.cos(math.pi * k / 8), 0.70 * math.sin(math.pi * k / 8), 0.66 + 0.03 * math.sin(k)) for k in range(16)], 0.045,
                mottled((0.45, 0.30, 0.15), (0.6, 0.42, 0.22), 12), True)
    for ob in (body, inside, cord):
        ob.rotation_euler = (0.25, 0.42, 0)
    bpy.context.view_layer.update()


def make_box(o):
    wood, brass, dark = grain((0.30, 0.13, 0.045)), gold(0.35), plain_material("dark", (0.015, 0.008, 0.005), 0, 0.9)
    block(-1.5, 1.5, -0.9, 0.9, -0.5, 0.15, wood)
    block(-0.17, 0.17, -0.98, -0.86, -0.2, 0.2, brass)
    for x in (-1.38, 1.38):
        block(x - 0.07, x + 0.07, -0.94, 0.94, -0.53, 0.17, brass)
    if o["open"]:
        block(-1.32, 1.32, -0.74, 0.74, 0.11, 0.17, dark)
        block(-1.5, 1.5, 0.85, 1.15, 0.2, 1.75, wood)
        block(-1.25, 1.25, 0.80, 0.86, 0.45, 1.5, dark)
        rng = random.Random(2)
        for _ in range(34):
            b = ball(rng.uniform(-1.1, 1.1), rng.uniform(-0.6, 0.6), 0.2 + rng.uniform(0, 0.1), 0.17, 0.17, 0.035, brass)
            b.rotation_euler = (rng.uniform(-.5, .5), rng.uniform(-.5, .5), 0)
    else:
        block(-1.53, 1.53, -0.93, 0.93, 0.19, 0.42, wood)


def make_map(o):
    c = o["colour"]
    frame = mottled([v * 0.55 for v in c], [min(1, v * 1.35) for v in c], 3.5, 0.45, 0.35)
    glass = plain_material("screen", (0.0, 0.0, 0.001), 0.0, 0.95)
    next(n for n in glass.node_tree.nodes if n.type == "BSDF_PRINCIPLED").inputs["Specular IOR Level"].default_value = 0.0
    for x0, x1, z0, z1 in ((-1.3, 1.3, 0.95, 1.4), (-1.3, 1.3, -1.4, -0.95), (-1.3, -0.9, -1.4, 1.4), (0.9, 1.3, -1.4, 1.4)):
        block(x0, x1, -0.2, 0.2, z0, z1, frame, 0.07)
    block(-1.0, 1.0, -0.05, 0.1, -1.05, 1.05, glass, 0.01)
    for x in (-1.1, 1.1):
        for z in (-1.18, 1.18):
            ball(x, -0.2, z, 0.1, 0.06, 0.1, worn(plain_material("rivet", (0.7, 0.68, 0.6), 1.0, 0.3)))
    if o["side"]:
        block(1.32, 1.62, -0.15, 0.15, -1.2, 1.2, mottled((0.28, 0.12, 0.05), (0.42, 0.2, 0.08), 4), 0.1)


def make_moon_key(o):
    metal = gold()
    ring = [(-1.1 + 0.95 * math.cos(t), 0.95 * math.sin(t)) for t in [math.radians(52 + 256 * i / 40) for i in range(41)]]
    ring += [(-0.75 + 0.775 * math.cos(t), 0.775 * math.sin(t)) for t in [math.radians(282 - 204 * i / 40) for i in range(41)]]
    outline_solid("moon", ring, [], 0.18, metal, 0.05)
    tube([(-1.75, 0, 0), (-0.6, 0, 0), (0.5, 0, 0), (1.9, 0, 0)], 0.15, metal)
    for x in (0.9, 1.35, 1.75):
        block(x - 0.12, x + 0.12, -0.08, 0.08, -0.5, 0.5, metal, 0.03)


def make_plate_key(o):
    metal, dark = gold(), mottled((0.16, 0.07, 0.02), (0.28, 0.14, 0.05), 6, 0.5)
    sign = o["plate"]
    if sign == "h":
        outline_solid("plate", [(0, -1.2), (1.2, 0), (0, 1.2), (-1.2, 0)], [], 0.3, metal, 0.09)
        outline_solid("boss", [(0, -0.6), (0.6, 0), (0, 0.6), (-0.6, 0)], [], 0.55, metal, 0.08)
        return
    if sign == "i":
        outline_solid("plate", [(-1, -0.4), (-0.3, -1), (1, -0.9), (1, 0.4), (0.3, 1), (-1, 0.9)], [], 0.3, metal, 0.09)
        for k in range(3):
            tube([(-0.6 + 0.3 * k, -0.25, -0.6), (-0.3 + 0.3 * k, -0.3, 0.0), (0.0 + 0.3 * k, -0.25, 0.6)], 0.08, metal)
        return
    edge = [(-1, -1), (1, -1), (1, 1), (-1, 1)] if sign == "f" else [(-1, -0.5), (-0.5, -1), (1, -1), (1, 0.5), (0.5, 1), (-1, 1)]
    inner = [(x * 0.74, y * 0.74) for x, y in edge]
    outline_solid("frame", edge, [inner], 0.3, metal, 0.06)
    outline_solid("field", inner, [], 0.1, dark if sign == "f" else plain_material("blue", (0.01, 0.06, 0.5), 0.2, 0.15, 1.0), 0.02)
    if sign == "f":
        for x in (-0.3, 0.3):
            block(x - 0.07, x + 0.07, -0.2, 0, -0.62, 0.62, metal, 0.03)
            block(-0.62, 0.62, -0.2, 0, x - 0.07, x + 0.07, metal, 0.03)
    else:
        outline_solid("ring", circle(0, 0, 0.5), [circle(0, 0, 0.3)], 0.3, metal, 0.03)
        block(-0.6, 0.6, -0.2, 0, -0.07, 0.07, metal, 0.03)


def make_planks(o):
    wood = grain((0.34, 0.16, 0.06))
    if o.get("small"):
        for a, y in ((0.55, 0), (-0.35, -0.2)):
            block(-1.5, 1.5, y - 0.08, y + 0.08, -0.17, 0.17, wood).rotation_euler = (0, -a, 0)
    else:
        b = block(-1.9, 1.9, -0.14, 0.14, -0.42, 0.42, wood)
        b.rotation_euler = (0.25, -0.72, 0)


def make_crystal(o):
    import bmesh
    import bpy
    bm = bmesh.new()
    n, rng = 6, random.Random(5)
    rings = [[bm.verts.new((x, r * math.cos(2 * math.pi * (i + .3) / n), r * math.sin(2 * math.pi * (i + .3) / n))) for i in range(n)]
             for x, r in ((-1.0, 0.55), (0.7, 0.55))]
    ends = [bm.verts.new((-1.6, 0, 0)), bm.verts.new((1.5, 0, 0))]
    for i in range(n):
        j = (i + 1) % n
        bm.faces.new((rings[0][i], rings[0][j], rings[1][j], rings[1][i]))
        bm.faces.new((ends[0], rings[0][j], rings[0][i]))
        bm.faces.new((ends[1], rings[1][i], rings[1][j]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new("crystal")
    bm.to_mesh(me)
    c = bpy.data.objects.new("crystal", me)
    c.rotation_euler = (0, -0.75, 0)
    bpy.context.scene.collection.objects.link(c)
    for level in (0.3, 0.7, 1.0, 1.8):
        me.materials.append(plain_material("f", [min(1, v * level + (0.08 if level > 1.5 else 0)) for v in o["stone"]], 0, 0.05, 1.0))
    for f in me.polygons:
        f.material_index = rng.randrange(4)


def make_fuse(o):
    import bpy
    brass, steel = mottled((0.30, 0.14, 0.05), (0.45, 0.24, 0.10), 6, 0.4, 0.8), worn(plain_material("s", (0.6, 0.61, 0.63), 1.0, 0.3))
    parts = [lathe([(0, -0.95), (0.42, -0.95), (0.46, 0.95), (0, 0.95)], plain_material("glass", (0.10, 0.12, 0.14), 0.0, 0.03, 1.0))]
    for s in (-1, 1):
        parts.append(lathe([(0, s * 0.9), (0.56, s * 0.9), (0.58, s * 1.35), (0.25, s * 1.45), (0.2, s * 1.75), (0, s * 1.75)], steel))
        parts.append(lathe([(0.5, s * 0.75), (0.62, s * 0.8), (0.62, s * 0.95), (0.5, s * 1.0)], brass))
    for p in parts:
        p.rotation_euler = (0, math.pi / 2, 0)
    hot = bpy.data.materials.new("hot")
    hot.use_nodes = True
    b = next(n for n in hot.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    b.inputs["Emission Color"].default_value, b.inputs["Emission Strength"].default_value = (1.0, 0.45, 0.1, 1), 2.0
    tube([(-0.9, -0.48, 0), (-0.3, -0.48, 0.13), (0.3, -0.48, -0.13), (0.9, -0.48, 0)], 0.035, hot)


def make_gear(o):
    metal = mottled((0.42, 0.20, 0.07), (0.62, 0.34, 0.13), 5, 0.4, 0.85)
    n, ring = 10, []
    for i in range(n):
        for da, r in ((-.30, 1.0), (-.20, 1.32), (.20, 1.32), (.30, 1.0)):
            a = 2 * math.pi * (i + da) / n
            ring.append((r * math.cos(a), r * math.sin(a)))
    outline_solid("gear", ring, [circle(0, 0, 0.26)], 0.36, metal, 0.05)
    outline_solid("rim", circle(0, 0, 0.95), [circle(0, 0, 0.74)], 0.62, metal, 0.04)
    outline_solid("hub", circle(0, 0, 0.46), [circle(0, 0, 0.26)], 0.8, metal, 0.05)


def make_sun(o):
    frame, sky, metal = grain((0.30, 0.13, 0.05)), plain_material("sky", (0.02, 0.12, 0.5), 0, 0.25, 1.0), gold()
    outline_solid("frame", [(-1.5, -1), (1.5, -1), (1.5, 1), (-1.5, 1)], [[(-1.2, -.7), (1.2, -.7), (1.2, .7), (-1.2, .7)]], 0.34, frame, 0.06)
    outline_solid("sky", [(-1.25, -.75), (1.25, -.75), (1.25, .75), (-1.25, .75)], [], 0.06, sky, 0.0)
    half = [(0.55 * math.cos(math.pi * i / 24), -0.68 + 0.55 * math.sin(math.pi * i / 24)) for i in range(25)]
    outline_solid("sun", half, [], 0.24, metal, 0.05)
    for k in range(9):
        a = math.pi * (k + 0.5) / 9
        r1 = 1.28 if 1 <= k <= 7 else 1.1
        pts = [(0.66 * math.cos(a - .09), -.68 + 0.66 * math.sin(a - .09)), (r1 * math.cos(a), min(0.66, -.68 + r1 * math.sin(a))),
               (0.66 * math.cos(a + .09), -.68 + 0.66 * math.sin(a + .09))]
        outline_solid("ray", pts, [], 0.16, metal, 0.02)


def make_piece(o):
    stone = mottled((0.01, 0.05, 0.45), (0.05, 0.30, 0.95), 2.2, 0.2, 0.2, 1.0)
    ring = [(-1.5, 1.1), (1.5, 1.1), (1.35, 0.3), (0.9, -0.45), (0.2, -1.0), (-0.1, -0.75), (-0.5, -0.9), (-0.7, -0.35), (-1.2, -0.3), (-1.1, 0.4)]
    outline_solid("piece", ring, [], 0.35, stone, 0.09)
    white = plain_material("white", (0.8, 0.92, 1.0), 0.2, 0.3)
    tube([(-1.0, -0.3, 0.85), (-0.2, -0.3, 0.55), (0.5, -0.3, 0.75), (1.1, -0.3, 0.5)], 0.07, white)
    tube([(-0.6, -0.3, 0.1), (0.0, -0.3, -0.1), (0.5, -0.3, 0.15)], 0.07, white)


def make_palmapple(o):
    ball(0, 0, 0, 1, 1, 0.97, mottled((0.38, 0.01, 0.01), (0.62, 0.03, 0.02), 2.5, 0.22, 0, 0.8, 0.08))
    ball(0.25, -0.55, 0.72, 0.17, 0.12, 0.10, mottled((0.5, 0.3, 0.05), (0.8, 0.5, 0.1), 9))


def make_cover(o):
    metal = mottled((0.20, 0.20, 0.21), (0.42, 0.42, 0.43), 4, 0.45, 0.85)
    outline_solid("plate", [(-1.2, -1.2), (1.2, -1.2), (1.2, 1.2), (-1.2, 1.2)], [], 0.2, metal, 0.07)
    for x in (-0.95, 0.95):
        for z in (-0.95, 0.95):
            ball(x, -0.14, z, 0.14, 0.1, 0.14, metal)
    tube([(-0.5, -0.2, 0.7), (-0.5, -0.2, 0.1), (0.1, -0.2, -0.1), (0.1, -0.2, -0.8)], 0.07, metal)
    tube([(0.55, -0.2, 0.8), (0.55, -0.2, 0.3), (0.6, -0.2, -0.3), (0.6, -0.2, -0.7)], 0.07, metal)
    ball(-0.5, -0.2, -0.45, 0.16, 0.05, 0.16, mottled((0.35, 0.12, 0.04), (0.5, 0.2, 0.07), 9))


def make_tapestry(o):
    cloth, trim = mottled((0.38, 0.01, 0.01), (0.60, 0.03, 0.02), 9, 0.85), mottled((0.85, 0.5, 0.06), (1.0, 0.72, 0.15), 12, 0.5, 0.3)
    dark = plain_material("dark", (0.02, 0.01, 0.01), 0, 0.6)
    tube([(-1.5, 0, 1.25), (-0.5, 0, 1.25), (0.5, 0, 1.25), (1.5, 0, 1.25)], 0.10, trim)
    outline_solid("cloth", [(-1.25, 1.2), (-1.25, -0.9), (-0.6, -1.3), (0, -0.95), (0.6, -1.3), (1.25, -0.9), (1.25, 1.2)], [], 0.06, cloth, 0.03)
    for x in (-1.12, 1.12):
        block(x - 0.06, x + 0.06, -0.12, 0, -0.85, 1.15, trim, 0.02)
    outline_solid("eye", circle(0, 0.2, 0.75, squash=0.6), [circle(0, 0.2, 0.62, squash=0.55)], 0.16, trim, 0.02)
    ball(0, -0.05, 0.2, 0.28, 0.12, 0.28, trim)
    ball(0, -0.14, 0.2, 0.12, 0.08, 0.14, dark)


def make_bone(o):
    bone = mottled((0.62, 0.55, 0.40), (0.85, 0.79, 0.64), 3, 0.5)
    tube([(-1.3, 0, -0.9), (-0.5, 0, -0.3), (0.5, 0, 0.3), (1.3, 0, 0.9)], [0.24, 0.17, 0.17, 0.24], bone)
    for s in (-1, 1):
        for dx, dz in ((0.18, -0.16), (-0.12, 0.24)):
            ball(s * (1.35 + dx), 0, s * (0.95 + dz), 0.28, 0.24, 0.28, bone)


def make_shell(o):
    import bpy
    shell = mottled((0.01, 0.05, 0.45), (0.05, 0.35, 0.9), 2, 0.2, 0.1, 1.0)
    n, m, verts, faces = 96, 24, [], []
    for j in range(m + 1):
        v = j / m
        for i in range(n + 1):
            a = math.pi * (0.06 + 0.88 * i / n)
            rib = 1 + 0.05 * math.cos(22 * a)
            r = 1.3 * v * rib
            verts.append((r * math.cos(a), -0.55 * math.sin(math.pi * min(v, 0.98) * 0.62) * rib, -0.7 + r * math.sin(a) * 1.05))
    for j in range(m):
        for i in range(n):
            k = j * (n + 1) + i
            faces.append((k, k + 1, k + n + 2, k + n + 1))
    me = bpy.data.meshes.new("shell")
    me.from_pydata(verts, [], faces)
    solid("shell", me, shell, True)
    ball(0, -0.05, -0.72, 0.34, 0.2, 0.16, shell)


def make_orb(o):
    metal = worn(plain_material("metal", (0.72, 0.73, 0.75), 1.0, 0.3))
    dark = plain_material("dark", (0.02, 0.02, 0.025), 0.5, 0.4)
    eye = plain_material("eye", o["eye"], 0.0, 0.05, 1.0)
    ball(0, 0, 0, 0.97, 0.97, 0.97, dark)
    for sx in (-1, 1):
        for sz in (-1, 1):
            # Four plates with a dark cross between them.
            import bpy
            b = ball(0, 0, 0, 1, 1, 1, metal)
            for axis, s in ((0, sx), (2, sz)):
                bpy.ops.object.mode_set(mode="EDIT")
                bpy.ops.mesh.select_all(action="SELECT")
                co, no = [0, 0, 0], [0, 0, 0]
                co[axis], no[axis] = 0.05 * s, s
                bpy.ops.mesh.bisect(plane_co=co, plane_no=no, clear_inner=True, clear_outer=False)
                bpy.ops.object.mode_set(mode="OBJECT")
    r = 0.5 if o.get("large") else 0.3
    outline_solid("ring", circle(0, 0, r + 0.12), [circle(0, 0, r)], 0.3, metal, 0.05).location.y = -0.88
    ball(0, -0.86, 0, r, 0.22, r, eye)
    if o.get("large"):
        ball(0, -1.05, 0, 0.2, 0.06, 0.2, dark)


MAKERS = {name[5:].replace("_", "-"): f for name, f in list(globals().items()) if name.startswith("make_")}
base.MADE.update({f"made-{name}": f for name, f in MAKERS.items()})


def seed(icon):
    return random.Random(zlib.crc32(str(icon).encode()))


def soft(a, radius):
    import numpy as np
    from PIL import Image, ImageFilter
    return np.asarray(Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(radius)), np.float32) / 255


def drawn(n, painter, radius=1):
    import numpy as np
    from PIL import Image, ImageDraw
    sheet = Image.new("L", (n, n))
    painter(ImageDraw.Draw(sheet))
    return soft(np.asarray(sheet) / 255, radius)


def noise(n, cells, rng):
    """Smooth random field from 0 to 1."""
    import numpy as np
    from PIL import Image
    small = np.array([[rng.random() for _ in range(cells)] for _ in range(cells)], np.float32)
    return np.asarray(Image.fromarray(small).resize((n, n), Image.BICUBIC))


def paint_over(image, colour, mask):
    """Dye the surface and keep its light and shade."""
    import numpy as np
    shade = image[..., :3].mean(2, keepdims=True)
    dyed = np.clip(np.array(colour) * (0.35 + 1.1 * shade) + np.maximum(shade - 0.75, 0) * 0.8, 0, 1)
    out = image.copy()
    out[..., :3] = image[..., :3] * (1 - mask[..., None]) + dyed * mask[..., None]
    return out


def dm2_effects(image, options, icon):
    import numpy as np
    n = image.shape[0]
    yy, xx = np.mgrid[0:n, 0:n] / n
    a = image[..., 3]
    flat = lambda c: np.broadcast_to(np.array(c, float), image[..., :3].shape)
    rows, cols = np.nonzero(a > 0.5)
    cx, cy = (cols.min() + cols.max()) / 2 / n, (rows.min() + rows.max()) / 2 / n
    wide, high = np.ptp(cols) / n, np.ptp(rows) / n
    if "bubbles" in options:
        colour, frame, level = options["bubbles"]
        rng, top = seed(icon), 1 - level

        def dots(d):
            for _ in range(15):
                y = rng.uniform(top + 0.04, 0.93)
                reach = 0.27 * math.sqrt(max(0.05, 1 - ((y - 0.72) / 0.25) ** 2))
                x, r = 0.5 + rng.uniform(-reach, reach), rng.uniform(0.010, 0.024)
                d.ellipse([n * (x - r), n * (y - r), n * (x + r), n * (y + r)], fill=230)
        image = over(flat(colour), drawn(n, dots, 1.5) * a * 0.85, image)
    if "rainbow" in options:
        t = ((xx - yy) * 2.2 + options["rainbow"]) % 1
        k = (np.array([5, 3, 1]) + t[..., None] * 6) % 6
        image = paint_over(image, (1, 1, 1), np.zeros((n, n)))
        hue = 1 - np.clip(np.minimum(k, 4 - k), 0, 1)
        shade = image[..., :3].mean(2, keepdims=True)
        image[..., :3] = np.clip(hue * (0.35 + 1.1 * shade) + np.maximum(shade - 0.75, 0), 0, 1)
        glow = np.clip(soft(a, n / 40) * 1.4, 0, 1) * (1 - a)
        image = base.over_behind(hue, 0.6 * glow, image)
    if "licks" in options:
        rng = np.random.default_rng(options["licks"])
        for t in rng.uniform(0.42, 0.95, 6):
            image = base.flame(image, rng.uniform(0.0, 0.3), f"{icon}{t:.2f}", (t, 1 - t))
    if "burning" in options:
        rng = seed(icon)
        v = np.clip((yy - cy) / high + 0.5, 0, 1)
        field = noise(n, 9, rng) * 0.6 + noise(n, 18, rng) * 0.4
        heat = np.clip((field - 0.38) * 3.2 + (v - 0.5) * 0.7, 0, 1)
        image = over(flat((1.0, 0.42, 0.02)), np.clip(heat * 2, 0, 1) * a * 0.9, image)
        image = over(flat((1.0, 0.86, 0.25)), np.clip(heat * 2.2 - 1.1, 0, 1) * a * 0.95, image)
    if "studs" in options:
        def heads(d):
            for i in range(40):
                for j in range(40):
                    x, y, r = (i + 0.5 * (j % 2)) / 15, j / 17, 0.0085
                    d.ellipse([n * (x - r), n * (y - r), n * (x + r), n * (y + r)], fill=255)
        m = drawn(n, heads, 1)
        inner = np.clip((soft(a, n / 40) - 0.8) * 6, 0, 1)
        image = over(flat((0.03, 0.02, 0.02)), np.roll(m, (n // 130, n // 130), (0, 1)) * inner * 0.7, image)
        image = over(flat(options["studs"]), m * inner, image)
    if "rim" in options:
        edge = (soft(a, n / 26) < 0.86) & (a > 0.1)
        image = paint_over(image, options["rim"], soft(edge.astype(float), 1.2) * (a > 0))
    if "crystal" in options:
        k = options["crystal"]

        def rays(d):
            for i in range(8):
                t = math.pi * i / 4 + 0.2 * k
                r = (0.30 if i % 2 == 0 else 0.18) * (1 if k == 2 else 0.8)
                w = 0.012 + 0.008 * k
                d.polygon([(n * (cx + r * math.cos(t)), n * (cy + r * math.sin(t))),
                           (n * (cx + w * math.cos(t + 1.57)), n * (cy + w * math.sin(t + 1.57))),
                           (n * (cx - w * math.cos(t + 1.57)), n * (cy - w * math.sin(t + 1.57)))], fill=255)
        m = drawn(n, rays, 2)
        image = over(flat((0.85, 1.0, 1.0)), np.clip(m + 0.6 * soft(m, n / 30), 0, 1) * a, image)
    if "bars" in options:
        bar = ((np.abs(xx - cx) < 0.045) | ((np.abs(yy - cy + 0.04) < 0.045))).astype(float)
        image = paint_over(image, options["bars"], soft(bar, 1.5) * a)
    if "swirl" in options:
        rng = seed(options["swirl"])
        field = noise(n, 5, rng) * 0.7 + noise(n, 9, rng) * 0.3
        pale = np.clip((field - np.median(field[a > 0.5])) * 14, 0, 1)
        shade = image[..., :3].mean(2, keepdims=True)
        light = np.clip(0.42 + 1.5 * shade, 0, 1) * np.array([0.95, 0.96, 0.92])
        image = image.copy()
        image[..., :3] = image[..., :3] * (1 - pale[..., None]) + light * pale[..., None]
    if "sign" in options:
        kind, lamp = options["sign"], options["lamp"]
        r = 0.16 * min(1, 0.85 + 0.08 * options.get("pulse", options.get("crackle", 1)))

        def mark(d):
            shapes = dict(triangle=[(-1, -.8), (1, -.8), (0, 1)], diamond=[(0, -1), (1, 0), (0, 1), (-1, 0)])
            if kind in shapes:
                d.polygon([(n * (cx + r * x), n * (cy + r * y)) for x, y in shapes[kind]], fill=255)
            else:
                d.ellipse([n * (cx - r), n * (cy + 0.12 - r), n * (cx + r), n * (cy + 0.12 + r)], fill=255)
                q = r * (0.25 + 0.12 * options.get("pulse", 0))
                d.ellipse([n * (cx - q), n * (cy + 0.12 - q), n * (cx + q), n * (cy + 0.12 + q)], fill=40)
        m = drawn(n, mark, 1.5) * a
        image = paint_over(image, (0.05, 0.05, 0.06), np.clip(soft(m, 5) * 2.2, 0, 1) * a)
        image = paint_over(image, lamp, m)
        if kind != "diamond":
            image = over(flat(lamp), np.maximum(soft(m, n / 24) * 0.45, m * 0.6) * a, image)
    if "crackle" in options:
        rng = seed(icon)

        def arcs(d):
            for _ in range(5):
                t = rng.uniform(0, 6.3)
                x, y, line = cx + 0.1 * math.cos(t), cy + 0.1 * math.sin(t), []
                for _ in range(6):
                    line.append((n * x, n * y))
                    x += 0.07 * math.cos(t) + rng.uniform(-.045, .045)
                    y += 0.07 * math.sin(t) + rng.uniform(-.045, .045)
                d.line(line, fill=255, width=max(2, n // 110))
        m = drawn(n, arcs, 1)
        image = over(flat(CYAN), np.clip(soft(m, n / 60) * 2.2, 0, 1) * 0.75, image)
        image = over(flat((0.75, 0.97, 1.0)), m, image)
    if "lights" in options:
        k = options["lights"]

        def lamps(d):
            for i in range(4):
                for side in (-1, 1):
                    x, y = cx + side * 0.27 * wide, cy - 0.33 * high + 0.19 * high * i
                    r = 0.022
                    d.ellipse([n * (x - r), n * (y - r), n * (x + r), n * (y + r)], fill=255 if i == (k - 1) % 4 and k else 90)
        m = drawn(n, lamps, 1) * a
        image = over(flat((0.2, 0.6, 1.0)), np.clip(m + soft(m, n / 50), 0, 1), image)
    return image


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    glbs, out = Path(sys.argv[1]), Path(sys.argv[2])
    out.mkdir(parents=True, exist_ok=True)
    base.EFFECTS.append(dm2_effects)
    base.PICTURES.update(P)
    for name in sys.argv[3:] or sorted(P):
        if name not in P:
            sys.exit(f"no picture {name}")
        base.render(name, glbs, out)
        print(name, P[name][0], flush=True)


if __name__ == "__main__":
    main()
