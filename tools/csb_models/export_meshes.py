#!/usr/bin/env python3
"""Export the authored Bob models to the compact CSB runtime mesh table.

Run with a directory outside the repository for intermediate OBJ files.
"""
import argparse
import math
import pathlib
import subprocess

# F31E/J G647, G648 and G650 all span 83 source rows.
ZYTAZ = (83 * 0.9 / 82, {
    "shroud": "#121016", "iris": "#994623", "rim": "#ff3030", "pupil": "#0b0809"})

MODELS = {
    "ruster": (0.538, {
        "shell": "#a46a37", "legs": "#68401f", "feelers": "#83a049", "scutes": "#788793"}),
    "materializer": ZYTAZ,
    "materializer_attack": ZYTAZ,
    "lord_order": (1.02, {
        "robe": "#c7c4b8", "face": "#8f603c", "trim": "#c09a45", "eyes": "#35291d"}),
    "mummy": (0.90, {
        "cloth": "#a6a29a", "wraps": "#d0ccc1", "eyes": "#302824"}),
    "mummy_walk": (0.90, {
        "cloth": "#a6a29a", "wraps": "#d0ccc1", "eyes": "#302824"}),
    "mummy_rear": (0.90, {
        "cloth": "#a6a29a", "wraps": "#d0ccc1", "eyes": "#302824"}),
    "mummy_attack": (0.90, {
        "cloth": "#a6a29a", "wraps": "#d0ccc1", "eyes": "#302824"}),
    "animated_armour": (0.90, {
        "steel": "#77777b", "edges": "#a6a4a0", "weapons": "#c6c5c2",
        "visor": "#29272a"}),
    "animated_armour_walk": (0.90, {
        "steel": "#77777b", "edges": "#a6a4a0", "weapons": "#c6c5c2",
        "visor": "#29272a"}),
    "animated_armour_attack": (0.90, {
        "steel": "#77777b", "edges": "#a6a4a0", "weapons": "#c6c5c2",
        "visor": "#29272a"}),
}


def export_model(name, height, colors, directory, bob, *, max_faces=1024):
    source_name, options = name, []
    for pose in ("attack", "walk", "rear"):
        if name.endswith("_" + pose):
            source_name = name.removesuffix("_" + pose)
            options = ["--set", pose + "=1"]
            break
    source = pathlib.Path(__file__).parent / (source_name + ".pipe")
    obj = directory / (name + ".obj")
    subprocess.run([bob, "eval", "-q", "--scene", *options, "--out",
                    str(obj), str(source)], check=True)
    vertices, faces = [], []
    part = None
    for line in obj.read_text().splitlines():
        fields = line.split()
        if not fields:
            continue
        if fields[0] == "v":
            vertices.append(tuple(map(float, fields[1:4])))
        elif fields[0] == "o":
            part = fields[1]
            if part not in colors:
                raise ValueError(f"Unknown Bob part {part}")
        elif fields[0] == "f":
            if part is None:
                raise ValueError("Face without a part")
            indices = list(dict.fromkeys(int(f.split("/")[0]) - 1
                                         for f in fields[1:]))
            if len(indices) < 3 or min(indices) < 0:
                raise ValueError("Invalid face")
            # Pair fan triangles into quads. The final triangle repeats its
            # last vertex, matching the runtime's two-triangle packet.
            for i in range(1, len(indices) - 1, 2):
                faces.append((indices[0], indices[i], indices[i + 1],
                              indices[min(i + 2, len(indices) - 1)], part))
    if len(vertices) > 65535 or len(faces) > max_faces:
        raise ValueError("Model exceeds the runtime mesh budget")
    # The raised blades must not shrink the body in the attack pose.
    reference_height = 1.80 if source_name == "animated_armour" else max(v[2] for v in vertices)
    scale = height / reference_height
    points = [(x * scale, z * scale, -y * scale) for x, y, z in vertices]
    return points, faces


def fitted_actor_mesh(pose, parts, width, height, depth, work_dir, bob, *, floor=0):
    """Fit an F31 pose above any transparent bottom rows before computing smooth normals."""
    points, faces = export_model(pose, 1, parts, work_dir, bob,
                                 max_faces=4050)
    axes = list(zip(*points))
    spans = (width, height, depth)
    origin = (-width / 2, floor, -depth / 2)
    lo = [min(axis) for axis in axes]
    scales = [span / (max(axis) - low)
              for axis, low, span in zip(axes, lo, spans)]
    points = [tuple(((v - lo[k]) * scales[k] + origin[k]) * 0.9 / 82
                    for k, v in enumerate(point)) for point in points]
    return actor_mesh_lines(pose, points, faces, parts)


def actor_mesh_lines(prefix, points, faces, parts):
    """Emit indexed triangles and smooth normals in the CSB shared actor layout."""
    normals = [[0.0] * 3 for _ in points]
    triangles = []
    for a, b, c, d, part in faces:
        for i, j, k in [(a, b, c), (a, c, d)]:
            if j == k:
                continue
            u = [x - y for x, y in zip(points[j], points[i])]
            v = [x - y for x, y in zip(points[k], points[i])]
            normal = [u[t-2]*v[t-1] - u[t-1]*v[t-2] for t in range(3)]
            if math.hypot(*normal) < 1e-10:
                raise ValueError("Degenerate triangle")
            for index in (i, j, k):
                for t in range(3):
                    normals[index][t] += normal[t]
            triangles.append((i, j, k, parts[part]))
    lines = [f"static const float {prefix}_points[][6] = {{"]
    for point, normal in zip(points, normals):
        length = math.hypot(*normal)
        if not length or not all(map(math.isfinite, (*point, length))):
            raise ValueError("Invalid vertex")
        values = (*point, *(v / length for v in normal))
        lines.append("    {" + ",".join(f"{v:.8f}f" for v in values) + "},")
    lines += ["};", f"static const unsigned short {prefix}_faces[][4] = {{"]
    lines += ["    {%d,%d,%d,%d}," % face for face in triangles]
    lines += ["};"]
    print(f"{prefix}: {len(points)} vertices, {len(triangles)} triangles")
    return lines


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--work-dir", required=True, type=pathlib.Path)
    parser.add_argument("--output", required=True, type=pathlib.Path)
    parser.add_argument("--bob", default="bob")
    args = parser.parse_args()
    args.work_dir.mkdir(parents=True, exist_ok=True)
    lines = ["/* Generated by tools/csb_models/export_meshes.py. */"]
    for name, (height, colors) in MODELS.items():
        points, faces = export_model(name, height, colors, args.work_dir, args.bob)
        parts = list(colors)
        lines.append(f"static const CSB_BobVertex bob_{name}_vertices[] = {{")
        for point in points:
            lines.append("    {" + ", ".join(f"{v:.8f}f" for v in point) + "},")
        lines.append("};")
        lines.append(f"static const CSB_BobFace bob_{name}_faces[] = {{")
        for a, b, c, d, part in faces:
            lines.append(f"    {{{{{a}, {b}, {c}, {d}}}, {parts.index(part)}}},")
        lines.append("};")
        lines.append(f"static const unsigned char bob_{name}_colors[][3] = {{")
        for color in colors.values():
            lines.append("    {" + ", ".join(str(int(color[i:i+2], 16))
                                             for i in (1, 3, 5)) + "},")
        lines.append("};")
    args.output.write_text("\n".join(lines) + "\n")


if __name__ == "__main__":
    main()
