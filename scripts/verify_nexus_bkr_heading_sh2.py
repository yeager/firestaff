#!/usr/bin/env python3
"""Verify the bounded retail Continue heading transfer into the actor record."""
import argparse
import hashlib
from pathlib import Path

from verify_nexus_title_camera_sh2 import BASE, CODE, DM_HASH, signed
from verify_nexus_title_setup_sh2 import SetupMachine

RAM_HASH = "0b291617ea45de5291676e0e326e7eb9d215bebc3d5d4efe1f9b3bd9877c1f1f"
TUPLE = 0x06064544
SLOT = 0x060746c0
ACTOR = 0x060792b0


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("ram", type=Path)
    args = parser.parse_args()
    dm, ram = args.dm.read_bytes(), args.ram.read_bytes()
    if (hashlib.sha256(dm).hexdigest() != DM_HASH or
            hashlib.sha256(ram).hexdigest() != RAM_HASH or len(ram) != 0x100000):
        raise ValueError("Input identity mismatch")
    for start, end in ((0x06021092, 0x0602109a), (0x0601f584, 0x0601f5a0),
                       (0x06018890, 0x060188cc), (0x06018930, 0x06018960)):
        if ram[start-BASE:end-BASE] != dm[start-CODE:end-CODE]:
            raise ValueError(f"Code differs at {start:08x}")
    captured = int.from_bytes(ram[TUPLE+2-BASE:TUPLE+4-BASE], "big")
    if captured != 0x4000 or int.from_bytes(ram[ACTOR+14-BASE:ACTOR+16-BASE], "big") != captured:
        raise ValueError("Captured heading differs")
    for heading in (captured, 0, 0x1234, 0x8000, 0xffff):
        m = SetupMachine(ram)
        m.write(TUPLE+2, 2, heading)
        m.r[14], m.r[15], m.r[4] = TUPLE, 0x060ff000, 0x060ff200
        m.run(0x06021092, {0x06021096})
        m.plain(0x06021098)  # JSR delay slot loads the heading into R5.
        if m.r[3] != 0x0601f584 or m.r[5] != (signed(heading, 16) & 0xffffffff):
            raise ValueError("Continue callback arguments differ")
        m.pr = 0x0602109a
        m.run(0x0601f584, {0x0601f59c})
        m.plain(0x0601f59e)
        if (m.r[3], m.r[4], m.r[5], m.r[6]) != (
                0x06018890, 0, 0x060ff200, signed(heading, 16) & 0xffffffff):
            raise ValueError("Allocator arguments differ")
        m.run(0x06018890, {0x060188c8})
        if (m.r[4], m.r[6], m.r[7]) != (SLOT, 0, signed(heading, 16) & 0xffffffff):
            raise ValueError("Slot initializer arguments differ")
        m.run(0x06018930, {0x06018960})
        if m.read(SLOT+16, 2) != heading:
            raise ValueError("Slot heading differs")
    print("PASS: captured Continue heading and four controlled inputs reach the slot word")
    print("Allocator calls are bounded; their indirect effects are outside this check.")


if __name__ == "__main__":
    main()
