#!/usr/bin/env python3
"""Compare the source title graph with the authenticated Saturn hierarchy."""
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


class Node(C.Structure):
    _fields_ = [
        ("mesh_source", C.c_uint32), ("mesh_index", C.c_uint32),
        ("first_child", C.c_uint32), ("next", C.c_uint32), ("placement", Placement),
    ]


class Window(C.Structure):
    _fields_ = [(name, C.c_uint32) for name in ("x", "z", "width", "height")]


def main():
    bundle = os.environ.get("FIRESTAFF_NEXUS_TITLE_CAMERA_BUNDLE")
    lev00 = os.environ.get("FIRESTAFF_NEXUS_TITLE_CAMERA_LEV00")
    if not bundle or not lev00 or len(sys.argv) != 2:
        print("Nexus title scene evidence not configured")
        return 77
    paths = (Path(bundle) / "wram-hi.bin", Path(lev00))
    expected = (
        "f61d104f5aff5715ef61fce7fe69d3759ae09be7a8e1a251672c3e0ced1bde39",
        "24e3b3cdf2496b53f489df456d822ba85593a67325f90dd414c6af26bf683d9a",
    )
    ram, dgn = [p.read_bytes() for p in paths]
    if any(hashlib.sha256(d).hexdigest() != h for d, h in zip((ram, dgn), expected)):
        raise ValueError("Unexpected Nexus evidence hash")
    lib = C.CDLL(str(Path(sys.argv[1]).resolve()))
    window = lib.nexus_v1_scene_window
    window.argtypes = [C.c_int32, C.c_int32, C.c_uint32, C.c_uint32,
                       C.c_uint32, C.POINTER(Window)]
    for x, z, radius, expected_window in (
        (32, 31, 5, (27, 26, 11, 11)), (0, 0, 5, (0, 0, 6, 6)),
        (63, 63, 5, (58, 58, 6, 6)), (3, 62, 5, (0, 57, 9, 7)),
    ):
        result = Window()
        if not window(x, z, radius, 64, 64, C.byref(result)) or tuple(
                getattr(result, name) for name, _ in result._fields_) != expected_window:
            raise ValueError("Unexpected clipped window")
    build = lib.nexus_v1_title_scene_graph
    build.argtypes = [C.c_void_p, C.c_size_t, C.c_int32, C.c_int32, C.c_uint32,
                      C.POINTER(Node), C.c_size_t, C.POINTER(C.c_size_t)]
    n = C.c_size_t()
    if not build(dgn, len(dgn), 32, 31, 5, None, 0, C.byref(n)) or n.value != 61:
        raise ValueError("Unexpected title graph size")
    nodes = (Node * n.value)()
    nodes[0].mesh_index = 0xffffffff
    if build(dgn, len(dgn), 32, 31, 5, nodes, n.value - 1, C.byref(n)):
        raise ValueError("Insufficient capacity accepted")
    if nodes[0].mesh_index != 0xffffffff:
        raise ValueError("Failed build changed output")
    if not build(dgn, len(dgn), 32, 31, 5, nodes, n.value, C.byref(n)):
        raise ValueError("Title graph construction failed")
    if build(dgn, 16, 32, 31, 5, None, 0, C.byref(n)) or build(
            dgn, len(dgn), 64, 63, 0, None, 0, C.byref(n)):
        raise ValueError("Unsupported graph input accepted")
    # The last grid cell is valid. Its clipped window may contain no
    # placements, but the root and built-in child must still be present.
    if not build(dgn, len(dgn), 63, 63, 0, None, 0, C.byref(n)) or n.value < 2:
        raise ValueError("Valid edge window rejected")

    def read(address, fmt):
        return struct.unpack_from(">" + fmt, ram, address - 0x06000000)

    directory_base = lib.nexus_v1_title_scene_directory_base
    directory_base.argtypes = [C.c_void_p, C.c_size_t, C.c_uint32, C.POINTER(C.c_uint32)]
    directory_base.restype = C.c_int
    level, = read(0x0606457c, "I")
    resolved = C.c_uint32()
    if not directory_base(dgn, len(dgn), level, C.byref(resolved)):
        raise ValueError("Retail directory placement rejected")
    directory = resolved.value
    if directory != 0x060d0564:
        raise ValueError("Directory placement differs from the captured title")
    source = int.from_bytes(dgn[0x1c:0x1e], "big") * 2048
    count = int.from_bytes(dgn[source:source+4], "big")
    for i in range(count):
        relative = int.from_bytes(dgn[source+4+4*i:source+8+4*i], "big")
        if read(directory+4+4*i, "I")[0] != directory + relative:
            raise ValueError("Relocated directory differs from the captured title")
    count, = read(directory, "I")
    meshes = {read(directory + 4 + 4*i, "I")[0]: i for i in range(count)}
    builtin = {1: 0x0606a514, 2: 0x0606a53c}
    for i, node in enumerate(nodes):
        address = 0x06067634 + 52*i
        mesh, = read(address + 24, "I")
        child, = read(address + 32, "I")
        sibling, = read(address + 28, "I")
        if (read(address + 12, "3i") != tuple(node.placement.position)
                or read(address + 4, "3H") != tuple(node.placement.angles)
                or child != (0 if node.first_child == 0xffffffff else 0x06067634 + 52*node.first_child)
                or sibling != (0 if node.next == 0xffffffff else 0x06067634 + 52*node.next)):
            raise ValueError(f"Node or link mismatch at {i}")
        if node.mesh_source == 0:
            if meshes.get(mesh) != node.mesh_index:
                raise ValueError(f"Retail mesh mismatch at {i}")
        elif node.mesh_source != 1 or builtin.get(node.mesh_index) != mesh:
            raise ValueError(f"Built-in mesh mismatch at {i}")
    print("61 title nodes, mesh identities and links match; four window cases passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
