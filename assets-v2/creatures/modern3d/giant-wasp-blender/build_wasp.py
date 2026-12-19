"""Rebuild the Modern Giant Wasp in a fresh background Blender session."""
from math import ceil, cos, sin, tau, pi
from pathlib import Path
import sys

import bpy
from mathutils import Vector, Euler

if not bpy.app.background:
    raise RuntimeError("Run in a fresh blender -b session")
out = Path(__file__).resolve().parent
draft = "--draft" in sys.argv
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
bpy.context.preferences.filepaths.save_version = 0


def collection(name):
    group = bpy.data.collections.new(name)
    scene.collection.children.link(group)
    return group


figure = collection("Giant Wasp | hover")
studio = collection("Studio | render only")


def surface(name, base, roughness, relief=0, tint=False, metal=0, opacity=1):
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*base, 1)
    if mat.node_tree is None:
        mat.use_nodes = True
    nodes = mat.node_tree.nodes
    link = mat.node_tree.links.new
    shader = next(n for n in nodes if n.type == 'BSDF_PRINCIPLED')
    shader.inputs['Base Color'].default_value = (*base, 1)
    shader.inputs['Roughness'].default_value = roughness
    shader.inputs['Metallic'].default_value = metal
    if opacity < 1:
        shader.inputs['Alpha'].default_value = opacity
        mat.diffuse_color = (*base, opacity)
        mat.surface_render_method = 'BLENDED'
    if tint:
        colors = nodes.new("ShaderNodeVertexColor")
        colors.layer_name = 'Pigment'
        colors.location = (-480, 360)
        link(colors.outputs[0], shader.inputs['Base Color'])
    if relief:
        coord = nodes.new("ShaderNodeTexCoord")
        coord.location = (-1040, -180)
        noise = nodes.new("ShaderNodeTexNoise")
        noise.location = (-795, -180)
        noise.inputs['Scale'].default_value = relief
        noise.inputs['Detail'].default_value = 3
        noise.inputs['Roughness'].default_value = .68
        link(coord.outputs['Object'], noise.inputs['Vector'])
        bump = nodes.new("ShaderNodeBump")
        bump.location = (-435, -180)
        bump.inputs['Strength'].default_value = .33
        bump.inputs['Distance'].default_value = .0018
        link(noise.outputs['Fac'], bump.inputs['Height'])
        link(bump.outputs['Normal'], shader.inputs['Normal'])
    return mat


slate = surface('Basalt', (.009, .013, .021), .965)



