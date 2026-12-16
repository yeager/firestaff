#!/usr/bin/env python3
"""Verify the per-dungeon $DB42 map-lookup projection in original media."""
import hashlib
import os
from pathlib import Path

# Width, height, X offset, Y offset, ordinal, map count.
EDITIONS = {
    "JP": ("FIRESTAFF_THERON_TRACK02_JP_RAW", "b7afb338ad31be1025b53f9aff12d73a", 0x83800, (
        (0x691D, 0x6921, 0x6925, 0x6929, 0x692D, 4),
        (0x6D50, 0x6D58, 0x6D60, 0x6D68, 0x6D70, 8),
        (0x7261, 0x7266, 0x726B, 0x7270, 0x7275, 5),
        (0x6B47, 0x6B4D, 0x6B53, 0x6B59, 0x6B5F, 6),
        (0x73CB, 0x73CE, 0x73D1, 0x73D4, 0x73D7, 3),
        (0x6860, 0x6864, 0x6868, 0x686C, 0x6870, 4),
        (0x7043, 0x7047, 0x704B, 0x704F, 0x7053, 4),
    )),
    "US": ("FIRESTAFF_THERON_TRACK02_RAW", "f23601102138f87c33025877767ebf76", 0x84000, (
        (0x68F1, 0x68F5, 0x68F9, 0x68FD, 0x6901, 4),
        (0x6B33, 0x6B3B, 0x6B43, 0x6B4B, 0x6B53, 8),
        (0x71BC, 0x71C1, 0x71C6, 0x71CB, 0x71D0, 5),
        (0x6B1B, 0x6B21, 0x6B27, 0x6B2D, 0x6B33, 6),
        (0x733C, 0x733F, 0x7342, 0x7345, 0x7348, 3),
        (0x6834, 0x6838, 0x683C, 0x6840, 0x6844, 4),
        (0x7031, 0x7035, 0x7039, 0x703D, 0x7041, 4),
    )),
}


def verify(path, digest, base, tables):
    raw = Path(path).read_bytes()
    if hashlib.md5(raw).hexdigest() != digest or len(raw) % 2352:
        raise ValueError(f"Unexpected original Track 02 identity: {path}")
    for dungeon, (width, height, xoff, yoff, ordinal, count) in enumerate(tables):
        def byte(pc):
            offset = base + dungeon * 0x40000 + pc
            return raw[(offset // 2048) * 2352 + 16 + offset % 2048]

        def expect(pc, data):
            actual = bytes(byte(pc + i) for i in range(len(data)))
            if actual != bytes(data):
                raise ValueError(f"Dungeon {dungeon + 1} unexpected bytes at ${pc:04X}")

        def indexed(pc, opcode, address):
            expect(pc, (opcode, address & 255, address >> 8))

        indexed(0xDB48, 0xBD, xoff)
        expect(0xDB4B, (0x18, 0x65, 0x32, 0x85, 0x32))
        indexed(0xDB50, 0xBD, yoff)
        expect(0xDB53, (0x18, 0x65, 0x33, 0x85, 0x33, 0x98, 0x18, 0x7D))
        expect(0xDB5B, (ordinal & 255, ordinal >> 8, 0x85, 0xC4, 0x82))
        indexed(0xDB60, 0xBD, ordinal)
        expect(0xDB63, (0xC5, 0xC4, 0xD0, 0x30, 0xA5, 0x32, 0x38))
        indexed(0xDB6A, 0xFD, xoff)
        expect(0xDB6D, (0x90, 0x28))
        indexed(0xDB6F, 0xDD, width)
        expect(0xDB72, (0xF0, 0x02, 0xB0, 0x21, 0xA5, 0x33, 0x38))
        indexed(0xDB79, 0xFD, yoff)
        expect(0xDB7C, (0x90, 0x19))
        indexed(0xDB7E, 0xDD, height)
        expect(0xDB81, (0xF0, 0x02, 0xB0, 0x12, 0xA5, 0x33, 0x38))
        indexed(0xDB88, 0xFD, yoff)
        expect(0xDB8B, (0x85, 0x33, 0xA5, 0x32, 0x38))
        indexed(0xDB90, 0xFD, xoff)
        expect(0xDB93, (0x85, 0x32, 0x8A, 0x60, 0xE8, 0xE0, count, 0xD0, 0xC4, 0xA9, 0xFF, 0x60))


def main():
    checked = 0
    for edition, (variable, digest, base, tables) in EDITIONS.items():
        if path := os.environ.get(variable):
            verify(path, digest, base, tables)
            print(f"PASS: {edition} original Track 02 map lookups")
            checked += 1
    if not checked:
        print("SKIP: private Theron Track 02 BINs are not staged")
        return 77
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
