#!/usr/bin/env python3
"""Measure literal Track 02 matches for visible JP frame-3800 BG patterns.

This is a byte search. Matches do not establish a runtime data dependency.
"""
import argparse
import hashlib
from collections import Counter
from pathlib import Path

VRAM_SHA256 = "33c7fc87e27cd0fa29f9f08878c840ce2fda86b4e9dbe236e542e8701c174a93"
ISO_SHA256 = "9af44aa835cc34c06904a7fa09aa21e38df2d92e2577fa112e66b6f1daeab4d5"


def checked_bytes(path, digest):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != digest:
        raise ValueError(f"SHA-256 mismatch: {path}")
    return data


def scan(vram, iso):
    # BXR=0, BYR=200, MWR=0x5a, active 320x200. BAT words are
    # little-endian, with the low 11 bits selecting a 32-byte pattern.
    ids = set()
    for y in range(0, 200, 8):
        for x in range(0, 320, 8):
            word = (((y + 200) // 8) % 64 * 64 + (x // 8) % 64) * 2
            ids.add(int.from_bytes(vram[word:word + 2], "little") & 0x7ff)
    counts = Counter()
    for tile in sorted(ids):
        pattern = vram[tile * 32:tile * 32 + 32]
        if not any(pattern):
            counts["zero_patterns"] += 1
            continue
        first = iso.find(pattern)
        if first < 0:
            counts["no_literal_match"] += 1
        elif iso.find(pattern, first + 1) < 0:
            counts["unique_literal_match"] += 1
        else:
            counts["multiple_literal_matches"] += 1
    counts["distinct_tile_ids"] = len(ids)
    return counts


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("vram", type=Path, help="private frame-3800 VRAM snapshot")
    parser.add_argument("iso", type=Path, help="normalized authentic JP Track 02 ISO")
    args = parser.parse_args()
    try:
        vram = checked_bytes(args.vram, VRAM_SHA256)
        iso = checked_bytes(args.iso, ISO_SHA256)
        if len(vram) != 65536:
            raise ValueError("unexpected VRAM size")
        counts = scan(vram, iso)
    except (OSError, ValueError) as exc:
        parser.exit(1, f"{exc}\n")
    for key in ("distinct_tile_ids", "zero_patterns", "no_literal_match",
                "unique_literal_match", "multiple_literal_matches"):
        print(f"{key}={counts[key]}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
