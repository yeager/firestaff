#!/usr/bin/env python3
"""Verify the private System Card 3 spans used by the AD_READ VDC path."""
import hashlib
import os
from pathlib import Path

# Hashes authenticate source spans without distributing firmware bytes.
SPANS = [
    (0xe036, 0xe039, "feb58ca9711e42ec859beebaa8cf7c8b5fe57cfd69cc98cf2645c3098eb60fe4"),
    (0xf407, 0xf46b, "0958ab9ced52f263732d1378c54868106109ec38092f2cfc0d7797f77050ab79"),
    (0xf6db, 0xf6f5, "58dcbf6f0542148e30ed786f080e73dd8140ded900b831af3aa3402052d3b4b4"),
    (0xf6f5, 0xf6ff, "7ce762442867c68c5728f59c9eda3063785b751a5843778f6de67d24c83d8d09"),
    (0xf6ff, 0xf710, "2adc9945a48ef896c9b6ce758bdc15d34c31325053b3c9037bc7119f80f2ca3c"),
    (0xf725, 0xf730, "e7ab8d6dc3907458d1cec08c7f46b7441bd49ec4cc4bbf438e81f9c0337441a2"),
    (0xf337, 0xf347, "50a3a86a570b8b2dd1caefe23445804f7c6ac82ee492295dab2948ef78407c05"),
    (0xf3fe, 0xf407, "220ea3df41ad3dc64b8dee6e8413fa49ecc3dece011f089dc0945e1a0b471777"),
]


def main():
    path = os.environ.get("FIRESTAFF_THERON_SYSCARD3_RAW")
    if not path:
        print("SKIP: private System Card 3 firmware not staged")
        return 77
    data = Path(path).read_bytes()
    if len(data) != 262656 or hashlib.md5(data).hexdigest() != "ff1a674273fe3540ccef576376407d1d":
        raise ValueError("Unexpected System Card 3 identity")

    def read(address, size):
        start = 512 + address - 0xe000
        return data[start:start + size]

    for lo, hi, digest in SPANS:
        if hashlib.sha256(read(lo, hi - lo)).hexdigest() != digest:
            raise ValueError(f"Unexpected BIOS span {lo:04x}")

    # Check the entry, nested calls and loop branches used by the native owner.
    def absolute(pc, opcode, target):
        raw = read(pc, 3)
        if raw[0] != opcode or int.from_bytes(raw[1:], "little") != target:
            raise ValueError(f"Unexpected absolute instruction at {pc:04x}")

    def relative(pc, opcode, target):
        raw = read(pc, 2)
        displacement = int.from_bytes(raw[1:], "little", signed=True)
        if raw[0] != opcode or pc + 2 + displacement != target:
            raise ValueError(f"Unexpected relative instruction at {pc:04x}")

    for pc, target in [(0xe036, 0xf407), (0xf407, 0xf6db), (0xf410, 0xf729),
                       (0xf413, 0xf6ff), (0xf444, 0xf6f5), (0xf6f5, 0xf337)]:
        absolute(pc, 0x4c if pc == 0xe036 else 0x20, target)
    # HuC6280 BSR uses a signed displacement from the following instruction.
    for pc, target in [(0xf416, 0xf3fe), (0xf44e, 0xf3fe)]:
        relative(pc, 0x44, target)
    for pc, op, target in [(0xf40a, 0xd0, 0xf407), (0xf41a, 0xf0, 0xf423),
                           (0xf41e, 0xf0, 0xf43d), (0xf429, 0xd0, 0xf42d),
                           (0xf42f, 0xd0, 0xf433), (0xf439, 0xd0, 0xf423),
                           (0xf464, 0xd0, 0xf44e),
                           (0xf6e0, 0xd0, 0xf6e7), (0xf6ed, 0xd0, 0xf6f4),
                           (0xf401, 0x30, 0xf3fe), (0xf70a, 0xd0, 0xf709)]:
        relative(pc, op, target)
    relative(0xf423, 0x44, 0xf3fe)
    if read(0xf425, 2) != bytes([0x92, 0xfa]) or read(0xf43b, 2) != bytes([0x62, 0x60]):
        raise ValueError("Unexpected direct transfer/return")
    if read(0xf43d, 2) != bytes([0xa9, 0x00]) or read(0xf469, 1) != bytes([0x62]):
        raise ValueError("Unexpected LDA/CLA")
    print("PASS: authentic System Card 3 AD_READ VDC/RAM source spans")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
