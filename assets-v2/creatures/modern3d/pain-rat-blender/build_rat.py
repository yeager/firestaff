"""Generate the Modern DM1 giant rat in a fresh Blender background session."""
import sys
from math import cos, sin, tau, pi
from pathlib import Path
from random import Random

import bpy
from mathutils import Vector as V, Euler

if not bpy.app.background:
    raise RuntimeError("Run as a standalone Blender background job")

draft = '--draft' in sys.argv
out = Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version = 0
scene = bpy.context.scene
rat = bpy.data.collections.new("Pain Rat | ambush")
studio = bpy.data.collections.new("Studio")
for group in [rat, studio]:
    scene.collection.children.link(group)
rng = Random(458)
black = V((.005, .0035, .006))
smoke = V((.041, .043, .057))
umber = V((.122, .06, .037))
rust = V((.317, .102, .032))
brass = V((.54, .24, .068))
sand = V((.605, .432, .25))
bone = V((.885, .673, .331))
rose = V((.364, .105, .083))
wine = V((.106, .016, .023))
gum = V((.25, .026, .035))


def material(name, tint, rough, grain=0):
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*tint, 1)
    if not mat.node_tree:
        mat.use_nodes = True
    nodes = mat.node_tree.nodes
    link = mat.node_tree.links.new
    shader = next(n for n in nodes if n.type == 'BSDF_PRINCIPLED')
    shader.inputs['Roughness'].default_value = rough
    shader.inputs['Base Color'].default_value = (*tint, 1)
    if mat.name == 'Slate':
        shader.inputs['Specular IOR Level'].default_value = 0
        return mat
    paint = nodes.new('ShaderNodeVertexColor')
    paint.layer_name = 'Coat'
    paint.location = (-390, 350)
    link(paint.outputs[0], shader.inputs['Base Color'])
    if grain:
        coord = nodes.new('ShaderNodeTexCoord')
        coord.location = (-990, -155)
        noise = nodes.new('ShaderNodeTexNoise')
        noise.location = (-750, -150)
        noise.inputs['Scale'].default_value = grain
        noise.inputs['Detail'].default_value = 2
        link(coord.outputs['Object'], noise.inputs['Vector'])
        bump = nodes.new('ShaderNodeBump')
        bump.location = (-420, -120)
        bump.inputs['Strength'].default_value = .37
        bump.inputs['Distance'].default_value = .002
        link(noise.outputs['Fac'], bump.inputs['Height'])
        link(bump.outputs['Normal'], shader.inputs['Normal'])
    return mat


coat = material('Soot and copper', umber, .74, 175)
hide = material('Bare skin', rose, .49, 110)
wet = material('Eyes and nose', black, .18)
fang = material('Enamel', sand, .31)
floor_mat = material('Slate', (.013, .018, .027), .97)
X, Y, Z = (V(v) for v in [(1, 0, 0), (0, 1, 0), (0, 0, 1)])


class Part:
    """A mesh in local joint coordinates. Profiles are given in world space."""
    def __init__(self, name, joint, parent=None, mat=coat):
        self.p = V(joint)
        self.obj = bpy.data.objects.new(name, bpy.data.meshes.new(name))
        self.obj.data.materials.append(mat)
        rat.objects.link(self.obj)
        self.obj.location = self.p
        if parent:
            self.obj.parent = parent.obj
            self.obj.location -= parent.p
        self.v, self.f, self.c = [], [], []

    def loft(self, rings):
        start = len(self.v)
        n = len(rings[0])
        self.f.append(tuple(reversed(range(start, start+n))))
        for k, ring in enumerate(rings):
            for i, (p, color) in enumerate(ring):
                self.c.append(color)
                self.v.append(p-self.p)
                if k:
                    a = start + n*(k-1) + i
                    b = start + n*(k-1) + (i+1) % n
                    self.f.append((a, b, b+n, a+n))
        self.f.append(tuple(range(len(self.v)-n, len(self.v))))

    def oval(self, pos, size, color, angles=(0, 0, 0), n=14, m=9):
        basis = Euler(angles).to_matrix()
        rings = []
        for i in range(m+1):
            t = pi*((i+.03)/(m+.06)-.5)
            ring = []
            for j in range(n):
                a = tau*j/n
                u = V((cos(t)*cos(a), cos(t)*sin(a), sin(t)))
                p = V(pos) + basis @ V([s*d for s, d in zip(size, u)])
                ring.append((p, color(u) if callable(color) else color))
            rings.append(ring)
        self.loft(rings)

    def sweep(self, sections, n=9, normal=X, flat=1):
        centres = [V(p) for p, r, c in sections]
        rings = []
        for i, (pos, radius, color) in enumerate(sections):
            axis = (centres[min(i+1, len(centres)-1)]-centres[max(0, i-1)]).normalized()
            if abs(axis.dot(normal)) > .995:
                normal = axis.orthogonal()
            side = axis.cross(normal).normalized()
            normal = side.cross(axis)
            rings.append([(V(pos)+radius*(cos(tau*j/n)*normal+flat*sin(tau*j/n)*side),
                           color(tau*j/n) if callable(color) else color) for j in range(n)])
        self.loft(rings)

    def finish(self):
        mesh = self.obj.data
        mesh.from_pydata(self.v, [], self.f)
        attr = mesh.color_attributes.new(name='Coat', type='FLOAT_COLOR', domain='POINT')
        for d, color in zip(attr.data, self.c):
            d.color = (*color, 1)
        for face in mesh.polygons:
            face.use_smooth = True


