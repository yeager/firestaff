#!/usr/bin/env python3
"""Verify the bounded VRR masked-plane source projection on private media."""
import hashlib
import os
from pathlib import Path

EDITIONS = {
    "JP": ("FIRESTAFF_THERON_TRACK02_JP_RAW",
           "b7afb338ad31be1025b53f9aff12d73a", 0x931C5, "bd91b9"),
    "US": ("FIRESTAFF_THERON_TRACK02_RAW",
           "f23601102138f87c33025877767ebf76", 0x93A48, "bd14ba"),
}


def verify(path, edition):
    _, md5, start, lookup = edition
    raw = Path(path).read_bytes()
    if len(raw) % 2352 or hashlib.md5(raw).hexdigest() != md5:
        raise ValueError(f"Unexpected original Track 02 identity: {path}")

    def check(offset, expected):
        actual = bytes(raw[(i // 2048) * 2352 + 16 + i % 2048]
                       for i in range(offset, offset + len(expected)))
        if actual != expected:
            raise ValueError(f"Unexpected source instructions at {offset:#x}")

    check(start, bytes.fromhex("f3 02 00 62 20 20 00"))
    check(start + 10, bytes.fromhex(lookup + " 85 a9 49 ff 85 a8"))
    check(start + 0x40, bytes.fromhex("a5 ba 0a aa a5 b8 18 65 ba c9 09 90 02 a9 08 38 e5 ba a8"))
    check(start + 0x53, bytes.fromhex(
        "b5 62 25 a8 0f b7 02 05 a9 95 62 "
        "b5 63 25 a8 1f b7 02 05 a9 95 63 "
        "b5 72 25 a8 2f b7 02 05 a9 95 72 "
        "b5 73 25 a8 3f b7 02 05 a9 95 73 e8 e8 88 d0 cf"))


def main():
    checked = 0
    for name, edition in EDITIONS.items():
        path = os.environ.get(edition[0])
        if path:
            verify(path, edition)
            print(f"PASS: {name} original Track 02 VRR mask projection")
            checked += 1
    if not checked:
        print("SKIP: private Theron Track 02 BINs are not staged")
        return 77
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
