#!/usr/bin/env python3
"""Build a GLB skin and sampled actions from the native DM1 mesh and joint bindings."""
import argparse
import json
from pathlib import Path
import struct
import subprocess

import numpy as np
from scipy.spatial.transform import Rotation


# Sample zero is rest. Timings are editing previews, independent of game ticks.
POSES = ((-1.57079633, 0), (-0.52359878, 0), (0.52359878, 0),
         (1.57079633, 0), (0, 0.5), (0, 1))
CLIPS = {"Idle": (2.0, [0, 2, 0, 3, 0]),
         "Walk": (1.0, [0, 2, 1, 2, 0, 3, 4, 3, 0]),
         "Attack": (0.6, [0, 5, 6, 5, 0])}


def binding_arrays(rig, count):
    joints = rig["joints"]
    if not 2 <= len(joints) <= 256 or len(rig["weights"]) != count:
        raise ValueError("Invalid joint or vertex count")
    names = set()
    for i, joint in enumerate(joints):
        parent, name = joint["parent"], joint["name"]
        if type(parent) is not int or not (-1 if i == 0 else 0) <= parent < i:
            raise ValueError(f"Joint {i} must follow its parent with a single root")
        if not isinstance(name, str) or not name or name in names:
            raise ValueError(f"Invalid joint name {name!r}")
        names.add(name)
    heads = np.asarray([j["head"] for j in joints], dtype=float)
    if heads.shape != (len(joints), 3) or not np.isfinite(heads).all():
        raise ValueError("Invalid joint heads")
    ids = np.zeros((count, 4), dtype=np.uint8)
    weights = np.zeros((count, 4))
    for i, links in enumerate(rig["weights"]):
        if not 1 <= len(links) <= 4 or len(set(j for j, _ in links)) != len(links):
            raise ValueError(f"Invalid influence count at vertex {i}")
        for k, (j, weight) in enumerate(links):
            if type(j) is not int or not 0 <= j < len(joints) or not 0 < weight <= 1:
                raise ValueError(f"Invalid influence at vertex {i}")
            ids[i, k], weights[i, k] = j, weight
    if not np.allclose(weights.sum(axis=1), 1, rtol=0, atol=1e-6):
        raise ValueError("Weights must sum to one per vertex")
    return heads, ids, weights


def fit(rest, pose, heads, ids, weights):
    """Fit each joint in model space, then factor out linear blend skinning."""
    rotations = np.tile(np.eye(3), (len(heads), 1, 1))
    pivots = heads.copy()
    for j in range(len(heads)):
        rows, slots = np.where(ids == j)
        w = weights[rows, slots]
        if w.sum() == 0:
            continue
        w = w / w.sum()
        x, y = rest[rows, :3], pose[rows, :3]
        a, b = w @ x, w @ y
        u, s, vt = np.linalg.svd(((y-b)*w[:, None]).T @ (x-a))
        # Keep a proper rotation. Degenerate fits and opposing rotations
        # can collapse a blended matrix. Leave extreme bends to shape keys.
        r = u @ np.diag([1, 1, np.linalg.det(u @ vt)]) @ vt
        if s[1] > 1e-10 and np.trace(r) > 1.5:
            rotations[j] = r
        pivots[j] = b + rotations[j] @ (heads[j] - a)
    offset = pivots - np.einsum("ijk,ik->ij", rotations, heads)
    blended = np.einsum("ij,ijkl->ikl", weights, rotations[ids])
    origin = np.einsum("ij,ijk->ik", weights, offset[ids])
    # glTF applies morph targets *before* skinning. Preserve the native
    # nonrigid component and the posed normals in the joint's rest space.
    inverse = np.linalg.inv(blended)
    position = np.einsum("ijk,ik->ij", inverse, pose[:, :3] - origin)
    normal = np.einsum("ijk,ik->ij", inverse, pose[:, 3:6])
    return pivots, rotations, position-rest[:, :3], normal-rest[:, 3:6]


class GLB:
    def __init__(self):
        self.binary = bytearray()
        self.doc = dict(asset=dict(version="2.0", generator="Firestaff DM1"),
                        accessors=[], bufferViews=[], animations=[])

    def accessor(self, data, shape, dtype="<f4", bounds=False):
        a = np.ascontiguousarray(data, dtype=dtype)
        if not np.isfinite(a).all():
            raise ValueError("Non-finite accessor")
        self.binary.extend(bytes(-len(self.binary) % 4))
        view = dict(buffer=0, byteOffset=len(self.binary), byteLength=a.nbytes)
        self.doc["bufferViews"].append(view)
        self.binary.extend(a.tobytes())
        component = {"<f4": 5126, "<u2": 5123, "u1": 5121}[dtype]
        acc = dict(bufferView=len(self.doc["bufferViews"])-1, componentType=component,
                   count=len(a), type=shape)
        if bounds:
            flat = a.reshape(len(a), -1)
            acc.update(min=flat.min(axis=0).tolist(), max=flat.max(axis=0).tolist())
        self.doc["accessors"].append(acc)
        return len(self.doc["accessors"])-1

    def encode(self):
        self.doc["buffers"] = [dict(byteLength=len(self.binary))]
        data = json.dumps(self.doc, allow_nan=False, separators=(",", ":")).encode()
        data += b" " * (-len(data) % 4)
        blob = self.binary + bytes(-len(self.binary) % 4)
        return (struct.pack("<4sIIII", b"glTF", 2, 28+len(data)+len(blob), len(data),
                            0x4e4f534a) + data + struct.pack("<I4s", len(blob), b"BIN\0") + blob)


