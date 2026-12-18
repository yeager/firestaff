"""Generate the standalone Modern DM1 Red Dragon from editable sections.

Run in a fresh Blender 5.0.1 background session. No external art is loaded.
"""
from math import cos, sin, tau
from pathlib import Path

import bpy
from mathutils import Vector

OUT = Path(__file__).resolve().parent
if not bpy.app.background or bpy.data.filepath:
    raise RuntimeError("Run in a fresh Blender background session without an input scene.")
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version = 0
scene = bpy.context.scene
root = bpy.data.collections.new("Red Dragon | crouching study")
studio = bpy.data.collections.new("Studio | render only")
for collection in (root, studio):
    scene.collection.children.link(collection)


def material(name, color, roughness, metallic=0.0, patina=None, glow=0):
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*color, 1)
    mat.use_nodes = True
    nodes, links = mat.node_tree.nodes, mat.node_tree.links
    bsdf = next(node for node in nodes if node.type == "BSDF_PRINCIPLED")
    bsdf.inputs["Base Color"].default_value = mat.diffuse_color
    bsdf.inputs["Roughness"].default_value = roughness
    bsdf.inputs["Metallic"].default_value = metallic
    if glow:
        bsdf.inputs["Emission Color"].default_value = mat.diffuse_color
        bsdf.inputs["Emission Strength"].default_value = glow
    if patina:
        geometry = nodes.new("ShaderNodeNewGeometry")
        geometry.location = (-1000, 0)
        for i, scale in enumerate((5, 63)):
            noise = nodes.new("ShaderNodeTexNoise")
            noise.location = (-780, 300 - i * 430)
            noise.inputs["Scale"].default_value = scale
            noise.inputs["Detail"].default_value = 5
            noise.inputs["Roughness"].default_value = .68
            noise.inputs["Distortion"].default_value = .24
            links.new(geometry.outputs["Position"], noise.inputs["Vector"])
            if i == 0:
                ramp = nodes.new("ShaderNodeValToRGB")
                ramp.location = (-510, 300)
                colors = ramp.color_ramp.elements
                colors[0].position, colors[0].color = .28, (*patina, 1)
                colors[1].position, colors[1].color = .68, (*[c * 1.65 for c in color], 1)
                colors.new(.46).color = (*[c * .54 for c in color], 1)
                links.new(noise.outputs["Fac"], ramp.inputs["Fac"])
                links.new(ramp.outputs["Color"], bsdf.inputs["Base Color"])
            bump = nodes.new("ShaderNodeBump")
            bump.location = (-500 + 200 * i, -100 - 160 * i)
            bump.inputs["Strength"].default_value = .32 if i else .24
            bump.inputs["Distance"].default_value = .009 if i else .045
            links.new(noise.outputs["Fac"], bump.inputs["Height"])
            if i:
                links.new(coarse.outputs["Normal"], bump.inputs["Normal"])
                links.new(bump.outputs["Normal"], bsdf.inputs["Normal"])
            else:
                coarse = bump
    return mat


shell = material("Vermilion scales", (.182, .015, .01), .45, .16, (.052, .017, .014))
scute = material("Firebrick ridges", (.251, .028, .016), .39, .21, (.051, .012, .008))
horn = material("Ironwood horns", (.073, .038, .029), .35, .21, (.136, .074, .034))
joint = material("Crease", (.037, .005, .006), .56, .09, (.022, .011, .008))
fang = material("Obsidian tip", (.015, .012, .012), .32, .24, (.042, .027, .023))
belly = material("Ochre shields", (.167, .046, .02), .44, .1, (.066, .027, .014))
membrane = material("Oxblood membrane", (.113, .008, .008), .55, .07, (.05, .012, .007))
ivory = material("Weathered ivory", (.65, .458, .253), .32, .02, (.192, .091, .043))
amber = material("Ember iris", (.49, .009, .001), .16, glow=1.27)
fire = material("Incandescent core", (1, .26, .004), .12, glow=4.5)
slate = material("Slate", (.006, .006, .008), .9, patina=(.016, .011, .009))
ground_bsdf = next(node for node in slate.node_tree.nodes if node.type == "BSDF_PRINCIPLED")
ground_bsdf.inputs["Specular IOR Level"].default_value = .12


