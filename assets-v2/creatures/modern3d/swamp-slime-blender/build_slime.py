"""Rebuild the Modern Swamp Slime in a fresh background Blender session."""
from math import cos, sin, tau
from pathlib import Path
from random import Random
import sys

import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree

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


figure = collection("Swamp Slime | mantle and filaments")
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


hide = surface('Duckweed | pleated skin', (.068, .18, .032), .36, 34, True)
cilia = surface('Verdigris | stinging thread', (.01, .22, .29), .23, 55, True)
nodules = surface('Golden olive | glands', (.32, .39, .061), .26, 42)
dew = surface('Spring green | dew', (.113, .255, .038), .17)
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


def gland(center, radius, mat, stretch=1):
    rows = []
    for h in (-1.43, -.75, 0, .75, 1.43):
        rows.append([(Vector(center) + radius*Vector((
            cos(h)*cos(tau*i/7), cos(h)*sin(tau*i/7), sin(h)*stretch)), None
                     ) for i in range(7)])
    bodypart("Dew" if mat == dew else "Spore", rows, mat, center)


# A single continuous outline from the tread up to the hood and over its ridge.
# Rows give height, width, depth, lateral offset, fore/aft offset and lobe relief.
profile = [
    (.000, .35, .29, .01, .03, .04), (.000, .81, .59, .01, .02, .19),
    (.035, .87, .64, .02, .01, .205), (.086, .91, .675, .02, .00, .205),
    (.160, .89, .65, .025, .02, .18), (.235, .82, .60, .03, .05, .14),
    (.350, .735, .52, .035, .068, .123), (.485, .646, .464, .026, .085, .111),
    (.675, .547, .396, .01, .104, .111), (.870, .491, .35, -.024, .128, .125),
    (1.06, .446, .336, -.056, .122, .122), (1.19, .432, .331, -.078, .102, .103),
    (1.33, .457, .32, -.08, .069, .11), (1.395, .56, .36, -.074, .008, .124),
    (1.425, .668, .455, -.069, -.01, .116), (1.475, .726, .532, -.06, -.036, .10),
    (1.57, .754, .572, -.034, -.046, .078), (1.71, .77, .572, -.017, -.058, .07),
    (1.832, .727, .531, .0, -.048, .068), (1.915, .626, .463, .012, -.034, .068),
    (1.964, .465, .359, .023, -.038, .064), (1.993, .276, .193, .029, -.033, .035),
    (1.999, .096, .075, .029, -.033, .02)]
peat = (.008, .036, .013)
moss = (.056, .202, .024)
lime = (.252, .377, .041)


def contour(row, a):
    z, w, d, x, y, depth = profile[row]
    t = a + .24*sin(z*2.7 + .85*sin(3*a)) + .07*z
    ridges = cos(7*t) + .47*sin(4*t+.64) + .24*cos(13*t+.47)
    r = 1 + depth*ridges + .018*sin(19*a+3*z)
    wave = .037*cos(4*a+z) + .013*sin(9*a-2*z) + .012*cos(15*a)
    if 13 <= row <= 16:
        wave += .066*cos(8*a+.7)
    wave *= min(1, z*3.6, w*3)
    p = Vector((x + w*r*sin(a), y - d*r*cos(a), z+wave))
    value = max(.035, min(.94, .42 + .235*ridges + .09*sin(22*t+z)))
    color = blend(peat, moss, value)
    edge = (.34 if row in (2, 3) else .0) + (.44 if row in (14, 15) else .0)
    if row >= 17:
        edge += .24*(.55+.45*cos(9*a + 4*z))
    return p, blend(color, lime, edge*value)


mantle = bodypart("Mantle | creeping foot to hood",
                  [[contour(j, tau*i/72) for i in range(72)]
                   for j in range(len(profile))], hide)

