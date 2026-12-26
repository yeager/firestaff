"""Convert the owned Tripo skeleton GLB to the bounded CSB runtime mesh table.

Run in Blender with -b -t 1 --factory-startup --python this_file -- input.glb output.inc.
The input is a locally downloaded Tripo export. No network access is performed.
"""
import hashlib
import os
import pathlib
import sys

import bpy
import numpy as np

# Install fast-simplification in Blender's Python environment, or set
# CSB_PYTHON_PACKAGES to a directory containing a compatible installation.
if os.environ.get("CSB_PYTHON_PACKAGES"):
    sys.path.insert(0, os.environ["CSB_PYTHON_PACKAGES"])
import fast_simplification



def raise_sword(vertices, triangles):
    """Raise the separate blade below the grip using source mesh connectivity."""
    bottom = vertices[:, 2].min()
    scale = 0.90 / (vertices[:, 2].max() - bottom)
    p = np.stack((vertices[:, 1], vertices[:, 2] - bottom,
                  vertices[:, 0]), axis=1) * scale
    # The generated sword and leg overlap in the front projection. Select
    # only the connected blade below the grip in the original mesh.
    mask = (p[:, 0] < -0.15) & (p[:, 1] < 0.43) & (p[:, 2] > -0.04)
    parent = np.arange(len(vertices), dtype=np.int32)

    def root(i):
        while parent[i] != i:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i

    for a, b in ((0, 1), (1, 2), (2, 0)):
        edges = triangles[mask[triangles[:, a]] & mask[triangles[:, b]]]
        for u, v in edges[:, [a, b]]:
            u, v = root(u), root(v)
            parent[v] = u
    candidates = np.flatnonzero(mask)
    seed = candidates[np.argmax(p[candidates, 2])]
    blade = root(seed)
    selected = np.array([i for i in candidates if root(i) == blade])
    if not 20000 < len(selected) < len(vertices) // 4:
        raise ValueError("Could not isolate the generated sword blade")
    x, y = p[selected, 0], p[selected, 1]
    weight = np.clip((0.43 - y) / 0.06, 0, 1)
    angle = np.deg2rad(-165) * weight
    dx, dy = x + 0.245, y - 0.43
    raised_x = -0.245 + np.cos(angle)*dx - np.sin(angle)*dy
    raised_y = 0.43 + np.sin(angle)*dx + np.cos(angle)*dy
    vertices[selected, 1] = raised_x / scale
    vertices[selected, 2] = raised_y / scale + bottom

def main():
    source, output = map(pathlib.Path, sys.argv[sys.argv.index("--") + 1:])
    digest = hashlib.sha256(source.read_bytes()).hexdigest()
    if digest != "a6ee118e2076c8bfd023e619711931d988260a54d66983d406e9db7f610a75d4":
        raise ValueError("This pose conversion requires the documented Tripo GLB")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(source.resolve()))
    objects = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    if len(objects) != 1:
        raise ValueError("Expected one Tripo mesh")
    obj = objects[0]
    mesh = obj.data
    mesh.calc_loop_triangles()
    vertices = np.empty(len(mesh.vertices) * 3, dtype=np.float32)
    mesh.vertices.foreach_get("co", vertices)
    vertices = vertices.reshape(-1, 3)
    transform = np.array(obj.matrix_world, dtype=np.float32)
    vertices = vertices @ transform[:3, :3].T + transform[:3, 3]
    triangles = np.empty(len(mesh.loop_triangles) * 3, dtype=np.int32)
    mesh.loop_triangles.foreach_get("vertices", triangles)
    triangles = triangles.reshape(-1, 3)
    raise_sword(vertices, triangles)
    # Simplify bounded horizontal sections independently. Keeping the source
    # topology avoids welding adjacent ribs or sword edges into one surface.
    levels = np.linspace(vertices[:, 2].min(), vertices[:, 2].max(), 9)
    centers = vertices[triangles, 2].mean(axis=1)
    bands = np.clip(np.searchsorted(levels, centers, side="right") - 1, 0, 7)
    all_points, all_faces = [], []
    offset = 0
    for band in range(8):
        section = triangles[bands == band]
        if not len(section):
            continue
        indices, inverse = np.unique(section, return_inverse=True)
        local_points = vertices[indices]
        local_faces = inverse.reshape(-1, 3).astype(np.int32)
        target = max(30, round(8000 * len(section) / len(triangles)))
        for _ in range(8):
            if len(local_faces) <= target + 2:
                break
            previous_count = len(local_faces)
            local_points, local_faces = fast_simplification.simplify(
                local_points, local_faces, target_count=target, agg=7)
            if len(local_faces) >= previous_count:
                break
        all_points.append(local_points)
        all_faces.append(local_faces + offset)
        offset += len(local_points)
    vertices = np.concatenate(all_points)
    faces = [tuple(map(int, t)) for t in np.concatenate(all_faces)]
    print("Simplified counts", len(vertices), len(faces), flush=True)
    if not 1 <= len(faces) <= 8100 or len(vertices) > 65535:
        raise ValueError("Reduced mesh exceeds runtime budget")
    # Tripo's generated character faces +X. Rotate to the CSB forward axis
    # and convert Blender Z-up to the runtime's Y-up coordinates.
    height = vertices[:, 2].max() - vertices[:, 2].min()
    if height <= 0:
        raise ValueError("Invalid source height")
    scale = 0.90 / height
    points = np.stack((vertices[:, 1], vertices[:, 2] - vertices[:, 2].min(),
                       vertices[:, 0]), axis=1) * scale
    # Discard collapsed faces before writing float coordinates to C.
    faces = [(a, b, c) for a, b, c in faces if np.linalg.norm(
        np.cross(points[b] - points[a], points[c] - points[a])) > 1e-7]
    colors = ("#d5d0bf", "#40372d", "#8b4828", "#777c80")
    lines = ["/* Generated by import_tripo_skeleton.py from Tripo GLB.",
             f" * Source SHA-256 {digest}. */",
             "static const CSB_TripoVertex tripo_skeleton_vertices[] = {"]
    for point in points:
        lines.append("    {" + ", ".join(f"{v:.8f}f" for v in point) + "},")
    lines.append("};")
    lines.append("static const CSB_TripoTriangle tripo_skeleton_faces[] = {")

    def face_color(face):
        x, y, z = np.mean(points[list(face)], axis=0)
        # Darken the recessed front eye sockets in the F31 skull.
        eye = min(((x - center) / 0.014) ** 2 + ((y - 0.851) / 0.011) ** 2
                  for center in (-0.089, -0.045))
        if eye < 1 and z > -0.035:
            return 1
        shield_radius = ((x - 0.185) / 0.115) ** 2 + ((y - 0.44) / 0.20) ** 2
        if shield_radius < 1.15 and z > -0.065:
            return 2 if shield_radius < 0.76 else 3
        if x < -0.29 or (x < -0.13 and y < 0.49 and z > -0.02):
            return 3
        if y < 0.04 or (0.66 < y < 0.73 and z < -0.07):
            return 1
        return 0

    for a, b, c in faces:
        lines.append(f"    {{{{{a}, {b}, {c}}}, {face_color((a, b, c))}}},")
    lines.append("};")
    lines.append("static const unsigned char tripo_skeleton_colors[][3] = {")
    for color in colors:
        lines.append("    {" + ", ".join(str(int(color[i:i+2], 16))
                                         for i in (1, 3, 5)) + "},")
    lines.append("};")
    output.write_text("\n".join(lines) + "\n")
    print("CSB skeleton", len(vertices), "vertices", len(faces), "triangles")


if __name__ == "__main__":
    main()
