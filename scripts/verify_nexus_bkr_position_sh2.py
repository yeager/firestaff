#!/usr/bin/env python3
"""Compare the Continue position argument copy with authenticated SH-2 code."""
import argparse
import ctypes
import hashlib
from pathlib import Path

from verify_nexus_title_start_sh2 import BASE, CODE, DM_HASH, TitleMachine

RAM_HASH = "1782568a03e5afa7ff999116b51bef7e435bffdb65f95466c57d51e6255eccda"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("ram", type=Path)
    parser.add_argument("--native-library", type=Path, required=True)
    args = parser.parse_args()
    dm, ram = args.dm.read_bytes(), args.ram.read_bytes()
    if (hashlib.sha256(dm).hexdigest() != DM_HASH or
            hashlib.sha256(ram).hexdigest() != RAM_HASH or len(ram) != 0x100000):
        raise ValueError("Unexpected source identity")
    for start, end in ((0x06021076, 0x06021092), (0x06021128, 0x0602112c)):
        if ram[start-BASE:end-BASE] != dm[start-CODE:end-CODE]:
            raise ValueError("Active code or literal differs from DM.BIN")
    literal = int.from_bytes(dm[0x11128:0x1112c], "big", signed=True)
    native = ctypes.CDLL(str(args.native_library.resolve())).nexus_v1_saturn_position_argument
    ptr, size = ctypes.c_void_p, ctypes.c_size_t
    native.argtypes = [ptr, size, ctypes.c_int32, ptr, size]
    native.restype = ctypes.c_int
    control_offset, stack_offset = 0x64544, 0xff004
    for seed in (None, 0x00, 0x5a, 0xff):
        machine = TitleMachine(bytearray(ram))
        if seed is not None:
            for i in range(20):
                machine.write(BASE + stack_offset + i, 1, seed)
        control = ram[control_offset:control_offset+20]
        machine.r[14], machine.r[15] = BASE + control_offset, BASE + stack_offset - 4
        initial = bytes(machine.read(BASE + stack_offset + i, 1) for i in range(20))
        machine.run(0x06021076, {0x06021092})
        expected = bytes(machine.read(BASE + stack_offset + i, 1) for i in range(20))
        source = ctypes.create_string_buffer(control, 20)
        result = ctypes.create_string_buffer(initial, 20)
        if not native(source, 20, literal, result, 20) or result.raw != expected:
            raise ValueError("Native position argument differs from SH-2")
    print("PASS: captured Continue control and three stack seeds match SH-2")


if __name__ == "__main__":
    main()