floor_bsdf = next(n for n in slate.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
floor_bsdf.inputs['Specular IOR Level'].default_value = 0

# All parts start in world coordinates with local origins at the joints.
X, Y, Z = Vector((1, 0, 0)), Vector((0, 1, 0)), Vector((0, 0, 1))
ink = (.009, .008, .015)
blue = (.018, .035, .044)
teal = (.025, .103, .096)
gold = (.82, .356, .019)
honey = (.41, .099, .007)
bronze = (.19, .053, .012)
lemon = (.94, .596, .076)
bone = (.91, .659, .35)
shell = surface("Engraved chitin", blue, .324, 76, True, .33)
horn = surface("Amber keratin", bronze, .25, 115, True, .13)
glass = surface("Smoked wing", (.162, .437, .416), .284, 0, False, .16, .48)
eye = surface("Cinnabar facets", (.45, .05, .006), .197, 0, True, .36)
bsdf = next(n for n in eye.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
bsdf.inputs['Emission Color'].default_value = (.49, .024, .003, 1)
bsdf.inputs['Emission Strength'].default_value = .22


class Part:
    def __init__(self, name, joint, parent=None, material=shell):
        self.name = name
        self.joint = Vector(joint)
        self.parent = parent
        self.material = material
        self.verts, self.faces, self.colors = [], [], []

    def stitch(self, rings):
        n = len(rings[0])
        base = len(self.verts)
        for row in rings:
            for p, color in row:
                self.verts.append(p - self.joint)
                self.colors.append(color)
        self.faces.append(tuple(reversed(range(base, base+n))))
        for j in range(len(rings)-1):
            for i in range(n):
                a = base + j*n + i
                b = base + j*n + (i+1) % n
                self.faces.append((a, b, b+n, a+n))
        self.faces.append(tuple(range(len(self.verts)-n, len(self.verts))))

    def tube(self, path, n=10, flat=1, ref=X):
        # Transport the section along a curved limb without twisting at a pole.
        points = [Vector(p) for p, _, _ in path]
        rings = []
        for i, (p, (_, r, color)) in enumerate(zip(points, path)):
            axis = (points[min(i+1, len(points)-1)]-points[max(i-1, 0)]).normalized()
            if abs(axis.dot(ref)) > .995:
                ref = axis.orthogonal()
            side = axis.cross(ref).normalized()
            ref = side.cross(axis)
            row = []
            for j in range(n):
                a = tau*j/n
                pos = p + r*(cos(a)*ref + flat*sin(a)*side)
                row.append((pos, color(a) if callable(color) else color))
            rings.append(row)
        self.stitch(rings)

    def oval(self, center, size, color, angles=(0, 0, 0), n=14, m=9):
        mat = Euler(angles).to_matrix()
        rings = []
        for i in range(m+1):
            t = pi*(.01+.98*i/m) - pi/2
            row = []
            for j in range(n):
                a = tau*j/n
                v = Vector((cos(a)*cos(t), sin(a)*cos(t), sin(t)))
                p = Vector(center) + mat @ Vector([x*r for x, r in zip(v, size)])
                row.append((p, color(v) if callable(color) else color))
            rings.append(row)
        self.stitch(rings)

    def finish(self, smooth=True):
        mesh = bpy.data.meshes.new(self.name)
        mesh.from_pydata(self.verts, [], self.faces)
        mesh.materials.append(self.material)
        if self.material != glass:
            attr = mesh.color_attributes.new(name='Pigment', type='FLOAT_COLOR', domain='POINT')
            for d, c in zip(attr.data, self.colors):
                d.color = (*c, 1)
        for f in mesh.polygons:
            f.use_smooth = smooth
        self.obj = bpy.data.objects.new(self.name, mesh)
        figure.objects.link(self.obj)
        if self.parent is None:
            self.obj.location = self.joint
        else:
            self.obj.parent = self.parent.obj
            self.obj.location = self.joint - self.parent.joint


chest = Part("Thorax", (0, 0, 1.48))
chest.oval((0, 0, 1.5), (.389, .47, .364), blue, n=28, m=16)
chest.tube([((0, y, z), r, c) for y, z, r, c in [
    (-.406, 1.54, .155, ink), (-.34, 1.54, .292, honey), (-.294, 1.55, .349, gold),
    (-.21, 1.56, .39, lemon), (-.19, 1.56, .381, honey), (-.18, 1.56, .376, ink),
    (-.142, 1.56, .402, blue), (.022, 1.56, .425, teal), (.181, 1.57, .378, blue),
    (.234, 1.58, .347, ink), (.254, 1.58, .336, gold), (.31, 1.58, .29, honey),
    (.325, 1.58, .21, ink), (.438, 1.55, .15, blue)]], 32, .86)
chest.finish()

# The petiole arches back, with an underslung sting visible below the head.
tail = Part("Petiole and abdomen", (0, .35, 1.56), chest)
tail.tube([((0, y, z), r, c) for y, z, r, c in [
    (.296, 1.56, .163, blue), (.448, 1.547, .119, ink), (.554, 1.49, .113, bronze),
    (.636, 1.413, .17, blue), (.727, 1.32, .296, ink), (.804, 1.194, .366, blue),
    (.834, 1.11, .38, ink), (.832, 1.08, .356, ink),
    (.831, 1.061, .384, gold), (.831, .962, .41, lemon),
    (.813, .882, .418, gold), (.809, .87, .42, ink), (.766, .769, .385, blue),
    (.745, .744, .36, ink), (.733, .723, .369, honey), (.678, .651, .37, gold),
    (.6, .587, .346, lemon), (.585, .579, .34, ink), (.461, .514, .289, blue),
    (.438, .51, .268, ink), (.427, .501, .268, gold), (.335, .466, .228, honey),
    (.315, .459, .207, ink), (.188, .438, .144, blue), (.133, .44, .101, ink)]], 36, .94)
tail.finish()
sting = Part("Sting", (0, .166, .437), tail, horn)
sting.tube([((0, y, z), r, c) for y, z, r, c in [
    (.19, .434, .094, ink), (.094, .431, .101, bronze), (-.003, .433, .069, ink),
    (-.22, .45, .041, blue), (-.38, .491, .023, bronze), (-.55, .558, .001, bone)]], 12)
sting.finish()

head = Part("Head", (0, -.355, 1.481), chest)
head.oval((0, -.543, 1.492), (.399, .287, .312), blue, n=26, m=15)
head.tube([((0, y, z), r, c) for y, z, r, c in [
    (-.70, 1.283, .13, ink), (-.744, 1.335, .174, honey), (-.769, 1.396, .19, gold),
    (-.776, 1.45, .137, lemon), (-.762, 1.529, .097, honey), (-.74, 1.612, .108, ink),
    (-.712, 1.701, .16, teal), (-.655, 1.777, .106, blue), (-.628, 1.8, .03, ink)]],
    16, .59)
for s in (-1, 1):
    head.oval((s*.064, -.871, 1.393), (.027, .01, .04), ink, (0, s*.29, 0), n=8, m=5)
    head.oval((s*.264, -.686, 1.539), (.196, .151, .262), honey, (.05, s*.46, s*.36), 22, 14)
    head.oval((s*.267, -.706, 1.533), (.191, .157, .255), ink, (.05, s*.46, s*.36), 22, 14)
    head.oval((s*.144, -.716, 1.72), (.068, .067, .055), gold)
head.finish()


def lens(v):
    gleam = max(0, v.z*.52 - v.y*.48)
    return (.017+.762*gleam**3, .002+.135*gleam**4, .003+.002*gleam)


for s, side in [(-1, "L"), (1, "R")]:
    eyes = Part("Compound eye."+side, (s*.277, -.728, 1.534), head, eye)
    eyes.oval(eyes.joint, (.179, .159, .242), lens, (.05, s*.46, s*.36), 29, 19)
    eyes.finish(False)
    feeler = Part("Antenna."+side, (s*.146, -.72, 1.727), head, horn)
    feeler.tube([((s*x, y, z), r, c) for x, y, z, r, c in [
        (.146, -.72, 1.727, .044, ink), (.172, -.786, 1.842, .031, blue),
        (.242, -.84, 1.981, .026, ink), (.263, -.869, 2.015, .03, gold),
        (.352, -.991, 2.085, .022, bronze), (.464, -1.07, 2.123, .019, ink),
        (.563, -1.099, 2.143, .016, blue), (.673, -1.10, 2.143, .012, gold),
        (.778, -1.072, 2.113, .004, honey)]], 9)
    feeler.finish()
    jaw = Part("Mandible."+side, (s*.18, -.699, 1.32), head, horn)
    jaw.tube([((s*x, y, z), r, c) for x, y, z, r, c in [
        (.167, -.683, 1.327, .084, ink), (.197, -.77, 1.274, .099, bronze),
        (.203, -.831, 1.219, .087, blue), (.179, -.876, 1.156, .064, ink),
        (.119, -.927, 1.098, .046, bronze), (.062, -.944, 1.07, .022, bone),
        (.013, -.957, 1.057, .002, bone)]], 10, .72)
    jaw.tube([((s*.19, -.833, 1.216), .04, ink), ((s*.128, -.877, 1.193), .023, bronze),
              ((s*.082, -.893, 1.191), .002, bone)], 7)
    jaw.finish()

    # Each tibia turns at its own knee. Tarsi and spurs follow the tibia.
    for number, (hip, knee, ankle, toe) in enumerate([
        ((.232, -.238, 1.408), (.57, -.498, 1.305), (.454, -.751, .911), (.35, -.99, .82)),
        ((.305, -.024, 1.437), (.781, -.049, 1.332), (.867, -.213, .902), (.742, -.34, .668)),
        ((.232, .145, 1.418), (1.008, .487, 1.29), (.985, .655, .766), (.821, .593, .48))], 1):
        a, b, c, d = (Vector((s*x, y, z)) for x, y, z in (hip, knee, ankle, toe))
        thigh = Part(f"Femur {number}.{side}", a, chest)
        thigh.tube([(a.lerp(b, t), r, color) for t, r, color in [
            (0, .068, ink), (.27, .059, honey), (.34, .053, gold), (.44, .072, blue),
            (.68, .076, ink), (.89, .054, bronze), (1, .034, gold)]])
        thigh.finish()
        leg = Part(f"Tibia {number}.{side}", b, thigh)
        leg.oval(b, (.056, .054, .055), ink, n=10, m=6)
        leg.tube([(b.lerp(c, t), r, color) for t, r, color in [
            (0, .031, ink), (.21, .044, honey), (.36, .053, gold), (.43, .052, ink),
            (.76, .043, blue), (.96, .031, ink), (1, .026, honey)]])
        leg.tube([(c, .029, ink), (c.lerp(d, .58), .021, bronze), (d, .016, ink),
                  (d+Vector((-.058*s, -.028, .021)), .002, bone)], 8)
        for t in (.63, .82):
            base = b.lerp(c, t)
            leg.tube([(base, .027, ink), (base+Vector((s*.081, .012, -.081)), .002, honey)], 7)
        leg.finish()

    # Each membrane uses the same arched surface as its leading edge and veins.
    for fore in (True, False):
        name = ("Forewing" if fore else "Hindwing") + "." + side
        hinge = Vector((s*.271, -.074 if fore else .15, 1.748))
        span = Vector((s*1.126, .48, 1.329) if fore else (s*1.035, .75, .58))
        chord = Vector((s*.312, .205, -.353) if fore else (s*.112, .098, -.293))

        def at(u, v):
            width = (.028 + sin(pi*u)**.52) * (.49 + .77*u)
            bow = Vector((s*.074, -.126, .06)) * sin(pi*u)
            return hinge + span*u + bow + chord*((v-.54)*width - .117*sin(pi*u))

        panel = Part(name, hinge, chest, glass)
        normal = span.cross(chord).normalized()
        rings = []
        for i in range(25):
            p, q = at(i/24, 0), at(i/24, 1)
            offset = normal*.0021
            rings.append([(point, None) for point in (p-offset, q-offset, q+offset, p+offset)])
        panel.stitch(rings)
        panel.finish(False)
        veins = Part("Veins "+name, hinge, panel)
        for v in (0, 1):
            veins.tube([(at(i/24, v), (.019 if not v else .012)*(1-.68*i/24),
                         gold if not v and 16 < i < 21 else blue) for i in range(25)], 7)
        for course in [
                [(0, .52), (.19, .31), (.4, .26), (.61, .26), (.75, .18), (.86, 0)],
                [(.19, .31), (.31, .56), (.57, .6), (.72, .64), (.88, .81), (.97, 1)],
                [(.31, .56), (.39, 1)], [(.4, .26), (.45, .58)],
                [(.57, .6), (.65, 1)], [(.61, .26), (.68, .64)],
                [(.75, .18), (.81, .38), (.94, .46), (1, .51)],
                [(.72, .64), (.81, .38)], [(.86, 0), (.94, .46)], [(.88, .81), (.94, .46)]]:
            # Match the membrane's tessellation along the full length of each vein.
            path = []
            for (u0, v0), (u1, v1) in zip(course, course[1:]):
                steps = ceil((u1-u0)*24)
                for k in range(steps):
                    t = k/steps
                    path.append(at(u0+(u1-u0)*t, v0+(v1-v0)*t))
            path.append(at(*course[-1]))
            veins.tube([(p, .0076 if fore else .0062, teal) for p in path], 6)
        veins.oval(hinge, (.082, .098, .08), gold, n=12, m=7)
        veins.finish()

# The set, cameras and lighting are excluded from the exchange file.
scene.world = bpy.data.worlds.new("Blue shale")
scene.world.color = (.015, .021, .034)
scene.render.engine = 'CYCLES'
scene.cycles.samples = 5 if draft else 28
scene.cycles.adaptive_threshold = .026
scene.cycles.max_bounces = 3
scene.cycles.use_denoising = True
scene.render.resolution_x = 1024
scene.render.resolution_y = 1024
scene.render.resolution_percentage = 46 if draft else 100
scene.render.image_settings.file_format = 'PNG'
scene.view_settings.view_transform = 'AgX'
scene.view_settings.look = 'AgX - Medium High Contrast'
bpy.ops.mesh.primitive_plane_add(size=140, location=(0, 0, -.002))
floor = bpy.context.object
floor.name = "Shale"
floor.data.materials.append(slate)
studio.objects.link(floor)
scene.collection.objects.unlink(floor)


def aim(name, data, location, target=(0, 0, 1.02)):
    obj = bpy.data.objects.new(name, data)
    studio.objects.link(obj)
    obj.location = location
    obj.rotation_euler = (Vector(target)-obj.location).to_track_quat('-Z', 'Y').to_euler()
    return obj


def camera(name, position, width, target):
    data = bpy.data.cameras.new(name)
    data.type = 'ORTHO'
    data.ortho_scale = width
    return aim(name, data, position, target)


def area(name, position, color, size, power):
    lamp = bpy.data.lights.new(name, 'AREA')
    lamp.energy = power
    lamp.color = color
    lamp.shape = 'DISK'
    lamp.size = size
    aim(name, lamp, position)


area("Lantern", (-3.82, -3.1, 4.8), (1, .682, .334), 2.3, 395)
area("Roof shaft", (.45, .68, 5.3), (.68, .87, 1), 2.8, 226)
area("Wet stone bounce", (2.4, -3.4, 2.37), (.56, .84, 1), 2.3, 188)
area("Cold rim", (2.2, 2.19, 3.27), (.35, .93, 1), 1.66, 245)
area("Left rim", (-2.41, 1.87, 1.64), (.94, .46, .22), 1.38, 78)
three_quarter = camera("Three-quarter", (5.3, -9.24, 3.8), 3.5, (0, .10, 1.743))
front = camera("Front", (0, -9, 2.66), 3.5, (0, 0, 1.716))
profile = camera("Profile", (9, 0, 2.64), 3.5, (0, .08, 1.715))
scene.camera = three_quarter
bpy.ops.object.select_all(action='DESELECT')
for obj in figure.objects:
    obj.select_set(True)
bpy.context.view_layer.objects.active = chest.obj
for area_view in bpy.context.screen.areas:
    if area_view.type == 'VIEW_3D':
        view = area_view.spaces.active
        view.region_3d.view_perspective = 'CAMERA'
        view.overlay.show_overlays = False
        view.shading.color_type = 'MATERIAL'
scene.render.filepath = "//giant-wasp-three-quarter.png"
if not draft:
    bpy.ops.wm.save_as_mainfile(filepath=str(out/"giant-wasp.blend"), compress=True)
    bpy.ops.export_scene.gltf(filepath=str(out/"giant-wasp.glb"), export_format='GLB',
                              use_selection=True, export_materials='EXPORT',
                              export_vertex_color='MATERIAL')
for cam in (three_quarter, front, profile):
    scene.camera = cam
    name = "giant-wasp-" + cam.name.lower() + (".draft.png" if draft else ".png")
    scene.render.filepath = str(out / name)
    bpy.ops.render.render(write_still=True)
