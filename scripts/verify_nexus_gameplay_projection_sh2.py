#!/usr/bin/env python3
"""Check the bounded gameplay projection setup against authenticated retail RAM."""
import argparse
import hashlib
import os
from pathlib import Path
import sys

from verify_nexus_title_camera_sh2 import BASE, CODE, DM_HASH, MASK, Machine, signed

RAM_HASH = "06fac81b301048a6ff958a983c463eca2222791870861653b538542ec9a0ea11"
COLD_RAM_HASH = "4142765782b892dec258901be95a7648bf9bc76ffff753421ee15a2c93812f9c"
RETURN = 0x060ff100


class ProjectionMachine(Machine):
    def plain(self, pc):
        op = self.read(pc, 2)
        n, m = (op >> 8) & 15, (op >> 4) & 15
        if op & 0xf00f == 0x3003:  # CMP/GE Rm,Rn
            self.t = signed(self.r[n], 32) >= signed(self.r[m], 32)
        elif op & 0xf0ff == 0x4028:  # SHLL16
            self.r[n] = (self.r[n] << 16) & MASK
        else:
            super().plain(pc)

    def execute(self, start, stops=(RETURN,)):
        pc = start
        for _ in range(512):
            if pc in stops:
                return
            if pc == 0x060873c4:
                # The retail helper writes the SH-2 division unit registers.
                # Model its signed 64/32 quotient at the hardware boundary.
                dividend = signed(self.r[4], 32) << 16
                divisor = signed(self.r[5], 32)
                if not divisor:
                    raise ValueError("Division by zero is outside this check")
                quotient = abs(dividend) // abs(divisor)
                self.r[0] = (-quotient if (dividend < 0) != (divisor < 0) else quotient) & MASK
                pc = self.pr
                continue
            op = self.read(pc, 2)
            n, high = (op >> 8) & 15, op >> 8
            if op & 0xf0ff in (0x400b, 0x402b):  # JSR or JMP
                target = self.r[n]
                if op & 0xff == 0x0b:
                    self.pr = pc + 4
                self.plain(pc + 2)
                pc = target
            elif op == 0x000b:
                target = self.pr
                self.plain(pc + 2)
                pc = target
            elif high in (0x89, 0x8b):
                taken = self.t if high == 0x89 else not self.t
                pc = (pc + 4 + signed(op & 255, 8) * 2) & MASK if taken else pc + 2
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("Instruction budget exceeded")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cold", action="store_true", help="use the cold-boot viewport capture")
    parser.add_argument("dm", type=Path, nargs="?", default=os.environ.get("FIRESTAFF_NEXUS_JAPANESE_DM_BIN"))
    parser.add_argument("ram", type=Path, nargs="?")
    args = parser.parse_args()
    if not args.ram:
        path = os.environ.get("FIRESTAFF_NEXUS_GAMEPLAY_COLD_PROJECTION_RAM" if args.cold
                              else "FIRESTAFF_NEXUS_GAMEPLAY_PROJECTION_RAM")
        args.ram = Path(path) if path else None
    if not args.dm or not args.ram:
        print("SKIP: authenticated gameplay projection inputs unavailable")
        return 77
    dm, ram = args.dm.read_bytes(), args.ram.read_bytes()
    if (hashlib.sha256(dm).hexdigest() != DM_HASH or
            hashlib.sha256(ram).hexdigest() != (COLD_RAM_HASH if args.cold else RAM_HASH)):
        raise ValueError("Input identity mismatch")
    for start, end in ((0x060116ba, 0x060116ce), (0x06025224, 0x06025256),
                       (0x06089644, 0x0608969e), (0x060896a0, 0x060896e6),
                       (0x060873c4, 0x060873e6)):
        if ram[start - BASE:end - BASE] != dm[start - CODE:end - CODE]:
            raise ValueError(f"Captured code differs at {start:08x}")
    machine = ProjectionMachine(ram)
    machine.r[14], machine.r[15], machine.pr = 0, 0x060ff000, RETURN
    machine.write(machine.r[15], 4, RETURN)
    machine.write(machine.r[15] + 4, 4, 0)
    machine.execute(0x06025224)
    for address, width in ((0x06049af8, 14), (0x060970ec, 16)):
        if machine.read(address, width) != int.from_bytes(ram[address - BASE:address - BASE + width], "big"):
            raise ValueError(f"Captured projection differs at {address:08x}")
    for mode, x, y in ((1, 0, 256), (2, 256, 320), (2, 0x8000, 0xffff)):
        m = ProjectionMachine(ram)
        m.write(0x060970e0, 4, mode)
        m.r[4], m.r[5], m.r[15], m.pr = x, y, 0x060ff000, RETURN
        old_scales = m.read(0x060970f4, 8)
        m.execute(0x060896a0)
        if (m.read(0x060970ec, 4), m.read(0x060970f0, 4)) != (x, y):
            raise ValueError("Dividend store mismatch")
        if mode < 2:
            if m.read(0x060970f4, 8) != old_scales:
                raise ValueError("Retained scale mismatch")
        else:
            for value, address in ((x, 0x060970f4), (y, 0x060970f8)):
                divisor = signed(value, 16)
                expected = abs(-65536000) // abs(divisor)
                expected = -expected if divisor > 0 else expected
                if m.read(address, 4) != expected & MASK:
                    raise ValueError("Signed scale mismatch")
    for mode in (0, 1, 2, 0xffff):
        m = ProjectionMachine(ram)
        m.write(0x060970ec, 4, 0x8000)
        m.write(0x060970f0, 4, 0xffff)
        m.r[4], m.r[5], m.r[6], m.r[15], m.pr = mode, (-123) & MASK, (-1) & MASK, 0x060ff000, RETURN
        m.execute(0x06089644)
        expected = (mode, (-123 if mode else -0x80000000), (-1 if mode else 0x7fffffff),
                    (2000 if mode >= 2 else 0), (65536000 if mode >= 2 else 0))
        actual = tuple(signed(m.read(a, 4), 32) for a in
                       (0x060970e0, 0x060970fc, 0x06097100, 0x060970f4, 0x060970f8))
        if actual != expected or (m.read(0x060970ec, 4), m.read(0x060970f0, 4)) != (0x8000, 0xffff):
            raise ValueError("Projection mode setup mismatch")
    title = ProjectionMachine(ram)
    title.write(0x06049b04, 2, 256)
    title.write(0x060970ec, 4, 0x8000)
    title.write(0x060970f0, 4, 0xffff)
    title.r[15], title.pr = 0x060ff000, RETURN
    title.execute(0x060116ba, (0x060116ce,))
    actual = tuple(signed(title.read(a, 4), 32) for a in
                   (0x060970e0, 0x060970fc, 0x06097100, 0x060970ec, 0x060970f0,
                    0x060970f4, 0x060970f8))
    if actual != (2, -0x140000, -0x1999, 256, 256, -0x3e800, -0x3e800):
        raise ValueError("Title projection caller mismatch")
    print("PASS: captured gameplay viewport, projection setup, mode transitions and signed divisor boundaries")
    print("The division unit is modeled at its register boundary. Gameplay mode remains an explicit input.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
