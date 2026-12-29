#!/usr/bin/env python3
"""Bake original smooth food models for PC34 junk types 29 through 36.

F0115 uses G526 apple, G527 corn, G524 bread, G525 cheese,
G570 screamer slice, G569 worm round, G504 drumstick and G565 dragon steak.
The source outlines and colors guide these authored volumetric models.
"""
import argparse
from collections import Counter
import math
import re
from pathlib import Path

PI = math.pi
TAU = 2 * PI
MATERIALS = {
    "apple": ((.55, .012, .008), .25, .02),
    "stem": ((.12, .047, .012), .80, 0),
    "leaf": ((.045, .28, .018), .55, 0),
    "corn": ((.78, .45, .016), .37, 0),
    "husk": ((.035, .24, .009), .60, 0),
    "bread": ((.27, .092, .019), .86, 0),
    "score": ((.59, .32, .11), .93, 0),
    "cheese": ((.65, .25, .025), .72, 0),
    "wax": ((.61, .012, .008), .34, .01),
    "skin": ((.014, .41, .042), .47, 0),
    "flesh": ((.91, .87, .77), .51, 0),
    "edge": ((.012, .045, .72), .36, 0),
    "red": ((.72, .014, .008), .41, 0),
    "bore": ((.025, .009, .008), .66, 0),
    "bone": ((.61, .55, .38), .72, 0),
    "roast": ((.28, .09, .018), .68, 0),
}


def cross(a, b):
    return (a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2],
            a[0]*b[1]-a[1]*b[0])


def sub(a, b):
    return tuple(x-y for x, y in zip(a, b))


def unit(v):
    n = math.sqrt(sum(x*x for x in v))
    return tuple(x/n for x in v) if n > 1e-14 else (0, 1, 0)


def rotate(p, angle, center):
    x, y, z = p
    c, s = math.cos(angle), math.sin(angle)
    return (center[0]+c*x-s*y, center[1]+s*x+c*y, center[2]+z)


class Model:
    def __init__(self):
        self.vertices, self.indices, self.materials = [], [], []
        self.colors = {}

    def surface(self, fn, nu, nv, material, variation=0):
        """Periodic u surface, with smooth finite-difference normals."""
        if material not in self.materials:
            self.materials.append(material)
        slot = self.materials.index(material)
        start = len(self.vertices)
        for j in range(nv+1):
            v = .00001 + (1-.00002)*j/nv
            for i in range(nu+1):
                u = i/nu
                p = fn(u, v)
                du = sub(fn(u+1e-5, v), fn(u-1e-5, v))
                dv = sub(fn(u, min(1, v+1e-5)), fn(u, max(0, v-1e-5)))
                n = unit(cross(dv, du))
                shade = 1 + variation * math.sin(p[0]*47+p[1]*23) * math.cos(p[2]*39-p[1]*18)
                self.vertices.append((p, n, (u, v), slot, shade))
        for j in range(nv):
            for i in range(nu):
                a = start+j*(nu+1)+i
                b = a+nu+1
                self.indices.extend((a, b, a+1, a+1, b, b+1))

    def ellipsoid(self, center, radii, material, angle=0, nu=20, nv=12, variation=0):
        def fn(u, v):
            a, b = TAU*u, PI*(v-.5)
            p = (radii[0]*math.cos(b)*math.cos(a), radii[1]*math.sin(b),
                 radii[2]*math.cos(b)*math.sin(a))
            return rotate(p, angle, center)
        self.surface(fn, nu, nv, material, variation)


def apple():
    m = Model()
    def fruit(u, v):
        a, b = TAU*u, PI*(v-.5)
        r = math.cos(b)
        lobes = 1 + .045*math.cos(5*a)*abs(math.sin(b))**3
        y = .83*math.sin(b)
        y -= .21*math.exp(-(r/.30)**2) if b > 0 else -.10*math.exp(-(r/.30)**2)
        return (.67*r*lobes*math.cos(a), .92+y, .61*r*lobes*math.sin(a))
    m.surface(fruit, 40, 24, "apple", .035)
    m.ellipsoid((.025, 1.65, 0), (.055, .20, .055), "stem", -.22, 12, 8)
    m.ellipsoid((.24, 1.67, .015), (.24, .055, .105), "leaf", .30, 16, 8)
    return m


def corn():
    m = Model()
    angle = -.37
    center = (0, .93, 0)
    # A tapered cob lies diagonally, with a green husk around its base.
    def cob(u, v):
        a, b = TAU*u, PI*(v-.5)
        x = .91*math.sin(b)
        r = .28*math.cos(b)*(1+.18*math.sin(b))
        return rotate((x, r*math.cos(a), r*math.sin(a)), angle, center)
    # The parametric cob is oriented along X. Reverse u for outward normals.
    m.surface(lambda u,v: cob(-u,v), 24, 20, "corn")
    for row in range(8):
        x = -.74 + row*.17
        radius = .28*math.sqrt(max(.05, 1-(x/.91)**2))*(1+.18*x/.91)
        for col in range(6):
            a = TAU*(col+(row%2)*.08)/6
            p = rotate((x, radius*math.cos(a), radius*math.sin(a)), angle, center)
            m.ellipsoid(p, (.080, .072, .072), "corn", angle, 8, 4)
    for x, y, z, tilt in ((.63,.65,.0,-.55),(.65,.71,.12,-.72),(.61,.70,-.12,-.65)):
        m.ellipsoid((x,y,z), (.30,.095,.09), "husk", tilt, 16, 8)
    return m