def tuft(part, p, end, normal, width, tint, streak=.5):
    """Broad roots, creased spine and a split, tapered tip."""
    p, end, normal = V(p), V(end), V(normal)
    axis = (end-p).normalized()
    side = axis.cross(normal).normalized()
    normal = side.cross(axis)
    part.loft([[(p.lerp(end, t) + normal*(lift + height*size)*width + side*width*size*w,
                 tint*value*brightness)
                for height, w, value in [(0, -1, .61), (.53, -.35, 1), (.58, -.21, 1+streak),
                                         (.42, .6, .84), (0, 1, .54), (-.55, 0, .34)]]
               for t, lift, size, brightness in [(0, -.26, .65, .49), (.41, .18, 1, 1),
                                                 (.8, .14, .44, .85), (1, 0, .015, .57)]])


def torso_profile(part, sections, n, tint):
    part.loft([[(V((w*cos(a), y, z-h*sin(a))), tint(y, -sin(a)))
                for a in [tau*i/n for i in range(n)]] for y, z, w, h in sections])


body = Part("Spine", (0, .38, .72))
profile = [(-.72, .715, .18, .19), (-.58, .69, .367, .38), (-.37, .73, .428, .477),
           (-.15, .78, .464, .536), (.13, .825, .46, .538), (.4, .803, .455, .49),
           (.68, .718, .446, .477), (.894, .658, .395, .429), (1.07, .598, .28, .31),
           (1.164, .556, .074, .1)]
torso_profile(body, profile, 32, lambda y, z: smoke.lerp(umber, .6+.35*sin(y*5))
              if z > -.46 else umber.lerp(sand, (-z-.46)*.84))
# Lay the guard hairs back along the changing slope of the spine.
for k, (y, z, w, h) in enumerate(profile[1:-2]):
    for i in range(52):
        angle = rng.uniform(-.42, 3.56)
        normal = V((cos(angle), 0, sin(angle)))
        start = V((w*cos(angle), y, z+h*sin(angle))) - .03*normal
        length = rng.uniform(.15, .34)
        tip = start + length*Y + rng.uniform(.052, .141)*normal - Z*(.01+.028*k)
        color = smoke.lerp(umber, rng.uniform(.08, .74))
        if sin(angle) > .84:
            color = color.lerp(rust, rng.uniform(.29, 1))
            tip += Z*.057
        tuft(body, start, tip, normal, rng.uniform(.026, .063), color)
body.finish()

head = Part("Skull", (0, -.54, .789), body)
torso_profile(head, [(-1.345, .755, .114, .087), (-1.24, .763, .17, .125),
                     (-1.08, .775, .221, .17), (-.946, .807, .285, .228),
                     (-.793, .8, .355, .316), (-.61, .756, .387, .367),
                     (-.44, .722, .319, .324), (-.34, .71, .15, .16)], 32,
              lambda y, z: smoke.lerp(umber, .2+.65*max(z, 0)) if z > -.25 else umber)
jaw = Part("Jaw", (0, -.774, .591), head)
for i in range(58):
    y = rng.uniform(-.985, -.616)
    _, z, w, h = min([(-.94, .807, .285, .228), (-.793, .8, .355, .316),
                      (-.61, .756, .387, .367)], key=lambda row: abs(y-row[0]))
    theta = rng.uniform(-.64, .64)
    normal = V((sin(theta), -.24, cos(theta))).normalized()
    root = V((w*sin(theta), y, z+h*cos(theta)))-.047*normal
    tip = root + rng.uniform(.11, .26)*Y + rng.uniform(.044, .111)*normal
    tuft(head, root, tip, normal, rng.uniform(.018, .046), umber*rng.uniform(.51, 1.34))
