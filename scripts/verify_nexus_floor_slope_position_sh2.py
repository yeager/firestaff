#!/usr/bin/env python3
"""Verify floor slope positions by executing the retail SH-2 helper calls."""
import argparse
import ctypes as C
import hashlib
import random
from pathlib import Path

from verify_nexus_floor_slope_angle_sh2 import AngleMachine, MASK
from verify_nexus_title_camera_sh2 import BASE, CODE, DM_HASH, signed


class BuilderMachine(AngleMachine):
    def __init__(self, ram):
        super().__init__(ram)
        self.mach = self.macl = 0

    def plain(self, pc):
        op = self.read(pc, 2)
        n, m = (op >> 8) & 15, (op >> 4) & 15
        r = self.r
        if op & 0xf0ff == 0x000a:
            r[n] = self.mach
        elif op & 0xf0ff == 0x001a:
            r[n] = self.macl
        elif op & 0xf0ff == 0x400a:
            self.mach = r[n]
        elif op & 0xf0ff == 0x401a:
            self.macl = r[n]
        elif op == 0x4f12:  # STS.L MACL,@-R15
            r[15] = (r[15] - 4) & MASK
            self.write(r[15], 4, self.macl)
        elif op == 0x4f16:  # LDS.L @R15+,MACL
            self.macl = self.read(r[15], 4)
            r[15] = (r[15] + 4) & MASK
        elif op & 0xf00f == 0x0007:  # MUL.L
            self.macl = (r[n] * r[m]) & MASK
        elif op & 0xf0ff == 0x402a:
            self.pr = r[n]
        elif op & 0xf00f == 0x300d:  # DMULS.L
            product = signed(r[n], 32) * signed(r[m], 32)
            self.mach, self.macl = (product >> 32) & MASK, product & MASK
        elif op & 0xf00f == 0x200d:  # XTRCT
            r[n] = ((r[m] << 16) | (r[n] >> 16)) & MASK
        elif op & 0xf00f == 0x6009:  # SWAP.W
            r[n] = ((r[m] << 16) | (r[m] >> 16)) & MASK
        elif op & 0xf00f == 0x6008:  # SWAP.B
            r[n] = (r[m] & 0xffff0000) | ((r[m] & 255) << 8) | ((r[m] >> 8) & 255)
        elif op & 0xf00f == 0x0005:  # MOV.W Rm,@(R0,Rn)
            self.write((r[0] + r[n]) & MASK, 2, r[m])
        elif op & 0xff00 == 0xcb00:  # OR #imm,R0
            r[0] |= op & 255
        elif op & 0xf0ff in (0x4001, 0x4021):  # SHLR, SHAR
            self.t = bool(r[n] & 1)
            r[n] = ((signed(r[n], 32) if op & 0xf0ff == 0x4021 else r[n]) >> 1) & MASK
        else:
            super().plain(pc)

    def build(self, start, stop):
        pc = start
        for _ in range(512):
            if pc == stop:
                return
            op = self.read(pc, 2)
            high = op >> 8
            if op & 0xf0ff == 0x400b:  # JSR
                target = self.r[(op >> 8) & 15]
                self.pr = pc + 4
                self.plain(pc + 2)
                pc = target
            elif op == 0x000b:  # RTS
                target = self.pr
                self.plain(pc + 2)
                pc = target
            elif high in (0x89, 0x8b, 0x8d, 0x8f):
                taken = self.t if high in (0x89, 0x8d) else not self.t
                target = (pc + 4 + signed(op & 255, 8) * 2) & MASK if taken else \
                    pc + (4 if high in (0x8d, 0x8f) else 2)
                if high in (0x8d, 0x8f):
                    self.plain(pc + 2)
                pc = target
            elif op >> 12 == 0xa:
                target = (pc + 4 + signed(op & 4095, 12) * 2) & MASK
                self.plain(pc + 2)
                pc = target
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("Instruction budget exceeded")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("ram", type=Path)
    parser.add_argument("native_library", type=Path)
    args = parser.parse_args()
    dm, ram = args.dm.read_bytes(), args.ram.read_bytes()
    if hashlib.sha256(dm).hexdigest() != DM_HASH or len(ram) != 0x100000:
        raise ValueError("Invalid input identity or size")
    for start, end in ((0x0601393c, 0x0601395e), (0x060139f8, 0x06013a18),
                       (0x06013a40, 0x06013ac0), (0x060873b0, 0x0608745c),
                       (0x0608845e, 0x06088910)):
        if ram[start-BASE:end-BASE] != dm[start-CODE:end-CODE]:
            raise ValueError("Retail builder code differs")
    native = C.CDLL(str(args.native_library.resolve())).nexus_v1_floor_texture_node_position_slope
    native.argtypes = [C.c_void_p, C.c_size_t, C.c_void_p, C.c_uint, C.c_uint,
                       C.c_void_p, C.c_void_p, C.POINTER(C.c_int32), C.POINTER(C.c_uint16)]
    native.restype = C.c_int
    source = C.create_string_buffer(dm)
    rng = random.Random(13888)
    for i in range(256):
        machine = BuilderMachine(ram)
        node = bytearray(24)
        node[:4] = rng.randrange(65536).to_bytes(2, "big") + rng.randrange(65536).to_bytes(2, "big")
        node[4:6] = b"\x00\x02"
        gx, gz = rng.randrange(64), rng.randrange(64)
        cell, bound = bytearray(8), bytearray(48)
        cell[1] = 0x20 | (0x10 if i & 1 else 0)
        base, rise = rng.randrange(1 << 32), rng.randrange(-0x80000, 0x80001)
        bound[4:8] = base.to_bytes(4, "big")
        edge = 40 if cell[1] & 0x10 else 16
        bound[edge:edge+4] = ((base + rise) & MASK).to_bytes(4, "big")
        cell_addr, bound_addr, stack, dest = 0x060fd000, 0x060fd100, 0x060fe000, 0x060fc000
        for address, data in ((cell_addr, cell), (bound_addr, bound)):
            for j, byte in enumerate(data):
                machine.write(address + j, 1, byte)
        machine.write(stack + 32, 4, int.from_bytes(node[:4], "big"))
        machine.write(stack + 8, 4, gx)
        machine.write(stack + 12, 4, gz)
        machine.r[15], machine.r[14], machine.r[10] = stack, dest, 0
        machine.run(0x060139f8, {0x06013a18})
        temporary = stack + 56
        machine.r[4], machine.r[5] = rise & MASK, 0x14000
        machine.run(0x0608845e, {0x06088504})
        rotation = machine.r[0] & 65535
        machine.r[8], machine.r[9], machine.r[11], machine.r[12] = (
            cell_addr, rotation, bound_addr, temporary)
        machine.build(0x06013a40, 0x06013ac0)
        angle_offset = 4 if cell[1] & 0x10 else 8
        if machine.read(dest + angle_offset, 2) != rotation:
            raise ValueError("Builder rotation store differs")
        machine.run(0x06013ac0, {0x06013afa})
        expected = [signed(machine.read(dest + j, 4), 32) for j in (12, 16, 20)]
        xyz, angle = (C.c_int32 * 3)(), C.c_uint16()
        if (not native(source, len(dm), C.create_string_buffer(bytes(node)), gx, gz,
                       C.create_string_buffer(bytes(cell)), C.create_string_buffer(bytes(bound)),
                       xyz, C.byref(angle)) or list(xyz) != expected or angle.value != rotation):
            raise ValueError(f"Slope position differs for case {i}: native {list(xyz)} "
                             f"angle {angle.value}, retail {expected} angle {rotation}, rise {rise}")
    node, cell, bound = bytearray(24), bytearray(8), bytearray(48)
    node[5], cell[1] = 2, 0x20
    bound[16:20] = (0x7fffffff).to_bytes(4, "big")
    xyz, angle = (C.c_int32 * 3)(1, 2, 3), C.c_uint16(123)
    if (native(source, len(dm), C.create_string_buffer(bytes(node)), 0, 0,
               C.create_string_buffer(bytes(cell)), C.create_string_buffer(bytes(bound)),
               xyz, C.byref(angle)) or list(xyz) != [1, 2, 3] or angle.value != 123):
        raise ValueError("A zero cosine was not rejected atomically")
    print("PASS: 256 sloped positions match retail SH-2 calls and division")


if __name__ == "__main__":
    main()