def scales(mat, frequency):
    tree = mat.node_tree
    bsdf = next(node for node in tree.nodes if node.type == "BSDF_PRINCIPLED")
    geometry = next(node for node in tree.nodes if node.type == "NEW_GEOMETRY")
    cells = tree.nodes.new("ShaderNodeTexVoronoi")
    cells.location = (-980, -690)
    cells.feature = "DISTANCE_TO_EDGE"
    cells.inputs["Scale"].default_value = frequency
    cells.inputs["Randomness"].default_value = .739
    tree.links.new(geometry.outputs["Position"], cells.inputs["Vector"])
    edge = tree.nodes.new("ShaderNodeValToRGB")
    edge.location = (-712, -765)
    edge.color_ramp.elements[0].position = .008
    edge.color_ramp.elements[1].position = .094
    edge.color_ramp.interpolation = "EASE"
    tree.links.new(cells.outputs["Distance"], edge.inputs["Fac"])
    bump = tree.nodes.new("ShaderNodeBump")
    bump.location = (-118, -681)
    bump.inputs["Strength"].default_value = .37
    bump.inputs["Distance"].default_value = .016
    tree.links.new(edge.outputs["Color"], bump.inputs["Height"])
    tree.links.new(bsdf.inputs["Normal"].links[0].from_socket, bump.inputs["Normal"])
    tree.links.new(bump.outputs["Normal"], bsdf.inputs["Normal"])


scales(shell, 10.5)
scales(scute, 14)


def pivot(name, where, parent=None):
    obj = bpy.data.objects.new(name, None)
    root.objects.link(obj)
    obj.empty_display_type = "PLAIN_AXES"
    obj.empty_display_size = .08
    obj.location = where
    if parent:
        obj.parent = parent
        obj.location -= parent.matrix_world.translation
    bpy.context.view_layer.update()
    return obj


def skin(name, rings, materials, select, parent, level=1):
    """Join closed, consistently wound rings. Local origin follows the joint."""
    n = len(rings[0])
    faces, indices = [], []
    for i in range(len(rings) - 1):
        for j in range(n):
            a, b = i * n + j, i * n + (j + 1) % n
            faces.append((a, b, b + n, a + n))
            indices.append(select(i, j))
    faces.extend((tuple(reversed(range(n))), tuple(range((len(rings)-1)*n, len(rings)*n))))
    indices.extend((indices[0], indices[-1]))
    data = bpy.data.meshes.new(name)
    origin = parent.matrix_world.translation
    data.from_pydata([Vector(p) - origin for ring in rings for p in ring], [], faces)
    for mat in materials:
        data.materials.append(mat)
    for poly, index in zip(data.polygons, indices):
        poly.use_smooth = True
        poly.material_index = index
    obj = bpy.data.objects.new(name, data)
    root.objects.link(obj)
    obj.parent = parent
    if level:
        modifier = obj.modifiers.new("Smooth contours", "SUBSURF")
        modifier.levels = modifier.render_levels = level
    return obj


def sweep(name, path, parent, surface=shell, width=1, axis=(0, 1, 0),
          tip=None, n=10, flutes=0, level=1):
    """Sweep tapered, slightly ridged ellipses along a transported frame."""
    points = [Vector(row[:3]) for row in path]
    u = Vector(axis)
    rings = []
    for i, (p, row) in enumerate(zip(points, path)):
        t = (points[min(i+1, len(points)-1)] - points[max(i-1, 0)]).normalized()
        if abs(t.dot(u)) > .995:
            u = t.orthogonal()
        u = (u - t * u.dot(t)).normalized()
        v = t.cross(u)
        ring = []
        for j in range(n):
            a = tau * j / n
            r = row[3] * (1 + flutes * cos(4*a))
            ring.append(p + r * (width*cos(a)*u + sin(a)*v))
        rings.append(ring)
    mats = [surface, tip[0]] if tip else [surface]
    return skin(name, rings, mats, lambda i, j: int(bool(tip) and i >= tip[1]), parent, level)


