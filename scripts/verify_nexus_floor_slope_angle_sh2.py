#!/usr/bin/env python3
"""Compare Nexus floor slope angles with the retail SH-2 builder and divider."""
import argparse
import ctypes as C
import hashlib
import random
from pathlib import Path

from verify_nexus_floor_texture_node_sh2 import FloorMachine
from verify_nexus_title_camera_sh2 import BASE, CODE, DM_HASH, signed

DIV = 0xffffff00
MASK = 0xffffffff


class AngleMachine(FloorMachine):
    """Execute the retail arctangent with the SH-2 signed division registers."""

    def __init__(self, ram):
        super().__init__(ram)
        self.divisor = self.high = self.quotient = 0

    def read(self, address, size):
        if address == DIV + 20 and size == 4:
            return self.quotient
        return super().read(address, size)

    def write(self, address, size, value):
        if size == 4 and address in (DIV, DIV + 16, DIV + 20):
            value &= MASK
            if address == DIV:
                self.divisor = signed(value, 32)
            elif address == DIV + 16:
                self.high = value
            else:
                dividend = signed((self.high << 32) | value, 64)
                if not self.divisor:
                    raise ValueError("Unexpected division by zero")
                quotient = abs(dividend) // abs(self.divisor)
                if (dividend < 0) != (self.divisor < 0):
                    quotient = -quotient
                if not -(1 << 31) <= quotient < (1 << 31):
                    raise ValueError("Unexpected division overflow")
                self.quotient = quotient & MASK
            return
        super().write(address, size, value)

    def plain(self, pc):
        op = self.read(pc, 2)
        n, m = (op >> 8) & 15, (op >> 4) & 15
        r = self.r
        if op & 0xf0ff == 0x002a:  # STS PR,Rn
            r[n] = self.pr
        elif op & 0xf00f == 0x600b:  # NEG
            r[n] = -r[m] & MASK
        elif op & 0xf0ff == 0x4010:  # DT
            r[n] = (r[n] - 1) & MASK
            self.t = r[n] == 0
        elif op & 0xf00f == 0x3006:  # CMP/HI
            self.t = r[n] > r[m]
        elif op & 0xf0ff in (0x4009, 0x4019, 0x4029):
            r[n] >>= {0x4009: 2, 0x4019: 8, 0x4029: 16}[op & 0xf0ff]
        elif op & 0xf0ff in (0x4018, 0x4028):
            r[n] = (r[n] << (8 if op & 0xf0ff == 0x4018 else 16)) & MASK
        elif op & 0xff00 == 0xc700:  # MOVA
            r[0] = ((pc + 4) & ~3) + (op & 255) * 4
        else:
            super().plain(pc)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("ram", type=Path)
    parser.add_argument("native_library", type=Path)
    args = parser.parse_args()
    dm, ram = args.dm.read_bytes(), args.ram.read_bytes()
    if hashlib.sha256(dm).hexdigest() != DM_HASH or len(ram) != 0x100000:
        raise ValueError("Invalid input identity or size")
    for start, end in ((0x0601393c, 0x0601395e), (0x0608845e, 0x06088910)):
        if ram[start-BASE:end-BASE] != dm[start-CODE:end-CODE]:
            raise ValueError("Retail slope code or table differs")
    native = C.CDLL(str(args.native_library.resolve())).nexus_v1_floor_texture_slope_angle
    native.argtypes = [C.c_void_p, C.c_size_t, C.c_void_p, C.c_void_p, C.POINTER(C.c_uint16)]
    native.restype = C.c_int
    source = C.create_string_buffer(dm)
    rng = random.Random(82)
    values = [0, 1, -1, 0x13fff, -0x13fff, 0x14000, -0x14000,
              0x14001, -0x14001, 0x7fffffff, -0x7fffffff]
    values += [rng.randrange(-0x7fffffff, 0x80000000) for _ in range(500)]
    for i, rise in enumerate(values):
        machine = AngleMachine(ram)
        cell, bound = bytearray(8), bytearray(48)
        cell[1] = 0x20 | (0x10 if i & 1 else 0)
        base = rng.randrange(1 << 32)
        far = (base + rise) & MASK
        bound[4:8] = base.to_bytes(4, "big")
        edge = 40 if cell[1] & 0x10 else 16
        bound[edge:edge+4] = far.to_bytes(4, "big")
        cell_addr, bound_addr = 0x060fd000, 0x060fd100
        for address, data in ((cell_addr, cell), (bound_addr, bound)):
            for j, byte in enumerate(data):
                machine.write(address + j, 1, byte)
        machine.r[8], machine.r[11] = cell_addr, bound_addr
        machine.run(0x0601393c, {0x06013958})
        if machine.r[4] != rise & MASK or machine.r[5] != 0x14000:
            raise ValueError("Slope edge selection differs")
        machine.run(0x0608845e, {0x06088504})
        expected = machine.r[0] & 0xffff
        angle = C.c_uint16()
        if not native(source, len(dm), C.create_string_buffer(bytes(cell)),
                      C.create_string_buffer(bytes(bound)), C.byref(angle)) or angle.value != expected:
            raise ValueError(f"Slope angle differs for rise {rise}")
    angle = C.c_uint16(123)
    cell[1] = 0
    if native(source, len(dm), C.create_string_buffer(bytes(cell)),
              C.create_string_buffer(bytes(bound)), C.byref(angle)) or angle.value != 123:
        raise ValueError("Flat cell was not rejected atomically")
    print("PASS: 511 slope angles match the retail SH-2 builder and division")


if __name__ == "__main__":
    main()
