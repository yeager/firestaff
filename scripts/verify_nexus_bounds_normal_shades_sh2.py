#!/usr/bin/env python3
"""Compare the normal-lighting batch with retail 0608EFB8 instructions."""
import argparse
import ctypes
import hashlib
from pathlib import Path

from verify_nexus_scene_bounds_transform_sh2 import DispatchMachine
from verify_nexus_title_camera_sh2 import BASE, DM_HASH

RAM_HASH = "c3278e328ec0278b73aaa48819ef74194ea29f32a0b8705b9aec192ccca28ab3"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("ram", type=Path)
    parser.add_argument("library", type=Path)
    args = parser.parse_args()
    dm, ram = args.dm.read_bytes(), args.ram.read_bytes()
    if hashlib.sha256(dm).hexdigest() != DM_HASH or hashlib.sha256(ram).hexdigest() != RAM_HASH:
        raise ValueError("Input identity mismatch")
    if ram[0x8efb8:0x8f040] != dm[0x7efb8:0x7f040]:
        raise ValueError("Retail lighting instructions differ")
    def read(address, size=4):
        offset = address - BASE
        if not 0 <= offset <= len(ram) - size:
            raise ValueError("Unmapped retail input")
        return int.from_bytes(ram[offset:offset+size], "big")
    mesh = read(0x06067634 + 24)
    source, count = read(mesh + 20), read(mesh + 6, 2)
    if count != 121 or source != 0x060700b4:
        raise ValueError("Unexpected retail mesh")
    node, context, output, stack = 0x060ff000, 0x060ff100, 0x060ff200, 0x060ff800
    matrix, direction, return_pc = 0x06096a18, 0x06097070, 0x060ff900
    seed = bytearray(ram)
    def store(address, value):
        seed[address-BASE:address-BASE+4] = value.to_bytes(4, "big")
    for address, value in ((node, count), (node+20, source), (node+36, output),
                           (context+64, matrix), (stack, count)):
        store(address, value)
    machine = DispatchMachine(seed)
    machine.r[4:8] = [matrix, source, output, direction]
    machine.r[15], machine.pr = stack, return_pc
    machine.dispatch(0x0608efb8, return_pc)
    native = ctypes.CDLL(str(args.library.resolve())).nexus_v1_scene_bounds_normal_shades
    native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int] + [ctypes.c_uint32]*3
    native.restype = ctypes.c_int
    dest = ctypes.create_string_buffer(bytes(seed), len(seed))
    expected = bytes(machine.read(output+i*4, 4).to_bytes(4, "big") for i in ()) if False else \
        b"".join(machine.read(output+i*4, 4).to_bytes(4, "big") for i in range(count))
    if not native(dest, len(seed), 1, node, context, direction) or \
            dest.raw[output-BASE:output-BASE+4*count] != expected:
        raise ValueError("Native lighting differs from retail SH-2")
    if dest.raw[:output-BASE] != seed[:output-BASE] or \
            dest.raw[output-BASE+4*count:] != seed[output-BASE+4*count:]:
        raise ValueError("Native lighting changed unrelated RAM")
    print(f"PASS: {count} retail normal lighting values match SH-2")


if __name__ == "__main__":
    main()