def bread():
    m = Model()
    angle = .20
    center = (0, .88, 0)
    def loaf(u, v):
        a, b = TAU*u, PI*(v-.5)
        x = .88*math.cos(b)*math.cos(a)
        y = .63*math.sin(b)
        z = .53*math.cos(b)*math.sin(a)
        if y > 0:
            # Three shallow diagonal cuts in the upper crust.
            for cut in (-.48, -.10, .28):
                distance = x-cut-.35*z
                y -= .065*math.exp(-(distance/.065)**2)*(y/.63)**2
        return rotate((x,y,z), angle, center)
    m.surface(loaf, 64, 40, "bread", .10)
    # Pale crumb blends into the crust inside each scored groove.
    c, s = math.cos(angle), math.sin(angle)
    crust, crumb = MATERIALS["bread"][0], MATERIALS["score"][0]
    for i, (p, _, _, _, shade) in enumerate(m.vertices):
        px, py = p[0]-center[0], p[1]-center[1]
        x, y = c*px+s*py, -s*px+c*py
        if y <= 0:
            continue
        distance = min(abs(x-cut-.35*p[2]) for cut in (-.48,-.10,.28))
        blend = math.exp(-(distance/.058)**4)*min(1,(y/.30)**2)
        m.colors[i] = tuple((a*(1-blend)+b*blend)*shade for a,b in zip(crust,crumb))
    return m


def cheese():
    m = Model()
    def wheel(u, v):
        a, b = TAU*u, PI*(v-.5)
        cb, sb = math.cos(b), math.sin(b)
        r = max(0, cb)**.30
        y = math.copysign(abs(sb)**.32, sb)
        return (.86*r*math.cos(a), .87+.65*y, .53*r*math.sin(a))
    # Separate the red wax top and golden rind at a narrow material boundary.
    m.surface(wheel, 48, 24, "cheese", .025)
    # A gently rounded wax cap follows the broad upper face.
    m.ellipsoid((0, 1.41, 0), (.78, .22, .47), "wax", 0, 40, 14, .025)
    return m


