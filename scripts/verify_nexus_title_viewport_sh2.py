#!/usr/bin/env python3
"""Verify the bounded title viewport stores against retail SH-2 instructions."""
import argparse
import hashlib
from pathlib import Path

from verify_nexus_title_camera_sh2 import BASE, CODE, DM_HASH, MASK, signed
from verify_nexus_title_setup_sh2 import RAM_HASHES, SetupMachine


class ViewportMachine(SetupMachine):
    def plain(self, pc):
        op = self.read(pc, 2)
        n = (op >> 8) & 15
        if op & 0xf0ff == 0x4021:  # SHAR
            self.r[n] = (signed(self.r[n], 32) >> 1) & MASK
        elif op & 0xf0ff == 0x4028:  # SHLL16
            self.r[n] = (self.r[n] << 16) & MASK
        else:
            super().plain(pc)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("ram", type=Path)
    args = parser.parse_args()
    dm, ram = args.dm.read_bytes(), args.ram.read_bytes()
    if (hashlib.sha256(dm).hexdigest() != DM_HASH or
            hashlib.sha256(ram).hexdigest() not in RAM_HASHES or len(ram) != 0x100000):
        raise ValueError("Input identity mismatch")
    start, end = 0x06010fb8, 0x0601100a
    if ram[start-BASE:end-BASE] != dm[start-CODE:end-CODE]:
        raise ValueError("Viewport instructions differ")
    machine = ViewportMachine(ram)
    machine.run(start, {0x06010ffa})
    for pc, address, width, value in machine.stores:
        if not 0x060645c8 <= address <= 0x060645ff:
            raise ValueError(f"Unexpected store at {pc:08x}")
        if machine.read(address, width) != value:
            raise ValueError("Store replay differs")
    for offset, width in ((0x645c8, 4), (0x645cc, 4), (0x645d0, 4),
                          (0x645d4, 4), (0x645fc, 1), (0x645ff, 1)):
        if machine.read(BASE + offset, width) != int.from_bytes(ram[offset:offset+width], "big"):
            raise ValueError(f"Captured viewport differs at {offset:05x}")
    dispatch = ViewportMachine(ram)
    dispatch.run(0x06011000, {0x0601100c})
    if dispatch.stores != [(0x06011008, 0x0604be28, 4, 1),
                           (0x0601100a, 0x060494d4, 4, 1)]:
        raise ValueError("Title dispatcher flag stores differ")
    print("PASS: title viewport SH-2 stores match the retained capture")


if __name__ == "__main__":
    main()
