#!/usr/bin/env python3
"""Verify the split IRQ path against private original Track 02 media."""
import hashlib
import os
from pathlib import Path

EDITIONS = {
    "JP": ("FIRESTAFF_THERON_TRACK02_JP_RAW",
           "b7afb338ad31be1025b53f9aff12d73a", 0x81800, 0, 0xb0, 0x01),
    "US": ("FIRESTAFF_THERON_TRACK02_RAW",
           "f23601102138f87c33025877767ebf76", 0x82000, 3, 0xb6, 0x07),
}


def verify(path, edition):
    _, md5, base, delta, joypad, next_call = edition
    raw = Path(path).read_bytes()
    if len(raw) % 2352 or hashlib.md5(raw).hexdigest() != md5:
        raise ValueError(f"Unexpected original Track 02 identity: {path}")

    def check(address, expected):
        start = base + (address & 0x1fff)
        actual = bytes(raw[(i // 2048) * 2352 + 16 + i % 2048]
                       for i in range(start, start + len(expected)))
        if actual != expected:
            raise ValueError(f"Unexpected IRQ instructions at {address:04x}")

    check(0x42bf + delta, bytes.fromhex("ad 00 00 29 04 f0 04 fa 7a 68 40"))
    check(0x42e0 + delta, bytes((0xa5, 0x08, 0xf0, 3, 0x4c, 0x46 + delta, 0x43)))
    check(0x4346 + delta, bytes((0x20, joypad, 0x44, 0xee, 0xb7, 0x28,
                                0x20, next_call, 0x47)))


def main():
    checked = 0
    for name, edition in EDITIONS.items():
        path = os.environ.get(edition[0])
        if path:
            verify(path, edition)
            print(f"PASS: {name} original Track 02 split IRQ path")
            checked += 1
    if not checked:
        print("SKIP: private Theron Track 02 BINs are not staged")
        return 77
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