def bob_cut(name, bands, expected):
    """Reuse the checked Bob loft and face labels without a runtime CSB dependency.

    ReDMCSB DUNGEON.C G0237:241,242,244 and DUNVIEW.C G0209:1495,
    1494,1490 select G570, G569 and G565 in F0115:4927–4933.
    The matching cuts in tools/csb_models/export_morningstar.py already
    have those silhouettes. DM1 retains its own colours and surface finish.
    """
    path = Path(__file__).resolve().parents[1]/"src/csb_gpu"/f"csb_v22_{name}_mesh.inc"
    points, faces = path.read_text().split("static const FoodFace")
    xyz = [tuple(map(float, row.replace("f", "").split(",")))
           for row in re.findall(r"^\s*\{([^{}]+)\},", points, re.M)]
    cells = [tuple(map(int, row.split(",")))
             for row in re.findall(r"^\s*\{([^{}]+)\},", faces, re.M)]
    if (len(xyz), len(cells)) != expected:
        raise ValueError(f"Review {name} loft topology before baking")
    # Keep every profile station. Collapse one of every four angular
    # samples on the two cuts that exceed the DM1 static index budget.
    def retained(i):
        if name == "worm_round":
            return i-46 if (i//46)%4 == 2 else i
        if name == "screamer_slice" and i < 49*64 and i%4 == 2:
            return i-1
        return i

    kept = [i for i in range(len(xyz)) if retained(i) == i]
    ids = {i: j for j, i in enumerate(kept)}
    low = min(p[1] for p in xyz)
    scale = 1.8/(max(p[1] for p in xyz)-low)
    coords = [(x*scale, (y-low)*scale, z*scale) for x,y,z in map(xyz.__getitem__, kept)]
    normals = [[0.,0.,0.] for _ in kept]
    labels = [Counter() for _ in kept]
    m = Model()
    for a,b,c,label in cells:
        tri = [ids[retained(i)] for i in (a,b,c)]
        if len(set(tri)) < 3:
            continue
        p,q,r = (coords[i] for i in tri)
        normal = cross(sub(q,p), sub(r,p))
        for i in tri:
            labels[i][label] += 1
            for axis in range(3):
                normals[i][axis] += normal[axis]
        m.indices.extend(tri)
    for i, p in enumerate(coords):
        label = labels[i].most_common(1)[0][0]
        material, tint = bands[label]
        if material not in m.materials:
            m.materials.append(material)
        m.vertices.append((p,unit(normals[i]),(p[0],p[1]),m.materials.index(material),tint))
    return m


def screamer():
    return bob_cut("screamer_slice", [
        ("flesh",1), ("edge",1), ("skin",1), ("skin",1.4),
        ("skin",.65), ("skin",.10)], (3138,6272))


def worm():
    return bob_cut("worm_round", [
        ("red",1), ("red",.7), ("red",.40), ("skin",1),
        ("skin",.6), ("skin",1.5), ("flesh",.9), ("bore",1)], (2944,5888))


def dragon():
    return bob_cut("dragon_steak", [
        ("red",1), ("red",.36), ("flesh",1), ("bore",1)], (1666,3328))


def drumstick():
    m = Model()
    angle = .20
    # Ivory shaft and two rounded joint ends.
    m.ellipsoid((-.57,.77,0),(.32,.095,.105),"bone",angle,20,10)
    m.ellipsoid((-.81,.69,.045),(.10,.12,.10),"bone",angle,12,8)
    m.ellipsoid((-.80,.73,-.055),(.10,.11,.10),"bone",angle,12,8)
    def meat(u, v):
        a, b = TAU*u, PI*(v-.5)
        x = .72*math.sin(b)
        r = .40*math.cos(b)*(1+.40*math.sin(b))
        ripple = 1+.025*math.cos(5*a+3*b)*math.cos(b)
        return rotate((x,r*math.cos(a)*ripple,r*math.sin(a)*ripple),
                      angle,(.13,.97,0))
    m.surface(lambda u,v: meat(-u,v), 32, 24, "roast", .12)
    return m


def present_from_above(model, angle):
    """Match the elevated view of the PC34 food icons."""
    c, s = math.cos(angle), math.sin(angle)
    points = []
    for p, n, uv, slot, shade in model.vertices:
        x, y, z = p
        y -= .9
        q = (x, .9+c*y-s*z, s*y+c*z)
        normal = (n[0], c*n[1]-s*n[2], s*n[1]+c*n[2])
        points.append((q, normal, uv, slot, shade))
    low = min(p[0][1] for p in points)
    high = max(p[0][1] for p in points)
    scale = 1.8/(high-low)
    model.vertices = [
        ((p[0], (p[1]-low)*scale, p[2]), unit((n[0], n[1]/scale, n[2])),
         uv, slot, shade) for p, n, uv, slot, shade in points
    ]


def floats(values):
    return ",".join(f"{x:.8e}f" for x in values)


def bake():
    lines = ["/* Generated by tools/bake_dm1_food.py. Authored PC34 food models. */",
             '#include "dm1_modern_item_mesh.h"']
    for subtype, make in enumerate(
            (apple, corn, bread, cheese, screamer, worm, drumstick, dragon), 29):
        model = make()
        if subtype in (29, 30, 31, 32, 35):
            present_from_above(model, {29:.40, 30:.52, 31:.60, 32:.95, 35:.42}[subtype])
        if len(model.vertices)>4096 or len(model.indices)>16384 or len(model.materials)>4:
            raise ValueError(f"Food {subtype} exceeds native mesh limits")
        name = f"dm1_food_{subtype}"
        lines += [f"static const DM1ModernCreatureMesh {name}_mesh = {{",
                  f" {len(model.vertices)}, {len(model.indices)}, {{"]
        for p, n, uv, slot, shade in model.vertices:
            rough = MATERIALS[model.materials[slot]][1]
            lines.append("  {"+floats((*p,*n,*uv,rough))+f",{slot}"+"},")
        lines += [" }, {"]
        for i in range(0,len(model.indices),24):
            lines.append("  "+",".join(map(str,model.indices[i:i+24]))+",")
        lines += [" },0,0","};",f"static const DM1ModernCreatureMaterial {name}_materials[] = {{"]
        for mat in model.materials:
            color, rough, metal = MATERIALS[mat]
            lines.append(" {{"+floats(color)+"},"+floats((rough,metal))+",{0,0,0}},")
        lines += ["};",f"static const DM1ModernCreatureSurface {name}_surfaces[] = {{"]
        for i, (p, n, uv, slot, shade) in enumerate(model.vertices):
            color, rough, metal = MATERIALS[model.materials[slot]]
            color = model.colors.get(i, tuple(c*shade for c in color))
            color = tuple(max(0,min(1,c)) for c in color)
            lines.append(" {"+floats((*uv,rough,metal))+",{"+floats(color)+"},{"+floats(n)+"}},")
        lines += ["};",f"static const uint16_t {name}_corners[] = {{"]
        for i in range(0,len(model.indices),24):
            lines.append("  "+",".join(map(str,model.indices[i:i+24]))+",")
        lines += ["};",f"static const DM1ModernItemImport {name}_import = {{",
                  f" &{name}_mesh,{name}_materials,{name}_surfaces,{name}_corners,",
                  f" {len(model.materials)},sizeof({name}_surfaces)/sizeof(*{name}_surfaces)","};"]
    return "\n".join(lines)+"\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    output = Path(__file__).resolve().parents[1]/"src/engine/dm1_modern_food.h"
    text = bake()
    if args.check:
        if output.read_text() != text:
            raise SystemExit("Food mesh tables are stale")
    else:
        output.write_text(text)


if __name__ == "__main__":
    main()
