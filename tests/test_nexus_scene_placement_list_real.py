#!/usr/bin/env python3
"""Compare the source placement list with the authenticated title hierarchy."""
import ctypes as C
import hashlib
import os
from pathlib import Path
import struct
import sys


class Placement(C.Structure):
    _fields_ = [
        ("family", C.c_uint32), ("source_index", C.c_uint32),
        ("mesh_index", C.c_uint32), ("next", C.c_uint32),
        ("grid_x", C.c_uint32), ("grid_z", C.c_uint32),
        ("grid_rotation", C.c_uint32), ("position", C.c_int32 * 3),
        ("angles", C.c_uint16 * 3),
    ]


class Rotation(C.Structure):
    _fields_ = [("angle", C.c_uint16), ("operation", C.c_uint8)]


class Node(C.Structure):
    _fields_ = [
        ("kind", C.c_uint16), ("translation", C.c_int32 * 3),
        ("mesh", C.c_uint32), ("sibling", C.c_uint32), ("child", C.c_uint32),
        ("rotation_count", C.c_size_t), ("rotations", Rotation * 3),
    ]


def main():
    bundle = os.environ.get("FIRESTAFF_NEXUS_TITLE_CAMERA_BUNDLE")
    lev00 = os.environ.get("FIRESTAFF_NEXUS_TITLE_CAMERA_LEV00")
    dm_path = os.environ.get("FIRESTAFF_NEXUS_TITLE_CAMERA_DM_BIN")
    if not bundle or not lev00 or not dm_path or len(sys.argv) != 2:
        print("Nexus title scene evidence not configured")
        return 77
    paths = (Path(bundle) / "wram-hi.bin", Path(lev00))
    expected = (
        "f61d104f5aff5715ef61fce7fe69d3759ae09be7a8e1a251672c3e0ced1bde39",
        "24e3b3cdf2496b53f489df456d822ba85593a67325f90dd414c6af26bf683d9a",
    )
    data = [p.read_bytes() for p in paths]
    if any(hashlib.sha256(d).hexdigest() != h for d, h in zip(data, expected)):
        raise ValueError("Unexpected Nexus evidence hash")
    ram, dgn = data
    dm = Path(dm_path).read_bytes()
    if hashlib.sha256(dm).hexdigest() != "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124":
        raise ValueError("Unexpected DM.BIN hash")
    lib = C.CDLL(str(Path(sys.argv[1]).resolve()))
    fn = lib.nexus_v1_scene_placement_list
    fn.argtypes = [C.c_void_p, C.c_size_t, C.c_uint, C.c_uint, C.c_uint,
                   C.c_uint, C.POINTER(Placement), C.c_size_t, C.POINTER(C.c_size_t)]
    fn.restype = C.c_int
    transform = lib.nexus_v1_scene_placement_transform
    transform.argtypes = [C.POINTER(Placement), C.c_void_p, C.c_size_t,
                          C.POINTER(C.c_int32), C.POINTER(C.c_int32)]
    decode = lib.nexus_v1_scene_node_decode
    decode.argtypes = [C.c_void_p, C.c_size_t, C.POINTER(Node)]
    node_transform = lib.nexus_v1_scene_node_transform
    node_transform.argtypes = [C.POINTER(Node), C.c_void_p, C.c_size_t,
                               C.POINTER(C.c_int32), C.POINTER(C.c_int32)]
    append_node = lib.nexus_v1_scene_node_append
    append_node.argtypes = [C.c_void_p, C.c_size_t, C.c_uint32, C.POINTER(C.c_size_t),
                            C.c_uint32, C.c_int, C.c_void_p, C.c_size_t,
                            C.POINTER(C.c_uint32)]
    append_placement = lib.nexus_v1_scene_placement_append
    append_placement.argtypes = [C.POINTER(Placement), C.c_uint16, C.c_uint32,
                                 C.c_void_p, C.c_size_t, C.c_uint32,
                                 C.POINTER(C.c_size_t), C.c_uint32, C.c_int,
                                 C.POINTER(C.c_uint32)]
    Matrix = C.c_int32 * 12
    parent = Matrix(65536, 0, 0, 0, 0, 65536, 0, 0, 0, 0, 65536, 0)
    n = C.c_size_t()
    rect = (27, 26, 37, 36)
    if not fn(dgn, len(dgn), *rect, None, 0, C.byref(n)) or n.value != 59:
        raise ValueError("Unexpected source placement count")
    result = (Placement * n.value)()
    result[0].source_index = 0xffffffff
    if fn(dgn, len(dgn), *rect, result, n.value - 1, C.byref(n)):
        raise ValueError("Insufficient capacity accepted")
    if result[0].source_index != 0xffffffff:
        raise ValueError("Insufficient capacity changed output")
    if not fn(dgn, len(dgn), *rect, result, len(result), C.byref(n)):
        raise ValueError("Source placement list failed")
    if fn(dgn, 16, *rect, None, 0, C.byref(n)) or fn(
            dgn, len(dgn), 34, 26, 30, 36, None, 0, C.byref(n)):
        raise ValueError("Invalid source or rectangle accepted")

    def read(address, fmt):
        return struct.unpack_from(">" + fmt, ram, address - 0x06000000)

    directory = 0x060d0564
    count, = read(directory, "I")
    meshes = {read(directory + 4 + 4*i, "I")[0]: i for i in range(count)}
    node, = read(0x06067634 + 32, "I")
    pool = C.create_string_buffer(60 * 0x34)
    used, address = C.c_size_t(), C.c_uint32()
    root = ram[0x67634:0x67634 + 28]
    if not append_node(pool, len(pool), 0x06067634, C.byref(used), 0, 0,
                       root, len(root), C.byref(address)):
        raise ValueError("Root pool initialization failed")
    previous = address.value
    families = [0, 0, 0]
    for i, placement in enumerate(result):
        if not node:
            raise ValueError("Captured sibling chain ended early")
        mesh, = read(node + 24, "I")
        position = read(node + 12, "3i")
        angles = read(node + 4, "3H")
        if (meshes.get(mesh) != placement.mesh_index or position != tuple(placement.position)
                or angles != tuple(placement.angles)
                or placement.next != (i + 1 if i + 1 < len(result) else 0xffffffff)):
            raise ValueError(f"Placement or sibling mismatch at {i}")
        if read(node + 32, "I")[0]:
            raise ValueError("Unexpected child in captured placement chain")
        captured = Node()
        a, b = Matrix(), Matrix()
        raw = ram[node - 0x06000000:node - 0x06000000 + 36]
        header, = read(node, "H")
        if not append_placement(C.byref(placement), header, mesh, pool, len(pool),
                                0x06067634, C.byref(used), previous, int(i != 0),
                                C.byref(address)):
            raise ValueError(f"Placement append failed at {i}")
        offset = address.value - 0x06067634
        if address.value != node or pool.raw[offset:offset + 28] != raw[:28]:
            raise ValueError(f"Constructed node prefix differs at {i}")
        previous = address.value
        if (not decode(raw, len(raw), C.byref(captured)) or captured.kind != 0
                or not transform(C.byref(placement), dm, len(dm), parent, a)
                or not node_transform(C.byref(captured), dm, len(dm), parent, b)
                or tuple(a) != tuple(b)):
            raise ValueError(f"Placement transform mismatch at {i}")
        families[placement.family] += 1
        node, = read(node + 28, "I")
    if not node or read(node + 28, "I")[0] or families != [25, 2, 32]:
        raise ValueError("Unexpected trailing node or family counts")
    print("59 source placements, transforms and sibling order match; external tail remains")
    return 0


if __name__ == "__main__":
    sys.exit(main())
