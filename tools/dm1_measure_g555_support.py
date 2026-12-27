#!/usr/bin/env python3
"""Measure a proposed PC34 G555 pose without changing the model or renderer."""
from math import cos, dist, radians, sin, tan
from pathlib import Path
import re

MESH = Path(__file__).resolve().parents[1] / "src/csb_gpu/csb_v22_plate_greaves_mesh.inc"
# Left, top, width, height from the C2500 Hall diagnostic, before clipping.
POSES = {
    "D0C": (36, 139, 64, 25),
    "D1C near": (125, 125, 54, 21),
    "D1L near": (-20, 124, 54, 21),
    "D1C far": (63, 115, 42, 16),
    "D1R far": (180, 115, 42, 16),
    "D2C far": (81, 100, 28, 11),
}


def plate(points, faces, side, degrees):
    """Use screen-down local Y and depth increasing toward the viewer."""
    angle = radians(degrees)
    vertices = {}
    for i, (x, y, z) in enumerate(points):
        if z * side <= 0:
            continue
        a, b = x + side * 8 + 1.1, z - side * 5.5
        vertices[i] = (a*cos(angle) - b*sin(angle), a*sin(angle) + b*cos(angle),
                       y - 4 - side*4.95)
    area = moment = 0.0
    for face in faces:
        if face[0] not in vertices:
            continue
        a, b, c = (vertices[i] for i in face)
        # Uniform thin shell estimate. Overlapping parts retain their own area.
        u, v, w = dist(a, b), dist(b, c), dist(c, a)
        s = (u + v + w) / 2
        weight = (s*(s-u)*(s-v)*(s-w))**0.5
        area += weight
        moment += weight * (a[0]+b[0]+c[0]) / 3
    bottom = max(p[1] for p in vertices.values())
    support = [x for x, y, z in vertices.values() if bottom-y < 1e-5]
    print(f"{degrees:+.4f} deg: {len(support)} floor vertices, "
          f"support x [{min(support):.3f}, {max(support):.3f}], "
          f"shell centroid x {moment/area:.3f}")
    return list(vertices.values())


def measure(name, bounds, plates):
    left, top, width, height = bounds
    left -= 112
    top -= 101
    bottom = top + height
    tip = left + width * 52 / 64
    inv_focal = 0 if name == "D0C" else tan(0.55) / 112

    def edge(p):
        return p[1] + bottom * p[2] * inv_focal

    scale = height / max(max(map(edge, plate)) -
                         min(y + top*z*inv_focal for x, y, z in plate)
                         for plate in plates)
    floors, touching = [], []
    for i, plate in enumerate(plates):
        contact = max(plate, key=edge)
        ty = bottom - scale * edge(contact)
        if i == 0:
            tx = left - scale * min(x + left*z*inv_focal for x, y, z in plate)
        else:
            tx = tip - scale * (contact[0] + tip*contact[2]*inv_focal)
        floors.append(ty + scale * max(y for x, y, z in plate))
        # The two closed half-spaces meet at depth zero. Each plate has
        # only one vertex on that plane, so only those vertices can touch.
        if any((1 if i == 0 else -1)*z > 1e-5 for x, y, z in plate):
            raise ValueError("Plate crosses the separation plane")
        point, = [(tx+scale*x, ty+scale*y) for x, y, z in plate if abs(z) < 1e-5]
        touching.append(point)
    gap = abs(floors[0]-floors[1])
    print(f"{name:9s} bottom gap {gap:.3f} ({gap/height:.1%}), "
          f"separation-plane vertex distance {dist(*touching):.3f}")


def main():
    data = MESH.read_text()
    points = [tuple(map(float, match)) for match in
              re.findall(r"\{([-\d.]+)f,([-\d.]+)f,([-\d.]+)f\}", data)]
    faces = [tuple(map(int, match)) for match in
             re.findall(r"\{(\d+),(\d+),(\d+),\d+\}", data)]
    if len(points) != 396 or len(faces) != 760:
        raise ValueError("Recheck landmarks against the changed Bob export")
    plates = [plate(points, faces, 1, -17.4753166), plate(points, faces, -1, 21)]
    for name, bounds in POSES.items():
        measure(name, bounds, plates)


if __name__ == "__main__":
    main()
