#!/usr/bin/env python3
"""Verify bitmap upload instruction projections against private Track 02 media."""
import hashlib
import os
from pathlib import Path

EDITIONS = {
    "JP": ("FIRESTAFF_THERON_TRACK02_JP_RAW",
           "b7afb338ad31be1025b53f9aff12d73a", 0x931F0, 0x84157),
    "US": ("FIRESTAFF_THERON_TRACK02_RAW",
           "f23601102138f87c33025877767ebf76", 0x93A73, 0x84957),
}


def verify(path, md5, direct, lookup):
    raw = Path(path).read_bytes()
    if len(raw) % 2352 or hashlib.md5(raw).hexdigest() != md5:
        raise ValueError(f"Unexpected original Track 02 identity: {path}")

    def check(offset, expected):
        actual = bytes(raw[(i // 2048) * 2352 + 16 + i % 2048]
                       for i in range(offset, offset + len(expected)))
        if actual != expected:
            raise ValueError(f"Unexpected source instructions at {offset:#x}")

    # SEI, select MAWR, transfer two address bytes, select VWR, TIA, CLI, RTS.
    check(direct, bytes.fromhex("78 03 00 73 b4 20 02 00 02 00 03 02 "
                                "e3 62 20 02 00 20 00 58 60"))
    # Each loop emits eight low/high byte pairs via the $A000 table.
    check(lookup, bytes.fromhex("b4 62 b9 00 a0 8d 02 00 b4 6a b9 00 a0 "
                                "8d 03 00 e8 e0 08 d0 eb"))
    check(lookup + 0x16, bytes.fromhex("b4 72 b9 00 a0 8d 02 00 b4 7a b9 00 a0 "
                                       "8d 03 00 e8 e0 08 d0 eb"))


def main():
    checked = 0
    for name, (env, md5, direct, lookup) in EDITIONS.items():
        path = os.environ.get(env)
        if path:
            verify(path, md5, direct, lookup)
            print(f"PASS: {name} original Track 02 bitmap upload projection")
            checked += 1
    if not checked:
        print("SKIP: private Theron Track 02 BINs are not staged")
        return 77
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
