"""Rebuild the Modern Animated Armour in a fresh background Blender session."""
from math import cos, sin, tau, pi
from pathlib import Path
import sys

import bpy
from mathutils import Vector, Euler

if not bpy.app.background:
    raise RuntimeError("Run in a fresh blender -b session")
out = Path(__file__).resolve().parent
draft = "--draft" in sys.argv
rig_study = "--rig-study" in sys.argv
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
bpy.context.preferences.filepaths.save_version = 0


def collection(name):
    group = bpy.data.collections.new(name)
    scene.collection.children.link(group)
    return group


figure = collection("Animated Armour | two swords")
studio = collection("Studio | render only")


def surface(name, base, roughness, relief=0, tint=False, metal=0):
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
black = (.009, .013, .021)
blue = (.042, .076, .097)
iron = (.117, .177, .208)
steel = (.243, .328, .354)
silver = (.657, .71, .72)
bronze = (.242, .098, .03)
gold = (.636, .347, .092)
brass = (.95, .65, .28)
wax = (.182, .021, .008)
plate = surface("Tempered steel", iron, .33, 75, True, .77)
leather = surface("Oxblood and charcoal", wax, .64, 54, True)
edge = surface("Honed steel", steel, .215, 0, True, .84)
spirit = surface("Sea fire", (.029, .8, .68), .26)
bsdf = next(n for n in spirit.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
bsdf.inputs['Emission Color'].default_value = (.02, .92, .724, 1)
bsdf.inputs['Emission Strength'].default_value = 4.5


class Part:
    def __init__(self, name, joint, parent=None, material=plate):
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
        if self.material != spirit:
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



    def forge(self, rows, x=0, y=0, n=24, flutes=0, point=0):
        """Loft horizontal sections, lowering the leading edge to form a keel."""
        rings = []
        for z, w, d, color in rows:
            row = []
            for j in range(n):
                a = tau*j/n
                k = max(0, -sin(a))
                r = 1 + flutes*cos(8*a) + .065*k**16
                p = Vector((x+w*r*cos(a), y+d*r*sin(a), z-point*k**6))
                row.append((p, color))
            rings.append(row)
        self.stitch(rings)

    def stud(self, p, r=.014, color=brass):
        self.oval(p, (r, .62*r, r), color, n=8, m=5)


# The cuirass is the root. Tapered bands overlap at the waist.
chest = Part("Cuirass", (0, 0, 1.23))
chest.forge([(1.226, .236, .166, black), (1.33, .244, .17, blue),
             (1.607, .34, .207, iron), (1.866, .356, .192, black),
             (1.93, .243, .172, blue), (1.97, .175, .153, black)])
for i in range(3):
    z = 1.358+i*.085
    w = .257+.022*i
    d = .19+.015*i
    chest.forge([(z, w, d, bronze), (z+.009, w, d, gold),
                 (z+.018, w, d, blue), (z+.109, w+.011, d, iron)], point=.052)
chest.forge([(1.61, .325, .242, bronze), (1.628, .332, .248, brass),
             (1.646, .337, .249, blue), (1.72, .374, .272, iron),
             (1.78, .385, .274, steel), (1.842, .371, .247, iron),
             (1.904, .333, .193, blue), (1.945, .234, .177, iron)],
            n=40, point=.088, flutes=.012)
chest.forge([(1.869, .294, .209, bronze), (1.883, .295, .212, brass),
             (1.901, .286, .208, blue), (1.963, .207, .182, iron),
             (2.002, .197, .181, blue), (2.014, .197, .182, gold),
             (2.022, .196, .182, bronze)], point=.093)
# The winged lozenge appears on the breastplate, pommels and sallet.
for s in (-1, 1):
    for i in range(3):
        chest.tube([((s*.036, -.299, 1.707-.037*i), .015, bronze),
                    ((s*.125, -.272, 1.753-.044*i), .019, gold),
                    ((s*(.237-.024*i), -.209-.021*i, 1.819-.068*i), .003, brass)], 6, .69, ref=Z)
    for x, y, z in ((.189, -.208, 1.638), (.272, -.151, 1.663), (.143, -.168, 1.897)):
        chest.stud((s*x, y, z))
chest.forge([(1.583, .009, .01, bronze), (1.695, .073, .045, gold),
             (1.793, .007, .01, brass)], y=-.29, n=4)
chest.finish()

gem = Part("Breast jewel", (0, -.317, 1.695), chest, spirit)
gem.forge([(1.628, .003, .005, None), (1.695, .041, .023, None),
           (1.764, .003, .005, None)], y=-.32, n=4)
gem.finish(False)

waist = Part("Fauld", (0, 0, 1.28), chest)
waist.forge([(1.04, .345, .239, bronze), (1.051, .349, .241, brass),
             (1.072, .346, .241, blue), (1.185, .3, .201, iron),
             (1.191, .312, .217, gold), (1.207, .311, .215, blue),
             (1.286, .258, .183, iron)], flutes=.021)
waist.forge([(1.231, .289, .208, bronze), (1.242, .293, .21, gold),
             (1.253, .293, .21, black), (1.297, .289, .208, black),
             (1.309, .288, .207, gold), (1.317, .286, .206, bronze)])
waist.oval((0, -.222, 1.273), (.088, .027, .067), gold, n=10, m=6)
waist.oval((0, -.239, 1.272), (.061, .016, .052), blue, n=10, m=6)
waist.stud((0, -.249, 1.272), .03)
for s in (-1, 1):
    for i in range(2):
        waist.stud((s*(.114+.07*i), -.201+.041*i, 1.274))
waist.finish()

# A split oxblood skirt hangs behind the leg plates.
drape = Part("Split skirt", (0, 0, 1.21), waist, leather)
for s in (-1, 1):
    drape.forge([(.715, .094, .028, bronze), (.739, .099, .029, gold),
                 (.757, .101, .031, wax), (1.04, .093, .045, wax),
                 (1.195, .085, .042, black)], x=s*.112, y=.181, point=.071)
drape.finish()

# A recessed band separates the raised brow from the fluted bevor.
helm = Part("Armet", (0, 0, 1.956), chest)
helm.forge([(1.927, .135, .125, black), (2.017, .17, .157, blue),
            (2.114, .178, .185, black), (2.203, .178, .185, black),
            (2.25, .156, .155, iron)], y=-.03)
helm.forge([(2.004, .14, .147, bronze), (2.019, .155, .174, brass),
            (2.036, .165, .19, blue), (2.117, .184, .221, iron),
            (2.134, .185, .224, steel), (2.141, .185, .224, black)],
           y=-.032, point=.024, flutes=.029, n=32)
helm.forge([(2.19, .189, .218, bronze), (2.201, .195, .224, gold),
            (2.218, .196, .216, brass), (2.225, .196, .21, blue),
            (2.277, .183, .185, iron), (2.329, .15, .143, steel),
            (2.368, .085, .094, iron), (2.382, .01, .021, blue)],
           y=-.026, point=.041, n=32)
helm.tube([((0, -.274, 2.079), .009, bronze), ((0, -.278, 2.167), .024, brass),
           ((0, -.247, 2.244), .021, gold), ((0, -.154, 2.317), .022, gold),
           ((0, -.034, 2.386), .026, brass), ((0, .068, 2.36), .021, gold),
           ((0, .146, 2.263), .01, bronze)], 8, 1.36)
for s in (-1, 1):
    helm.oval((s*.18, -.03, 2.177), (.021, .059, .061), gold)
    helm.oval((s*.199, -.03, 2.177), (.015, .034, .034), blue)
    for i in range(3):
        x = .047+.032*i
        y = -.249+.016*i
        helm.tube([((s*x, y+.018, 2.031+.011*i), .006, black),
                   ((s*(x+.004), y, 2.088+.008*i), .01, black)], 8)
helm.finish()
eyes = Part("Visor fire", (0, -.214, 2.147), helm, spirit)
for s in (-1, 1):
    eyes.tube([((s*.019, -.23, 2.134), .005, None),
               ((s*.077, -.219, 2.15), .012, None),
               ((s*.128, -.192, 2.168), .007, None),
               ((s*.158, -.141, 2.176), .002, None)], 8, ref=Z)
eyes.finish()


def cuff(part, a, b, profile, n=14):
    part.tube([(a.lerp(b, t), r, c) for t, r, c in profile], n)


def sword(part, axis):
    # The diamond edge, amber quillons and pommel turn with the grip.
    center = part.joint
    forward = Vector(axis).normalized()
    right = Vector((1, .14, .12))
    normal = forward.cross(right).normalized()
    right = normal.cross(forward)

    def at(h, w=0, d=0):
        return center + h*forward + w*right + d*normal

    part.tube([(at(h), r, c) for h, r, c in [
        (-.218, .008, gold), (-.183, .055, brass), (-.146, .046, bronze),
        (-.134, .028, gold), (-.11, .026, black), (.11, .026, black),
        (.13, .033, gold), (.153, .031, bronze)]], 10)
    part.tube([(at(h, w), r, c) for h, w, r, c in [
        (.21, -.183, .008, brass), (.188, -.17, .024, gold), (.144, -.066, .017, bronze),
        (.141, 0, .044, gold), (.144, .066, .017, bronze), (.188, .17, .024, gold),
        (.21, .183, .008, brass)]], 8, ref=normal)
    for sign in (-1, 1):
        part.oval(at(.144, 0, .034*sign), (.025, .025, .025), blue, n=8, m=5)
    rings = []
    for h, w, d in [(.161, .048, .014), (.235, .053, .016), (.28, .044, .014),
                    (.814, .033, .011), (.928, .001, .001)]:
        rings.append([(at(h, x*w, y*d), c) for x, y, c in [
            (1, 0, silver), (.69, .58, steel), (.15, 1, iron), (0, .73, blue),
            (-.15, 1, iron), (-.69, .58, steel), (-1, 0, silver),
            (-.69, -.58, steel), (-.15, -1, iron), (0, -.73, blue),
            (.15, -1, iron), (.69, -.58, steel)]])
    part.stitch(rings)
    part.finish(False)


for s, side in ((-1, "R"), (1, "L")):
    # The left boot leads. Each knee and ankle is a separate pivot.
    hip = Vector((s*.159, 0, 1.16))
    knee = Vector((s*.234, -.064-s*.106, .658))
    ankle = Vector((s*.297, -.019-s*.166, .154))
    thigh = Part("Cuisse."+side, hip, waist)
    cuff(thigh, hip, knee, [(0, .13, black), (.2, .147, iron), (.28, .149, steel),
                            (.46, .141, iron), (.68, .124, blue), (.703, .123, gold),
                            (.738, .119, bronze), (.811, .11, iron), (.96, .101, black)])
    for i in range(3):
        z = 1.025-.066*i
        x = s*(.199+.018*i)
        y = -.157-.039*s-i*.006*s
        thigh.forge([(z, .146, .084, bronze), (z+.009, .15, .088, gold),
                     (z+.019, .147, .086, blue), (z+.095, .137, .076, iron)],
                    x=x, y=y, point=.043, n=16)
        for t in (-1, 1):
            thigh.stud((x+.094*t, y-.065, z+.04), .011)
    thigh.finish()
    shin = Part("Greave."+side, knee, thigh)
    shin.oval(knee, (.132, .134, .122), blue)
    shin.forge([(.54, .056, .031, bronze), (.59, .119, .061, steel),
                (.663, .135, .077, iron), (.721, .114, .064, blue),
                (.748, .094, .061, gold), (.761, .081, .055, bronze)],
               x=knee.x, y=knee.y-.099, n=12, point=.021)
    shin.stud(knee-.179*Y, .024)
    cuff(shin, knee, ankle, [(0, .096, black), (.199, .114, blue), (.23, .125, gold),
                             (.258, .123, bronze), (.289, .119, steel), (.494, .114, iron),
                             (.78, .083, blue), (.871, .088, gold), (.914, .086, bronze),
                             (.937, .081, black), (1, .075, blue)], 16)
    shin.tube([(knee.lerp(ankle, t)-r*Y, w, c) for t, r, w, c in [
        (.265, .12, .016, gold), (.448, .115, .012, steel), (.884, .087, .008, bronze)]], 6)
    shin.finish()
    boot = Part("Sabatons."+side, ankle, shin)
    x, y, _ = ankle
    boot.forge([(0, .127, .212, black), (.036, .13, .214, black),
                (.047, .13, .211, bronze), (.061, .128, .203, iron),
                (.119, .112, .155, blue), (.173, .093, .112, black)],
               x=x, y=y-.073, n=16)
    for i in range(4):
        boot.oval((x, y-.209+.062*i, .066+.023*i),
                  (.109, .091, .043+.011*i), steel if i == 0 else iron,
                  (.18, 0, 0), n=14, m=7)
    boot.finish()

    shoulder = Vector((s*.398, .006, 1.831))
    elbow = Vector((s*.578-.022, -.022, 1.489))
    grip = Vector((s*.611, -.452, 1.367) if s == 1 else (s*.78, -.381, 1.61))
    arm = Part("Pauldron."+side, shoulder, chest)
    cuff(arm, shoulder, elbow, [(0, .142, black), (.32, .134, blue), (.62, .129, iron),
                               (.68, .128, gold), (.73, .122, bronze), (.77, .12, blue),
                               (.84, .113, iron), (.93, .107, black), (1, .091, black)])
    for i in range(2):
        z = 1.74-i*.088
        arm.forge([(z, .169, .195, bronze), (z+.014, .173, .198, gold),
                   (z+.026, .17, .192, blue), (z+.126, .141, .156, iron)],
                  x=s*(.448+i*.035), point=.044)
    arm.forge([(1.829, .235, .246, bronze), (1.836, .242, .252, gold),
               (1.854, .241, .252, brass), (1.868, .236, .243, blue),
               (1.903, .226, .232, iron), (1.951, .194, .207, steel),
               (1.992, .153, .144, iron), (2.021, .068, .087, blue),
               (2.026, .023, .048, bronze)], x=s*.427, point=.052, flutes=.012, n=32)
    for a in (-.81, -.42, 0, .42, .81):
        arm.stud((s*(.427+.23*sin(a)), -.238*cos(a), 1.901-.056*cos(a)**6), .017)
    arm.finish()
    forearm = Part("Vambrace."+side, elbow, arm)
    forearm.oval(elbow, (.131, .131, .123), blue)
    forearm.oval(elbow+s*.103*X, (.063, .093, .11), gold)
    cuff(forearm, elbow, grip, [(0, .1, black), (.16, .117, blue), (.192, .129, bronze),
                                (.223, .134, gold), (.26, .129, blue), (.384, .125, steel),
                                (.611, .094, iron), (.644, .101, bronze), (.698, .103, gold),
                                (.74, .091, black), (.88, .082, blue)])
    forearm.finish()
    hand = Part("Gauntlet."+side, grip, forearm)
    hand.oval(grip, (.098, .102, .103), blue)
    for i in range(4):
        hand.oval(grip-.064*Y+(.053-.037*i)*Z, (.078, .058, .026), iron,
                  (0, -.12*s, 0), n=10, m=6)
    hand.oval(grip-.07*s*X-.058*Y+.033*Z, (.044, .055, .061), gold)
    hand.finish()
    weapon = Part("Sword."+side, grip, hand, edge)
    sword(weapon, (.347, -.529, -.831) if s == 1 else (-.338, -.235, .921))

# The set, cameras and lighting are excluded from the exchange file.
scene.world = bpy.data.worlds.new("Blue shale")
scene.world.color = (.032, .046, .071)
scene.render.engine = 'CYCLES'
scene.cycles.samples = (12 if rig_study else 5) if draft else 20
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


area("Lantern", (-3.82, -3.1, 4.8), (1, .682, .334), 2.3, 480)
area("Roof shaft", (.45, .68, 5.3), (.68, .87, 1), 2.8, 226)
area("Wet stone bounce", (2.4, -3.4, 2.37), (.56, .84, 1), 2.3, 188)
area("Cold rim", (2.2, 2.19, 3.27), (.35, .93, 1), 1.66, 245)
area("Left rim", (-2.41, 1.87, 1.64), (.94, .46, .22), 1.38, 78)
three_quarter = camera("Three-quarter", (-3.25, -10.54, 2.89), 2.87, (.011, -.19, 1.24))
front = camera("Front", (0, -9, 1.91), 2.86, (0, 0, 1.234))
portrait = camera("Helmet", (-3.42, -9, 2.5), 1.04, (0, -.092, 1.989))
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
scene.render.filepath = "//animated-armour-three-quarter.png"
if not draft:
    bpy.ops.wm.save_as_mainfile(filepath=str(out/"animated-armour.blend"), compress=True)
    bpy.ops.export_scene.gltf(filepath=str(out/"animated-armour.glb"), export_format='GLB',
                              use_selection=True, export_materials='EXPORT',
                              export_vertex_color='MATERIAL')
if rig_study:
    # Keep a second, rigged export so the original still study remains intact.
    armature_data = bpy.data.armatures.new("Animated Armour | pose rig")
    armature = bpy.data.objects.new("Animated Armour | pose rig", armature_data)
    figure.objects.link(armature)
    bpy.context.view_layer.objects.active = armature
    armature.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT')
    bones = [
        ("Root", (0, 0, 0), (0, 0, .35), None),
        ("Pelvis", (0, 0, 1.05), (0, 0, 1.3), "Root"),
        ("Spine", (0, 0, 1.3), (0, 0, 1.8), "Pelvis"),
        ("Head", (0, 0, 1.8), (0, 0, 2.26), "Spine"),
    ]
    for side, s in (("L", 1), ("R", -1)):
        shoulder = (s*.398, .006, 1.831)
        elbow = (s*.578-.022, -.022, 1.489)
        grip = (s*.611, -.452, 1.367) if s == 1 else (s*.78, -.381, 1.61)
        hip = (s*.159, 0, 1.16)
        knee = (s*.234, -.064-s*.106, .658)
        ankle = (s*.297, -.019-s*.166, .154)
        bones += [(f"UpperArm.{side}", shoulder, elbow, "Spine"),
                  (f"Forearm.{side}", elbow, grip, f"UpperArm.{side}"),
                  (f"Hand.{side}", grip, (grip[0], grip[1]-.06, grip[2]-.1), f"Forearm.{side}"),
                  (f"Thigh.{side}", hip, knee, "Pelvis"),
                  (f"Shin.{side}", knee, ankle, f"Thigh.{side}"),
                  (f"Foot.{side}", ankle, (ankle[0], ankle[1]-.2, .06), f"Shin.{side}")]
    edit_bones = {}
    for name, head, tail, parent in bones:
        b = armature_data.edit_bones.new(name)
        b.head, b.tail = head, tail
        if parent:
            b.parent = edit_bones[parent]
            b.use_connect = False
        edit_bones[name] = b
    bpy.ops.object.mode_set(mode='OBJECT')
    armature.select_set(False)
    armature_data.display_type = 'BBONE'
    deform_names = [b[0] for b in bones if b[0] not in ("Root", "Pelvis", "Spine", "Head")]
    deform_names += ["Pelvis", "Spine", "Head"]
    for obj in list(figure.objects):
        if obj == armature or obj.type != 'MESH':
            continue
        groups = {name: obj.vertex_groups.new(name=name) for name in deform_names}
        # Rigidly weight each authored plate to its nearest named joint.
        name = obj.name
        if name.startswith(("Cuisse.", "Greave.", "Sabatons.")):
            prefix = next(k for k in ("Cuisse.", "Greave.", "Sabatons.") if name.startswith(k))
            bone = {"Cuisse.": "Thigh.", "Greave.": "Shin.", "Sabatons.": "Foot."}[prefix] + name[-1]
        elif name.startswith(("Pauldron.", "Vambrace.", "Gauntlet.", "Sword.")):
            prefix = next(k for k in ("Pauldron.", "Vambrace.", "Gauntlet.", "Sword.") if name.startswith(k))
            suffix = name[-1]
            bone = {"Pauldron.": "UpperArm.", "Vambrace.": "Forearm.", "Gauntlet.": "Hand.", "Sword.": "Hand."}[prefix] + suffix
        elif name in ("Cuirass", "Breast jewel", "Fauld", "Split skirt"):
            bone = "Spine" if name in ("Cuirass", "Breast jewel") else "Pelvis"
        elif name.startswith("Armet") or name.startswith("Visor fire"):
            bone = "Head"
        else:
            continue
        groups[bone].add(list(range(len(obj.data.vertices))), 1.0, 'REPLACE')
        mod = obj.modifiers.new("Pose rig", 'ARMATURE')
        mod.object = armature
        world_matrix = obj.matrix_world.copy()
        obj.parent = armature
        obj.matrix_world = world_matrix
    scene.frame_start, scene.frame_end = 1, 36
    poses = {
        1: {},
        12: {"UpperArm.L": (0, .08, -.34), "Forearm.L": (.12, 0, -.2), "Thigh.L": (.34, 0, 0), "Shin.L": (-.46, 0, 0), "Thigh.R": (-.22, 0, 0), "UpperArm.R": (-.12, 0, .24)},
        24: {"UpperArm.L": (-.36, .12, .68), "Forearm.L": (-.52, .08, .38), "UpperArm.R": (.18, 0, -.25), "Forearm.R": (.08, 0, -.42), "Thigh.L": (.24, 0, -.08), "Shin.L": (-.38, 0, .05), "Thigh.R": (-.16, 0, .06)},
        36: {},
    }
    for frame, pose in poses.items():
        scene.frame_set(frame)
        for bone_name in deform_names:
            pb = armature.pose.bones[bone_name]
            pb.rotation_mode = 'XYZ'
            pb.rotation_euler = pose.get(bone_name, (0, 0, 0))
            pb.keyframe_insert(data_path="rotation_euler", frame=frame, group=bone_name)
    scene.frame_set(12)
    scene.camera = three_quarter
    scene.render.filepath = str(out / "animated-armour-rig-walk.png")
    bpy.ops.render.render(write_still=True)
    scene.frame_set(1)
    scene.render.filepath = str(out / "animated-armour-rig-guard.png")
    bpy.ops.render.render(write_still=True)
    scene.frame_set(24)
    scene.render.filepath = str(out / "animated-armour-rig-strike.png")
    bpy.ops.render.render(write_still=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(out/"animated-armour-rig.blend"), compress=True)
    bpy.ops.object.select_all(action='DESELECT')
    armature.select_set(True)
    for obj in figure.objects:
        if obj != armature:
            obj.select_set(True)
    bpy.context.view_layer.objects.active = armature
    bpy.ops.export_scene.gltf(filepath=str(out/"animated-armour-rig.glb"), export_format='GLB',
                              use_selection=True, export_animations=True,
                              export_materials='EXPORT', export_vertex_color='MATERIAL')

for cam in (() if rig_study else (three_quarter, front, portrait)):
    scene.camera = cam
    name = "animated-armour-" + cam.name.lower() + (".draft.png" if draft else ".png")
    scene.render.filepath = str(out / name)
    bpy.ops.render.render(write_still=True)
