"""Run inside Blender 5.3 in background mode. See docs/dm1/modern-creature-rigs.md."""
import argparse
import json
from pathlib import Path
import subprocess
import sys

import bpy
import numpy as np


def require(condition, message):
    if not condition:
        raise ValueError(message)


def positions(mesh):
    obj = mesh.evaluated_get(bpy.context.evaluated_depsgraph_get())
    xyz = np.empty((len(mesh.data.vertices), 3), dtype=np.float32)
    obj.data.vertices.foreach_get("co", xyz.ravel())
    # Blender imports Y-up glTF in Z-up object coordinates.
    return xyz[:, [0, 2, 1]] * [1, 1, -1]


def verify(dump, path):
    native = json.loads(subprocess.check_output([dump, str(int(path.stem))]))
    poses = [np.asarray(p["vertices"])[:, :3] for p in [native]+native["samples"]]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(path))
    arm, = [o for o in bpy.data.objects if o.type == "ARMATURE"]
    mesh, = [o for o in bpy.data.objects if o.type == "MESH" and o.data.shape_keys]
    require(len(arm.data.bones) > 1 and
            any(m.type == "ARMATURE" and m.object == arm for m in mesh.modifiers),
            "No active armature")
    require(len(mesh.data.vertices) == len(poses[0]), "Wrong vertex count")
    require(len(mesh.data.polygons)*3 == len(native["indices"]), "Wrong triangle count")
    shapes = mesh.data.shape_keys
    require(len(shapes.key_blocks) == 7, "Missing residual targets")
    clips = {"Idle": [0, 2, 0, 3, 0], "Walk": [0, 2, 1, 2, 0, 3, 4, 3, 0],
             "Attack": [0, 5, 6, 5, 0]}
    require(set(bpy.data.actions.keys()) == set(clips), "Unexpected actions")
    metrics = []
    for name, keys in clips.items():
        action = bpy.data.actions[name]
        for obj in (arm, shapes):
            data = obj.animation_data
            slot = data.action_slot.identifier
            data.action = action
            data.action_slot = next(s for s in action.slots if s.identifier == slot)
        peak = energy = residual = skin = 0.0
        for frame, key in zip(np.linspace(*action.frame_range, len(keys)), keys):
            bpy.context.scene.frame_set(int(frame), subframe=frame-int(frame))
            full = positions(mesh)
            error = np.max(np.abs(full-poses[key]))
            require(error < 1e-5, f"{path} {name} key {key} error {error}")
            peak = max(peak, error)
            for block in shapes.key_blocks[1:]:
                block.mute = True
            bpy.context.view_layer.update()
            joints = positions(mesh)
            for block in shapes.key_blocks[1:]:
                block.mute = False
            bpy.context.view_layer.update()
            energy += np.sum((poses[key]-poses[0])**2)
            residual += np.sum((poses[key]-joints)**2)
            skin += np.sum((joints-poses[0])**2)
        require(energy > 1e-8 and skin > 1e-8, f"{path} {name} is static")
        metrics.append((np.sqrt(residual/energy), peak))
        print(f"PASS {path.stem} {native['name']} {len(arm.data.bones)} joints {name} "
              f"max error {peak:.3g}, skin-only relative RMS error {np.sqrt(residual/energy):.2%}")

    row = [str(native["type"]), native["name"], str(len(arm.data.bones))]
    row.extend(f"{error:.2%}" for error, _ in metrics)
    row.append(f"{max(peak for _, peak in metrics):.3g}")
    return "| " + " | ".join(row) + " |"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dump", type=Path)
    parser.add_argument("models", nargs="+", type=Path, help="GLBs named by decimal PC34 ID")
    parser.add_argument("--report", type=Path, help="Write a Markdown results table")
    args = parser.parse_args(sys.argv[sys.argv.index("--")+1:])
    rows = ["| ID | Creature | Joints | Idle | Walk | Attack | Peak error |",
            "| ---: | --- | ---: | ---: | ---: | ---: | ---: |"]
    for path in sorted(args.models, key=lambda p: int(p.stem)):
        rows.append(verify(args.dump.resolve(), path.resolve()))
    if args.report:
        args.report.write_text("\n".join(rows)+"\n", encoding="utf-8")


if __name__ == "__main__":
    main()
