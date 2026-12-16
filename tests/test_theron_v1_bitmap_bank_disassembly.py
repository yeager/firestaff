#!/usr/bin/env python3
"""Verify the bank tables and bitmap producers in private original media."""
import hashlib
import os
from pathlib import Path

EDITIONS = {
    "JP": ("FIRESTAFF_THERON_TRACK02_JP_RAW",
           "b7afb338ad31be1025b53f9aff12d73a", 0x83800, 0x93800,
           0x83E72, 0x931C5),
    "US": ("FIRESTAFF_THERON_TRACK02_RAW",
           "f23601102138f87c33025877767ebf76", 0x84000, 0x94000,
           0x84672, 0x93A48),
}
IDENTITY = bytes(range(256))
REVERSED = bytes(int(f"{i:08b}"[::-1], 2) for i in range(256))


def verify(path, edition):
    _, md5, identity, reversed_offset, transfer, read_vrr = edition
    raw = Path(path).read_bytes()
    if len(raw) % 2352 or hashlib.md5(raw).hexdigest() != md5:
        raise ValueError(f"Unexpected original Track 02 identity: {path}")

    def check(offset, expected):
        actual = bytes(raw[(i // 2048) * 2352 + 16 + i % 2048]
                       for i in range(offset, offset + len(expected)))
        if actual != expected:
            raise ValueError(f"Unexpected source bytes at {offset:#x}")

    check(identity, IDENTITY)
    check(reversed_offset, REVERSED)
    for delta, destination in ((0, 0x62), (0x13, 0x6A),
                               (0x26, 0x72), (0x39, 0x7A)):
        # The source operand is patched at runtime before each TII.
        check(transfer + delta, bytes((0x73, 0x00, 0xA0, destination, 0x20, 0x08, 0x00)))
    check(read_vrr, bytes.fromhex("f3 02 00 62 20 20 00"))


def main():
    checked = 0
    for name, edition in EDITIONS.items():
        path = os.environ.get(edition[0])
        if path:
            verify(path, edition)
            print(f"PASS: {name} original Track 02 bitmap banks and producers")
            checked += 1
    if not checked:
        print("SKIP: private Theron Track 02 BINs are not staged")
        return 77
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
