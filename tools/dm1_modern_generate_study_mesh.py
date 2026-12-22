#!/usr/bin/env python3
"""Bake the reviewed swamp-slime GLB study into bounded C mesh data."""

import hashlib
import json
import struct
import sys
from pathlib import Path


def load_glb(path):
    raw = Path(path).read_bytes()
    magic, version, total = struct.unpack_from("<III", raw)
    if magic != 0x46546C67 or version != 2 or total != len(raw):
        raise ValueError("expected a GLB 2.0 study")
    json_length, json_kind = struct.unpack_from("<II", raw, 12)
    binary_start = 20 + json_length
    binary_length, binary_kind = struct.unpack_from("<II", raw, binary_start)
    if json_kind != 0x4E4F534A or binary_kind != 0x004E4942:
        raise ValueError("expected JSON and BIN chunks")
    document = json.loads(raw[20:binary_start])
    return raw, document, raw[binary_start + 8:binary_start + 8 + binary_length]


def accessor(document, binary, index):
    item = document["accessors"][index]
    view = document["bufferViews"][item["bufferView"]]
    layout = {(5126, "VEC3"): "fff", (5123, "SCALAR"): "H"}
    fmt = layout.get((item["componentType"], item["type"]))
    if fmt is None or item.get("sparse"):
        raise ValueError("unsupported study accessor")
    size = struct.calcsize("<" + fmt)
    stride = view.get("byteStride", size)
    start = view.get("byteOffset", 0) + item.get("byteOffset", 0)
    if stride < size or start + (item["count"] - 1) * stride + size > len(binary):
        raise ValueError("accessor outside BIN chunk")
    return [struct.unpack_from("<" + fmt, binary, start + i * stride)
            for i in range(item["count"])]


def quantize_signed(value):
    return round(max(-1.0, min(1.0, value)) * 32767)


def quantize_color(value):
    return round(max(0.0, min(1.0, value)) * 255)


def generate(source, target):
    raw, document, binary = load_glb(source)
    if document.get("animations") or document.get("skins"):
        raise ValueError("this static study must have no animation or skin")
    nodes = document["nodes"]
    parent = {}
    for i, node in enumerate(nodes):
        if any(key in node for key in ("rotation", "scale", "matrix")):
            raise ValueError("unexpected node transform")
        for child in node.get("children", []):
            parent[child] = i

    def translation(node_index):
        result = [0.0, 0.0, 0.0]
        while node_index is not None:
            part = nodes[node_index].get("translation", [0.0, 0.0, 0.0])
            result = [a + b for a, b in zip(result, part)]
            node_index = parent.get(node_index)
        return result

    vertices = []
    indices = []
    for node_index, node in enumerate(nodes):
        if "mesh" not in node:
            continue
        offset = translation(node_index)
        for primitive in document["meshes"][node["mesh"]]["primitives"]:
            if primitive.get("mode", 4) != 4:
                raise ValueError("expected triangles")
            attributes = primitive["attributes"]
            positions = accessor(document, binary, attributes["POSITION"])
            normals = accessor(document, binary, attributes["NORMAL"])
            colors = (accessor(document, binary, attributes["COLOR_0"])
                      if "COLOR_0" in attributes else [(1.0, 1.0, 1.0)] * len(positions))
            material = document["materials"][primitive["material"]]["pbrMetallicRoughness"]
            factor = material.get("baseColorFactor", [1.0, 1.0, 1.0, 1.0])
            if material.get("metallicFactor", 1.0) != 0:
                raise ValueError("study material must be nonmetallic")
            base = len(vertices)
            for position, normal, color in zip(positions, normals, colors):
                vertices.append((tuple(a + b for a, b in zip(position, offset)), normal,
                                 tuple(a * b for a, b in zip(color, factor)),
                                 material["roughnessFactor"]))
            indices.extend(base + part[0] for part in
                           accessor(document, binary, primitive["indices"]))
    if len(vertices) > 8192 or len(indices) > 45000 or len(indices) % 3:
        raise ValueError("study exceeds bounded GPU mesh budget")
    low = [min(v[0][axis] for v in vertices) for axis in range(3)]
    high = [max(v[0][axis] for v in vertices) for axis in range(3)]
    horizontal = max(high[0] - low[0], high[2] - low[2])
    height = high[1] - low[1]
    if horizontal <= 0 or height <= 0:
        raise ValueError("empty study")
    lines = ["/* Generated from %s; SHA256 %s. */" %
             (Path(source).name, hashlib.sha256(raw).hexdigest()),
             "typedef struct Dm1StudyVertex {",
             " int16_t x,y,z,nx,ny,nz; uint8_t r,g,b,roughness;",
             "} Dm1StudyVertex;",
             "static const Dm1StudyVertex swampSlimeVertices[] = {"]
    for position, normal, color, roughness in vertices:
        p = [(position[axis] - (low[axis] + high[axis]) * 0.5) /
             (horizontal if axis != 1 else height) for axis in range(3)]
        values = [quantize_signed(value * 2) for value in p]
        values += [quantize_signed(value) for value in normal]
        values += [quantize_color(value) for value in color]
        values += [quantize_color(roughness)]
        lines.append(" {%s}," % ",".join(map(str, values)))
    lines += ["};", "static const uint16_t swampSlimeIndices[] = {"]
    for i in range(0, len(indices), 24):
        lines.append(" " + ",".join(map(str, indices[i:i + 24])) + ",")
    lines += ["};", ""]
    Path(target).write_text("\n".join(lines))
    print("%d vertices, %d triangles" % (len(vertices), len(indices) // 3))


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit("usage: dm1_modern_generate_study_mesh.py source.glb target.inc")
    generate(sys.argv[1], sys.argv[2])
