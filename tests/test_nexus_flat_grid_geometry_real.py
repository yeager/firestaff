#!/usr/bin/env python3
"""Compare generated flat-grid geometry with authenticated title VRAM inputs."""
import ctypes as C
import hashlib
import os
from pathlib import Path
import struct
import sys


class Vertex(C.Structure):
    _fields_ = [(name, C.c_int32) for name in ("x", "y", "z")]


class Face(C.Structure):
    _fields_ = [("vertex", C.c_uint16 * 4), ("normal", C.c_int32 * 3)]


def main():
    bundle = os.environ.get("FIRESTAFF_NEXUS_TITLE_CAMERA_BUNDLE")
    lev00 = os.environ.get("FIRESTAFF_NEXUS_TITLE_CAMERA_LEV00")
    if not bundle or not lev00 or len(sys.argv) != 2:
        print("Nexus title scene evidence not configured")
        return 77
    paths = (Path(bundle) / "wram-hi.bin", Path(lev00))
    hashes = (
        "f61d104f5aff5715ef61fce7fe69d3759ae09be7a8e1a251672c3e0ced1bde39",
        "24e3b3cdf2496b53f489df456d822ba85593a67325f90dd414c6af26bf683d9a",
    )
    ram, dgn = [p.read_bytes() for p in paths]
    if any(hashlib.sha256(d).hexdigest() != h for d, h in zip((ram, dgn), hashes)):
        raise ValueError("Unexpected Nexus evidence hash")
    lib = C.CDLL(str(Path(sys.argv[1]).resolve()))
    fn = lib.nexus_v1_flat_grid_geometry
    fn.argtypes = [C.c_void_p, C.c_size_t, C.c_uint32, C.c_uint32, C.c_uint32,
                   C.c_uint32, C.POINTER(Vertex), C.c_size_t, C.POINTER(Face), C.c_size_t]
    vertices, faces = (Vertex * 484)(), (Face * 121)()
    if not fn(dgn, len(dgn), 27, 26, 11, 11, vertices, 484, faces, 121):
        raise ValueError("Flat grid rejected")
    def read(address, fmt):
        return struct.unpack_from(">" + fmt, ram, address - 0x06000000)
    for i, v in enumerate(vertices):
        if (v.x, v.y, v.z) != read(0x0606ce38 + 12*i, "3i"):
            raise ValueError(f"Vertex mismatch at {i}")
    for i, f in enumerate(faces):
        if tuple(f.vertex) != read(0x0606ee48 + 12*i, "4H") or tuple(f.normal) != read(
                0x060700b4 + 12*i, "3i"):
            raise ValueError(f"Face mismatch at {i}")
    vertices[0].x = -1
    if fn(dgn, len(dgn), 27, 26, 11, 11, vertices, 483, faces, 121) or vertices[0].x != -1:
        raise ValueError("Insufficient capacity changed output")
    if fn(dgn, len(dgn), 63, 63, 1, 1, vertices, 484, faces, 121):
        raise ValueError("Out-of-range grid accepted")
    print("484 vertices and 121 face indices/normals match captured grid")
    return 0


if __name__ == "__main__":
    sys.exit(main())
