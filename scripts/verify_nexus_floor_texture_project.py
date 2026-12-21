#!/usr/bin/env python3
"""Check floor texture projection against the shared scene projection primitives."""
import argparse
import ctypes as C
import hashlib
from pathlib import Path

from verify_nexus_floor_texture_node_sh2 import RAM_HASH


class Vector(C.Structure):
    _fields_ = [(name, C.c_int32) for name in ("x", "y", "z")]


class Face(C.Structure):
    _fields_ = [("indexes", C.c_uint16 * 4), ("flags", C.c_uint8),
                ("raw", C.c_uint8), ("selector", C.c_uint16), ("triangle", C.c_int)]


class Buffers(C.Structure):
    _fields_ = [("vertices", C.POINTER(Vector)), ("normals", C.POINTER(Vector)),
                ("faces", C.POINTER(Face)), ("vc", C.c_int), ("fc", C.c_int),
                ("nc", C.c_int), ("camera", C.POINTER(Vector)),
                ("screen", C.POINTER(C.c_uint16 * 2)), ("masks", C.POINTER(C.c_uint)),
                ("pvc", C.c_size_t), ("flags", C.POINTER(C.c_uint32)), ("pfc", C.c_size_t)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("ram", type=Path)
    parser.add_argument("library", type=Path)
    args = parser.parse_args()
    ram = args.ram.read_bytes()
    if len(ram) != 0x100000 or hashlib.sha256(ram).hexdigest() != RAM_HASH:
        raise ValueError("Invalid retail work RAM identity")
    lib = C.CDLL(str(args.library.resolve()))
    init = lib.nexus_v1_floor_texture_node_from_work_ram
    init.argtypes = [C.c_void_p, C.c_size_t, C.c_int, C.c_uint32, C.c_void_p]
    project = lib.nexus_v1_floor_texture_project
    project.argtypes = [C.c_void_p, C.POINTER(C.c_int32), C.POINTER(C.c_int32)] + [C.c_int32] * 6 + [C.POINTER(Buffers)]
    cache = lib.nexus_v1_floor_texture_geometry
    from verify_nexus_floor_geometry_sh2 import Geometry
    cache.argtypes = [C.c_void_p, C.POINTER(Geometry)]
    screen = lib.nexus_v1_scene_screen_vertex
    class ScreenResult(C.Structure):
        _fields_ = [("xyz", C.c_int32 * 3), ("written", C.c_uint)]
    class Screen(C.Structure):
        _fields_ = [("workspace", ScreenResult), ("screen", C.c_uint16 * 2),
                    ("written", C.c_uint)]
    screen.argtypes = [C.POINTER(C.c_int32), C.POINTER(C.c_int32)] + [C.c_int32] * 6 + [C.POINTER(Screen)]
    matrix = (C.c_int32 * 12)(65536, 0, 0, 0, 0, 65536, 0, 0, 0, 0, 65536, 0x50000)
    direction = (C.c_int32 * 3)(0, 0, 65536)
    params = (1, 0x200000, 0, 0, 160, 112)
    source = C.create_string_buffer(ram)
    for slot in (23, 24):
        temp, geometry = C.create_string_buffer(24), Geometry()
        if not init(source, len(ram), 1, 0x06064dd4 + 20*slot, temp) or not cache(temp, C.byref(geometry)):
            raise ValueError(f"Cannot initialize retail slot {slot}")
        vertices, normals, faces = (Vector * 4)(), (Vector * 1)(), (Face * 1)()
        camera, screens, masks, flags = (Vector * 4)(), ((C.c_uint16 * 2) * 4)(), (C.c_uint * 4)(), (C.c_uint32 * 1)()
        buffers = Buffers(vertices, normals, faces, 4, 1, 1, camera, screens, masks, 4, flags, 1)
        if not project(temp, matrix, direction, *params, C.byref(buffers)):
            raise ValueError("Projection failed")
        if (list(faces[0].indexes) != list(geometry.face)[:4] or
                (faces[0].flags << 8 | faces[0].raw) != geometry.face[4] or
                faces[0].selector != geometry.face[5] or normals[0].z != 65536):
            raise ValueError("Projected face differs from retail cache")
        for i in range(4):
            point, result = (C.c_int32 * 3)(*geometry.vertices[i]), Screen()
            if not screen(matrix, point, *params, C.byref(result)):
                raise ValueError("Reference projection failed")
            if masks[i] != result.workspace.written | result.written << 3:
                raise ValueError("Projection write mask differs")
            for j, field in enumerate(("x", "y", "z")):
                if result.workspace.written & (1 << j) and getattr(camera[i], field) != result.workspace.xyz[j]:
                    raise ValueError("Camera workspace differs")
            for j in range(2):
                if result.written & (1 << j) and screens[i][j] != result.screen[j]:
                    raise ValueError("Screen workspace differs")
        buffers.vc = 3
        if project(temp, matrix, direction, *params, C.byref(buffers)):
            raise ValueError("Insufficient capacity was accepted")
    print("PASS: retail floor texture slots project through shared scene primitives")


if __name__ == "__main__":
    main()
