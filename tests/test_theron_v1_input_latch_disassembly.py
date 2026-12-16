#!/usr/bin/env python3
"""Verify the original Theron low-button latch and dispatcher gate."""
import hashlib
import os
from pathlib import Path

EDITIONS = {
    "JP": ("FIRESTAFF_THERON_TRACK02_JP_RAW", "b7afb338ad31be1025b53f9aff12d73a", 0x81F47,
           (0x06, 0x2E), (0x05, 0x45)),
    "US": ("FIRESTAFF_THERON_TRACK02_RAW", "f23601102138f87c33025877767ebf76", 0x8274D,
           (0x07, 0x2E), (0x0B, 0x45)),
}


def verify(path, digest, offset, repeat_address, trampoline):
    raw = Path(path).read_bytes()
    if len(raw) % 2352 or hashlib.md5(raw).hexdigest() != digest:
        raise ValueError("unexpected original Track 02 identity")

    def read(start, count):
        return bytes(raw[(i // 2048) * 2352 + 16 + i % 2048]
                     for i in range(start, start + count))

    prefix = bytes.fromhex("ad 1d 29 29 0d 85 c5 ad b8 28 29 0d ae")
    branch = bytes.fromhex("d0 04 c5 c5 f0 19")
    dispatch = bytes((0xA9, 0x05, 0x20, *trampoline, 0x20, 0x4D, 0xCC))
    latch = bytes.fromhex("ad b8 28 29 0d 8d 1d 29 60")
    if (read(offset, 13) != prefix or read(offset + 13, 2) != bytes(repeat_address) or
            read(offset + 15, 6) != branch or read(offset + 38, 8) != dispatch or
            read(offset + 46, 9) != latch):
        raise ValueError("unexpected button latch instructions")


def main():
    checked = 0
    for edition, (variable, digest, offset, address, trampoline) in EDITIONS.items():
        if path := os.environ.get(variable):
            verify(path, digest, offset, address, trampoline)
            print(f"PASS: {edition} original Track 02 input latch")
            checked += 1
    if not checked:
        print("SKIP: private Theron Track 02 BINs are not staged")
        return 77
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
