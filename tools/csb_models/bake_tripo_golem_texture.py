"""Bake six orthographic UV projections from the owned Tripo Golem GLB.

Run in Blender with -- input.glb output.npy. Encode the result with
encode_tripo_golem_texture.py. Projection bounds match the runtime mesh.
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
if hashlib.sha256(source.read_bytes()).hexdigest() not in {
        "8815aaa36a1323f704c15750f1f95e2ccb6c6c0c4d2a842fac9156e28be54b17",
        "50f0fc7e32777e108c4e13634a0fadaaaaeea92b17e495942d8319630b7f2442"}:
    raise ValueError("Unexpected Tripo texture export")
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(source.resolve()))
o=next(o for o in bpy.context.scene.objects if o.type=='MESH')
if not np.allclose(np.array(o.matrix_world), np.eye(4)):
    raise ValueError("Unexpected source transform")
m=o.data
if any(len(poly.vertices) != 3 for poly in m.polygons):
    raise ValueError("Expected triangle source")
v=np.empty(len(m.vertices)*3,np.float32);m.vertices.foreach_get('co',v);v=v.reshape(-1,3)
f=np.empty(len(m.polygons)*3,np.int32);m.polygons.foreach_get('vertices',f);f=f.reshape(-1,3)
uv=np.empty(len(m.loops)*2,np.float32);m.uv_layers.active.data.foreach_get('uv',uv);uv=uv.reshape(-1,3,2)
assert len(uv)==len(f)
tree=BVHTree.FromObject(o,bpy.context.evaluated_depsgraph_get())
lo=(-.31,-.01,-.17);hi=(.27,.91,.17)
size=192
out=np.full((6,size,size,2),-1,np.float32)
def blender(p): return Vector((p[2]/.9,p[0]/.9+.03,p[1]/.9-.5))
def direction(p): return Vector((p[2],p[0],p[1]))
for tile in range(6):
 axis=tile//2; sign=1 if tile%2==0 else -1
 ua,va=((2,1),(0,2),(0,1))[axis]
 d=[0,0,0];d[axis]=-sign;d=direction(d)
 hits=0
 for y in range(size):
  for x in range(size):
   p=[0.,0.,0.];p[axis]=sign*1.5
   p[ua]=lo[ua]+(hi[ua]-lo[ua])*(x+.5)/size
   p[va]=lo[va]+(hi[va]-lo[va])*(y+.5)/size
   loc,normal,face,dist=tree.ray_cast(blender(p),d,4)
   if face is None: continue
   a,c,e=f[face]; t=uv[face]
   u=barycentric_transform(loc,Vector(v[a]),Vector(v[c]),Vector(v[e]),
      Vector((t[0,0],t[0,1],0)),Vector((t[1,0],t[1,1],0)),Vector((t[2,0],t[2,1],0)))
   out[tile,y,x]=(u.x,u.y);hits+=1
 print('TILE',tile,hits,flush=True)
np.save(output, out)
