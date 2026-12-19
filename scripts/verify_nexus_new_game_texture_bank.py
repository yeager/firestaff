#!/usr/bin/env python3
"""Verify the retail LEV01 texture bank against the pinned New Game capture."""

import argparse
import hashlib
from pathlib import Path
import subprocess

HASHES = {
    "wram-hi.bin": "06fac81b301048a6ff958a983c463eca2222791870861653b538542ec9a0ea11",
    "vdp1-vram.bin": "331a6675207f86de643ea3b7a1a8c82fed0937647734182775b33c44d93f90e7",
    "LEV01.DGN": "b359a89ffa344439b6d0d15de223f3211caa7725b13dfdb4461b579c48f06723",
}


COLD_HASHES = {
    **HASHES,
    "wram-hi.bin": "7ee271fd866611263f92e972d0e7e37ff08aebbf0f5e1b4eda451d48d3c89114",
    "vdp1-vram.bin": "24d3a7c6a21e51646eb9bff023f658562f2ecffcbe66c1793c6a3520956e3611",
}


def verified_file(path, name, hashes=HASHES):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != hashes[name]:
        raise ValueError(f"{name} does not match the pinned evidence")
    return data


def word(data, offset):
    if offset < 0 or offset + 2 > len(data):
        raise ValueError("word outside source")
    return int.from_bytes(data[offset:offset + 2], "big")


def longword(data, offset):
    return (word(data, offset) << 16) | word(data, offset + 2)


def verify(capture, dgn_path, cold_boot=False):
    hashes = COLD_HASHES if cold_boot else HASHES
    ram = verified_file(capture / "wram-hi.bin", "wram-hi.bin", hashes)
    vram = verified_file(capture / "vdp1-vram.bin", "vdp1-vram.bin", hashes)
    dgn = verified_file(dgn_path, "LEV01.DGN", hashes)
    section = word(dgn, 0x14) * 2048
    size = longword(dgn, 0x18)
    if not section or section + size > len(dgn):
        raise ValueError("invalid texture section")
    first = word(ram, 0x49B0A)
    palette_first = word(ram, 0x49B06)
    palette_base = longword(ram, 0x95218) - 0x25C00000
    if not 0 <= palette_base < len(vram):
        raise ValueError("invalid palette base")
    images = palettes = 0
    while images * 20 + 2 <= size:
        entry = section + images * 20
        if word(dgn, entry) == 0xFFFF:
            break
        if images * 20 + 20 > size or word(dgn, entry) != images:
            raise ValueError("invalid source descriptor")
        encoding = word(dgn, entry + 2)
        width, height = word(dgn, entry + 6), word(dgn, entry + 8)
        if encoding not in (8, 40) or not width or width % 8 or not height:
            raise ValueError("unsupported texture")
        length = width * height // 2 if encoding == 8 else width * height * 2
        source = longword(dgn, entry + 12)
        descriptor = 0x4BE44 + (first + images) * 10
        image = word(ram, descriptor) * 8
        if (word(ram, descriptor + 2) != ((width // 8) << 8 | height)
                or word(ram, descriptor + 4) != encoding
                or word(ram, descriptor + 8) != (length + 31) // 32
                or source + length > size
                or image + length > len(vram)
                or vram[image:image + length] != dgn[section + source:section + source + length]):
            raise ValueError(f"image {images} does not match")
        if encoding == 8:
            palette_id = word(dgn, entry + 4)
            index = images
            while True:
                palette_entry = section + index * 20
                palette_source = longword(dgn, palette_entry + 16)
                if word(dgn, palette_entry + 4) == palette_id and palette_source:
                    break
                if index == 0:
                    raise ValueError("missing source palette")
                index -= 1
            slot = word(ram, descriptor + 6)
            dest = palette_base + slot * 32
            if (slot != palette_first + palette_id or palette_source + 32 > size
                    or dest + 32 > len(vram)
                    or vram[dest:dest + 32] != dgn[section + palette_source:section + palette_source + 32]):
                raise ValueError(f"palette {images} does not match")
            palettes += 1
        images += 1
    else:
        raise ValueError("missing texture terminator")
    if (images, palettes) != (122, 119):
        raise ValueError("unexpected bank size")
    return images, palettes


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path, help="New Game control dumps directory")
    parser.add_argument("dgn", type=Path, help="Japanese retail LEV01.DGN")
    parser.add_argument("--cold-boot", action="store_true", help="use the pinned cold-boot evidence")
    parser.add_argument("--replay", type=Path, help="Built test_nexus_scene_texture_bank_real")
    args = parser.parse_args()
    images, palettes = verify(args.capture, args.dgn, args.cold_boot)
    print(f"Verified {images} retail images and {palettes} palettes")
    if args.replay:
        subprocess.run([str(args.replay.resolve()), "--new-game",
                        str(args.capture / "wram-hi.bin"), str(args.dgn),
                        str(args.capture / "vdp1-vram.bin")], check=True)