jaw.oval((0, -1.053, .399), (.161, .284, .093), lambda u: umber.lerp(sand, .39-.31*u.z),
         (.32, 0, 0))
mouth = Part("Gums and palate", jaw.p, jaw, hide)
mouth.oval((0, -1.035, .492), (.153, .306, .077), wine, (.393, 0, 0))
mouth.oval((0, -1.075, .542), (.116, .231, .034), gum, (.34, 0, 0))
throat = Part("Throat", head.p, head, hide)
throat.oval((0, -.924, .581), (.17, .172, .163), black)
throat.oval((0, -1.055, .546), (.127, .138, .093), wine)
throat.oval((0, -1.179, .658), (.162, .158, .066), wine)
nose = Part("Nose", (0, -1.32, .809), head, wet)
nose.oval((0, -1.382, .792), (.119, .073, .072), V((.046, .016, .019)), n=20)
for s in [-1, 1]:
    def pt(x, y, z):
        return V((s*x, y, z))

    label = " L" if s > 0 else " R"
    # The outer edge rolls inwards around a recessed ear bowl.
    ear = Part("Pinna"+label, pt(.267, -.6, 1.01), head, hide)
    centre = pt(.423, -.52, 1.207)
    horizontal = pt(.831, .524, -.184)
    up = pt(.229, .241, .935)
    forward = (horizontal.cross(up)*s).normalized()
    rings = []
    for scale, depth, tint in [(.02, -.084, smoke), (.71, -.054, smoke),
                               (.94, .012, umber), (1, .05, rust), (.97, .076, rose),
                               (.877, .086, sand*.6), (.79, .068, rose), (.68, .029, wine),
                               (.39, -.023, rose*.56), (.03, -.027, wine)]:
        row = []
        for i in range(40):
            a = s*tau*i/40
            r = scale*(1+.16*sin(a))
            if s > 0 and i in (4, 5):
                r *= (.59 if i == 4 else .85)
            p = centre + r*(horizontal*.196*cos(a) + up*.23*sin(a)) + forward*depth
            row.append((p, tint*(.78+.22*sin(a))))
        rings.append(row)
    ear.loft(rings)
    ear.sweep([(pt(.269, -.697, .996), .051, smoke),
               (pt(.346, -.635, 1.13), .04, umber),
               (pt(.442, -.555, 1.208), .019, rose),
               (pt(.466, -.537, 1.265), .003, wine)])
    ear.finish()
    # Black orbital masks and brows drop towards the bridge of the nose.
    angles = (0, -.35*s, .61*s)
    head.oval(pt(.233, -.978, .887), (.144, .068, .101), black, angles)
    eye = Part("Eye"+label, pt(.227, -.987, .89), head, wet)
    eye.oval(eye.p, (.092, .081, .074), V((.555, .073, .006)), angles, 18)
    eye.oval(eye.p+pt(.04, -.055, 0), (.062, .021, .055), V((1, .399, .013)), angles)
    eye.oval(eye.p+pt(.051, -.066, 0), (.025, .014, .042), black, angles)
    eye.finish()
    head.sweep([(pt(.07, -1.092, .933), .026, umber),
                (pt(.151, -1.06, .953), .047, umber),
                (pt(.263, -.957, 1.021), .057, rust*.84),
                (pt(.317, -.851, 1.037), .042, umber),
                (pt(.381, -.723, 1.058), .002, smoke)], 10, flat=.82)
    for i in range(19):
        t = i/18
        root = pt(.235+.075*sin(pi*t), -.947+.128*t, .977-.413*t)
        tip = root + pt(rng.uniform(.123, .213), rng.uniform(.242, .411), .142-.31*t)
        tint = smoke.lerp(umber, rng.random())
        if .44 < t < .69:
            tint = sand*rng.uniform(.29, .72)
        tuft(head, root, tip, pt(1, -.4, .45-t), rng.uniform(.035, .086), tint)
    for i in range(10):
        x = rng.uniform(.083, .238)
        base = pt(x, -1.086+.445*(x-.066), .927+.51*(x-.066))
        tuft(head, base, base+pt(.106, .089, .071), pt(.41, -.77, .35),
             .021, rust*rng.uniform(.62, 1.11))
    head.oval(pt(.103, -1.232, .702), (.132, .166, .114),
              lambda u: umber.lerp(sand, .56-.33*u.z), (.17, 0, -.16*s), 18)
    nose.oval(pt(.056, -1.444, .787), (.039, .017, .024), black, (0, .35*s, .27*s))
    # Paired orange incisors with exposed pale cutting edges.
    for top in (True, False):
        tooth = Part(("Upper" if top else "Lower")+" incisor"+label,
                     pt(.049, -1.308, .649 if top else .357), head if top else jaw, fang)
        outline = [(.066, -1.287, .689, .061, umber), (.067, -1.338, .612, .061, brass),
                   (.061, -1.363, .539, .055, bone), (.049, -1.358, .466, .041, bone),
                   (.042, -1.346, .449, .026, sand)] if top else [
                       (.054, -1.254, .344, .048, rust), (.051, -1.303, .397, .041, sand),
                       (.044, -1.314, .469, .03, bone), (.038, -1.306, .505, .011, bone)]
        tooth.sweep([(pt(x, y, z), r, c) for x, y, z, r, c in outline], 10, flat=.66)
        tooth.finish()
    whiskers = Part("Whiskers"+label, pt(.188, -1.259, .705), head)
    for i in range(8):
        start = pt(.184, rng.uniform(-1.314, -1.242), rng.uniform(.667, .735))
        whiskers.oval(start, (.012, .012, .012), umber, n=6, m=4)
        delta = pt(rng.uniform(.282, .532), rng.uniform(-.16, .189), .158-.05*i)
        whiskers.sweep([(start+delta*t+Z*.047*sin(pi*t), .005*(1-.944*t), sand)
                        for t in (0, .17, .42, .76, 1)], 5)
    whiskers.finish()