def export(mesh, rig):
    if mesh["type"] != rig["type"]:
        raise ValueError("Mesh and binding types differ")
    rest = np.asarray(mesh["vertices"], dtype=float)
    indices = np.asarray(mesh["indices"])
    if (rest.ndim != 2 or rest.shape[1] != 9 or not 0 < len(rest) <= 4096 or
            not np.isfinite(rest).all() or indices.ndim != 1 or not len(indices) or
            not np.issubdtype(indices.dtype, np.integer) or len(indices) % 3 or
            indices.min() < 0 or indices.max() >= len(rest)):
        raise ValueError("Invalid native mesh")
    joints = rig["joints"]
    heads, ids, weights = binding_arrays(rig, len(rest))
    glb = GLB()
    attrs = dict(POSITION=glb.accessor(rest[:, :3], "VEC3", bounds=True),
                 NORMAL=glb.accessor(rest[:, 3:6], "VEC3"),
                 COLOR_0=glb.accessor(np.asarray(mesh["colors"])[rest[:, 8].astype(int)], "VEC3"),
                 JOINTS_0=glb.accessor(ids, "VEC4", "u1"),
                 WEIGHTS_0=glb.accessor(weights, "VEC4"))
    primitive = dict(attributes=attrs, indices=glb.accessor(indices, "SCALAR", "<u2"),
                     material=0, targets=[])
    nodes = [dict(name=mesh["name"], mesh=0, skin=0)]
    bind = np.tile(np.eye(4), (len(heads), 1, 1))
    bind[:, 3, :3] = -heads  # Column-major inverse rest translations.
    for i, joint in enumerate(joints):
        parent = joint["parent"]
        local = heads[i].copy()
        if parent >= 0:
            nodes[parent+1].setdefault("children", []).append(i+1)
            local -= heads[parent]
        nodes.append(dict(name=joint["name"], translation=local.tolist()))
    skin = dict(joints=list(range(1, len(nodes))), skeleton=1,
                inverseBindMatrices=glb.accessor(bind, "MAT4"))
    glb.doc.update(nodes=nodes, skins=[skin], scene=0, scenes=[dict(nodes=[0, 1])],
                   materials=[dict(pbrMetallicRoughness=dict(metallicFactor=0, roughnessFactor=.8))],
                   meshes=[dict(name=mesh["name"], primitives=[primitive],
                                extras=dict(targetNames=["Low", "LowHalf", "HighHalf", "High",
                                                         "StrikeHalf", "Strike"]))])
    translations = [[node["translation"] for node in nodes[1:]]]
    quaternions = [np.tile([0, 0, 0, 1], (len(heads), 1))]
    for sample, key in zip(mesh["samples"], POSES, strict=True):
        pose = np.asarray(sample["vertices"], dtype=float)
        if (pose.shape != (len(rest), 6) or not np.isfinite(pose).all() or
                not np.allclose([sample["phase"], sample["attack"]], key)):
            raise ValueError("Unexpected native pose")
        pivots, rotations, dp, dn = fit(rest, pose, heads, ids, weights)
        primitive["targets"].append(dict(POSITION=glb.accessor(dp, "VEC3", bounds=True),
                                         NORMAL=glb.accessor(dn, "VEC3")))
        # Convert the fitted model-space controls to parent-local channels.
        for j in reversed(range(1, len(joints))):
            p = joints[j]["parent"]
            pivots[j] = rotations[p].T @ (pivots[j]-pivots[p])
            rotations[j] = rotations[p].T @ rotations[j]
        translations.append(pivots.tolist())
        quaternions.append(Rotation.from_matrix(rotations).as_quat(canonical=True))
    for name, (duration, keys) in CLIPS.items():
        times = glb.accessor(np.linspace(0, duration, len(keys)), "SCALAR", bounds=True)
        animation = dict(name=name, channels=[], samplers=[])
        glb.doc["animations"].append(animation)

        def channel(node, path, values, shape):
            output = glb.accessor(values, shape)
            animation["channels"].append(dict(sampler=len(animation["samplers"]),
                                               target=dict(node=node, path=path)))
            animation["samplers"].append(dict(input=times, output=output))

        for i in range(len(heads)):
            channel(i+1, "translation", np.asarray(translations)[keys, i], "VEC3")
            channel(i+1, "rotation", np.asarray(quaternions)[keys, i], "VEC4")
        channel(0, "weights", np.eye(len(POSES)+1)[keys, 1:].ravel(), "SCALAR")
    return glb.encode()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dump", type=Path, help="Path to dump_dm1_creature_pose executable")
    parser.add_argument("type", type=int, choices=range(27))
    parser.add_argument("output", type=Path)
    parser.add_argument("--bindings", type=Path, help="Override the source joint definitions")
    args = parser.parse_args()
    mesh = json.loads(subprocess.check_output([args.dump.resolve(), str(args.type)]))
    if args.bindings:
        rig = json.loads(args.bindings.read_text(encoding="utf-8"))
    else:
        from dm1_creature_rig_bindings import build_bindings
        rig = build_bindings(mesh)
    args.output.write_bytes(export(mesh, rig))
    print(f"{mesh['name']}: {len(mesh['vertices'])} vertices, {len(rig['joints'])} joints")


if __name__ == "__main__":
    main()
