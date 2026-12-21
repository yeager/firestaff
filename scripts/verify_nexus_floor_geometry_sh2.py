#!/usr/bin/env python3
"""Verify type-two floor texture geometry against the retail SH-2 builder."""
import argparse
import ctypes as C
import hashlib
import random
from pathlib import Path

from verify_nexus_floor_slope_position_sh2 import BuilderMachine
from verify_nexus_title_camera_sh2 import BASE, CODE, DM_HASH, signed


class Geometry(C.Structure):
    _fields_ = [("vertices", (C.c_int32 * 3) * 4), ("face", C.c_uint16 * 6)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("ram", type=Path)
    parser.add_argument("native_library", type=Path)
    args = parser.parse_args()
    dm, ram = args.dm.read_bytes(), args.ram.read_bytes()
    if hashlib.sha256(dm).hexdigest() != DM_HASH or len(ram) != 0x100000:
        raise ValueError("Invalid input identity or size")
    start, end = 0x0601aec6, 0x0601afea
    if ram[start-BASE:end-BASE] != dm[start-CODE:end-CODE]:
        raise ValueError("Retail geometry builder differs")
    native = C.CDLL(str(args.native_library.resolve())).nexus_v1_floor_texture_geometry
    native.argtypes = [C.c_void_p, C.POINTER(Geometry)]
    native.restype = C.c_int
    rng = random.Random(1746)
    temporary, face, vertices, stack = 0x060fd000, 0x060fd100, 0x060fd200, 0x060fe000
    for i in range(260):
        source = bytearray(rng.randrange(256) for _ in range(24))
        source[4:6] = b"\x00\x02"
        if i < 4:
            source[12:16] = (0, 0x7fff0000, 0x80007fff, 0xffffffff)[i].to_bytes(4, "big")
        machine = BuilderMachine(ram)
        for j, byte in enumerate(source):
            machine.write(temporary+j, 1, byte)
        machine.r[4], machine.r[5], machine.r[7] = face, vertices, 0
        machine.r[0] = 1  # 0601aec2 initializes the second face index.
        machine.r[12], machine.r[14], machine.r[15] = 2, temporary, stack
        machine.run(0x0601aec6, {0x0601afea})
        expected = [[signed(machine.read(vertices + 12*v + 4*c, 4), 32)
                     for c in range(3)] for v in range(4)]
        words = [machine.read(face + 2*j, 2) for j in range(6)]
        result = Geometry()
        if (not native(C.create_string_buffer(bytes(source)), C.byref(result)) or
                [list(v) for v in result.vertices] != expected or list(result.face) != words):
            raise ValueError(f"Geometry differs in case {i}: "
                             f"{[list(v) for v in result.vertices]} {list(result.face)} vs {expected} {words}")
    before = bytes(result)
    source[5] = 4
    if native(C.create_string_buffer(bytes(source)), C.byref(result)) or bytes(result) != before:
        raise ValueError("Unsupported texture kind was not rejected atomically")
    print("PASS: 260 floor texture geometries match retail SH-2")


if __name__ == "__main__":
    main()
