"""Fit a sculpted creature, thin its mesh and keep its own maps. Needs bpy 5, numpy and Pillow.

prepare_dm1_creature.py SOURCE_GLB OUT_DIR --turn DEGREES [--triangles N] [--size N] [--half -1|1]

The sculpt keeps its UV layout, so colour, normal, roughness and metal maps carry over
untouched. Only ambient occlusion is baked. Run export_dm1_creature.py on OUT_DIR afterwards."""

import argparse
import hashlib
import json
import struct
from io import BytesIO
from math import radians
from pathlib import Path

import bpy
import bmesh
import numpy as np
from mathutils import Matrix
from PIL import Image

parser = argparse.ArgumentParser()
parser.add_argument("source", type=Path)
parser.add_argument("out", type=Path)
parser.add_argument(
    "--turn", type=float, default=0, help="degrees about the vertical that make it face the viewer"
)
parser.add_argument("--triangles", type=int, default=20000)
parser.add_argument("--size", type=int, default=2048)
parser.add_argument(
    "--half", type=int, choices=(-1, 1), default=0,
    help="keep one of two figures that stand side by side: the one on this side of the middle",
)
options = parser.parse_args()
options.out.mkdir(parents=True, exist_ok=True)


def glb_images(path):
    """The images behind the first material of a binary glTF."""
    data = path.read_bytes()
    length = struct.unpack("<I", data[12:16])[0]
    scene, blob = json.loads(data[20 : 20 + length]), data[28 + length :]

    def image(slot):
        if slot is None:
            return None
        view = scene["bufferViews"][scene["images"][scene["textures"][slot["index"]]["source"]]["bufferView"]]
        start = view.get("byteOffset", 0)
        return Image.open(BytesIO(blob[start : start + view["byteLength"]])).convert("RGB")

    material = scene["materials"][0]
    pbr = material["pbrMetallicRoughness"]
    return dict(
        colour=image(pbr.get("baseColorTexture")),
        surface=image(pbr.get("metallicRoughnessTexture")),
        normal=image(material.get("normalTexture")),
    )


bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(options.source))
scene = bpy.context.scene
parts = [o for o in bpy.data.objects if o.type == "MESH"]
for o in parts:
    o.data.transform(o.matrix_world)
    o.parent = None
    o.matrix_world = Matrix()
    o.select_set(True)
bpy.context.view_layer.objects.active = body = parts[0]
if len(parts) > 1:
    bpy.ops.object.join()
mesh = body.data
points = np.empty(len(mesh.vertices) * 3)
mesh.vertices.foreach_get("co", points)
turn = Matrix.Rotation(radians(options.turn), 4, "Z")
q = points.reshape(-1, 3) @ np.array(turn.to_3x3()).T
if options.half:
    middle = (q[:, 0].min() + q[:, 0].max()) / 2
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bm.verts.ensure_lookup_table()
    other = [bm.verts[i] for i in np.flatnonzero((q[:, 0] - middle) * options.half < 0)]
    bmesh.ops.delete(bm, geom=other, context="VERTS")
    bm.to_mesh(mesh)
    bm.free()
    points = np.empty(len(mesh.vertices) * 3)
    mesh.vertices.foreach_get("co", points)
    q = points.reshape(-1, 3) @ np.array(turn.to_3x3()).T
scale = 1.8 / np.ptp(q[:, 2])
middle = (q.min(0) + q.max(0)) / 2
mesh.transform(
    Matrix.Diagonal((scale, scale, scale, 1))
    @ Matrix.Translation((-middle[0], -middle[1], -q[:, 2].min()))
    @ turn
)
bm = bmesh.new()
bm.from_mesh(mesh)
bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
bm.to_mesh(mesh)
bm.free()
before = len(mesh.polygons)
if before > options.triangles:
    thin = body.modifiers.new("thin", "DECIMATE")
    thin.ratio = options.triangles / before
    bpy.ops.object.modifier_apply(modifier="thin")
even = body.modifiers.new("even", "TRIANGULATE")
bpy.ops.object.modifier_apply(modifier="even")
for p in mesh.polygons:
    p.use_smooth = True
v = np.empty(len(mesh.vertices) * 3)
mesh.vertices.foreach_get("co", v)
v = v.reshape(-1, 3)
corner = np.empty(len(mesh.loops), int)
mesh.loops.foreach_get("vertex_index", corner)
uv = np.empty(len(mesh.loops) * 2)
mesh.uv_layers.active.data.foreach_get("uv", uv)
uv = uv.reshape(-1, 2)
uv[:, 1] = 1 - uv[:, 1]
print(f"{before} to {len(mesh.polygons)} triangles, {len(v)} vertices")
np.savez(
    options.out / "body.npz",
    p=np.stack([v[:, 0], v[:, 2], -v[:, 1]], 1),
    f=corner.reshape(-1, 3),
    uv=uv,
    sha256=hashlib.sha256(options.source.read_bytes()).hexdigest(),
)
size = options.size
for name, image in glb_images(options.source).items():
    if image is None:
        image = Image.new(
            "RGB", (8, 8), dict(surface=(255, 200, 0), normal=(128, 128, 255)).get(name, (128,) * 3)
        )
    print(name, image.size)
    image.resize((size, size), Image.LANCZOS).save(options.out / f"{name}.png")
bake = bpy.data.materials.new("bake")
bake.use_nodes = True
mesh.materials.clear()
mesh.materials.append(bake)
scene.render.engine = "CYCLES"
scene.cycles.samples = 48
scene.render.threads_mode = "FIXED"
scene.render.threads = 3
scene.world = bpy.data.worlds.new("world")
scene.world.light_settings.distance = 0.35
image = bpy.data.images.new("AO", size // 2, size // 2, alpha=False)
image.colorspace_settings.name = "Non-Color"
node = bake.node_tree.nodes.new("ShaderNodeTexImage")
node.image = image
bake.node_tree.nodes.active = node
bpy.ops.object.bake(type="AO", margin=8)
image.filepath_raw = str(options.out / "ao.png")
image.file_format = "PNG"
image.save()
