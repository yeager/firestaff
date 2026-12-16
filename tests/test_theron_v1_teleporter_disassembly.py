#!/usr/bin/env python3
"""Check the JP/US teleporter source projection against private original BINs."""
import hashlib
import os
from pathlib import Path

EDITIONS = {
    "JP": ("FIRESTAFF_THERON_TRACK02_JP_RAW",
           "b7afb338ad31be1025b53f9aff12d73a", 0x81800, (0x53A9, 0x53B0, 0x45DD)),
    "US": ("FIRESTAFF_THERON_TRACK02_RAW",
           "f23601102138f87c33025877767ebf76", 0x82000, (0x53AB, 0x53B2, 0x45E3)),
}


def verify(path, md5, base, helpers):
    raw = Path(path).read_bytes()
    if hashlib.md5(raw).hexdigest() != md5 or len(raw) % 2352:
        raise ValueError(f"Unexpected original Track 02 identity: {path}")

    def byte(pc):
        offset = base + pc
        return raw[(offset // 2048) * 2352 + 16 + offset % 2048]

    def word(pc):
        return byte(pc) | byte(pc + 1) << 8

    def instruction(pc, opcode, operand):
        if byte(pc) != opcode or word(pc + 1) != operand:
            raise ValueError(f"Unexpected instruction at ${pc:04X}")

    if tuple(byte(0xC203 + i) for i in range(4)) != (0xA9, 2, 0x85, 0xB3):
        raise ValueError("Party mask initialization changed")
    if tuple(byte(0xC233 + i) for i in range(8)) != (0xA9, 0xE8, 0x85, 0xB8, 0xA9, 3, 0x85, 0xB9):
        raise ValueError("Chain counter initialization changed")
    instruction(0xC249, 0x4C, 0xC332)
    instruction(0xC25D, 0x20, 0x5391 if base == 0x81800 else 0x5393)
    if (byte(0xC287), byte(0xC28B), byte(0xC28F),
        byte(0xC293), byte(0xC294)) != (0xE4, 0xC4, 0xC5, 0xE6, 0xA6):
        raise ValueError("Self-link comparison changed")
    if tuple(byte(0xC2AF + i) for i in range(7)) != (0x73, 0xB4, 0x20, 0x40, 0x20, 2, 0):
        raise ValueError("Party coordinate transfer changed")
    instruction(0xC2C6, 0x20, helpers[0])
    instruction(0xC2CA, 0x20, helpers[1])
    instruction(0xC2D5, 0x20, helpers[2])
    if byte(0xC2DA) != 0x80:
        raise ValueError("Expected relative branch after inline argument")
    displacement = byte(0xC2DB)
    displacement -= 256 if displacement & 0x80 else 0
    if 0xC2DC + displacement != 0xC328:
        raise ValueError("Unexpected branch destination")
    instruction(0xC32C, 0x4C, 0xC446)
    instruction(0xC32F, 0x4C, 0xC435)
    instruction(0xC443, 0x4C, 0xC23B)


def main():
    checked = 0
    for edition, (variable, md5, base, helpers) in EDITIONS.items():
        path = os.environ.get(variable)
        if not path:
            continue
        verify(path, md5, base, helpers)
        print(f"PASS: {edition} original Track 02 teleporter projection")
        checked += 1
    if not checked:
        print("SKIP: private Theron Track 02 BINs are not staged")
        return 77
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
