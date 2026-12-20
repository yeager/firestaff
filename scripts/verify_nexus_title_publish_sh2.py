#!/usr/bin/env python3
"""Verify the zero-flag title pose publication against bounded SH-2 execution."""
import argparse
import ctypes
import hashlib
from pathlib import Path

from verify_nexus_title_start_sh2 import TitleMachine
from verify_nexus_title_setup_sh2 import BASE, CODE, DM_HASH, RAM_HASHES, SLOT, signed


class PoseMachine(TitleMachine):
    def __init__(self, ram):
        super().__init__(ram)
        self.mach = self.macl = 0

    def plain(self, pc):
        op = self.read(pc, 2)
        n, m, d = (op >> 8) & 15, (op >> 4) & 15, op & 15
        if op >> 12 == 0 and d == 7:
            self.macl = (self.r[n] * self.r[m]) & 0xffffffff
        elif op >> 12 == 3 and d == 13:
            product = signed(self.r[n], 32) * signed(self.r[m], 32)
            self.mach, self.macl = (product >> 32) & 0xffffffff, product & 0xffffffff
        elif op & 0xf0ff == 0x000a:
            self.r[n] = self.mach
        elif op & 0xf0ff == 0x001a:
            self.r[n] = self.macl
        elif op & 0xf0ff == 0x400a:
            self.mach = self.r[n]
        elif op & 0xf0ff == 0x401a:
            self.macl = self.r[n]
        elif op & 0xf00f == 0x200d:
            self.r[n] = ((self.r[m] << 16) | (self.r[n] >> 16)) & 0xffffffff
        elif op in (0x4f12, 0x4f16):
            if op == 0x4f12:
                self.r[15] -= 4
                self.write(self.r[15], 4, self.macl)
            else:
                self.macl = self.read(self.r[15], 4)
                self.r[15] += 4
        else:
            super().plain(pc)

    def run_calls(self, pc, stop):
        for _ in range(512):
            if pc == stop:
                return
            op = self.read(pc, 2)
            if op & 0xf0ff == 0x400b:
                dest = self.r[(op >> 8) & 15]
                self.pr = pc + 4
                self.plain(pc + 2)
                pc = dest
            elif op == 0x000b:
                dest = self.pr
                self.plain(pc + 2)
                pc = dest
            elif op >> 8 in (0x89, 0x8b):
                taken = self.t if op >> 8 == 0x89 else not self.t
                pc = pc + 4 + signed(op & 255, 8) * 2 if taken else pc + 2
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("Instruction budget exceeded")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("ram", type=Path)
    parser.add_argument("--native-library", type=Path, required=True)
    args = parser.parse_args()
    dm, ram = args.dm.read_bytes(), args.ram.read_bytes()
    if hashlib.sha256(dm).hexdigest() != DM_HASH or hashlib.sha256(ram).hexdigest() not in RAM_HASHES:
        raise ValueError("Unexpected source identity")
    for start, end in ((0x0601f5a0, 0x0601f604), (0x0601f6c0, 0x0601f6d0),
                       (0x0601abc0, 0x0601ac24), (0x060873b0, 0x060873c2)):
        if ram[start-BASE:end-BASE] != dm[start-CODE:end-CODE]:
            raise ValueError(f"Active code differs at {start:08x}")
    lib = ctypes.CDLL(str(args.native_library.resolve()))
    ptr, size, integer = ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int
    publish = lib.nexus_v1_title_initial_pose_publish
    publish.argtypes = [ptr, size, ptr, size, integer, ctypes.c_uint32, ptr, size, ctypes.c_uint16]
    publish.restype = integer
    source = ctypes.create_string_buffer(dm)
    position_fn = lib.nexus_v1_title_initial_position
    position_fn.argtypes, position_fn.restype = [ptr, size, ptr, size, ptr, size], integer
    control_fn = lib.nexus_v1_title_initial_control
    control_fn.argtypes, control_fn.restype = [ptr, size, ptr, size], integer
    cases = []
    for seed, angle in ((0, 0x8000), (0x5a, 0), (0xff, 0xffff)):
        control = ctypes.create_string_buffer(bytes([seed]) * 20, 20)
        position = ctypes.create_string_buffer(bytes([seed]) * 20, 20)
        if not control_fn(source, len(dm), control, 20) or not position_fn(
                source, len(dm), control, 20, position, 20):
            raise ValueError("Title position rejected")
        cases.append((f"startup {seed:02x}", position.raw, angle))
    # The established retail title has a later slot position.
    cases.append(("captured title", ram[SLOT-BASE+40:SLOT-BASE+60],
                  int.from_bytes(ram[SLOT-BASE+16:SLOT-BASE+18], "big")))
    for label, raw_position, angle in cases:
        position = ctypes.create_string_buffer(raw_position, 20)
        image = bytearray(ram)
        stack = 0x060ff000
        image[stack-BASE:stack-BASE+20] = position.raw
        image[SLOT-BASE+40:SLOT-BASE+60] = position.raw
        machine = PoseMachine(image)
        machine.r[0], machine.r[13], machine.r[14], machine.r[15] = (
            SLOT, stack, 0x0606455c, stack - 0x100)
        machine.write(machine.r[15] + 4, 2, angle)
        machine.run_calls(0x0601f5a0, 0x0601f604)
        expected = bytearray(image)
        for pc, addr, width, value in machine.stores:
            if 0x0606455c <= addr < 0x06064572 or 0x060792b0 <= addr < 0x060792c4:
                offset = addr - BASE
                expected[offset:offset+width] = value.to_bytes(width, "big")
        destination = ctypes.create_string_buffer(bytes(image), len(image))
        if not publish(source, len(dm), destination, len(image), 1, SLOT, position, 20, angle):
            raise ValueError("Native pose publication rejected")
        if destination.raw != expected:
            raise ValueError(f"Native pose publication differs for {label}")
    print("PASS: title pose publication and coordinate conversion match SH-2")


if __name__ == "__main__":
    main()
