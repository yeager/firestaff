"""Verify the cold-boot terrain window against retail LEV01 and captured WRAM."""
import ctypes as C
import hashlib
import os
from pathlib import Path
import struct
import sys

from test_nexus_flat_grid_geometry_real import Face, Material, Vertex

RAM_SHA = "7ee271fd866611263f92e972d0e7e37ff08aebbf0f5e1b4eda451d48d3c89114"
DGN_SHA = "b359a89ffa344439b6d0d15de223f3211caa7725b13dfdb4461b579c48f06723"


def main():
    capture = os.environ.get("FIRESTAFF_NEXUS_COLD_GAME_DUMP_DIR")
    data = os.environ.get("FIRESTAFF_NEXUS_DATA_DIR")
    if not capture or not data or len(sys.argv) != 2:
        print("SKIP: cold-boot capture and retail corpus are required")
        return 77
    paths = (Path(capture) / "wram-hi.bin", Path(data) / "LEV01.DGN")
    if not all(p.is_file() for p in paths):
        print("SKIP: cold-boot terrain inputs unavailable")
        return 77
    ram, dgn = (p.read_bytes() for p in paths)
    if any(hashlib.sha256(b).hexdigest() != h for b, h in
           ((ram, RAM_SHA), (dgn, DGN_SHA))):
        raise ValueError("Unexpected cold-boot terrain evidence")
    lib = C.CDLL(str(Path(sys.argv[1]).resolve()))
    terrain = lib.nexus_v1_grid_geometry
    terrain.argtypes = [C.c_void_p, C.c_size_t, C.c_uint32, C.c_uint32,
                        C.c_uint32, C.c_uint32, C.POINTER(Vertex), C.c_size_t,
                        C.POINTER(Face), C.c_size_t]
    vertices, faces = (Vertex * 484)(), (Face * 121)()
    if not terrain(dgn, len(dgn), 24, 42, 11, 11, vertices, 484, faces, 121):
        raise ValueError("Terrain generator rejected the captured window")

    def read(offset, fmt):
        return struct.unpack_from(">" + fmt, ram, offset)

    for i, v in enumerate(vertices):
        if (v.x, v.y, v.z) != read(0x6CE38 + 12 * i, "3i"):
            raise ValueError(f"Vertex mismatch at {i}")
    for i, f in enumerate(faces):
        if tuple(f.vertex) != read(0x6EE48 + 12 * i, "4H") or tuple(f.normal) != read(
                0x700B4 + 12 * i, "3i"):
            raise ValueError(f"Face mismatch at {i}")
    material = lib.nexus_v1_grid_material
    material.argtypes = [C.c_void_p, C.c_size_t, C.c_uint16,
                         C.POINTER(C.c_uint16), C.POINTER(Material)]
    flags = (C.c_uint16 * 32)(*(read(0x64588 + 2 * i, "H")[0] for i in range(32)))
    base, = read(0x49B0A, "H")
    start = int.from_bytes(dgn[12:14], "big") * 2048
    grid = start + int.from_bytes(dgn[start + 0x14:start + 0x18], "big")
    for i in range(121):
        offset = grid + 8 * ((42 + i // 11) * 64 + 24 + i % 11)
        cell = dgn[offset:offset + 8]
        result = Material()
        if not material(cell, len(cell), base, flags, C.byref(result)) or (
                result.flags, result.selector) != read(0x6EE48 + 12 * i + 8, "2H"):
            raise ValueError(f"Material mismatch at {i}")
    print("PASS: 484 terrain vertices, 121 faces, normals and materials match cold-boot WRAM")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
