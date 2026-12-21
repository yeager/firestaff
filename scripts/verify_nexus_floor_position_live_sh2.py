#!/usr/bin/env python3
"""Verify the assembled floor position path against retail SH-2 lookups."""
import argparse
import ctypes as C
import hashlib
import random
from pathlib import Path

from verify_nexus_floor_slope_position_sh2 import BuilderMachine, MASK
from verify_nexus_title_camera_sh2 import BASE, CODE, DM_HASH, signed


class Position(C.Structure):
    _fields_ = [("xyz", C.c_int32 * 3), ("rotation", C.c_uint16),
                ("rotation_offset", C.c_uint8)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("ram", type=Path)
    parser.add_argument("native_library", type=Path)
    args = parser.parse_args()
    dm, ram = args.dm.read_bytes(), args.ram.read_bytes()
    if hashlib.sha256(dm).hexdigest() != DM_HASH or len(ram) != 0x100000:
        raise ValueError("Invalid input identity or size")
    for start, end in ((0x0601aba2, 0x0601abc0), (0x0601adda, 0x0601ae14)):
        if ram[start-BASE:end-BASE] != dm[start-CODE:end-CODE]:
            raise ValueError("Retail grid lookup differs")
    library = C.CDLL(str(args.native_library.resolve()))
    native = library.nexus_v1_floor_texture_position_from_work_ram
    native.argtypes = [C.c_void_p, C.c_size_t, C.c_void_p, C.c_size_t, C.c_int,
                       C.c_uint32, C.c_void_p, C.c_uint, C.c_uint, C.POINTER(Position)]
    native.restype = C.c_int
    encode = library.nexus_v1_floor_texture_scene_node_fields
    encode.argtypes = [C.c_void_p, C.POINTER(Position), C.c_void_p]
    encode.restype = C.c_int
    source = C.create_string_buffer(dm)
    rng = random.Random(13888)
    context, parent, directory, camera = 0x060f0100, 0x060f0200, 0x060f0300, 0x060f0400
    grid, bounds, special_table = 0x060d0000, 0x06090000, 0x060e0000
    stack, dest, sentinel = 0x060fe000, 0x060fc000, 0x060ff100
    for i in range(120):
        memory = bytearray(ram)

        def put(address, width, value):
            memory[address-BASE:address-BASE+width] = (value & ((1 << (width*8))-1)).to_bytes(width, "big")

        ox, oz = rng.randrange(48), rng.randrange(48)
        width, rows = rng.randrange(1, 65-ox), rng.randrange(1, 65-oz)
        x, z = ox + rng.randrange(width), oz + rng.randrange(rows)
        index = (z-oz)*width + x-ox
        cell = grid + (z*64+x)*8
        bound = bounds + index*48
        for address, value in ((0x0606457c, context), (0x06064564, camera),
                               (0x06064640, ox), (0x06064644, oz),
                               (0x06064648, width), (0x0606464c, rows),
                               (context+16, special_table), (context+20, grid),
                               (parent+24, directory), (directory+8, bounds)):
            put(address, 4, value)
        put(context+2, 1, 64)
        flags = (0, 0x20, 0x30)[i % 3]
        put(cell+1, 1, flags)
        put(cell+2, 2, rng.randrange(65536))
        special = i % 4 == 0
        put(cell+4, 4, (0xe0 if special else 0) << 24)
        put(special_table+8, 4, 0x100000)
        put(camera+16, 4, 0x100000 + (0 if i % 8 == 0 else 0x100000))
        near = rng.randrange(-0x200000, 0x200001)
        rise = rng.randrange(-0x40000, 0x40001)
        put(bound+4, 4, near)
        put(bound+(40 if flags & 0x10 else 16), 4, near+rise)
        node = bytearray(24)
        node[:4] = rng.randrange(1 << 32).to_bytes(4, "big")
        node[5] = 2
        node[10:12] = rng.randrange(65536).to_bytes(2, "big")
        put(stack+20, 4, parent)
        put(stack+32, 4, int.from_bytes(node[:4], "big"))
        put(stack+42, 2, int.from_bytes(node[10:12], "big"))
        put(stack+8, 4, x)
        put(stack+12, 4, z)
        put(stack+52, 2, 0)
        for j in range(28):
            put(dest+j, 1, 0)
        machine = BuilderMachine(bytes(memory))
        machine.r[4], machine.r[5], machine.r[15], machine.pr = x, z, stack, sentinel
        machine.build(0x0601adda, sentinel)
        if machine.r[0] != index:
            raise ValueError("Scene index differs")
        machine.r[4], machine.r[5], machine.pr = x, z, sentinel
        machine.build(0x0601aba2, sentinel)
        if machine.r[0] != cell:
            raise ValueError("Terrain cell address differs")
        machine.r[8] = cell
        machine.write(stack+24, 4, index)
        machine.run(0x0601391c, {0x0601393c, 0x06013960})
        if machine.r[11] != bound:
            raise ValueError("Terrain bound address differs")
        machine.r[4], machine.r[5], machine.pr = cell, stack+4, sentinel
        machine.build(0x06019898, sentinel)
        machine.run(0x060138c4, {0x060138ec})
        active = machine.read(stack+52, 2)
        rotation = 0
        if flags & 0x20 and not active:
            machine.r[8], machine.r[11] = cell, bound
            machine.run(0x0601393c, {0x06013958})
            machine.run(0x0608845e, {0x06088504})
            rotation = machine.r[0] & 65535
        machine.r[15], machine.r[14], machine.r[10] = stack, dest, 0
        machine.run(0x060139f8, {0x06013a24})
        machine.r[8], machine.r[9], machine.r[11] = cell, rotation, bound
        machine.build(0x06013a24, 0x06013ac0)
        machine.run(0x06013ac0, {0x06013afa})
        expected = [signed(machine.read(dest+j, 4), 32) for j in (12, 16, 20)]
        machine.run(0x06013b2e, {0x06013b34})
        result = Position()
        buf = (C.c_ubyte * len(memory)).from_buffer(memory)
        offset = (4 if flags & 0x10 else 8) if flags & 0x20 and not active else 0
        if (not native(source, len(dm), buf, len(memory), 1, parent,
                       C.create_string_buffer(bytes(node)), x, z, C.byref(result)) or
                list(result.xyz) != expected or result.rotation != rotation or
                result.rotation_offset != offset):
            raise ValueError(f"Live position differs in case {i}: {list(result.xyz)} vs {expected}")
        encoded = C.create_string_buffer(20)
        if (not encode(C.create_string_buffer(bytes(node)), C.byref(result), encoded) or
                encoded.raw != bytes(machine.read(dest+j, 1) for j in range(4, 24))):
            raise ValueError(f"Scene node differs in case {i}: {encoded.raw.hex()} vs "
                             f"{bytes(machine.read(dest+j, 1) for j in range(28)).hex()} "
                             f"stack rotation {machine.read(stack+42, 2):04x}")
    before = bytes(result)
    for verified, parent_arg, x_arg, z_arg in ((0, parent, x, z), (1, 0, x, z),
                                              (1, parent, 64, z), (1, parent, x, 64)):
        if (native(source, len(dm), buf, len(memory), verified, parent_arg,
                   C.create_string_buffer(bytes(node)), x_arg, z_arg, C.byref(result)) or
                bytes(result) != before):
            raise ValueError("Invalid live position was not rejected atomically")
    invalid = C.create_string_buffer(20)
    before = invalid.raw
    result.rotation_offset = 3
    if encode(C.create_string_buffer(bytes(node)), C.byref(result), invalid) or invalid.raw != before:
        raise ValueError("Invalid rotation offset was not rejected atomically")
    print("PASS: 120 assembled floor positions match retail SH-2")


if __name__ == "__main__":
    main()
