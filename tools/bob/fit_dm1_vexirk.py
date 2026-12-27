#!/usr/bin/env python3
"""Fit CC0 MakeHuman anatomy to the Vexirk Bob rig from two local inputs.

See assets-v2/creatures/modern3d/bob/README.md for the pinned source URLs.
The game and regular Bob bake use only the three checked-in OBJ pieces.
"""
import argparse
import hashlib
from pathlib import Path

import fast_simplification
import numpy as np


def checked(path, expected):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != expected:
        raise ValueError(f"Expected MakeHuman revision a8bc2d54 for {path}")
    return data.decode().splitlines()


def base_mesh(directory):
    source = checked(directory / "base.obj",
                     "8e761e6624b8f54536409135d1636da63b32486a90d4897f84e121d144f6fb4c")
    target = checked(directory / "caucasian-male-old.target",
                     "b0d2b1d58cba0358af59833740e70229265f7da1c20a11240f4123b7192cfd6d")
    points = np.array([line.split()[1:] for line in source if line.startswith("v ")], float)
    old = np.loadtxt(target)
    points[old[:, 0].astype(int)] += 0.84 * old[:, 1:]
    body = source[source.index("g body"):source.index("g helper-tights")]
    quads = np.array([[int(c.split("/")[0]) - 1 for c in line.split()[1:]]
                      for line in body if line.startswith("f ")])
    return points[:quads.max()+1], quads, source, body


def reduce_part(points, quads, mask, budget):
    # Cutting at the neck or wrist leaves one boundary. Close it before
    # reduction, keeping both hand poses on the same triangle topology.
    faces = quads[mask[quads].all(axis=1)]
    edges = set()
    for face in faces:
        for a, b in zip(face, np.roll(face, -1)):
            if (b, a) in edges:
                edges.remove((b, a))
            else:
                edges.add((a, b))
    links = dict(edges)
    ring = []
    vertex = next(iter(links))
    while vertex in links:
        ring.append(vertex)
        vertex = links.pop(vertex)
    if links or len(ring) != len(edges) or vertex != ring[0]:
        raise ValueError("Expected one oriented boundary")
    cap = [[a, b, len(points)] for a, b in zip(np.roll(ring, -1), ring)]
    triangles = np.vstack((faces[:, [0, 1, 2]], faces[:, [2, 3, 0]], cap))
    ids, local = np.unique(triangles.ravel(), return_inverse=True)
    xyz = np.vstack((points, points[ring].mean(axis=0)))[ids]
    xyz, tris = fast_simplification.simplify(
        xyz, local.reshape(-1, 3).astype(np.int32), target_count=budget, agg=6.0)
    if len(tris) != budget or len(xyz) != budget // 2 + 2:
        raise ValueError("Unexpected topology for the fixed Bob vertex ranges")
    return xyz, tris


def write(directory, name, xyz, triangles):
    with (directory / f"14-vexirk-{name}.obj").open("w") as stream:
        stream.write("# MakeHuman Community CC0, adapted for Firestaff. See README.md.\n")
        np.savetxt(stream, xyz, fmt="v %.7f %.7f %.7f")
        np.savetxt(stream, triangles + 1, fmt="f %d %d %d")


def unit(vector):
    return vector / np.linalg.norm(vector)


def fitted_face(face):
    x, y, z = face.T
    # Register the sockets, lift the mouth corners, draw in the inner
    # brows and pull the crown inside the wool hood.
    height = 1.44 + 0.279*(y-7.73)
    face = np.column_stack((0.293*x, -0.412-0.32*(z-1.42)+np.maximum(y-7.96, 0)**2*0.21, height))
    face[:, 2] += 0.032*np.exp(-((abs(x)-0.27)/0.17)**2-((y-7.02)/0.18)**2)*np.clip((z-1.11)*4, 0, 1)
    face[:, 2] -= 0.008*np.exp(-((abs(x)-0.17)/0.23)**2-((y-7.9)/0.1)**2)
    face[:, 1] += 0.019*np.exp(-((y-8.18)/0.21)**2)
    face[:, 2] -= np.maximum(face[:, 2]-1.56, 0)*0.62
    return face


def hand_axes(hand):
    # Align to the left wrist, middle finger and knuckle span. Bob
    # mirrors this hand and carries each wrist through its sleeve pose.
    wrist = np.array([4.509, 2.746, 1.828])
    up = unit([0.47, -1.09, 1.26])
    back = unit(np.cross(up, [0.341, -0.297, -0.511]))
    side = np.cross(back, up)
    x, y, z = ((hand-wrist) @ np.column_stack((side, back, up))).T
    x, y, z = 0.178*x, 0.154*y-0.024, 0.157*z-0.062
    return x, y, z


def open_hand(x, y, z):
    join = np.clip((-z-0.022)/0.113, 0, 1)
    casting = np.column_stack((x*(1-0.42*join)+0.001*join,
                               y*(1-0.63*join)+0.073*join, z+0.048*join))
    return casting


def fit(directory, output):
    if fast_simplification.__version__ != "0.2.0":
        raise ValueError("Expected fast-simplification 0.2.0")
    points, quads, _, _ = base_mesh(directory)
    face, faces = reduce_part(points, quads, points[:, 1] > 6.44, 2180)
    write(output, "face", fitted_face(face), faces)
    hand, faces = reduce_part(points, quads, (points[:, 0] > 3.7) & (points[:, 2] > 1.45), 682)
    x, y, z = hand_axes(hand)
    casting = open_hand(x, y, z)
    write(output, "hand", casting, faces)

    # At rest flex the wrist back into the cuff, then curl the fingertips
    # toward the palm without changing the order of the shared vertices.
    angle = np.clip((-z-0.015)/0.057, 0, 1.90)
    radius = 0.057-(y+0.022)*0.66
    y = y+radius*(1-np.cos(angle))
    z = np.maximum(z, -0.015)-radius*np.sin(angle)
    angle = np.clip((z-0.045)*9, 0, 1.6)
    radius = 1/9+(y+0.024)
    curled = np.column_stack((x*(1-0.24*np.clip(z/0.2, 0, 1)),
                              y+radius*(np.cos(angle)-1),
                              np.minimum(z, 0.045)+radius*np.sin(angle)))
    write(output, "curl", curled, faces)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="directory with the two MakeHuman files")
    parser.add_argument("output", type=Path, help="existing output directory")
    args = parser.parse_args()
    fit(args.source, args.output)
