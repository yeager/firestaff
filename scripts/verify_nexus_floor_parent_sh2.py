#!/usr/bin/env python3
"""Verify the retail index-zero floor texture parent lookup."""
import argparse
import ctypes as C
import hashlib
from pathlib import Path

from verify_nexus_floor_slope_position_sh2 import BuilderMachine
from verify_nexus_title_camera_sh2 import BASE, CODE, DM_HASH, signed, MASK


class ParentMachine(BuilderMachine):
    def plain(self, pc):
        op = self.read(pc, 2)
        if op & 0xf00f == 0x200f:  # MULS.W Rm,Rn
            n, m = (op >> 8) & 15, (op >> 4) & 15
            self.macl = (signed(self.r[n] & 0xffff, 16) *
                         signed(self.r[m] & 0xffff, 16)) & MASK
        else:
            super().plain(pc)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("ram", type=Path)
    parser.add_argument("library", type=Path)
    args = parser.parse_args()
    dm, ram = args.dm.read_bytes(), args.ram.read_bytes()
    if hashlib.sha256(dm).hexdigest() != DM_HASH or len(ram) != 0x100000:
        raise ValueError("Invalid source identity")
    for start, end in ((0x06013bb8, 0x06013bd8), (0x060168fc, 0x0601690e),
                       (0x0601697c, 0x06016980), (0x06013c3c, 0x06013c40)):
        if ram[start-BASE:end-BASE] != dm[start-CODE:end-CODE]:
            raise ValueError("Retail instructions differ")
    if dm[0x3bc0:0x3bc4] != bytes.fromhex("430be400") or int.from_bytes(
            dm[0x3c3c:0x3c40], "big") != 0x060168fc:
        raise ValueError("Index-zero call changed")
    machine = ParentMachine(ram)
    machine.r[4], machine.r[15], machine.pr = 0, 0x060fe000, 0x060ff100
    machine.run(0x060168fc, {0x0601690a})
    machine.plain(0x0601690c)  # RTS delay slot restores MACL.
    native = C.CDLL(str(args.library.resolve())).nexus_v1_floor_texture_default_parent
    native.argtypes = [C.c_void_p, C.c_size_t, C.c_void_p, C.c_size_t, C.c_int,
                       C.POINTER(C.c_uint32)]
    native.restype = C.c_int
    source, memory = C.create_string_buffer(dm), C.create_string_buffer(ram)
    result = C.c_uint32()
    if not native(source, len(dm), memory, len(ram), 1, C.byref(result)) or result.value != machine.r[0]:
        raise ValueError("Native parent differs from SH-2")
    corrupted = bytearray(ram)
    corrupted[0x168fc] ^= 1
    result.value = 123
    if native(source, len(dm), C.create_string_buffer(bytes(corrupted)), len(ram), 1,
              C.byref(result)) or result.value != 123:
        raise ValueError("Modified code was accepted")
    print(f"PASS: retail index-zero parent {machine.r[0]:08x}")


if __name__ == "__main__":
    main()
