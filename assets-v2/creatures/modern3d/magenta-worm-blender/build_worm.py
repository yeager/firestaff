"""Rebuild the Modern Magenta Worm in a fresh background Blender session."""
from math import cos, sin, tau, pi
from pathlib import Path
from random import Random
import sys

import bpy
from mathutils import Vector

if not bpy.app.background:
    raise RuntimeError("Run in a fresh blender -b session")
out = Path(__file__).resolve().parent
draft = "--draft" in sys.argv
rand = Random(14)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
bpy.context.preferences.filepaths.save_version = 0


def collection(name):
    group = bpy.data.collections.new(name)
    scene.collection.children.link(group)
    return group


figure = collection("Magenta Worm | sclerites and jaws")
studio = collection("Studio | render only")


def surface(name, base, roughness, relief=0, tint=False):
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*base, 1)
    if mat.node_tree is None:
        mat.use_nodes = True
    nodes = mat.node_tree.nodes
    link = mat.node_tree.links.new
    shader = next(n for n in nodes if n.type == 'BSDF_PRINCIPLED')
    shader.inputs['Base Color'].default_value = (*base, 1)
    shader.inputs['Roughness'].default_value = roughness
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
        bump.inputs['Distance'].default_value = .011
        link(noise.outputs['Fac'], bump.inputs['Height'])
        link(bump.outputs['Normal'], shader.inputs['Normal'])
    return mat


slate = surface('Basalt', (.012, .017, .024), .76, 22)


def bodypart(name, rows, material, origin=(0, 0, 0)):
    # Rings run counterclockwise around the local axis, from base to tip.
    n = len(rows[0])
    faces = [tuple(reversed(range(n)))]
    for j in range(len(rows) - 1):
        for i in range(n):
            a = i + n*j
            b = (i+1) % n + n*j
            faces.append((a, b, b+n, a+n))
    faces.append(tuple(range((len(rows)-1)*n, len(rows)*n)))
    data = bpy.data.meshes.new(name)
    points = [p for row in rows for p in row]
    data.from_pydata([Vector(p) - Vector(origin) for p, _ in points], [], faces)
    data.materials.append(material)
    if points[0][1] is not None:
        pigment = data.color_attributes.new(name='Pigment', type='FLOAT_COLOR', domain='POINT')
        for d, (_, color) in zip(pigment.data, points):
            d.color = (*color, 1)
    for face in data.polygons:
        face.use_smooth = True
    obj = bpy.data.objects.new(name, data)
    figure.objects.link(obj)
    obj.location = origin
    return obj


def blend(a, b, t):
    return tuple(x+(y-x)*t for x, y in zip(a, b))