def thorn(name, a, b, c, r, parent, surface=horn):
    sweep(name, [(*a, r), (*b, r*.64), (*c, .001)], parent, surface,
          tip=(fang, 1), n=7)


def ellipsoid(name, center, size, parent, surface):
    x, y, z = center
    rx, ry, rz = size
    sweep(name, [(x, y, z + rz*sin(tau*i/28), rx*max(.001, cos(tau*i/28)))
                 for i in range(-7, 8)], parent, surface, ry/rx, n=20)


def loft(name, rows, parent, surface=shell, ventral=joint, square=.8):
    """Build a bilaterally symmetric body from width and height stations."""
    rings = []
    for y, z, width, height in rows:
        ring = []
        for j in range(20):
            a = tau*j/20
            x, dz = sin(a), cos(a)
            ring.append((width*x*abs(x)**(square-1) if abs(x) > 1e-8 else 0,
                         y, z + height*dz*max(.0001, abs(dz))**(square-1)))
        rings.append(ring)
    return skin(name, rings, [surface, ventral],
                lambda i, j: int(7 <= j < 13), parent, 2)


def blade(name, path, parent, surface=scute, width=.63, level=1):
    """A shield with a raised keel along its long axis."""
    sweep(name, path, parent, surface, width, axis=(0, 0, 1),
          n=12, flutes=.135, level=level)


def ribbed_horn(name, path, parent):
    rings = []
    for a, b in zip(path, path[1:]):
        for t, scale in ((0, 1.03), (.14, .94), (.66, .99), (.96, 1)):
            p = [(1-t)*x + t*y for x, y in zip(a, b)]
            p[-1] *= scale
            rings.append(p)
    sweep(name, rings + [path[-1]], parent, horn, tip=(fang, len(rings)-7),
          n=12, flutes=.117, level=1)


body = pivot("Chest", (0, 0, 1.4))
loft("Haunches and rib cage", [(-1.54, 1.59, .38, .45), (-1.326, 1.55, .81, .836),
    (-.87, 1.48, 1.06, 1.026), (-.33, 1.43, 1.066, .974),
    (.344, 1.326, .906, .779), (1.016, 1.268, .924, .827),
    (1.595, 1.222, .766, .706), (2.12, 1.161, .424, .423)],
    body, ventral=belly, square=.94)
neck = pivot("Neck", (0, -.62, 1.76), body)
sweep("Bent neck", [(0, -.587, 1.586, .799), (0, -.812, 1.96, .799),
    (0, -1.158, 2.185, .716), (0, -1.513, 2.262, .604),
    (0, -1.826, 2.21, .53)], neck, width=.97, axis=(1, 0, 0), n=20, level=2)
for i in range(6):
    y, z = -1.367 - .075*i, .756 + i*.151
    w = .461 + .061*sin(.7*i)
    sweep(f"Throat shield {i+1}", [(-w, y+.187, z+.13, .036),
        (-w*.83, y+.086, z+.075, .132), (0, y-.103, z-.066, .168),
        (w*.83, y+.086, z+.075, .132), (w, y+.187, z+.13, .036)], neck,
        belly, width=.58, n=10, flutes=.086)
for i, (y, z, length) in enumerate((
        (-1.179, 2.754, .472), (-.861, 2.612, .544), (-.572, 2.44, .477),
        (-.268, 2.33, .456), (.064, 2.171, .429), (.394, 2.03, .392),
        (.732, 2.006, .38), (1.081, 2.015, .35), (1.45, 1.938, .321),
        (1.736, 1.777, .256))):
    sweep(f"Spinal crest {i+1}", [(0, y-.165, z-.1, .104), (0, y, z+.024, .142),
          (0, y+.13, z+length*.66, .079), (0, y+.243, z+length, .001)],
          neck if i < 2 else body, scute, axis=(1, 0, 0), width=.54, tip=(horn, 2))

