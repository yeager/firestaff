"""Generate the standalone Modern DM1 Giant Scorpion from editable sections.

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
root = bpy.data.collections.new("Giant Scorpion | articulated study")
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
        for i, scale in enumerate((5.5, 85)):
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


shell = material("Peacock chitin", (.014, .105, .118), .37, .33, (.084, .041, .018))
horn = material("Worn horn", (.114, .052, .022), .38, .32, (.007, .01, .012))
joint = material("Ventral plates", (.012, .023, .026), .49, .08, (.039, .017, .012))
fang = material("Obsidian tip", (.018, .012, .011), .29, .24, (.06, .021, .009))
amber = material("Amber cornea", (.28, .02, .001), .19, .06, glow=.72)
fire = material("Eye core", (1, .24, .013), .17, glow=3)
slate = material("Slate", (.006, .006, .008), .9, patina=(.016, .011, .009))
ground_bsdf = next(node for node in slate.node_tree.nodes if node.type == "BSDF_PRINCIPLED")
ground_bsdf.inputs["Specular IOR Level"].default_value = .12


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
        modifier = obj.modifiers.new("Smooth shell", "SUBSURF")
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


def carapace(name, rows, parent):
    # The doubled lip forms a raised bronze seam around each lateral flange.
    profile = [(0, 1.06), (.11, .94), (.47, .83), (.78, .57), (.9, .3),
               (1.04, .16), (1.05, .09), (.93, .035), (.84, -.36),
               (.53, -.68), (0, -.77)]
    profile += [(-x, z) for x, z in profile[-2:0:-1]]
    rings = [[(x*w, y+abs(x)*sweepback, z+h*dz) for x, dz in profile]
             for y, z, w, h, sweepback in rows]
    return skin(name, rings, [shell, horn, joint],
                lambda i, j: 1 if j in (5, 6, 13, 14) else 2 if 7 <= j <= 12 else 0,
                parent, 2)


body = pivot("Thorax", (0, 0, .88))
carapace("V-shaped head shield", [
    (-1.25, 1.02, .04, .055, .025), (-1.19, 1.05, .28, .15, .12),
    (-1.02, 1.085, .54, .31, .26), (-.68, 1.08, .74, .48, .26),
    (-.29, 1.03, .86, .59, .25), (.08, .99, .90, .60, .17),
    (.2, .99, .86, .59, .14), (.24, .98, .73, .49, .12)], body)
ellipsoid("Sternum", (0, .03, .77), (.73, 1.15, .38), body, joint)
for i, (y, z, w, h) in enumerate(((.14, 1.00, .87, .56), (.42, 1, .81, .5),
                                  (.69, 1.01, .73, .44), (.94, 1.03, .62, .39),
                                  (1.15, 1.06, .49, .33))):
    carapace(f"Abdominal tergite {i+1}", [
        (y-.1, z, w*.8, h*.8, .15), (y+.03, z, w, h, .16),
        (y+.22, z, w, h, .18), (y+.27, z, w*.99, h*.97, .16),
        (y+.29, z, w*.76, h*.72, .12)], body)
    thorn(f"Dorsal hook {i+1}", (0, y+.1, z+h*.92),
          (0, y+.21, z+h+.045), (0, y+.29, z+h+.118), .063, body)

for side, label in ((-1, "Left"), (1, "Right")):
    def mirror(path):
        return [(side*x, y, z, r) for x, y, z, r in path]

    def spur(name, a, b, c, r, parent=body):
        thorn(f"{label} {name}", *[(side*x, y, z) for x, y, z in (a, b, c)], r, parent)

    # Narrow the eye sockets toward the rostrum, then flare the brows outward.
    for name, pos, size, mat in (
            ("orbit", (.289, -1.044, .986), (.18, .144, .17), fang),
            ("eye", (.296, -1.144, .993), (.102, .077, .099), amber),
            ("pupil", (.3, -1.209, .997), (.028, .019, .046), fire)):
        ellipsoid(f"{label} {name}", (side*pos[0], *pos[1:]), size, body, mat)
    sweep(f"{label} brow", mirror([(.018, -1.218, 1.012, .036),
        (.13, -1.195, 1.065, .069), (.32, -1.129, 1.16, .081),
        (.52, -.96, 1.209, .084), (.69, -.64, 1.266, .045),
        (.78, -.46, 1.364, .002)]), body, shell, tip=(horn, 3))
    sweep(f"{label} cheek", mirror([(.08, -1.19, .865, .054),
        (.29, -1.107, .817, .094), (.48, -.959, .868, .118),
        (.68, -.695, .98, .137), (.8, -.43, 1.09, .006)]), body, joint)
    for i, (x, y, z) in enumerate(((.54, -.84, 1.18), (.72, -.49, 1.23),
                                   (.8, -.16, 1.2), (.84, .18, 1.15),
                                   (.8, .49, 1.13), (.72, .79, 1.12))):
        spur(f"shell barb {i+1}", (x-.065, y, z-.04), (x+.016, y+.04, z+.04),
             (x+.103, y+.18, z+.159), .081)
    for i in range(3):
        x = .054 + i*.073
        sweep(f"{label} cutting tooth {i+1}", mirror([
            (x, -1.125, 1.005-i*.036, .064), (x, -1.218, .92-i*.049, .06),
            (x*.9, -1.26, .832-i*.052, .037), (x*.54, -1.267, .72-i*.05, .001)]),
            body, horn, tip=(fang, 2))
    sweep(f"{label} hooked mandible", mirror([(.39, -.897, .86, .107),
        (.421, -1.01, .78, .124), (.428, -1.159, .618, .101),
        (.36, -1.256, .485, .059), (.246, -1.3, .405, .001)]),
        body, horn, tip=(fang, 2), flutes=.12)
    sweep(f"{label} lower fang", mirror([(.18, -.95, .645, .072),
        (.186, -1.104, .503, .067), (.112, -1.168, .421, .045),
        (.045, -1.21, .416, .001)]), body, fang)

    # Splay the legs into a fan. Separate pivots let each bent limb be posed.
    for i, (hy, kx, ky, kz, ax, ay, fx, fy) in enumerate((
            (-.47, 1.19, -.59, 1.22, 1.69, -.8, 1.79, -1.056),
            (-.12, 1.36, .038, 1.37, 1.98, .05, 2.12, -.155),
            (.28, 1.34, .668, 1.32, 1.91, .978, 2.085, 1.16),
            (.63, 1.146, 1.19, 1.23, 1.56, 1.756, 1.685, 2.018))):
        name = f"{label} leg {i+1}"
        hip = pivot(name, (side*.53, hy, .73), body)
        knee = pivot(name + " knee", (side*kx, ky, kz), hip)
        foot = pivot(name + " ankle", (side*ax, ay, .48), knee)
        sweep(name + " femur", mirror([(.51, hy, .715, .125),
            (.694, hy, .665, .157), ((kx+.74)/2, (hy+ky)/2, kz-.25, .138),
            (kx-.074, ky, kz-.015, .099), (kx, ky, kz, .072)]), hip, shell,
            tip=(horn, 3), flutes=.09)
        sweep(name + " tibia", mirror([(kx-.047, ky, kz-.06, .077),
            (kx, ky, kz+.043, .115), (kx+.144, ky+.19*(ay-ky), kz-.061, .148),
            (.48*kx+.52*ax, (ky+ay)/2, .983, .129),
            (ax-.019, ay, .54, .089), (ax, ay, .477, .062)]), knee, shell,
            tip=(horn, 4), flutes=.1)
        sweep(name + " tarsus", mirror([(ax-.025, ay, .539, .065),
            (ax+.032, ay, .454, .084), (fx, fy*.4+ay*.6, .242, .053),
            (fx+.018, fy, .067, .022), (fx, fy, .001, .002)]), foot, joint,
            tip=(fang, 2))
        spur(f"knee prong {i+1}", (kx, ky, kz-.03), (kx+.023, ky+.03, kz+.076),
             (kx+.07, ky+.087, kz+.153), .061, knee)

    # Keep one claw higher and further forward to expose the mouth and teeth.
    arm = pivot(label + " pedipalp", (side*.51, -.7, .75), body)
    claw = pivot(label + " wrist", (side*1.225, -1.247, 1.26), arm)
    thumb = pivot(label + " movable finger", (side*1.421, -1.644, .918), claw)
    sweep(label + " pedipalp base", mirror([(.49, -.62, .83, .152),
        (.648, -.813, .719, .194), (.806, -.955, .694, .16),
        (.9, -1.058, .771, .136)]), arm, joint, tip=(horn, 2))
    sweep(label + " forearm", mirror([(.81, -.977, .703, .116),
        (.91, -1.065, .76, .157), (1.052, -1.144, .993, .166),
        (1.158, -1.238, 1.219, .125), (1.222, -1.248, 1.269, .08)]),
        arm, shell, tip=(horn, 3), flutes=.12)
    sweep(label + " claw shield", mirror([(1.138, -1.178, 1.224, .104),
        (1.265, -1.31, 1.281, .189), (1.453, -1.496, 1.201, .304),
        (1.614, -1.672, 1.058, .287), (1.698, -1.775, .895, .193),
        (1.704, -1.801, .86, .157)]), claw, shell, width=.86,
        axis=(1, -1, 0), flutes=.115, tip=(horn, 4), n=16, level=2)
    sweep(label + " fixed sickle", mirror([(1.684, -1.747, .964, .137),
        (1.776, -1.827, .825, .163), (1.806, -1.928, .582, .133),
        (1.779, -1.98, .362, .085), (1.695, -2.046, .194, .04),
        (1.585, -2.07, .091, .001)]), claw, shell, width=.77, flutes=.13,
        tip=(fang, 2), n=12, level=2)
    sweep(label + " opposing sickle", mirror([(1.493, -1.621, 1.019, .135),
        (1.359, -1.745, .863, .143), (1.247, -1.797, .697, .102),
        (1.253, -1.894, .47, .071), (1.332, -1.973, .326, .035),
        (1.436, -2.024, .242, .001)]), thumb, shell, width=.83, flutes=.11,
        tip=(fang, 2), n=12, level=2)
    for i, (x, y, z) in enumerate(((1.646, -1.823, .757),
                                  (1.696, -1.896, .624), (1.7, -1.935, .491))):
        spur(f"sickle tooth {i+1}", (x+.03, y, z), (x-.028, y, z-.026),
             (x-.084, y-.024, z-.073), .054-i*.007, claw)
    for i, (x, y, z) in enumerate(((1.265, -1.295, 1.38), (1.446, -1.472, 1.42),
                                  (1.613, -1.633, 1.316))):
        spur(f"pincer thorn {i+1}", (x, y, z-.071), (x+.048, y+.018, z+.028),
             (x+.07, y+.072, z+.119), .071, claw)
    arm.rotation_euler.x = -.105 if side < 0 else .048

# A continuous arcing spine carries overlapping segments. The radial flanges
# project away from the bend and break up the outline in side view.
spine = [Vector(p) for p in [
    (0, 1.29, 1.07), (.172, 1.722, 1.342), (.434, 1.864, 1.816),
    (.604, 1.693, 2.337), (.65, 1.258, 2.74), (.473, .672, 2.872),
    (.216, .103, 2.773)]]
base = body
for i, (a, b) in enumerate(zip(spine, spine[1:])):
    base = pivot(f"Tail joint {i+1}", a, base)
    delta = b-a
    outward = delta.cross(Vector((1, 0, 0))).normalized()
    r = .313 - .024*i
    sweep(f"Tail plate {i+1}", [(*(a+t*delta+outward*lift*r), radius*r)
        for t, lift, radius in ((-.11, -.035, .66), (.016, .01, .8),
                                (.17, .11, 1.03), (.6, .129, 1.01),
                                (.86, .047, .877), (.9, .029, .93),
                                (.95, .002, .744), (1.148, -.02, .64))],
          base, shell, axis=(1, 0, 0), n=16, flutes=.072, tip=(joint, 6), level=2)
    for side in (-1, 1):
        direction = Vector((side*.67, 0, 0)) + .74*outward
        p = a + .68*delta + r*.91*direction
        thorn(f"Tail barb {i+1} {side:+d}", p, p+r*.19*direction+.065*delta,
              p+r*.48*direction+.35*delta, r*.224, base)

bulb = pivot("Telson", spine[-1], base)
sweep("Venom reservoir", [(.261, .195, 2.816, .124), (.155, -.028, 2.757, .18),
      (.074, -.217, 2.641, .244), (.057, -.299, 2.472, .229),
      (.06, -.312, 2.309, .142), (.064, -.32, 2.231, .092)], bulb,
      shell, axis=(1, 0, 0), width=.9, n=16, flutes=.083, tip=(horn, 3), level=2)
sweep("Curved sting", [(.058, -.309, 2.374, .125), (.064, -.311, 2.228, .109),
      (.046, -.354, 2.109, .075), (-.018, -.46, 1.982, .047),
      (-.115, -.608, 1.921, .02), (-.209, -.737, 1.908, .001)], bulb,
      horn, axis=(1, 0, 0), tip=(fang, 2), level=2)

# A low camera keeps the gap beneath the sting visible.
scene.render.engine = "CYCLES"
scene.cycles.samples = 112
scene.cycles.max_bounces = 4
scene.cycles.adaptive_threshold = .018
scene.cycles.use_denoising = True
scene.render.resolution_x = 1440
scene.render.resolution_y = 1080
scene.render.resolution_percentage = 100
scene.render.image_settings.file_format = "PNG"
scene.world = bpy.data.worlds.new("Midnight")
scene.world.color = (.009, .013, .021)
scene.view_settings.view_transform = "AgX"
scene.view_settings.look = "AgX - Medium High Contrast"
bpy.ops.mesh.primitive_cylinder_add(vertices=128, radius=65, depth=.15,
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


scene.camera = camera("Three-quarter study", (4.65, -10.8, 3.6), (-.053, -.193, 1.352), 5.68)
camera("Front", (0, -11, 2.13), (0, 0, 1.494), 4.95)
camera("Profile", (11, 0, 2.6), (0, 0, 1.434), 5.1)


def area(name, pos, color, size, power, target=(0, 0, 1.05)):
    data = bpy.data.lights.new(name, "AREA")
    data.shape = "DISK"
    data.energy = power
    data.color = color
    data.size = size
    place(name, data, pos, target)


area("Cold skylight", (-3, -2.4, 6), (.72, .9, 1), 2.8, 445)
area("Turquoise edge", (2.1, 3.6, 3.9), (.224, .82, 1), 2.1, 630)
area("Torch reflection", (-3.52, 1.45, 1.99), (1, .344, .087), 1.7, 236)
area("Face bounce", (.3, -4.7, 1.18), (1, .565, .33), 2.2, 85, (0, -1, .9))
area("Shell glint", (3.4, -2.4, 4.6), (.71, .84, 1), 1.3, 206)

bpy.ops.object.select_all(action="DESELECT")
for obj in root.objects:
    obj.select_set(True)
bpy.context.view_layer.objects.active = body
scene.render.filepath = "//giant-scorpion-three-quarter.png"
for area_view in bpy.context.screen.areas:
    if area_view.type == "VIEW_3D":
        area_view.spaces.active.region_3d.view_perspective = "CAMERA"
        area_view.spaces.active.overlay.show_overlays = False
        area_view.spaces.active.shading.color_type = "MATERIAL"
bpy.ops.wm.save_as_mainfile(filepath=str(OUT / "giant-scorpion.blend"), compress=True)
bpy.ops.render.render(write_still=True)

# The portable materials use the base colours stored under the procedural
# layers. Disconnect these nodes only in memory after saving the source.
for mat in (shell, horn, joint, fang):
    tree = mat.node_tree
    bsdf = next(node for node in tree.nodes if node.type == "BSDF_PRINCIPLED")
    for key in ("Base Color", "Normal"):
        for link in list(bsdf.inputs[key].links):
            tree.links.remove(link)
bpy.ops.export_scene.gltf(filepath=str(OUT / "giant-scorpion.glb"), export_format="GLB",
                          use_selection=True, export_apply=True, export_materials="EXPORT")
