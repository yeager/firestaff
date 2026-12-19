#!/usr/bin/env python3
"""Compare the bounded Nexus loader copy with the retail SH-2 routine."""

import argparse
import ctypes
import hashlib
from pathlib import Path

from verify_nexus_title_camera_sh2 import Machine, MASK, signed

LOW = 0x00200000
CODE = 0x06010000
DM_SHA = "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124"
LOW_SHA = "61611ac742487770b045559425895b93b01f15632821c7d3cd448ac12bf14dad"


class CopyMachine(Machine):
    def __init__(self, dm, low):
        super().__init__(b"")
        self.dm, self.low = dm, bytearray(low)

    def read(self, address, size):
        if LOW <= address <= LOW + len(self.low) - size:
            return int.from_bytes(self.low[address - LOW:address - LOW + size], "big")
        if CODE <= address <= CODE + len(self.dm) - size:
            return int.from_bytes(self.dm[address - CODE:address - CODE + size], "big")
        raise ValueError(f"Unmapped read {address:08x}")

    def write(self, address, size, value):
        if not LOW <= address <= LOW + len(self.low) - size:
            raise ValueError(f"Unmapped write {address:08x}")
        self.low[address - LOW:address - LOW + size] = (
            value & ((1 << (size * 8)) - 1)).to_bytes(size, "big")

    def plain(self, pc):
        op = self.read(pc, 2)
        n, m, d = (op >> 8) & 15, (op >> 4) & 15, op & 15
        r = self.r
        if op >> 12 == 3 and d == 0:
            self.t = r[n] == r[m]
        elif op >> 12 == 3 and d == 2:
            self.t = r[n] >= r[m]
        elif op >> 12 == 6 and d in (0, 4):
            address = r[m]
            r[n] = signed(self.read(address, 1), 8) & MASK
            if d == 4 and n != m:
                r[m] = (address + 1) & MASK
        elif op >> 12 == 2 and d in (0, 4):
            if d == 4:
                r[n] = (r[n] - 1) & MASK
            self.write(r[n], 1, r[m])
        else:
            super().plain(pc)

    def copy(self, destination, source, length):
        self.r[4:7] = [destination, source, length]
        self.pr = 0xFFFFFFFF
        pc = 0x06041F6C
        for _ in range(12 * length + 100):
            if pc == self.pr:
                if self.r[0] != destination:
                    raise ValueError("Unexpected return value")
                return
            op = self.read(pc, 2)
            high = op >> 8
            if high in (0x89, 0x8B, 0x8D, 0x8F):
                taken = self.t if high in (0x89, 0x8D) else not self.t
                dest = (pc + 4 + signed(op & 255, 8) * 2) if taken else pc + (
                    4 if high in (0x8D, 0x8F) else 2)
                if high in (0x8D, 0x8F):
                    self.plain(pc + 2)
                pc = dest
            elif op >> 12 == 10:
                dest = pc + 4 + signed(op & 4095, 12) * 2
                self.plain(pc + 2)
                pc = dest
            elif op == 0x000B:
                self.plain(pc + 2)
                pc = self.pr
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("Instruction budget exceeded")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("low", type=Path)
    parser.add_argument("library", type=Path)
    args = parser.parse_args()
    dm, low = args.dm.read_bytes(), args.low.read_bytes()
    if hashlib.sha256(dm).hexdigest() != DM_SHA or hashlib.sha256(low).hexdigest() != LOW_SHA:
        raise ValueError("Input identity mismatch")
    lib = ctypes.CDLL(str(args.library.resolve()))
    native = lib.nexus_v1_title_entry_state_apply_loader
    native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
                       ctypes.c_size_t, ctypes.POINTER(ctypes.c_uint32)]
    native.restype = ctypes.c_int
    for length in (0, 1, 0x8005, 0x9000):
        seed = bytearray(low)
        seed[8:12] = (2).to_bytes(4, "big")
        seed[0xC000:0xC004] = length.to_bytes(4, "big")
        machine = CopyMachine(dm, seed)
        machine.copy(LOW + 0x4000, LOW + 0xC004, length)
        ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
        state = ctypes.c_uint32(0xFFFFFFFF)
        if native(dm, len(dm), ram, len(seed), ctypes.byref(state)) != 1 or state.value != 2:
            raise ValueError("Native loader state mismatch")
        if bytes(ram) != machine.low:
            raise ValueError(f"Copy mismatch at length {length}")
    print("PASS: four derived state-two copies match retail SH-2 execution")


if __name__ == "__main__":
    main()