# Curl the tail out beside the right hind leg so the tip reads against the floor.
tail = [(0, 1.57, 1.225, .598), (.006, 2.134, 1.117, .492),
        (.236, 2.717, .824, .393), (.781, 3.064, .569, .308),
        (1.638, 3.155, .39, .247), (2.374, 2.989, .316, .195),
        (2.772, 2.458, .253, .154), (2.781, 1.819, .218, .12),
        (2.521, 1.197, .197, .086), (2.406, .643, .254, .049),
        (2.46, .186, .449, .006)]
tail_base = pivot("Tail", tail[0][:3], body)
sweep("Tapered tail", tail, tail_base, width=.95, axis=(1, 0, 0), n=16, level=2)
for i, (a, b) in enumerate(zip(tail, tail[1:])):
    start, end = Vector(a[:3]), Vector(b[:3])
    for j in range(2):
        t = .25 + .5*j
        p = start.lerp(end, t)
        r = (1-t)*a[3] + t*b[3]
        p.z += r*.73
        d = (end-start).normalized()
        thorn(f"Tail spine {i+1}.{j+1}", p, p+r*(.33*d+Vector((0, 0, .385))),
              p+r*(1.09*d+Vector((0, 0, .997))), r*.305, tail_base, scute)

# Head cross sections broaden behind the nasal bridge before reaching the neck.
head = pivot("Skull", (0, -1.564, 2.27), neck)
loft("Maxilla and skull", [(-3.248, 1.853, .137, .102), (-3.181, 1.938, .375, .246),
    (-2.964, 2.004, .471, .282), (-2.722, 2.074, .437, .299),
    (-2.476, 2.229, .562, .424), (-2.251, 2.369, .751, .532),
    (-1.924, 2.395, .789, .59), (-1.65, 2.336, .639, .553),
    (-1.383, 2.273, .478, .426)], head, square=.69)
jaw = pivot("Jaw hinge", (0, -2.104, 1.984), head)
loft("Lower jaw", [(-3.137, 1.385, .18, .085), (-3.066, 1.412, .322, .122),
     (-2.88, 1.452, .41, .138), (-2.609, 1.541, .438, .146),
     (-2.307, 1.714, .54, .215), (-1.982, 1.936, .54, .224)], jaw, square=.78)
loft("Tongue", [(-3.044, 1.506, .116, .044), (-2.82, 1.593, .256, .062),
     (-2.486, 1.703, .274, .086), (-2.382, 1.849, .34, .137)], jaw,
     membrane, joint)
loft("Throat shadow", [(-2.569, 1.795, .308, .151), (-2.324, 1.846, .495, .258),
    (-2.067, 1.97, .523, .27)], head, joint)
for i, (y, z, r) in enumerate(((-2.987, 2.252, .146), (-2.758, 2.332, .162),
                               (-2.554, 2.512, .177), (-2.37, 2.713, .214),
                               (-2.155, 2.875, .21), (-1.9, 2.949, .204))):
    blade(f"Nasal ridge {i+1}", [(0, y-.183, z-.118, .008), (0, y-.02, z-.042, r),
          (0, y+.11, z+.066, r*.82), (0, y+.19, z+.089, .018)], head, width=.51)
for i, (y, z, r) in enumerate(((-2.24, 2.796, .208), (-2.041, 2.879, .31),
                               (-1.801, 2.854, .442), (-1.551, 2.768, .486))):
    sweep(f"Crown prong {i+1}", [(0, y, z, .123), (0, y+.079, z+.135, .111),
          (0, y+.148, z+r*.892, .051), (0, y+.121, z+r+.124, .001)],
          head, scute, tip=(horn, 2), axis=(1, 0, 0), width=.62)

