#!/usr/bin/env python3
"""Verify the live Nexus descriptor bank against retail DGN and Ymir VRAM."""
import argparse
import hashlib
from pathlib import Path

HASHES = (
    "b359a89ffa344439b6d0d15de223f3211caa7725b13dfdb4461b579c48f06723",
    "81d7aa474e614f01951f4b2acc73d266d152a1777e3c1ad96319166746b989e5",
    "e5ecc531e4b5abf0747db3539ef91d930e9433dfdbd01e546c9b1def8f17322d",
)


def word(data, offset, size=2):
    if offset < 0 or offset + size > len(data):
        raise ValueError("Invalid source span")
    return int.from_bytes(data[offset:offset + size], "big")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dgn", "ram", "vram"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    dgn, ram, vram = (path.read_bytes() for path in (args.dgn, args.ram, args.vram))
    if tuple(hashlib.sha256(data).hexdigest() for data in (dgn, ram, vram)) != HASHES:
        raise ValueError("Capture identity mismatch")
    section = word(dgn, 0x14) * 2048
    base, count = word(ram, 0x49b0a), word(ram, 0x49b0c)
    texture_offset = word(ram, word(ram, 0x64630, 4) - 0x06000000)
    if (base, count, texture_offset) != (332, 122, 9) or ram[0x650be] != 255:
        raise ValueError("Unexpected live source selection")
    palettes = 0
    for index in range(count):
        source = section + index * 20
        descriptor = 0x4be44 + (base + index) * 10
        encoding = word(dgn, source + 2)
        width, height = word(dgn, source + 6), word(dgn, source + 8)
        if word(dgn, source) != index or encoding not in (8, 40):
            raise ValueError("Unexpected source descriptor")
        size = width * height * (1 if encoding == 8 else 4) // 2
        image = section + word(dgn, source + 12, 4)
        address = word(ram, descriptor) * 8
        if (word(ram, descriptor + 2) != width * 32 + height or
                word(ram, descriptor + 4) != encoding or
                vram[address:address + size] != dgn[image:image + size] or
                image + size > len(dgn) or address + size > len(vram)):
            raise ValueError(f"Image {index} differs")
        if encoding == 8:
            owner = index
            palette_id = word(dgn, source + 4)
            while (word(dgn, section + owner * 20 + 4) != palette_id or
                   not word(dgn, section + owner * 20 + 16, 4)):
                if not owner:
                    raise ValueError("Missing palette")
                owner -= 1
            palette = section + word(dgn, section + owner * 20 + 16, 4)
            address = 0x18720 + word(ram, descriptor + 6) * 32
            if vram[address:address + 32] != dgn[palette:palette + 32]:
                raise ValueError(f"Palette {index} differs")
            palettes += 1
    print(f"PASS: {count} retail images and {palettes} palettes match live VRAM")


if __name__ == "__main__":
    main()