shell = surface("Mulberry | chitin", (.256, .019, .096), .405, 39, True)
fang = surface("Old ivory", (.568, .374, .207), .32, 58, True)
claw = surface("Black horn", (.048, .018, .029), .35, 44, True)
maw = surface("Oxblood | gullet", (.114, .008, .015), .53, 66, True)
iris = surface("Amber", (.94, .246, .018), .22)
obsidian = surface("Jet", (.003, .001, .004), .2)
bsdf = next(n for n in iris.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
bsdf.inputs['Emission Color'].default_value = (.86, .115, .002, 1)
bsdf.inputs['Emission Strength'].default_value = .84

shadow = (.021, .002, .008)
plum = (.079, .006, .038)
wine = (.245, .009, .066)
rose = (.296, .021, .107)
apricot = (.34, .082, .026)
rust = (.179, .029, .016)
garnet = (.154, .007, .012)
pink = (.41, .049, .041)
horn_root = (.056, .015, .023)
horn_tip = (.291, .105, .062)
bone = (.75, .547, .311)
X, Y, Z = Vector((1, 0, 0)), Vector((0, 1, 0)), Vector((0, 0, 1))


def attach(obj, parent):
    # All parts are built in world space with local origins at the joint.
    obj.location -= parent.matrix_world.translation
    obj.parent = parent
    return obj


def spline(keys, t):
    i = max(0, min(int(t), len(keys)-2))
    t -= i
    a, b = keys[max(0, i-1)], keys[i]
    c, d = keys[i+1], keys[min(i+2, len(keys)-1)]
    return .5*(2*b + t*(c-a) + t*t*(2*a - 5*b + 4*c - d)
               + t**3*(3*b - a - 3*c + d))


def sweep(name, path, radii, material, colors, n=10, flat=1, steps=2):
    points = [Vector(v) for v in path]
    tangent = (points[1]-points[0]).normalized()
    u = min((X, Y, Z), key=lambda a: abs(a.dot(tangent)))
    rows = []
    for k in range(steps*(len(path)-1)+1):
        t = k/steps
        p = spline(points, t)
        tangent = (spline(points, t+.005)-spline(points, t-.005)).normalized()
        v = tangent.cross(u).normalized()
        u = v.cross(tangent)
        r = max(.001, spline(radii, t))
        color = blend(*colors, t/(len(path)-1))
        ring = []
        for j in range(n):
            angle = tau*j/n
            q = p + r*(cos(angle)*u + flat*sin(angle)*v)
            ring.append((q, tuple(ch*(.93+.09*cos(3*angle)) for ch in color)))
        rows.append(ring)
    return bodypart(name, rows, material, points[0])


# Tail, ground contact, rising breast and throat. The lifted ends of the S
# curve leave a visible strip of floor beneath the head in profile.
spine = [Vector(key) for key in [
    (.28, 2.45, .076, .012), (.256, 2.17, .135, .158),
    (.215, 1.86, .244, .282), (.123, 1.55, .306, .361),
    (.004, 1.24, .343, .396), (-.123, .913, .374, .426),
    (-.204, .564, .397, .444), (-.204, .225, .407, .46),
    (-.156, -.106, .411, .452), (-.103, -.424, .435, .434),
    (-.055, -.710, .543, .414), (-.033, -.916, .762, .395),
    (-.011, -.984, 1.039, .381), (.032, -.952, 1.31, .362),
    (.091, -.922, 1.56, .351), (.127, -1.009, 1.787, .368),
    (.14, -1.206, 1.948, .393), (.13, -1.462, 1.998, .425),
    (.118, -1.636, 1.98, .425)]]


def frame(t):
    p = spline(spine, t)
    tangent = (spline(spine, t+.01)-spline(spine, t-.01)).xyz.normalized()
    dorsal = tangent.cross(X).normalized()
    lateral = dorsal.cross(tangent)
    return p.xyz, tangent, lateral, dorsal, p.w


def segment_ring(t, bulge, dye, n=44):
    p, axis, u, v, r = frame(t)
    row = []
    for j in range(n):
        a = tau*j/n
        h = sin(a)
        fold = .028*cos(8*a) + .021*cos(5*a+.3*t)
        keel = .103*max(h, 0)**21
        width = 1+.079*(1-h*h)
        # One sharper back edge and a looser, lighter ventral fold.
        # Flatten the inside of the neck bend to keep adjacent rings apart.
        throat = max(0, min(1, t-12.5, 17.68-t))
        scale = r*bulge*(1+fold+keel)*(1-.26*throat*min(h, 0)**2)
        q = p + scale*(width*cos(a)*u + h*v)
        if t < 11:
            q.z = max(0, q.z)
        belly = max(0, min(1, (-h-.62)*4))
        shell_color = blend(plum, wine, .72+.22*h+.06*cos(12*a))
        c = blend(shell_color, blend(rust, apricot, -h), belly)
        if dye < 0:
            c = blend(c, shadow, -dye)
        else:
            c = blend(c, blend(rose, apricot, belly), dye)
        row.append((q, c))
    return row


rings = []
for k in range(18):
    for offset, radius, dye in [
            (.00, .891, -.76), (.092, .983, -.26), (.164, 1.037, .51),
            (.295, 1.049, .23), (.65, 1.014, .009), (.901, .957, -.18)]:
        rings.append(segment_ring(k+offset, radius, dye))
rings.append(segment_ring(18, .934, -.72))
trunk = bodypart("Trunk | annulated hide", rings, shell)
bpy.context.view_layer.update()

# Bilateral sickles angle toward the floor on the rear segments and curl
# forward at the throat. No limb carries a weapon or an inventory item.
for k in range(3, 17):
    p, tangent, u, v, r = frame(k+.44)
    for side in (-1, 1):
        lat = side*u
        if k <= 10:
            wrist = p + r*(1.33*lat - .39*Z)
            root = p + r*(.85*lat - .10*Z)
            tip = p + r*(1.46*lat + .46*tangent)
            tip.z = .002 if k < 10 else .08
            path = [root, p + r*(1.152*lat - .16*Z), wrist,
                    wrist.lerp(tip, .54) + .029*lat, tip]
        else:
            root = p + r*(.885*lat - .124*v)
            path = [root, p+r*(1.11*lat-.189*v),
                    p+r*(1.456*lat-.39*v-.14*tangent),
                    p+r*(1.567*lat-.655*v-.314*tangent),
                    p+r*(1.391*lat-.884*v-.611*tangent)]
        part = sweep(f"Hook {k:02d} {'L' if side < 0 else 'R'}", path,
                     [r*s for s in (.163, .226, .166, .098, .005)],
                     claw, (horn_root, horn_tip), flat=.79)
        attach(part, trunk)
    if k <= 15:
        root = p + r*v
        part = sweep(f"Keel {k:02d}", [root, root+r*(.126*v-.043*tangent),
                     root+r*(.239*v-.198*tangent), root+r*(.281*v-.431*tangent)],
                     [r*s for s in (.212, .182, .089, .003)],
                     shell, (plum, rose), flat=.56)
        attach(part, trunk)

# Mouth faces -Y. A single section turns over the lip and spirals inward
# through alternating rows of muscle, ending in the blind, dark pharynx.
center = Vector((.118, -2.097, 1.94))
jaw = []
for depth, width, height, lift, color in [
        (-.65, .326, .323, .052, plum), (-.53, .42, .388, .052, plum),
        (-.38, .504, .456, .044, wine), (-.219, .559, .511, .018, rose),
        (-.156, .552, .486, .015, plum), (-.103, .56, .495, .012, wine),
        (-.03, .542, .486, .004, wine), (.035, .524, .452, -.003, rose),
        (.032, .483, .413, -.008, plum), (.015, .467, .399, -.009, pink),
        (-.008, .444, .383, -.011, garnet), (-.061, .428, .372, -.013, shadow),
        (-.078, .41, .352, -.015, garnet), (-.125, .379, .32, -.018, shadow),
        (-.151, .358, .297, -.02, garnet), (-.203, .314, .266, -.021, shadow),
        (-.221, .304, .252, -.021, (.081, .004, .011)),
        (-.258, .277, .227, -.021, (.008, .0007, .004)),
        (-.287, .232, .189, -.018, (.022, .0009, .004)),
        (-.31, .178, .142, -.017, (.001, 0, .0003)),
        (-.339, .064, .052, -.012, (.001, 0, 0))]:
    row = []
    for j in range(64):
        a = tau*j/64
        r = 1+.031*cos(6*a+.3)+.014*cos(11*a+.16)
        p = center + Vector((r*width*cos(a), -depth-.047*cos(2*a)-.014*cos(6*a),
                             lift + r*height*sin(a)))
        row.append((p, tuple(ch*(.86+.113*sin(a)+.11*cos(16*a)) for ch in color)))
    jaw.append(row)
head = bodypart("Skull | annular jaw", jaw, maw, center + .52*Y)
attach(head, trunk)
bpy.context.view_layer.update()


def lens(name, p, w, h, depth, material, direction):
    normal = direction.normalized()
    u = Z.cross(normal).normalized()
    v = normal.cross(u)
    rings = []
    for t in (-1.49, -1.06, -.58, 0, .62, 1.12, 1.49):
        rings.append([(p + depth*sin(t)*normal +
                       cos(t)*(w*cos(tau*j/18)*u + h*sin(tau*j/18)*v), None)
                      for j in range(18)])
    attach(bodypart(name, rings, material, p), head)


for side, label in ((-1, "L"), (1, "R")):
    def local(x, y, z):
        return center + Vector((side*x, y, z))

    # Horned brow breaks the circular mouth silhouette above each eye.
    eye = local(.366, .147, .342)
    normal = Vector((side*.67, -.648, .345)).normalized()
    lens("Orbit "+label, eye, .191, .123, .089, obsidian, normal)
    lens("Iris "+label, eye+.046*normal, .122, .078, .068, iris, normal)
    lens("Pupil "+label, eye+.099*normal, .022, .063, .021, obsidian, normal)
    brow = [local(.051, -.052, .444), local(.19, .008, .484),
            local(.343, .106, .474), local(.492, .243, .395),
            local(.56, .429, .322), local(.564, .621, .298)]
    attach(sweep("Supraorbital ridge "+label, brow,
                 [.04, .081, .106, .113, .074, .003], shell,
                 (wine, rose), n=12, flat=.74), head)
    cheek = [local(.434, .152, .163), local(.537, .167, .089),
             local(.572, .131, -.054), local(.66, .032, -.18),
             local(.744, -.146, -.211), local(.735, -.286, -.142),
             local(.661, -.354, -.015)]
    attach(sweep("Sickle jaw "+label, cheek,
                 [.104, .134, .111, .078, .053, .031, .002],
                 claw, (horn_root, horn_tip), flat=.82, n=12), head)

# Separate hooked tusks at the rim and a shorter inner row. The staggered
# spacing leaves the darker passage readable in a small front view.
for band, count in enumerate((24, 19)):
    for i in range(count):
        a = tau*(i+.48)/count
        u = Vector((cos(a), 0, sin(a)))
        along = Vector((-sin(a), 0, cos(a)))
        scale = rand.uniform(.77, 1.09)
        if band:
            w, h, depth = .385, .33, .13
            length, girth = .077*scale, .021
        else:
            w, h, depth = .457, .404, .009
            major = i in (2, 4, 7, 9, 15, 20)
            length = (.196 if major else .112)*scale
            girth = .045 if major else .029
        origin = center + Vector((w*cos(a), depth-.047*cos(2*a)-.014*cos(6*a),
                                  h*sin(a)-.009))
        path = [origin+.018*u, origin-.098*length*Y,
                origin-length*(.408*u+.247*Y),
                origin-length*(.804*u+.172*Y),
                origin-length*(u-.14*Y+.076*along)]
        tooth = sweep(f"{'Palate' if band else 'Tusk'} {i+1:02d}", path,
                      [girth*f for f in (.85, 1, .712, .332, .039)],
                      fang, (rust if band else (.327, .131, .049), bone),
                      n=8, flat=.84)
        attach(tooth, head)

# Join each tooth row for export. The jaw remains a separate pivot.
for label in ("Tusk", "Palate"):
    bpy.ops.object.select_all(action="DESELECT")
    teeth = [obj for obj in figure.objects if obj.name.startswith(label)]
    for obj in teeth:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = teeth[0]
    bpy.ops.object.join()
    teeth[0].name = label + " row"

# The set, cameras and lighting are excluded from the exchange file.
scene.world = bpy.data.worlds.new("Blue shale")
scene.world.color = (.015, .021, .034)
scene.render.engine = 'CYCLES'
scene.cycles.samples = 5 if draft else 28
scene.cycles.adaptive_threshold = .028
scene.cycles.max_bounces = 3
scene.cycles.use_denoising = True
scene.render.resolution_x = 1200
scene.render.resolution_y = 960
scene.render.resolution_percentage = 42 if draft else 100
scene.render.image_settings.file_format = 'PNG'
scene.view_settings.view_transform = 'AgX'
scene.view_settings.look = 'AgX - Medium High Contrast'
bpy.ops.mesh.primitive_plane_add(size=240, location=(0, 0, -.002))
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


area("Lantern", (-3.82, -3.1, 4.1), (1, .682, .334), 2.3, 395)
area("Roof shaft", (.45, .68, 5.3), (.68, .87, 1), 2.8, 226)
area("Wet stone bounce", (2.4, -3.4, 2.37), (.56, .84, 1), 2.3, 188)
area("Cold rim", (2.2, 2.19, 3.27), (.35, .93, 1), 1.66, 358)
area("Left rim", (-2.41, 1.87, 1.64), (.94, .46, .22), 1.38, 114)
three_quarter = camera("Three-quarter", (6.8, -8.45, 3.51), 4.20, (-.064, -.12, 1.026))
front = camera("Front", (0, -9, 1.88), 3.12, (-.021, 0, 1.18))
profile = camera("Profile", (9, 0, 3.21), 5.57, (0, 0, 1.29))
scene.camera = three_quarter
bpy.ops.object.select_all(action='DESELECT')
for obj in figure.objects:
    obj.select_set(True)
bpy.context.view_layer.objects.active = trunk
for area_view in bpy.context.screen.areas:
    if area_view.type == 'VIEW_3D':
        view = area_view.spaces.active
        view.region_3d.view_perspective = 'CAMERA'
        view.overlay.show_overlays = False
        view.shading.color_type = 'MATERIAL'
scene.render.filepath = "//magenta-worm-three-quarter.png"
if not draft:
    bpy.ops.wm.save_as_mainfile(filepath=str(out/"magenta-worm.blend"), compress=True)
    bpy.ops.export_scene.gltf(filepath=str(out/"magenta-worm.glb"), export_format='GLB',
                              use_selection=True, export_materials='EXPORT',
                              export_vertex_color='MATERIAL')
for cam in (three_quarter, front, profile):
    scene.render.resolution_y = {three_quarter: 960, front: 1200, profile: 760}[cam]
    scene.camera = cam
    name = "magenta-worm-" + cam.name.lower() + (".draft.png" if draft else ".png")
    scene.render.filepath = str(out / name)
    bpy.ops.render.render(write_still=True)