for sign, side in ((-1, "Left"), (1, "Right")):
    def mirror(path):
        return [(sign*x, y, z, r) for x, y, z, r in path]

    def mirrored_pivot(name, xyz, parent):
        return pivot(f"{side} {name}", (sign*xyz[0], *xyz[1:]), parent)

    def shape(name, path, parent=head, surface=shell, **kwargs):
        return sweep(f"{side} {name}", mirror(path), parent, surface, **kwargs)

    def bead(name, p, size, parent, mat):
        ellipsoid(f"{side} {name}", (sign*p[0], *p[1:]), size, parent, mat)

    ribbed_horn(f"{side} great horn", mirror([(.508, -1.977, 2.694, .254),
        (.67, -1.821, 2.983, .227), (.872, -1.654, 3.218, .184),
        (1.026, -1.479, 3.433, .121), (1.076, -1.397, 3.647, .069),
        (1.03, -1.424, 3.831, .03), (.942, -1.503, 3.952, .001)]), head)
    bead("eye socket", (.465, -2.508, 2.427), (.211, .131, .146), head, fang)
    bead("eye", (.461, -2.592, 2.423), (.112, .073, .081), head, amber)
    bead("inner flame", (.45, -2.646, 2.411), (.055, .029, .041), head, fire)
    bead("slit", (.447, -2.672, 2.412), (.009, .008, .041), head, fang)
    shape("brow", [(.137, -2.692, 2.383, .07), (.329, -2.677, 2.46, .145),
        (.544, -2.571, 2.628, .152), (.673, -2.315, 2.807, .145),
        (.824, -2.133, 2.971, .005)], surface=scute, width=.83, flutes=.115)
    shape("cheekbone", [(.298, -2.667, 2.301, .074), (.544, -2.573, 2.271, .135),
        (.732, -2.332, 2.335, .161), (.872, -2.083, 2.404, .094),
        (1.118, -1.913, 2.434, .004)], surface=scute, flutes=.126, tip=(horn, 3))
    for i in range(3):
        x, y, z = .289+.055*i, -2.94+.156*i, 2.151+.062*i
        shape(f"snout scale {i+1}", [(x-.074, y-.138, z-.044, .017),
              (x, y, z, .074), (x+.076, y+.143, z+.032, .027)], surface=scute)
    shape("nostril rim", [(.132, -3.221, 2.00, .023), (.159, -3.223, 2.127, .05),
        (.239, -3.164, 2.182, .061), (.343, -3.11, 2.135, .052),
        (.386, -3.072, 2.05, .006)], surface=scute)
    bead("nostril", (.238, -3.17, 2.084), (.077, .046, .075), head, fang)
    for i, (x, y, z, dx, dy, dz) in enumerate((
            (.553, -2.07, 2.604, .612, .459, .503), (.64, -2.128, 2.467, .66, .461, .21),
            (.61, -2.167, 2.282, .618, .426, -.083), (.586, -2.203, 2.098, .492, .35, -.26),
            (.479, -2.263, 1.993, .341, .256, -.412))):
        shape(f"frill {i+1}", [(x, y, z, .201), (x+.166, y+.057, z+.043, .176),
               (x+.68*dx, y+.62*dy, z+.57*dz, .079), (x+dx, y+dy, z+dz, .002)],
              surface=shell, flutes=.107, tip=(horn, 2))
    for i, (x, y, z, r) in enumerate(((.113, -3.187, 1.781, .134), (.24, -3.125, 1.775, .16),
            (.346, -3.024, 1.785, .222), (.39, -2.905, 1.823, .133),
            (.384, -2.774, 1.868, .116), (.401, -2.644, 1.895, .094))):
        shape(f"upper tooth {i+1}", [(x, y, z+.046, .063), (x, y, z-.032, .053),
            (x*.96, y+.018, z-.74*r, .029), (x*.89, y+.058, z-r, .001)],
            surface=ivory, n=8)
        x, y, z = x*.932, y+.115, 1.515+.03*i
        shape(f"lower tooth {i+1}", [(x, y, z-.02, .044), (x, y, z+.024, .037),
            (x*.955, y+.02, z+.096, .001)], jaw, ivory, n=8)
    for i in range(3):
        x, y, z = .086+.134*i, -3.017+.141*i, 1.343+.048*i
        shape(f"chin spur {i+1}", [(x, y, z+.039, .083), (x, y-.028, z-.061, .07),
              (x+.029, y-.069, z-.239+.045*i, .002)], jaw, scute, tip=(horn, 1))

    # Folded elbows flank the rib cage. The hind legs drive the crouching pose.
    shoulder = mirrored_pivot("shoulder", (.683, -.753, 1.751), body)
    elbow = mirrored_pivot("elbow", (1.297, -.417, .989), shoulder)
    hip = mirrored_pivot("hip", (.633, 1.069, 1.324), body)
    hock = mirrored_pivot("hock", (1.289, 1.525, .592), hip)
    shape("upper arm", [(.621, -.865, 1.872, .391), (.937, -.799, 1.718, .573),
          (1.138, -.657, 1.396, .461), (1.289, -.374, 1.002, .322),
          (1.287, -.362, .914, .215)], shoulder, n=16, level=2)
    shape("forearm", [(1.275, -.33, 1.058, .244), (1.322, -.505, .901, .369),
          (1.329, -.872, .761, .348), (1.348, -1.244, .475, .21),
          (1.38, -1.55, .307, .195)], elbow, axis=(1, 0, 0), n=14, level=2)
    shape("haunch", [(.62, 1.263, 1.383, .413), (.906, 1.153, 1.447, .593),
          (1.205, .854, 1.16, .532), (1.29, .597, .86, .393),
          (1.265, .713, .644, .21)], hip, n=16, level=2)
    shape("shin", [(1.27, .533, .869, .265), (1.362, .856, .766, .304),
          (1.302, 1.283, .632, .242), (1.289, 1.591, .566, .176)], hip,
          axis=(1, 0, 0), n=12)
    shape("heel", [(1.274, 1.516, .647, .152), (1.376, 1.58, .464, .154),
          (1.47, 1.368, .278, .161), (1.524, 1.13, .206, .143)], hock)
    for i in range(4):
        x, y, z = 1.07+.085*i, -.963+.098*i, 1.983-.205*i
        blade(f"{side} shoulder shield {i+1}", mirror([(x-.32, y-.213, z+.028, .077),
            (x-.028, y, z, .298-i*.026), (x+.213, y+.19, z-.034, .217-i*.022),
            (x+.31, y+.452, z-.132, .012)]), shoulder, width=.52)
        shape(f"shoulder spur {i+1}", [(x+.039, y+.062, z+.028, .091),
              (x+.179, y+.175, z+.112, .062), (x+.293, y+.33, z+.229, .001)],
              shoulder, horn)
    for i in range(4):
        y, z = -.645-.206*i, 1.155-.143*i
        blade(f"{side} vambrace {i+1}", mirror([(1.323, y-.218, z-.113, .024),
            (1.341, y-.062, z+.012, .216-.018*i), (1.39, y+.084, z+.039, .156),
            (1.429, y+.207, z+.153, .005)]), elbow)
    for label, x, y, parent, scale in (("forefoot", 1.356, -1.63, elbow, 1),
                                       ("hindfoot", 1.568, 1.06, hock, .846)):
        foot = mirrored_pivot(label, (x, y, .21), parent)
        bead(label+" pad", (x, y, .209), (.362*scale, .366*scale, .2), foot, shell)
        for i in range(4):
            dx = (i-1.5)*.212*scale
            reach = (.461-.093*abs(i-1.5))*scale
            toe_x, toe_y = x+dx*1.188, y-reach
            shape(f"{label} digit {i+1}", [(x+dx*.44, y+.059, .237, .12),
                  (x+dx*.83, y-.14*scale, .222, .154*scale),
                  (toe_x, toe_y, .156, .129*scale),
                  (toe_x+.055*dx, toe_y-.079, .091, .061)], foot, shell,
                  axis=(1, 0, 0), n=10)
            shape(f"{label} talon {i+1}", [(toe_x-.032*dx, toe_y+.068, .179, .079),
                  (toe_x, toe_y-.032, .167, .097), (toe_x+dx*.1, toe_y-.166, .095, .061),
                  (toe_x+dx*.226, toe_y-.259, .01, .014),
                  (toe_x+dx*.24, toe_y-.283, .002, .001)], foot, horn,
                  tip=(ivory, 2), axis=(1, 0, 0))
            bead(f"{label} knuckle {i+1}", (x+.929*dx, y-.201, .303),
                 (.092*scale, .116*scale, .052), foot, scute)

    wing = mirrored_pivot("wing shoulder", (.673, -.416, 1.939), body)
    wrist = mirrored_pivot("wing wrist", (1.659, -.257, 3.258), wing)
    shape("wing upper arm", [(.567, -.478, 1.965, .265), (.856, -.33, 2.101, .266),
          (1.214, .244, 2.393, .174), (1.407, .57, 2.612, .141)], wing,
          axis=(1, 0, 0), n=12)
    shape("wing radius", [(1.382, .56, 2.551, .13), (1.394, .319, 2.783, .142),
          (1.563, -.119, 3.048, .11), (1.677, -.262, 3.292, .092)], wing,
          axis=(1, 0, 0))
    shape("wing thumb", [(1.602, -.226, 3.162, .108), (1.661, -.252, 3.304, .099),
          (1.668, -.363, 3.491, .047), (1.589, -.454, 3.602, .001)],
          wrist, horn, tip=(fang, 2))

    # Each membrane edge follows the same quadratic arc as its supporting ray.
    # Lift the trailing edge between rays for the scalloped outline.
    start = Vector((1.659, -.257, 3.258))
    rays = [
        ((2.547, -.076, 2.809), (3.129, .993, 1.344)),
        ((2.197, .687, 2.567), (2.489, 1.774, 1.136)),
        ((1.904, .989, 2.378), (1.766, 2.188, 1.108)),
        ((1.346, .977, 2.469), (.921, 1.878, 1.271)),
        ((1.367, .66, 2.562), (.664, .627, 1.796)),
        ((1.478, .104, 2.794), (.715, -.391, 2.013))]

    def ray(i, t):
        mid, end = map(Vector, rays[i])
        return (1-t)**2*start + 2*t*(1-t)*mid + t*t*end

    for ray_id in range(len(rays)):
        thickness = .111 if ray_id == 0 else .058
        shape(f"wing finger {ray_id+1}", [(*ray(ray_id, i/10),
              thickness*(1-.694*i/10)) for i in range(11)], wrist, shell,
              axis=(1, 0, 0), tip=(horn, 9), n=9)
    vertices, faces = [], []
    steps, strips = 13, 9
    for i in range(len(rays)-1):
        for j in range(strips):
            blend = j/strips
            k = len(vertices)
            for row in range(steps+1):
                t = .019+.981*row/steps
                p = ray(i, t).lerp(ray(i+1, t), blend)
                p.y += .079*sin(t*tau/2)*sin(blend*tau/2)
                p.z += .264*t**4*sin(blend*tau/2)
                vertices.append(Vector((sign*p.x, p.y, p.z))-wrist.matrix_world.translation)
                if row:
                    faces.append((k+row-1, k+row, k+row+steps+1, k+row+steps))
    for row in range(steps+1):
        p = ray(len(rays)-1, .019+.981*row/steps)
        vertices.append(Vector((sign*p.x, p.y, p.z))-wrist.matrix_world.translation)
    mesh = bpy.data.meshes.new(f"{side} sail")
    mesh.from_pydata(vertices, [], faces if sign == 1 else [face[::-1] for face in faces])
    mesh.materials.append(membrane)
    for polygon in mesh.polygons:
        polygon.use_smooth = True
    sail = bpy.data.objects.new(mesh.name, mesh)
    root.objects.link(sail)
    sail.parent = wrist
    sail.modifiers.new("Membrane thickness", "SOLIDIFY").thickness = .012

    if sign < 0:
        wing.rotation_euler.y = -.323