# Anchor beads to Blender's triangulation, including the saddle-shaped folds.
mantle.data.calc_loop_triangles()
skin = BVHTree.FromPolygons([v.co for v in mantle.data.vertices],
                            [p.vertices[:] for p in mantle.data.loop_triangles],
                            all_triangles=True)

# Small groups trace the ribs, leaving the central throat in shadow.
for a, row, scale in [(-1.41, 18, .036), (-1.13, 16, .031), (-.4, 19, .027),
                      (.52, 19, .026), (1.28, 17, .039), (1.59, 16, .028),
                      (.74, 7, .031), (-1.06, 6, .038), (-.42, 4, .024),
                      (1.65, 5, .033), (2.43, 9, .019), (3.3, 17, .042)]:
    for i in range(6):
        k = a + rand.uniform(-.135, .135)
        j = row + rand.choice((-1, 0, 0, 1))
        p = contour(j, k)[0].lerp(contour(j+1, k)[0], rand.random())
        contact = skin.find_nearest(p)[0]
        gland(contact, scale*(1 if i == 0 else rand.uniform(.24, .71)),
              nodules if i % 3 == 0 else dew, 1.18)


# Keep each material in a single mesh. Individual beads can be edited with
# Select Linked, without adding one draw call for every point on the skin.
for name in ("Spore", "Dew"):
    bpy.ops.object.select_all(action="DESELECT")
    beads = [obj for obj in figure.objects if obj.name.startswith(name)]
    for bead in beads:
        bead.select_set(True)
    bpy.context.view_layer.objects.active = beads[0]
    bpy.ops.object.join()
    beads[0].name = name + " clusters"
    beads[0].parent = mantle


def thread(name, controls):
    """Catmull-Rom centerline with a transported cross section."""
    keys = [Vector(key) for key in controls]
    samples = []
    for i in range(len(keys)-1):
        a, b = keys[max(0, i-1)], keys[i]
        c, d = keys[i+1], keys[min(i+2, len(keys)-1)]
        for step in range(5):
            t = step/5
            v = .5*((2*b) + t*(c-a) + t*t*(2*a - 5*b + 4*c - d)
                    + t**3*(3*b - a - 3*c + d))
            samples.append(v)
    samples.append(keys[-1])
    rows = []
    u = Vector((1, 0, 0))
    for j, p in enumerate(samples):
        axis = (samples[min(j+1, len(samples)-1)] - samples[max(j-1, 0)]).xyz.normalized()
        v = axis.cross(u).normalized()
        u = v.cross(axis)
        fraction = j/(len(samples)-1)
        ring = []
        for i in range(9):
            a = tau*i/9
            pos = p.xyz + p.w*(cos(a)*u + sin(a)*v)
            color = blend((.002, .047, .093), (.036, .506, .576),
                          .14 + .41*fraction + .32*(.5+.5*cos(a*2+fraction*6)))
            ring.append((pos, color))
        rows.append(ring)
    return bodypart(name, rows, cilia, keys[0].xyz)


