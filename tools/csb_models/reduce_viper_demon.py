"""Blender stage of import_tripo_viper.py. Fuse the Bob rattle to the coil."""
import sys

import bpy
import numpy as np


def main(source, target):
    data = np.load(source)
    points = data["points"].astype(np.float32)
    faces = data["faces"].astype(np.int32)
    faces = faces[~np.any(faces == np.roll(faces, 1, 1), axis=1)]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    mesh = bpy.data.meshes.new("Viper Demon")
    mesh.vertices.add(len(points))
    mesh.vertices.foreach_set("co", points.ravel())
    mesh.loops.add(len(faces)*3)
    mesh.loops.foreach_set("vertex_index", faces.ravel())
    mesh.polygons.add(len(faces))
    mesh.polygons.foreach_set("loop_start", np.arange(0, len(faces)*3, 3, dtype=np.int32))
    mesh.update(calc_edges=True)
    if mesh.validate():
        raise ValueError("Invalid input to remesh")
    obj = bpy.data.objects.new("Viper Demon", mesh)
    bpy.context.scene.collection.objects.link(obj)
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    # A voxel spans 0.61 of a G657 row. Keep the spaces between the
    # arms and the coil open, with enough samples to resolve the spikes.
    mesh.remesh_voxel_size = 0.007
    mesh.use_remesh_preserve_volume = True
    bpy.ops.object.voxel_remesh()
    obj.data.calc_loop_triangles()
    modifier = obj.modifiers.new("CSB", "DECIMATE")
    modifier.ratio = 7939.5 / len(obj.data.loop_triangles)
    modifier.use_collapse_triangulate = True
    bpy.ops.object.modifier_apply(modifier=modifier.name)
    mesh = obj.data
    mesh.calc_loop_triangles()
    points = np.empty((len(mesh.vertices), 3), np.float32)
    faces = np.empty((len(mesh.loop_triangles), 3), np.int32)
    mesh.vertices.foreach_get("co", points.ravel())
    mesh.loop_triangles.foreach_get("vertices", faces.ravel())
    np.savez(target, points=points, faces=faces)


if __name__ == "__main__":
    main(*sys.argv[-2:])