for part in (head, jaw, mouth, throat, nose):
    part.finish()

for s in [-1, 1]:
    def pt(x, y, z):
        return V((s*x, y, z))

    for fore in (True, False):
        name = ("Front" if fore else "Hind")+(" L" if s > 0 else " R")
        stride = s*(-.087 if fore else .086)
        hip = pt(.314, -.373 if fore else .61, .734)
        knee = pt(.464, -.177 if fore else .308, .39)
        heel = pt(.468, -.655+stride if fore else .827+stride, .154)
        toe = pt(.532, -.777+stride if fore else .537+stride, .077)
        upper = Part(name+" upper", hip, body)
        lower = Part(name+" lower", knee, upper)
        paw = Part(name+" paw", heel, lower, hide)
        size = .202 if fore else .308
        upper.oval(hip.lerp(knee, .35), (size*.89, size, size*1.418),
                   lambda u: smoke.lerp(umber, .6+.35*u.z), (-.43 if fore else .56, -.31*s, 0), 20)
        upper.sweep([(hip, size*.7, umber), (hip.lerp(knee, .57), size*.85, smoke),
                     (knee, size*.6, smoke), (knee-Z*.068, size*.32, umber)])
        for i in range(27):
            a = rng.uniform(-1.21, 1.21)
            normal = pt(cos(a), -.73, sin(a)).normalized()
            start = hip.lerp(knee, .45) + size*.79*normal
            tuft(upper, start, start+normal*.092+Y*.192-Z*rng.uniform(.064, .22),
                 normal, .059, umber*rng.uniform(.39, 1.25))
        lower.sweep([(knee+Z*.048, .096, smoke), (knee, .129, umber),
                     (knee.lerp(heel, .38)+Z*.023, .11, smoke),
                     (knee.lerp(heel, .84), .073, umber), (heel, .062, wine)], 14)
        paw.sweep([(heel+Z*.034, .057, umber), (heel, .073, wine),
                   (heel.lerp(toe, .6), .087, rose*.73), (toe, .105, rose*.74),
                   (toe-Y*.045, .081, wine)], 12, flat=.63)
        paw.oval(toe - .046*Y - .033*Z, (.095, .081, .04), wine, n=12, m=6)
        for i in range(4 if fore else 5):
            f = i-(1.5 if fore else 2)
            knuckle = toe + pt(f*.059, -.109+.021*f*f, .002)
            nail = knuckle + pt(f*.017, -.071, -.039)
            paw.sweep([(toe+pt(.04*f, 0, -.004), .039, wine),
                       (knuckle, .041, rose), (nail, .032, wine)], 8)
            paw.sweep([(nail+Y*.022, .027, umber), (nail, .029, brass*.85),
                       (nail-Y*.037-Z*.009, .019, sand),
                       (nail-Y*.067-Z*.035, .001, bone)], 7)
        for part in (upper, lower, paw):
            part.finish()

