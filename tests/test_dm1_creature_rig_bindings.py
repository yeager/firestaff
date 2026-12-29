#!/usr/bin/env python3
"""Check all native rest bindings and optionally the GLB exporter's matching skins."""
import argparse
import json
import math
from pathlib import Path
import struct
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from dm1_creature_rig_bindings import build_bindings


def check(value, message):
    if not value:
        raise ValueError(message)


def verify_glb(path, rig):
    """Read the specific tightly packed accessors written by the DM1 exporter."""
    data = path.read_bytes()
    magic, version, size, n, chunk = struct.unpack_from("<4sIII4s", data)
    check((magic, version, size, chunk) == (b"glTF", 2, len(data), b"JSON"), path)
    gltf = json.loads(data[20:20+n])
    binary = memoryview(data)[28+n:]
    attrs = gltf["meshes"][0]["primitives"][0]["attributes"]
    joints = gltf["skins"][0]["joints"]
    nodes = gltf["nodes"]
    check(len(joints) == len(rig["joints"]), f"{path}: joint count")
    for node_id, expected in zip(joints, rig["joints"], strict=True):
        node = nodes[node_id]
        parent = expected["parent"]
        check(node["name"] == expected["name"], f"{path}: joint name")
        origin = [0, 0, 0]
        if parent >= 0:
            check(node_id in nodes[joints[parent]]["children"], f"{path}: joint parent")
            origin = rig["joints"][parent]["head"]
        head = [x+y for x, y in zip(origin, node["translation"], strict=True)]
        check(math.dist(head, expected["head"]) < 1e-5, f"{path}: joint position")

    def read(name, fmt, component):
        acc = gltf["accessors"][attrs[name]]
        view = gltf["bufferViews"][acc["bufferView"]]
        check(acc["type"] == "VEC4" and acc["componentType"] == component, name)
        check(acc["count"] == len(rig["weights"]), f"{path}: skin count")
        start = view.get("byteOffset", 0) + acc.get("byteOffset", 0)
        return struct.iter_unpack(fmt, binary[start:start+acc["count"]*struct.calcsize(fmt)])

    rows = zip(read("JOINTS_0", "<4B", 5121), read("WEIGHTS_0", "<4f", 5126),
               rig["weights"], strict=True)
    for i, (indices, weights, expected) in enumerate(rows):
        actual = {j:w for j, w in zip(indices, weights) if w}
        check(set(actual) == set(dict(expected)) and
              all(abs(actual[j]-w) < 1e-6 for j, w in expected), f"{path}: vertex {i}")


def verify(mesh, glbs):
    k = mesh["type"]
    rig = build_bindings(mesh)
    joints = rig["joints"]
    check(len(set(j["name"] for j in joints)) == len(joints), f"{k}: duplicate joint")
    for i, joint in enumerate(joints):
        check((-1 if i == 0 else 0) <= joint["parent"] < i, f"{k}: invalid joint tree")
        check(len(joint["head"]) == 3 and all(map(math.isfinite, joint["head"])), k)
    check(len(rig["weights"]) == len(mesh["vertices"]), f"{k}: vertex count")
    for i, row in enumerate(rig["weights"]):
        check(1 <= len(row) <= 4 and len(dict(row)) == len(row) and
              all(0 <= j < len(joints) and w > 0 for j, w in row) and
              abs(sum(w for _, w in row)-1) < 1e-6, f"{k}: vertex {i}")
    # Deliberately keep both counts constant while disrupting the rest mesh.
    for field in ("vertices", "indices"):
        values = mesh[field]
        if field == "vertices":
            original = values[0][0]
            values[0][0] += .02
        else:
            values[0], values[1] = values[1], values[0]
        try:
            build_bindings(mesh)
        except ValueError as exc:
            check("rest topology or positions changed" in str(exc), exc)
        else:
            raise ValueError(f"{k}: stale {field} accepted")
        finally:
            if field == "vertices":
                values[0][0] = original
            else:
                values[0], values[1] = values[1], values[0]
    if glbs:
        path = glbs / f"{k:02}.glb"
        verify_glb(path if path.is_file() else glbs / f"{k}.glb", rig)
    print(f"{k:02} {mesh['name']}: {len(joints)} joints, {len(rig['weights'])} bindings")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dump", type=Path, help="Native dump_dm1_creature_pose executable")
    parser.add_argument("--glbs", type=Path, help="Directory with all 27 GLB files")
    args = parser.parse_args()
    for creature in range(27):
        model = json.loads(subprocess.check_output([args.dump.resolve(), str(creature)]))
        check(model["type"] == creature, "Unexpected creature ID")
        verify(model, args.glbs)
