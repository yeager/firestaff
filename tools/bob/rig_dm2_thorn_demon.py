"""Append a Modern breathing study to the existing Tripo GLB.

Run python3 tools/bob/rig_dm2_thorn_demon.py /dev/shm/thorn-idle.glb
then bob inspect --json /dev/shm/thorn-idle.glb to check the rest mesh.
No original DOS timing is implied. The bind pose is the shipped static model.
"""

import argparse
import hashlib
import json
import math
from pathlib import Path
import struct

SOURCE = Path(__file__).resolve().parents[2] / "assets-v2/creatures/dm2/thorn-demon/model.glb"
DIGEST = "315399128102fbb09146f755ce0c4629e38ec1dd478be1269ca3da9824c7bdc0"


def smooth(t):
    t = min(1.0, max(0.0, t))
    return t * t * (3 - 2 * t)


def thorax_weight(x, y, z):
    # glTF Y-up, muzzle at negative X. Anchor the paws and spread the
    # displacement through the shoulders into the base of the dorsal spines.
    height = smooth((y - .095) / .16)
    length = smooth((x + .42) / .29) * smooth((.37 - x) / .30)
    flank = 1 - smooth((abs(z) - .13) / .13)
    return height * length * flank


def rig(source):
    if hashlib.sha256(source).hexdigest() != DIGEST:
        raise ValueError("Recheck axes and skin weights against this new mesh")
    size, = struct.unpack_from("<I", source, 12)
    doc = json.loads(source[20:20 + size])
    binary = bytearray(source[28 + size:])

    def append(rows, fmt, shape, component=5126, **metadata):
        offset = len(binary)
        for row in rows:
            binary.extend(struct.pack("<" + fmt, *row))
        doc["bufferViews"].append(dict(buffer=0, byteOffset=offset,
                                       byteLength=len(binary) - offset))
        doc["accessors"].append(dict(bufferView=len(doc["bufferViews"]) - 1,
                                     count=len(rows), componentType=component,
                                     type=shape, **metadata))
        return len(doc["accessors"]) - 1

    attrs = doc["meshes"][0]["primitives"][0]["attributes"]
    pos = doc["accessors"][attrs["POSITION"]]
    view = doc["bufferViews"][pos["bufferView"]]
    start = view["byteOffset"] + pos["byteOffset"]
    weights = []
    for i in range(pos["count"]):
        xyz = struct.unpack_from("<3f", binary, start + i * view["byteStride"])
        w = thorax_weight(*xyz)
        weights.append((1 - w, w, 0, 0))
    attrs["JOINTS_0"] = append([(0, 1, 0, 0)] * len(weights), "4B", "VEC4", 5121)
    attrs["WEIGHTS_0"] = append(weights, "4f", "VEC4")

    # The joints coincide at rest. Identity inverse bind matrices are
    # implicit in glTF when omitted. This joint only translates.
    doc["nodes"][0]["skin"] = 0
    doc["nodes"].extend([dict(name="Ground", children=[2]), dict(name="Thorax")])
    doc["scenes"][0]["nodes"].append(1)
    doc["skins"] = [dict(joints=[1, 2], skeleton=1)]
    times = [(i / 8,) for i in range(25)]
    lifts = [(0, .003 * (1 - math.cos(math.tau * t / 3)), 0) for t, in times]
    sampler = dict(input=append(times, "f", "SCALAR", min=[0], max=[3]),
                   output=append(lifts, "3f", "VEC3"), interpolation="LINEAR")
    channel = dict(sampler=0, target=dict(node=2, path="translation"))
    doc["animations"] = [dict(name="Idle", samplers=[sampler], channels=[channel])]
    doc["buffers"][0]["byteLength"] = len(binary)
    data = json.dumps(doc, separators=(",", ":")).encode()
    data += b" " * (-len(data) % 4)
    header = struct.pack("<4sIII4s", b"glTF", 2, 28 + len(data) + len(binary),
                         len(data), b"JSON")
    return header + data + struct.pack("<I4s", len(binary), b"BIN\0") + binary


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    result = rig(SOURCE.read_bytes())
    with args.output.open("xb") as stream:
        stream.write(result)
