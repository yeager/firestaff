#!/usr/bin/env python3
"""Verify the bounded US background palette reference."""
import hashlib
import os
from pathlib import Path
import re
import sys

HASHES = {
    "frame-5135.vce": "ba02dbd8f03665cce75dae462f53c0120757adc5864d751693d0744e2d0b2875",
    "frame-5135.receipt": "cbf19e54909df36f078d83e1a23af6e40ef2c0b7bcfdd5daf52b591fdf949833",
    "vce-owners.tsv": "b1ebb5da28693e0a2d750d8f7e7a53c2c5a56182616fdefe28446b0f3cc8d9dc",
}
OWNER = re.compile(
    r"index=([0-9a-f]+) color=([0-9a-f]+) written=(\d+) "
    r"frame=(\d+) pc=([0-9a-f]+) bank=([0-9a-f]+) reg=(\d+)"
)


def main():
    directory = os.environ.get("FIRESTAFF_THERON_US_COLD_FRAME_OWNER_DIR")
    if not directory:
        return 77
    root = Path(directory)
    for name, digest in HASHES.items():
        if hashlib.sha256((root / name).read_bytes()).hexdigest() != digest:
            raise SystemExit(f"Unexpected reference identity: {name}")
    vce = (root / "frame-5135.vce").read_bytes()
    lines = (root / "vce-owners.tsv").read_text().splitlines()
    if len(vce) != 1024 or len(lines) != 512:
        raise SystemExit("Unexpected reference dimensions")
    digest = 14695981039346656037
    for index in range(0x10, 0x40):
        match = OWNER.fullmatch(lines[index])
        if (not match or int(match[1], 16) != index or int(match[3]) != 1
                or int(match[4]) not in (2950, 2951)
                or int(match[5], 16) != 0x4375
                or int(match[6], 16) != 0x68 or int(match[7]) != 5):
            raise SystemExit(f"Unexpected owner at palette index {index:03x}")
        word = vce[2 * index:2 * index + 2]
        if int.from_bytes(word, "little") != int(match[2], 16):
            raise SystemExit("Palette and owner colors disagree")
        for byte in word:
            digest = ((digest ^ byte) * 1099511628211) & 0xFFFFFFFFFFFFFFFF
    if digest != 0x8B2BE51770C29DF1:
        raise SystemExit("Unexpected background palette digest")
    digest = 14695981039346656037
    for index in (*range(0x100, 0x110), *range(0x120, 0x130)):
        match = OWNER.fullmatch(lines[index])
        expected_frame = 2948 if index < 0x110 else 2949
        if (not match or int(match[1], 16) != index or int(match[3]) != 1
                or int(match[4]) != expected_frame or int(match[5], 16) != 0x4375
                or int(match[6], 16) != 0x68 or int(match[7]) != 5):
            raise SystemExit(f"Unexpected sprite owner at palette index {index:03x}")
        word = vce[2 * index:2 * index + 2]
        if int.from_bytes(word, "little") != int(match[2], 16):
            raise SystemExit("Palette and owner colors disagree")
        for byte in word:
            digest = ((digest ^ byte) * 1099511628211) & 0xFFFFFFFFFFFFFFFF
    if digest != 0x2C3CB5F4B23EFC64:
        raise SystemExit("Unexpected sprite palette digest")
    print("US cold palette: 48 background and 32 sprite colors verified")
    return 0


if __name__ == "__main__":
    sys.exit(main())
