#!/usr/bin/env python3
"""Verify special floor heights against the retail SH-2 terrain lookup."""
import argparse
import ctypes as C
import hashlib
import random
from pathlib import Path

from verify_nexus_floor_slope_position_sh2 import BuilderMachine, MASK
from verify_nexus_title_camera_sh2 import BASE, CODE, DM_HASH, signed


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("ram", type=Path)
    parser.add_argument("native_library", type=Path)
    args = parser.parse_args()
    dm, ram = args.dm.read_bytes(), args.ram.read_bytes()
    if hashlib.sha256(dm).hexdigest() != DM_HASH or len(ram) != 0x100000:
        raise ValueError("Invalid input identity or size")
    for start, end in ((0x060138c4, 0x060138ec), (0x0601396e, 0x06013970),
                       (0x06019898, 0x06019924), (0x06041928, 0x06041960)):
        if ram[start-BASE:end-BASE] != dm[start-CODE:end-CODE]:
            raise ValueError("Retail terrain lookup differs")
    native = C.CDLL(str(args.native_library.resolve())).nexus_v1_floor_cell_special_height
    native.argtypes = [C.c_void_p, C.c_size_t, C.c_int, C.c_uint32,
                       C.POINTER(C.c_int), C.POINTER(C.c_int32)]
    native.restype = C.c_int
    gate = C.CDLL(str(args.native_library.resolve())).nexus_v1_floor_height_override
    gate.argtypes = native.argtypes
    gate.restype = C.c_int
    rng = random.Random(19898)
    cell, context, grid, table, output, stack = (
        0x060f0000, 0x060f0100, 0x060d0000, 0x06090000, 0x060f0200, 0x060fe000)
    for i in range(160):
        memory = bytearray(ram)

        def put(address, width, value):
            memory[address-BASE:address-BASE+width] = (value & ((1 << (width*8))-1)).to_bytes(width, "big")

        first, second = rng.randrange(4096), rng.randrange(4096)
        flags = (0, 0x40, 0x50, 0x60, 0x70, 0xe0, 0xf0)[i % 7]
        put(0x0606457c, 4, context)
        put(context + 16, 4, table)
        put(context + 20, 4, grid)
        put(cell + 2, 2, rng.randrange(65536))
        put(cell + 4, 4, (flags << 24) | (first << 12))
        put(grid + first * 8 + 2, 2, rng.randrange(65536))
        put(grid + first * 8 + 4, 4, second << 12)
        put(table + first * 24 + 8, 4, rng.randrange(1 << 32))
        put(table + second * 24 + 8, 4, rng.randrange(1 << 32))
        put(output, 4, 0x12345678)
        machine = BuilderMachine(bytes(memory))
        machine.r[4], machine.r[5], machine.r[15], machine.pr = cell, output, stack, 0x060ff100
        machine.build(0x06019898, 0x060ff100)
        status = machine.r[0]
        expected = signed(machine.read(output, 4), 32) if status else 0
        present, height = C.c_int(-1), C.c_int32(123)
        buf = (C.c_ubyte * len(memory)).from_buffer(memory)
        if (not native(buf, len(memory), 1, cell, C.byref(present), C.byref(height)) or
                present.value != status or height.value != expected):
            raise ValueError(f"Special height differs in case {i}: "
                             f"{present.value}, {height.value} vs {status}, {expected}")
        camera = 0x060f0300
        delta = (-13108, -13107, -13106, 0, 13106, 13107, 13108, 0x80000000)[i % 8]
        put(0x06064564, 4, camera)
        put(camera + 16, 4, expected + delta)
        put(stack + 4, 4, expected)
        put(stack + 52, 2, 0)
        machine = BuilderMachine(bytes(memory))
        machine.r[0], machine.r[15] = status, stack
        machine.run(0x060138c4, {0x060138ec})
        active = machine.read(stack + 52, 2)
        present, height = C.c_int(-1), C.c_int32(123)
        if (not gate(buf, len(memory), 1, cell, C.byref(present), C.byref(height)) or
                present.value != active or height.value != (expected if active else 0)):
            raise ValueError(f"Height gate differs in case {i}")
    print("PASS: 160 special terrain heights and camera gates match retail SH-2")


if __name__ == "__main__":
    main()
