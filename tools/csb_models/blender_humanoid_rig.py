"""Edit exported Bob humanoid rigs in Blender.

blender -b -P blender_humanoid_rig.py -- import data.json scene.blend
blender -b scene.blend -P blender_humanoid_rig.py -- export data.json edits.json
"""
import json
import math
import sys

import bpy
from mathutils import Matrix, Vector


def to_blender(p):
    # Runtime is Y-up; Blender is Z-up.
    return (p[0], -p[2], p[1])


def from_blender(p):
    return [p[0], p[2], -p[1]]


def import_scene(data, output):
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)
    bones = data["bones"]
    for name, pose in data["poses"].items():
        collection = bpy.data.collections.new(name)
        bpy.context.scene.collection.children.link(collection)
        arm = bpy.data.armatures.new(name + "_skeleton")
        rig = bpy.data.objects.new(name + "_rig", arm)
        collection.objects.link(rig)
        bpy.context.view_layer.objects.active = rig
        rig.select_set(True)
        bpy.ops.object.mode_set(mode="EDIT")
        for i, (bone_name, parent, _) in enumerate(bones):
            bone = arm.edit_bones.new(bone_name)
            bone.head = to_blender(pose["pivots"][i])
            child = next((j for j, b in enumerate(bones) if b[1] == i), None)
            tail = (Vector(to_blender(pose["pivots"][child])) if child is not None
                    else bone.head + Vector((0, -0.035, 0.035)))
            if (tail - bone.head).length < 0.0001:
                tail = bone.head + Vector((0, 0, 0.035))
            bone.tail = tail
            if parent >= 0:
                bone.parent = arm.edit_bones[bones[parent][0]]
        bpy.ops.object.mode_set(mode="OBJECT")
        mesh = bpy.data.meshes.new(name + "_bind")
        # Bob faces may repeat the last corner for triangles.
        faces = [list(dict.fromkeys(f)) for f in pose["faces"]]
        mesh.from_pydata([to_blender(p) for p in pose["bind"]], [], faces)
        mesh.update()
        obj = bpy.data.objects.new(name + "_mesh", mesh)
        collection.objects.link(obj)
        obj["csb_pose"] = name
        obj["csb_mesh_sha256"] = pose["mesh_sha256"]
        groups = [obj.vertex_groups.new(name=b[0]) for b in bones]
        for vertex, weights in enumerate(pose["weights"]):
            for bone, weight in weights:
                groups[bone].add([vertex], weight, "REPLACE")
        mod = obj.modifiers.new("CSB humanoid rig", "ARMATURE")
        mod.object = rig
        rig["csb_pose"] = name
        # Keep each pose independently editable at the same origin.
        collection.hide_viewport = name != "mummy"
        collection.hide_render = name != "mummy"
        rig.select_set(False)
    bpy.ops.wm.save_as_mainfile(filepath=output)


def export_scene(data, output):
    bones = data["bones"]
    names = {b[0]: i for i, b in enumerate(bones)}
    meshes, rigs = {}, {}
    for obj in bpy.data.objects:
        if "csb_pose" not in obj:
            continue
        name = obj["csb_pose"]
        if obj.type == "MESH":
            if name in meshes:
                raise ValueError("Duplicate mesh " + name)
            meshes[name] = obj
        elif obj.type == "ARMATURE":
            if name in rigs:
                raise ValueError("Duplicate rig " + name)
            rigs[name] = obj
    if set(meshes) != set(data["poses"]) or set(rigs) != set(data["poses"]):
        raise ValueError("Missing or unexpected CSB poses")
    result = {"version": 1, "poses": {}}
    for name, baseline in data["poses"].items():
        obj, rig = meshes[name], rigs[name]
        for item in (obj, rig):
            if any(abs(item.matrix_world[r][c] - Matrix.Identity(4)[r][c]) > 1e-6
                   for r in range(4) for c in range(4)):
                raise ValueError("Object transforms must remain identity " + name)
        if obj.get("csb_mesh_sha256") != baseline["mesh_sha256"]:
            raise ValueError("Stale mesh identity " + name)
        if len(obj.data.vertices) != len(baseline["bind"]):
            raise ValueError("Changed vertex count " + name)
        for v, p in zip(obj.data.vertices, baseline["bind"]):
            if (v.co - Vector(to_blender(p))).length > 1e-6:
                raise ValueError("Geometry edits are not supported " + name)
        faces = [list(poly.vertices) for poly in obj.data.polygons]
        expected = [list(dict.fromkeys(f)) for f in baseline["faces"]]
        if faces != expected:
            raise ValueError("Changed face order or topology " + name)
        pivots = []
        for i, (bone_name, parent, _) in enumerate(bones):
            bone = rig.data.bones[bone_name]
            actual_parent = bone.parent.name if bone.parent else None
            expected_parent = bones[parent][0] if parent >= 0 else None
            if actual_parent != expected_parent:
                raise ValueError("Changed bone hierarchy " + name)
            pivots.append(from_blender(bone.head_local))
        weights = []
        for vertex in obj.data.vertices:
            influences = []
            for group in vertex.groups:
                group_name = obj.vertex_groups[group.group].name
                if group_name not in names or not math.isfinite(group.weight):
                    raise ValueError("Unexpected vertex group " + name)
                if group.weight > 0:
                    influences.append([names[group_name], group.weight])
            if not influences or len(influences) > 4:
                raise ValueError("Each vertex needs one to four influences " + name)
            weights.append(influences)
        result["poses"][name] = {
            "mesh_sha256": baseline["mesh_sha256"], "pivots": pivots, "weights": weights}
    with open(output, "w") as f:
        json.dump(result, f, separators=(",", ":"), allow_nan=False)
        f.write("\n")


if __name__ == "__main__":
    action, source, output = sys.argv[sys.argv.index("--") + 1:]
    with open(source) as f:
        data = json.load(f)
    if action == "import":
        import_scene(data, output)
    elif action == "export":
        export_scene(data, output)
    else:
        raise ValueError("Expected import or export")