# A continuous tapered tail. Interleaved bands describe the rings in silhouette.
tail = Part("Tail", (0, 1.049, .567), body, hide)
anchors = [tail.p, V((.052, 1.27, .395)), V((.198, 1.421, .205)), V((.526, 1.41, .123)),
           V((.815, 1.203, .105)), V((.896, .865, .109)), V((.838, .424, .074)),
           V((.825, .164, .054)), V((.952, -.066, .035)), V((1.141, -.126, .045)),
           V((1.28, -.059, .143)), V((1.309, .032, .21))]
sections = []
for k in range(len(anchors)-1):
    a, b = anchors[k:k+2]
    u = (b-anchors[max(0, k-1)])*.5
    v = (anchors[min(len(anchors)-1, k+2)]-a)*.5
    for j in range(6):
        for phase, scale, hue in [(0, .893, wine), (.37, 1, rose*.81), (.78, .979, rose*.61)]:
            t = (j+phase)/6
            p = a+(3*t*t-2*t**3)*(b-a)+u*t*(1-t)**2+v*t*t*(t-1)
            sections.append((p, scale*(.114-.109*(k+t)/(len(anchors)-1)), hue))
tail.sweep(sections, 12)
tail.finish()

# All four pads share a height. Align them with the origin in both formats.
bpy.context.view_layer.update()
body.obj.location.z -= min((obj.matrix_world @ v.co).z for obj in rat.objects
                           if obj.name.endswith(" paw") for v in obj.data.vertices)
bpy.context.view_layer.update()

scene.world = bpy.data.worlds.new("Cellar")
scene.world.color = (.026, .035, .056)
scene.render.engine = 'CYCLES'
scene.cycles.samples = 5 if draft else 28
scene.cycles.adaptive_threshold = .021
scene.cycles.max_bounces = 3
scene.cycles.use_denoising = True
scene.render.resolution_x = scene.render.resolution_y = 960
scene.render.resolution_percentage = 50 if draft else 100
scene.render.image_settings.file_format = 'PNG'
scene.view_settings.view_transform = 'AgX'
scene.view_settings.look = 'AgX - Medium High Contrast'
bpy.ops.mesh.primitive_plane_add(size=90)
floor = bpy.context.object
floor.name = 'Slate'
floor.data.materials.append(floor_mat)
studio.objects.link(floor)
scene.collection.objects.unlink(floor)


def aim(data, pos, target):
    obj = bpy.data.objects.new(data.name, data)
    studio.objects.link(obj)
    obj.location = pos
    obj.rotation_euler = (V(target)-V(pos)).to_track_quat('-Z', 'Y').to_euler()
    return obj


def lamp(name, pos, tint, watts, size):
    light = bpy.data.lights.new(name, 'AREA')
    light.energy, light.color, light.size, light.shape = watts, tint, size, 'DISK'
    aim(light, pos, (0, -.1, .66))


def camera(name, pos, centre, span):
    data = bpy.data.cameras.new(name)
    data.type, data.ortho_scale = 'ORTHO', span
    return aim(data, pos, centre)


lamp('Torch', (-2.4, -3.2, 4.1), (1, .67, .42), 322, 2.45)
lamp('Vault', (2.76, -2.13, 2.12), (.58, .77, 1), 146, 2.1)
lamp('Grating', (1.2, 2.16, 3.34), (.27, .73, 1), 344, 1.65)
lamp('Hearth', (-2.83, .91, 1.52), (1, .33, .09), 126, 1.34)
views = [camera("Three-quarter", (6, -8, 3.47), (.232, -.15, .686), 3.19),
         camera("Front", (0, -8, 1.4), (.27, 0, .735), 2.52),
         camera("Profile", (12, .03, 1.98), (0, .03, .727), 3.46)]
scene.camera = views[0]
bpy.ops.object.select_all(action='DESELECT')
for obj in rat.objects:
    obj.select_set(True)
bpy.context.view_layer.objects.active = body.obj
for area in bpy.context.screen.areas:
    if area.type == 'VIEW_3D':
        area.spaces.active.region_3d.view_perspective = 'CAMERA'
        area.spaces.active.overlay.show_overlays = False
        area.spaces.active.shading.color_type = 'MATERIAL'
scene.render.filepath = "//pain-rat-three-quarter.png"
if not draft:
    bpy.ops.wm.save_as_mainfile(filepath=str(out/"pain-rat.blend"), compress=True)
    bpy.ops.export_scene.gltf(filepath=str(out/"pain-rat.glb"), export_format='GLB',
                              use_selection=True, export_materials='EXPORT',
                              export_vertex_color='MATERIAL')
for view in views:
    scene.camera = view
    name = "pain-rat-" + view.name.lower() + (".draft.png" if draft else ".png")
    scene.render.filepath = str(out/name)
    bpy.ops.render.render(write_still=True)