head.rotation_euler.z = .211
# Keep the preview lights and floor out of the exchange model.
scene.render.engine = "CYCLES"
scene.cycles.samples = 72
scene.cycles.max_bounces = 4
scene.cycles.adaptive_threshold = .018
scene.cycles.use_denoising = True
scene.render.resolution_x = 1600
scene.render.resolution_y = 1120
scene.render.resolution_percentage = 100
scene.render.image_settings.file_format = "PNG"
scene.world = bpy.data.worlds.new("Midnight")
scene.world.color = (.009, .013, .021)
scene.view_settings.view_transform = "AgX"
scene.view_settings.look = "AgX - Medium High Contrast"
bpy.ops.mesh.primitive_cylinder_add(vertices=128, radius=250, depth=.15,
                                   location=(0, 0, -.076))
plinth = bpy.context.object
plinth.name = "Slate plinth"
plinth.data.materials.append(slate)
studio.objects.link(plinth)
scene.collection.objects.unlink(plinth)


def place(name, data, location, target):
    obj = bpy.data.objects.new(name, data)
    studio.objects.link(obj)
    obj.location = location
    obj.rotation_euler = (Vector(target)-obj.location).to_track_quat("-Z", "Y").to_euler()
    return obj


def camera(name, location, target, scale):
    data = bpy.data.cameras.new(name)
    data.type = "ORTHO"
    data.ortho_scale = scale
    return place(name, data, location, target)


