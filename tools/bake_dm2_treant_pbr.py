"""Bake the Treant's procedural bark to portable glTF PBR textures in Blender."""

import argparse
from pathlib import Path
import sys

import bpy


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--size", type=int, choices=(128, 2048), default=2048,
                        help="Use 128 for a quick smoke test")
    arguments = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    args = parser.parse_args(arguments)
    if not args.input.is_file() or args.output.exists() or not args.output.parent.is_dir():
        parser.error("Input must exist and output must be a new file in an existing directory")

    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)
    bpy.ops.import_scene.gltf(filepath=str(args.input))
    meshes = [obj for obj in bpy.context.scene.objects if obj.type == "MESH"]
    if len(meshes) != 1 or not meshes[0].data.materials:
        raise ValueError("Expected one textured mesh")
    obj = meshes[0]
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj

    material = obj.data.materials[0]
    material.use_nodes = True
    nodes = material.node_tree.nodes
    links = material.node_tree.links
    bsdf = next(node for node in nodes if node.type == "BSDF_PRINCIPLED")
    output = next(node for node in nodes if node.type == "OUTPUT_MATERIAL")
    source_color = bsdf.inputs["Base Color"].links[0].from_socket

    coord = nodes.new("ShaderNodeTexCoord")
    mapping = nodes.new("ShaderNodeVectorMath")
    mapping.operation = "MULTIPLY"
    links.new(coord.outputs["Generated"], mapping.inputs[0])
    mapping.inputs[1].default_value = (12, 12, 2.4)
    noise = nodes.new("ShaderNodeTexNoise")
    links.new(mapping.outputs[0], noise.inputs["Vector"])
    noise.inputs["Scale"].default_value = 5
    noise.inputs["Detail"].default_value = 4
    noise.inputs["Roughness"].default_value = 0.72

    ramp = nodes.new("ShaderNodeValToRGB")
    links.new(noise.outputs["Fac"], ramp.inputs[0])
    colors = ramp.color_ramp.elements
    colors[0].position, colors[0].color = 0.23, (0.028, 0.018, 0.012, 1)
    colors[1].position, colors[1].color = 0.78, (0.26, 0.17, 0.085, 1)
    colors.new(0.50).color = (0.095, 0.060, 0.032, 1)
    mix = nodes.new("ShaderNodeMixRGB")
    mix.inputs[0].default_value = 0.25
    links.new(ramp.outputs["Color"], mix.inputs[1])
    links.new(source_color, mix.inputs[2])

    fine = nodes.new("ShaderNodeTexNoise")
    links.new(coord.outputs["Generated"], fine.inputs["Vector"])
    fine.inputs["Scale"].default_value = 180
    fine.inputs["Detail"].default_value = 2
    height = nodes.new("ShaderNodeMixRGB")
    height.blend_type = "MULTIPLY"
    height.inputs[0].default_value = 0.25
    links.new(noise.outputs["Fac"], height.inputs[1])
    links.new(fine.outputs["Fac"], height.inputs[2])
    bump = nodes.new("ShaderNodeBump")
    bump.inputs["Strength"].default_value = 0.32
    bump.inputs["Distance"].default_value = 0.009
    links.new(height.outputs[0], bump.inputs["Height"])

    emission = nodes.new("ShaderNodeEmission")
    links.new(mix.outputs[0], emission.inputs["Color"])
    links.new(emission.outputs[0], output.inputs["Surface"])
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 8
    scene.render.threads_mode = "FIXED"
    scene.render.threads = 2
    scene.render.bake.margin = 8

    def bake_target(name, noncolor=False):
        image = bpy.data.images.new(name, width=args.size, height=args.size, alpha=False)
        if noncolor:
            image.colorspace_settings.name = "Non-Color"
        texture = nodes.new("ShaderNodeTexImage")
        texture.image = image
        for node in nodes:
            node.select = False
        texture.select = True
        nodes.active = texture
        return image

    color = bake_target("Treant bark color")
    bpy.ops.object.bake(type="EMIT")
    normal = bake_target("Treant bark normal", noncolor=True)
    links.new(bump.outputs["Normal"], bsdf.inputs["Normal"])
    links.new(mix.outputs[0], bsdf.inputs["Base Color"])
    links.new(bsdf.outputs[0], output.inputs["Surface"])
    bpy.ops.object.bake(type="NORMAL", normal_space="TANGENT")

    nodes.clear()
    output = nodes.new("ShaderNodeOutputMaterial")
    bsdf = nodes.new("ShaderNodeBsdfPrincipled")
    color_texture = nodes.new("ShaderNodeTexImage")
    color_texture.image = color
    links.new(color_texture.outputs["Color"], bsdf.inputs["Base Color"])
    normal_texture = nodes.new("ShaderNodeTexImage")
    normal_texture.image = normal
    normal_map = nodes.new("ShaderNodeNormalMap")
    links.new(normal_texture.outputs["Color"], normal_map.inputs["Color"])
    links.new(normal_map.outputs["Normal"], bsdf.inputs["Normal"])
    bsdf.inputs["Roughness"].default_value = 0.78
    bsdf.inputs["Metallic"].default_value = 0
    links.new(bsdf.outputs[0], output.inputs["Surface"])
    color.pack()
    normal.pack()
    bpy.ops.export_scene.gltf(filepath=str(args.output), export_format="GLB",
                              export_image_format="AUTO")


if __name__ == "__main__":
    main()