# Raised, scalloped siphons fold back into a dark, recessed core.
for index, (x, y, z, size, path) in enumerate([
    (-.484, -.50, 1.606, .178,
     [(-.56, -.70, 1.401, .048), (-.68, -.75, 1.222, .038),
      (-.94, -.70, 1.292, .032), (-1.083, -.595, 1.61, .023),
      (-1.03, -.51, 1.928, .014), (-.884, -.52, 2.084, .002)]),
    (-.198, -.633, 1.695, .191,
     [(-.196, -.87, 1.411, .054), (-.289, -.922, 1.242, .048),
      (-.568, -.904, 1.179, .037), (-.778, -.821, 1.046, .028),
      (-.788, -.771, .827, .015), (-.689, -.747, .756, .002)]),
    (.136, -.644, 1.654, .182,
     [(.105, -.89, 1.409, .049), (.196, -.968, 1.291, .041),
      (.449, -.999, 1.251, .033), (.599, -1.013, 1.119, .022),
      (.543, -1.011, .923, .013), (.437, -1.037, .84, .002)]),
    (.463, -.528, 1.623, .194,
     [(.535, -.754, 1.355, .053), (.718, -.838, 1.157, .046),
      (.989, -.771, 1.131, .036), (1.121, -.61, 1.303, .032),
      (1.158, -.54, 1.507, .024), (1.168, -.479, 1.663, .015),
      (1.254, -.441, 1.758, .002)])]):
    center = Vector((x, y, z))
    forward = Vector((x*.78, -1, -.17)).normalized()
    right = Vector((1, x*.78, 0)).normalized()
    up = forward.cross(right)
    rings = []
    for depth, radius, color in [
            (-1.35, .79, peat), (-.62, 1.079, moss), (-.24, 1.061, moss),
            (.041, 1.001, (.091, .27, .036)), (.26, .826, lime),
            (.30, .71, (.166, .239, .026)), (.247, .595, peat),
            (.13, .452, (.002, .009, .004)), (-.14, .26, (.001, .002, .001))]:
        ring = []
        for k in range(32):
            a = tau*k/32
            r = radius*(1 + .057*sin(5*a+index) + .038*cos(7*a))
            ridge = .093*cos(8*a+index)
            p = center + size*((depth+ridge)*forward +
                               r*(.92*cos(a)*right + 1.144*sin(a)*up))
            ring.append((p, tuple(ch*(.86+ridge*2.7+.19*sin(a)) for ch in color)))
        rings.append(ring)
    mouth = bodypart(f"Siphon {index+1}", rings, hide, center)
    strand = thread(f"Thread {index+1}",
                    [(*center, .061), (*(center+forward*.092), .056)] + path)
    mouth.parent = mantle
    strand.parent = mouth
    strand.location = (0, 0, 0)

# The set, cameras and lighting are excluded from the exchange file.
scene.world = bpy.data.worlds.new("Blue shale")
scene.world.color = (.015, .021, .034)
scene.render.engine = 'CYCLES'
scene.cycles.samples = 6 if draft else 40
scene.cycles.adaptive_threshold = .028
scene.cycles.max_bounces = 3
scene.cycles.use_denoising = True
scene.render.resolution_x = 1200
scene.render.resolution_y = 1200
scene.render.resolution_percentage = 42 if draft else 100
scene.render.image_settings.file_format = 'PNG'
scene.view_settings.view_transform = 'AgX'
scene.view_settings.look = 'AgX - Medium High Contrast'
bpy.ops.mesh.primitive_plane_add(size=70, location=(0, 0, -.002))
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
three_quarter = camera("Three-quarter", (4.22, -9.1, 3.45), 2.72, (.008, -.26, 1.011))
front = camera("Front", (0, -9, 1.91), 2.7, (.067, 0, .994))
camera("Profile", (9, 0, 2.1), 2.66, (0, -.23, 1))
scene.camera = three_quarter
bpy.ops.object.select_all(action='DESELECT')
for obj in figure.objects:
    obj.select_set(True)
bpy.context.view_layer.objects.active = mantle
for area_view in bpy.context.screen.areas:
    if area_view.type == 'VIEW_3D':
        view = area_view.spaces.active
        view.region_3d.view_perspective = 'CAMERA'
        view.overlay.show_overlays = False
        view.shading.color_type = 'MATERIAL'
scene.render.filepath = "//swamp-slime-three-quarter.png"
if not draft:
    bpy.ops.wm.save_as_mainfile(filepath=str(out/"swamp-slime.blend"), compress=True)
    bpy.ops.export_scene.gltf(filepath=str(out/"swamp-slime.glb"), export_format='GLB',
                              use_selection=True, export_materials='EXPORT',
                              export_vertex_color='MATERIAL')
for cam in (three_quarter, front):
    scene.camera = cam
    name = "swamp-slime-" + cam.name.lower() + (".draft.png" if draft else ".png")
    scene.render.filepath = str(out / name)
    bpy.ops.render.render(write_still=True)