scene.camera = camera("Three-quarter study", (5.2, -11.8, 4.65), (.192, -.18, 1.69), 7.42)
camera("Front", (0, -11, 3.2), (-.117, 0, 1.9), 7.29)
camera("Profile", (11, 0, 3.3), (0, 0, 1.81), 8)


camera("Portrait", (2.1, -11, 3.1), (.123, -1.78, 2.5), 4.68)


def area(name, pos, color, size, power, target=(0, 0, 1.05)):
    data = bpy.data.lights.new(name, "AREA")
    data.shape = "DISK"
    data.energy = power
    data.color = color
    data.size = size
    place(name, data, pos, target)


area("Cold skylight", (-4, -4.5, 7), (1, .84, .71), 3.1, 514)
area("Turquoise edge", (3.2, 4.6, 5), (.31, .76, 1), 2.8, 1150)
area("Torch reflection", (-4.3, 2.5, 3.1), (1, .216, .048), 2.4, 680)
area("Face bounce", (.3, -4.8, .68), (1, .255, .052), 1.8, 62, (0, -2, 1.7))
area("Horn glint", (4.4, -3.1, 5.6), (.62, .83, 1), 1.6, 318)

bpy.ops.object.select_all(action="DESELECT")
for obj in root.objects:
    obj.select_set(True)
bpy.context.view_layer.objects.active = body
scene.render.filepath = "//red-dragon-three-quarter.png"
for area_view in bpy.context.screen.areas:
    if area_view.type == "VIEW_3D":
        area_view.spaces.active.region_3d.view_perspective = "CAMERA"
        area_view.spaces.active.overlay.show_overlays = False
        area_view.spaces.active.shading.color_type = "MATERIAL"
bpy.ops.wm.save_as_mainfile(filepath=str(OUT / "red-dragon.blend"), compress=True)
bpy.ops.render.render(write_still=True)

# The portable materials use the base colours stored under the procedural
# layers. Disconnect these nodes only in memory after saving the source.
for mat in (shell, horn, joint, fang, scute, belly, membrane, ivory):
    tree = mat.node_tree
    bsdf = next(node for node in tree.nodes if node.type == "BSDF_PRINCIPLED")
    for key in ("Base Color", "Normal"):
        for link in list(bsdf.inputs[key].links):
            tree.links.remove(link)
bpy.ops.export_scene.gltf(filepath=str(OUT / "red-dragon.glb"), export_format="GLB",
                          use_selection=True, export_apply=True, export_materials="EXPORT")
