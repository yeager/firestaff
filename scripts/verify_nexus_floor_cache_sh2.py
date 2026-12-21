#!/usr/bin/env python3
"""Verify the allocated type-two floor texture payload against retail SH-2."""
import argparse
import ctypes as C
import hashlib
import random
from pathlib import Path

from verify_nexus_floor_slope_position_sh2 import BuilderMachine
from verify_nexus_floor_geometry_sh2 import Geometry
from verify_nexus_title_camera_sh2 import BASE, CODE, DM_HASH, signed


class Cache(C.Structure):
    _fields_ = [("flags", C.c_uint16), ("vertex_count", C.c_uint16),
                ("face_count", C.c_uint16), ("auxiliary", C.c_int32 * 3),
                ("geometry", Geometry)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("ram", type=Path)
    parser.add_argument("native_library", type=Path)
    args = parser.parse_args()
    dm, ram = args.dm.read_bytes(), args.ram.read_bytes()
    start, stop = 0x0601aeba, 0x0601b020
    if (hashlib.sha256(dm).hexdigest() != DM_HASH or len(ram) != 0x100000 or
            ram[start-BASE:stop-BASE] != dm[start-CODE:stop-CODE]):
        raise ValueError("Invalid retail code or memory identity")
    native = C.CDLL(str(args.native_library.resolve())).nexus_v1_floor_texture_cache
    native.argtypes = [C.c_void_p, C.POINTER(Cache)]
    native.restype = C.c_int
    rng = random.Random(17746)
    temporary, descriptor, face = 0x060fd000, 0x060fd100, 0x060fd200
    vertices, auxiliary, stack = 0x060fd300, 0x060fd400, 0x060fe000
    for case in range(128):
        source = bytearray(rng.randrange(256) for _ in range(24))
        source[4:6] = b"\x00\x02"
        machine = BuilderMachine(ram)
        for i, byte in enumerate(source):
            machine.write(temporary + i, 1, byte)
        machine.r[4], machine.r[5], machine.r[6] = face, vertices, descriptor
        machine.r[7], machine.r[12], machine.r[13] = 0, 2, auxiliary
        machine.r[14], machine.r[15] = temporary, stack
        machine.build(start, 0x0601aff0)
        words = [machine.read(descriptor + i, 2) for i in (2, 4, 6)]
        aux = [signed(machine.read(auxiliary + i, 4), 32) for i in (0, 4, 8)]
        points = [[signed(machine.read(vertices + 12*v + 4*c, 4), 32)
                   for c in range(3)] for v in range(4)]
        face_words = [machine.read(face + 2*i, 2) for i in range(6)]
        result = Cache()
        if (not native(C.create_string_buffer(bytes(source)), C.byref(result)) or
                [result.flags, result.vertex_count, result.face_count] != words or
                list(result.auxiliary) != aux or
                [list(v) for v in result.geometry.vertices] != points or
                list(result.geometry.face) != face_words):
            raise ValueError(f"Cache payload differs in case {case}")
    before = bytes(result)
    source[5] = 1
    if native(C.create_string_buffer(bytes(source)), C.byref(result)) or bytes(result) != before:
        raise ValueError("Unsupported kind was not rejected atomically")
    print("PASS: 128 allocated floor texture cache payloads match retail SH-2")


if __name__ == "__main__":
    main()
