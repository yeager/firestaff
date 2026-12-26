"""Bake source tangent frames into the Golem runtime's six projection frames.

Run in Blender with -- input.glb output.npy. The resulting matrices transform
source tangent-space normals into the runtime projected tangent space.
"""
import hashlib
import pathlib
import sys

import bpy
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree
from mathutils.geometry import barycentric_transform

source, output = map(pathlib.Path, sys.argv[sys.argv.index("--") + 1:])
if hashlib.sha256(source.read_bytes()).hexdigest() != (
        "50f0fc7e32777e108c4e13634a0fadaaaaeea92b17e495942d8319630b7f2442"):
    raise ValueError("Unexpected Tripo PBR export")
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(source.resolve()))
obj = next(o for o in bpy.context.scene.objects if o.type == "MESH")
if not np.allclose(np.array(obj.matrix_world), np.eye(4)):
    raise ValueError("Unexpected source transform")
mesh = obj.data
if any(len(p.vertices) != 3 for p in mesh.polygons):
    raise ValueError("Expected triangle source")
mesh.calc_tangents()
vertices = np.empty(len(mesh.vertices)*3, np.float32)
mesh.vertices.foreach_get("co", vertices)
vertices = vertices.reshape(-1, 3)
faces = np.empty(len(mesh.polygons)*3, np.int32)
mesh.polygons.foreach_get("vertices", faces)
faces = faces.reshape(-1, 3)
normals = np.empty(len(mesh.loops)*3, np.float32)
mesh.corner_normals.foreach_get("vector", normals)
normals = normals.reshape(-1, 3)
tangents = np.empty(len(mesh.loops)*3, np.float32)
mesh.loops.foreach_get("tangent", tangents)
tangents = tangents.reshape(-1, 3)
signs = np.empty(len(mesh.loops), np.float32)
mesh.loops.foreach_get("bitangent_sign", signs)
tree = BVHTree.FromObject(obj, bpy.context.evaluated_depsgraph_get())
lo, hi = (-.31, -.01, -.17), (.27, .91, .17)
size = 192
frames = np.zeros((6, size, size, 3, 3), np.float32)

def blender(p):
    return Vector((p[2]/.9, p[0]/.9+.03, p[1]/.9-.5))

def runtime(v):
    return Vector((v.y, v.z, v.x))

basis = (Vector((1, 0, 0)), Vector((0, 1, 0)), Vector((0, 0, 1)))
for tile in range(6):
    axis, sign = tile//2, 1 if tile%2 == 0 else -1
    ua, va = ((2, 1), (0, 2), (0, 1))[axis]
    direction = [0., 0., 0.]
    direction[axis] = -sign
    direction = Vector((direction[2], direction[0], direction[1]))
    for y in range(size):
        for x in range(size):
            p = [0., 0., 0.]
            p[axis] = sign*1.5
            p[ua] = lo[ua]+(hi[ua]-lo[ua])*(x+.5)/size
            p[va] = lo[va]+(hi[va]-lo[va])*(y+.5)/size
            loc, _, face, _ = tree.ray_cast(blender(p), direction, 4)
            if face is None:
                continue
            a, b, c = faces[face]
            weights = barycentric_transform(loc, Vector(vertices[a]),
                Vector(vertices[b]), Vector(vertices[c]), *basis)
            loops = (face*3, face*3+1, face*3+2)
            n = sum((Vector(normals[i])*w for i, w in zip(loops, weights)),
                    Vector((0, 0, 0))).normalized()
            t = sum((Vector(tangents[i])*w for i, w in zip(loops, weights)),
                    Vector((0, 0, 0)))
            t = (t-n*t.dot(n)).normalized()
            handed = sum(float(signs[i])*w for i, w in zip(loops, weights))
            bvec = n.cross(t) * (1 if handed >= 0 else -1)
            rn = runtime(n)
            if abs(rn[axis]) < 1e-5 or t.length < .5:
                continue
            rt = Vector((0, 0, 0))
            rt[ua] = 1
            rt[axis] = -rn[ua]/rn[axis]
            rt.normalize()
            rbref = Vector((0, 0, 0))
            rbref[va] = 1
            rbref[axis] = -rn[va]/rn[axis]
            rb = rn.cross(rt).normalized()
            if rb.dot(rbref) < 0:
                rb.negate()
            source_frame = (runtime(t), runtime(bvec), rn)
            for row, target in enumerate((rt, rb, rn)):
                frames[tile, y, x, row] = [target.dot(v) for v in source_frame]
    print("FRAME", tile, flush=True)
np.save(output, frames)
