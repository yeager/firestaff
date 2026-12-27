"""Create Blender materials from the shared dungeon PBR pack.

Run with Blender's Python, for example
blender --background --python tools/import_shared_dungeon_pbr_blender.py -- --output /path/to/dungeon.blend
"""
import argparse
import json
from pathlib import Path
import sys

import bpy

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets-v2/environment/shared-dungeon-pbr-v1"


def create_material(name, entry):
    material_name = "Dungeon Shared " + name.replace("-", " ").title()
    material = bpy.data.materials.new(material_name)
    material.use_fake_user = True
    material.use_nodes = True
    nodes = material.node_tree.nodes
    links = material.node_tree.links
    nodes.clear()
    shader = nodes.new("ShaderNodeBsdfPrincipled")
    output = nodes.new("ShaderNodeOutputMaterial")
    links.new(shader.outputs["BSDF"], output.inputs["Surface"])
    shader.location = (480, 100)
    output.location = (760, 100)

    def texture(suffix, color_space, location):
        image = bpy.data.images.load(str(PACK / "maps" / f"{name}_{suffix}.png"),
                                     check_existing=True)
        image.colorspace_settings.name = color_space
        node = nodes.new("ShaderNodeTexImage")
        node.image = image
        node.label = suffix
        node.location = location
        node.extension = "REPEAT" if entry["tileable"] else "EXTEND"
        return node

    base = texture("basecolor", "sRGB", (-680, 420))
    orm = texture("orm", "Non-Color", (-680, 110))
    normal = texture("normal_opengl", "Non-Color", (-680, -200))
    height = texture("height16", "Non-Color", (-680, -510))
    channels = nodes.new("ShaderNodeSeparateColor")
    channels.mode = "RGB"
    channels.label = "R: AO, G: roughness, B: metallic"
    channels.location = (-350, 110)
    links.new(base.outputs["Color"], shader.inputs["Base Color"])
    links.new(orm.outputs["Color"], channels.inputs["Color"])
    links.new(channels.outputs["Green"], shader.inputs["Roughness"])
    links.new(channels.outputs["Blue"], shader.inputs["Metallic"])
    # Principled has no ambient-occlusion input. Keep the red channel exposed
    # for export or a renderer-specific ambient-light connection.
    tangent = nodes.new("ShaderNodeNormalMap")
    tangent.location = (-340, -200)
    links.new(normal.outputs["Color"], tangent.inputs["Color"])
    bump = nodes.new("ShaderNodeBump")
    bump.location = (30, -160)
    bump.inputs["Strength"].default_value = 0.18
    bump.inputs["Distance"].default_value = 0.025
    links.new(height.outputs["Color"], bump.inputs["Height"])
    links.new(tangent.outputs["Normal"], bump.inputs["Normal"])
    links.new(bump.outputs["Normal"], shader.inputs["Normal"])
    return material


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, help="Save a .blend file to this path")
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else [])
    manifest = json.loads((PACK / "manifest.json").read_text())
    for name, entry in manifest["materials"].items():
        create_material(name, entry)
    if args.output:
        # Pack images so the saved file remains portable.
        for image in bpy.data.images:
            if image.source == "FILE":
                image.pack()
        bpy.ops.wm.save_as_mainfile(filepath=str(args.output.resolve()))


if __name__ == "__main__":
    main()
