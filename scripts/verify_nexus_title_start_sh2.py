#!/usr/bin/env python3
"""Verify the title-mode-zero control and position stores against SH-2."""
import argparse
import ctypes
import hashlib
from pathlib import Path

from verify_nexus_title_setup_sh2 import BASE, CODE, DM_HASH, RAM_HASHES, SetupMachine, signed


class TitleMachine(SetupMachine):
    def plain(self, pc):
        op = self.read(pc, 2)
        if op & 0xff00 == 0x8400:
            address = self.r[(op >> 4) & 15] + (op & 15)
            self.r[0] = signed(self.read(address, 1), 8) & 0xffffffff
        else:
            super().plain(pc)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("ram", type=Path)
    parser.add_argument("--native-library", type=Path, required=True)
    args = parser.parse_args()
    dm, ram = args.dm.read_bytes(), args.ram.read_bytes()
    if hashlib.sha256(dm).hexdigest() != DM_HASH or hashlib.sha256(ram).hexdigest() not in RAM_HASHES:
        raise ValueError("Unexpected source identity")
    for start, end in ((0x060110e2, 0x06011120), (0x06021076, 0x06021092)):
        if ram[start-BASE:end-BASE] != dm[start-CODE:end-CODE]:
            raise ValueError("Active code differs from DM.BIN")
    lib = ctypes.CDLL(str(args.native_library.resolve()))
    ptr, size, integer = ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int
    control_fn = lib.nexus_v1_title_initial_control
    control_fn.argtypes, control_fn.restype = [ptr, size, ptr, size], integer
    position_fn = lib.nexus_v1_title_initial_position
    position_fn.argtypes, position_fn.restype = [ptr, size, ptr, size, ptr, size], integer
    source = ctypes.create_string_buffer(dm)
    for seed in (0x00, 0x5a, 0xff):
        image = bytearray(ram)
        control_offset, stack_offset = 0x64544, 0xff004
        image[control_offset:control_offset+20] = bytes([seed]) * 20
        image[stack_offset:stack_offset+20] = bytes([seed]) * 20
        machine = TitleMachine(image)
        machine.r[13], machine.r[14], machine.r[12] = BASE + control_offset, 0, 1
        machine.run(0x060110e2, {0x06011140})
        expected = bytes(machine.read(BASE + control_offset + i, 1) for i in range(20))
        control = ctypes.create_string_buffer(bytes(image[control_offset:control_offset+20]), 20)
        if not control_fn(source, len(dm), control, 20) or control.raw != expected:
            raise ValueError("Native title control differs from SH-2")
        # The stack caller uses the initialized control as its live input.
        image[control_offset:control_offset+20] = expected
        machine = TitleMachine(image)
        machine.r[14], machine.r[15] = BASE + control_offset, BASE + stack_offset - 4
        machine.run(0x06021076, {0x06021092})
        expected_position = bytes(machine.read(BASE + stack_offset + i, 1) for i in range(20))
        position = ctypes.create_string_buffer(bytes(image[stack_offset:stack_offset+20]), 20)
        if not position_fn(source, len(dm), control, 20, position, 20) or position.raw != expected_position:
            raise ValueError("Native title position differs from SH-2")
    print("PASS: title control and position stores match SH-2 for three retained-byte inputs")


if __name__ == "__main__":
    main()
