"""Bake a Modern canopy transmission initializer from Blender mesh geometry.

Run with Blender's Python. Realize procedural instances before selecting them.
Blender X/Y correspond to engine X/Z and Blender Z to engine height.
"""
import argparse
import math
import sys
from pathlib import Path

GRID = 32


def bake_canopy(objects, origin_x, origin_z, cell_size, samples):
    import bpy
    from mathutils.bvhtree import BVHTree

    if not objects or not all(math.isfinite(v) for v in
                               (origin_x, origin_z, cell_size)) or cell_size <= 0:
        raise ValueError("Provide mesh objects and a finite positive cell size")
    if not 1 <= samples <= 8:
        raise ValueError("Samples per axis must be between 1 and 8")

    depsgraph = bpy.context.evaluated_depsgraph_get()
    vertices, triangles = [], []
    for obj in objects:
        evaluated = obj.evaluated_get(depsgraph)
        mesh = evaluated.to_mesh()
        if mesh is None:
            raise ValueError(f"{obj.name} has no evaluated mesh")
        try:
            mesh.calc_loop_triangles()
            offset = len(vertices)
            vertices.extend(evaluated.matrix_world @ v.co for v in mesh.vertices)
            triangles.extend(tuple(offset + i for i in t.vertices)
                             for t in mesh.loop_triangles)
        finally:
            evaluated.to_mesh_clear()
    if not triangles:
        raise ValueError("The canopy contains no triangles")
    tree = BVHTree.FromPolygons(vertices, triangles, all_triangles=True)
    top = max(v.z for v in vertices) + 1.0
    bottom = min(v.z for v in vertices) - 1.0
    rows = []
    for z in range(GRID):
        row = []
        for x in range(GRID):
            clear = 0
            for sy in range(samples):
                for sx in range(samples):
                    px = origin_x + (x + (sx + 0.5) / samples) * cell_size
                    py = origin_z + (z + (sy + 0.5) / samples) * cell_size
                    hit = tree.ray_cast((px, py, top), (0, 0, -1), top - bottom)[0]
                    clear += hit is None
            row.append(round(255 * clear / (samples * samples)))
        rows.append(row)
    return rows


def format_initializer(rows, origin_x, origin_z, cell_size, height):
    if not math.isfinite(height) or len(rows) != GRID or any(len(r) != GRID for r in rows):
        raise ValueError("Invalid canopy dimensions or height")
    def literal(value):
        return f"{value:.9e}f"
    body = ",\n".join("        {" + ",".join(map(str, row)) + "}" for row in rows)
    return ("/* Generated canopy data. Include after dm1_modern_scene.h. */\n"
            "static const Dm1ModernCanopy modern_canopy = {\n"
            f"    .enabled = 1, .originX = {literal(origin_x)},\n"
            f"    .originZ = {literal(origin_z)}, .cellSize = {literal(cell_size)},\n"
            f"    .height = {literal(height)},\n    .transmission = {{\n"
            + body + "\n    }\n};\n")


def main():
    import bpy
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--object", action="append", required=True,
                        help="Realized canopy mesh object name, repeatable")
    parser.add_argument("--origin-x", type=float, required=True)
    parser.add_argument("--origin-z", type=float, required=True)
    parser.add_argument("--cell-size", type=float, required=True)
    parser.add_argument("--height", type=float, required=True,
                        help="Engine height of the canopy projection plane")
    parser.add_argument("--samples-per-axis", type=int, default=4)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    objects = [bpy.data.objects.get(name) for name in args.object]
    if any(obj is None or obj.type != "MESH" for obj in objects):
        parser.error("Every named object must exist and be a mesh")
    rows = bake_canopy(objects, args.origin_x, args.origin_z,
                       args.cell_size, args.samples_per_axis)
    content = format_initializer(rows, args.origin_x, args.origin_z,
                                 args.cell_size, args.height)
    # Do not overwrite an existing authored file.
    with args.output.open("x", encoding="utf-8") as output:
        output.write(content)


if __name__ == "__main__":
    main()
