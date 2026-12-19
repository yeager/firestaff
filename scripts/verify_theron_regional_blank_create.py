#!/usr/bin/env python3
"""Verify the regional file-manager source note against original Track 02 ISOs."""

import argparse
import hashlib
from pathlib import Path

REGIONS = {
    "jp": ("62a39bbf43415c9739c41c2481080a49", 0xC5A76147, 0x4EBF, 0x193),
    "us": ("ceb02343868f80cec899e9b239aff2da", 0x337DE858, 0x517A, 0x199),
}


def verify(path, region):
    digest, fingerprint, destination, length = REGIONS[region]
    if path.stat().st_size != 6596608:
        raise ValueError(f"{region}: original Track 02 ISO size mismatch")
    data = path.read_bytes()
    if len(data) != 6596608 or hashlib.md5(data).hexdigest() != digest:
        raise ValueError(f"{region}: original Track 02 ISO identity mismatch")
    overlay = data[971 * 2048:975 * 2048]
    value = 2166136261
    for byte in overlay:
        value = ((value ^ byte) * 16777619) & 0xFFFFFFFF
    if value != fingerprint:
        raise ValueError(f"{region}: file-manager overlay fingerprint mismatch")

    lo, hi = destination & 255, destination >> 8
    length_lo, length_hi = length & 255, length >> 8
    clear = bytes((0x9C, lo, hi, 0x73, lo, hi, (lo + 1) & 255, (destination + 1) >> 8,
                   (length - 1) & 255, (length - 1) >> 8))

    # STZ initializes one byte. Forward overlapping TII copies it to the rest.
    def at(address, expected):
        offset = address - 0x4000
        if overlay[offset:offset + len(expected)] != expected:
            raise ValueError(f"{region}: unexpected source at {address:04X}")

    at(0x413D, bytes((0xA9, 0xA6, 0x85, 0xF8, 0xA9, 0x41, 0x85, 0xF9)))
    at(0x415D, bytes((0x20, 0x4E, 0xE0)))
    at(0x4178, clear)
    at(0x418A, bytes((0xA9, lo, 0x85, 0xFA, 0xA9, hi, 0x85, 0xFB,
                     0xA9, length_lo, 0x85, 0xFC, 0xA9, length_hi, 0x85, 0xFD)))
    at(0x41A2, bytes((0x20, 0x51, 0xE0)))
    at(0x41A6, b"\x00\x0bDMS-SG.001")
    print(f"{region}: authenticated file-manager read, clear and write")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--jp-iso", type=Path)
    parser.add_argument("--us-iso", type=Path)
    args = parser.parse_args()
    if not args.jp_iso and not args.us_iso:
        parser.error("provide at least one original Track 02 ISO")
    try:
        for region in REGIONS:
            path = getattr(args, f"{region}_iso")
            if path:
                verify(path, region)
    except (OSError, ValueError) as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()
