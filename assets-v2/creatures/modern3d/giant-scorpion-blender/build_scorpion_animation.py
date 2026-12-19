"""Add and export a procedural idle/stalk/sting animation for the scorpion."""
from pathlib import Path
import json
import struct
import bpy

OUT = Path(__file__).resolve().parent
source = OUT / "giant-scorpion.blend"
bpy.ops.wm.open_mainfile(filepath=str(source))
scene = bpy.context.scene
scene.frame_start, scene.frame_end = 1, 49
scene.render.resolution_percentage = 60
scene.cycles.samples = 32
for camera in (obj for obj in scene.objects if obj.type == 'CAMERA'):
    camera.data.ortho_scale = 9.5

objects = {obj.name: obj for obj in bpy.data.objects}
required = ["Thorax"] + [f"{side} leg {n}{suffix}" for side in ("Left", "Right") for n in range(1, 5) for suffix in ("", " knee", " ankle")]
required += [f"Tail joint {n}" for n in range(1, 7)] + ["Left pedipalp", "Right pedipalp", "Left wrist", "Right wrist", "Telson"]
missing = [name for name in required if name not in objects]
if missing:
    raise RuntimeError(f"Missing authored articulation pivots: {missing}")

# Rotation tuples are deliberately small: the model's existing pivots define
# segment placement, so animation only articulates plates at those pivots.
pose = {name: (0.0, 0.0, 0.0) for name in required}
for frame in (1, 9, 17, 25, 33, 41, 49):
    pose = {name: (0.0, 0.0, 0.0) for name in required}
    if frame in (9, 17):
        phase = 1 if frame == 9 else -1
        for side, sign in (("Left", -1), ("Right", 1)):
            for n in range(1, 5):
                stride = phase * sign * (1 if n in (1, 3) else -1)
                pose[f"{side} leg {n}"] = (0, .06 * stride, .10 * stride)
                pose[f"{side} leg {n} knee"] = (0, -.10 * stride, 0)
                pose[f"{side} leg {n} ankle"] = (0, .04 * stride, 0)
    if frame in (33, 41):
        # Raise and curl the tail, then drive it forward in an S curve.
        lift = .72 if frame == 33 else 1.0
        amounts = (.11, .13, .15, .16, .14, .10) if frame == 33 else (.21, .27, .33, .38, .43, .46)
        for n, amount in enumerate(amounts, 1):
            pose[f"Tail joint {n}"] = (lift * amount, 0, 0)
        pose["Telson"] = (lift * (-.19 if frame == 33 else -.42), 0, 0)
    if frame == 41:
        pose["Left pedipalp"] = (0, 0, -.16)
        pose["Right pedipalp"] = (0, 0, .16)
        pose["Left wrist"] = (0, .1, -.12)
        pose["Right wrist"] = (0, -.1, .12)
    scene.frame_set(frame)
    for name in required:
        obj = objects[name]
        obj.rotation_mode = 'XYZ'
        obj.rotation_euler = pose[name]
        obj.keyframe_insert(data_path="rotation_euler", frame=frame, group=name)

action = bpy.data.actions.get("Scorpion | Stalk and Sting")
if action:
    action.name = "Scorpion | Stalk and Sting"
if scene.animation_data and scene.animation_data.action:
    scene.animation_data.action.name = "Scorpion | Stalk and Sting"
scene.frame_set(33)
scene.render.filepath = str(OUT / "giant-scorpion-stalk.png")
bpy.ops.render.render(write_still=True)
scene.camera = objects["Three-quarter study"]
scene.frame_set(41)
scene.render.filepath = str(OUT / "giant-scorpion-strike.png")
bpy.ops.render.render(write_still=True)
scene.frame_set(1)
bpy.ops.wm.save_as_mainfile(filepath=str(OUT / "giant-scorpion-animated.blend"), compress=True)

# Export only creature collection; studio stays in the editable Blender file.
bpy.ops.object.select_all(action='DESELECT')
root = bpy.data.collections.get("Giant Scorpion | articulated study")
for obj in root.all_objects:
    obj.select_set(True)
bpy.context.view_layer.objects.active = objects["Thorax"]
bpy.ops.export_scene.gltf(filepath=str(OUT / "giant-scorpion-animated.glb"),
                          export_format='GLB', use_selection=True,
                          export_animations=True, export_materials='EXPORT')

# Blender exports one action per animated object. Combine their channels into
# one synchronized glTF clip so a runtime can play the whole creature at once.
glb_path = OUT / "giant-scorpion-animated.glb"
blob = glb_path.read_bytes()
magic, version, _ = struct.unpack_from("<III", blob, 0)
if magic != 0x46546C67 or version != 2:
    raise RuntimeError("Unexpected GLB header")
chunks, offset = [], 12
while offset < len(blob):
    size, kind = struct.unpack_from("<II", blob, offset)
    chunks.append((kind, blob[offset + 8:offset + 8 + size]))
    offset += 8 + size
json_chunk = next(data for kind, data in chunks if kind == 0x4E4F534A)
document = json.loads(json_chunk)
animations = document.get("animations", [])
if animations:
    merged = {"name": "Scorpion | Stalk and Sting", "samplers": [], "channels": []}
    for animation in animations:
        sampler_offset = len(merged["samplers"])
        merged["samplers"].extend(animation.get("samplers", []))
        for channel in animation.get("channels", []):
            channel = dict(channel)
            channel["sampler"] += sampler_offset
            merged["channels"].append(channel)
    document["animations"] = [merged]
    encoded = json.dumps(document, separators=(",", ":")).encode("utf-8")
    encoded += b" " * ((-len(encoded)) % 4)
    rebuilt = bytearray(struct.pack("<III", magic, version, 0))
    for kind, data in chunks:
        if kind == 0x4E4F534A:
            data = encoded
        rebuilt.extend(struct.pack("<II", len(data), kind))
        rebuilt.extend(data)
    struct.pack_into("<I", rebuilt, 8, len(rebuilt))
    glb_path.write_bytes(rebuilt)
