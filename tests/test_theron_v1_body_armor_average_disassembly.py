#!/usr/bin/env python3
"""Verify body armor selection and division projections against private media."""
import hashlib
import os
from pathlib import Path

EDITIONS = {
    "JP": {
        "env": "FIRESTAFF_THERON_TRACK02_JP_RAW",
        "md5": "b7afb338ad31be1025b53f9aff12d73a",
        "loop": 0x8E9EF, "divide": 0x83274, "trampoline": 0xDD,
        "part": 0x5410, "divide_call": 0x5A74,
        "loop_hash": "2de031eb0b402dd61773ce844033a9894c17b955d9328d902e1a0991ced9fdb0",
    },
    "US": {
        "env": "FIRESTAFF_THERON_TRACK02_RAW",
        "md5": "f23601102138f87c33025877767ebf76",
        "loop": 0x8F1EF, "divide": 0x83A76, "trampoline": 0xE3,
        "part": 0x5423, "divide_call": 0x5A76,
        "loop_hash": "379fee4e989953c88c75e4e984e2400ea46ade6f9954bee8a50a95159c6d0187",
    },
}


def verify(path, edition):
    raw = Path(path).read_bytes()
    if len(raw) % 2352 or hashlib.md5(raw).hexdigest() != edition["md5"]:
        raise ValueError(f"Unexpected original Track 02 identity: {path}")

    def read(offset, count):
        return bytes(raw[(i // 2048) * 2352 + 16 + i % 2048]
                     for i in range(offset, offset + count))

    def check(offset, expected):
        if read(offset, len(expected)) != expected:
            raise ValueError(f"Unexpected source instructions at {offset:#x}")

    def check_hash(offset, count, expected):
        if hashlib.sha256(read(offset, count)).hexdigest() != expected:
            raise ValueError(f"Unexpected source span at {offset:#x}")

    loop = edition["loop"]
    check_hash(loop, 0x53, edition["loop_hash"])
    check_hash(edition["divide"], 0x46,
               "a4d7cd9fc7dff2fc09668312f4a6df25c48ce160a9d6906a10884709eb0ebf71")
    # $D1EF bypasses armor for type zero. $D1F8 clears count and sum.
    check(loop, bytes.fromhex("a5 b9 c9 00 d0 03 4c 0a d3 64 b8 64 b5 64 b6"))
    # $D206 tests six mask bits. $D214 passes Y=$80 for type 4, else zero.
    check(loop + 0x17, bytes.fromhex(
        "a5 b1 c9 06 b0 29 a5 ba 25 b7 f0 1d e6 b8 a0 80 "
        "a5 b9 c9 04 f0 01 c2 a5 b1 a6 bb"))
    part = edition["part"]
    check(loop + 0x32, bytes((0x20, edition["trampoline"], 0x45,
                              part & 255, part >> 8, 0x18, 0x65, 0xB5)))
    # $D235 skips division for zero count, otherwise retains quotient X.
    div = edition["divide_call"]
    check(loop + 0x46, bytes((0xA5, 0xB8, 0xF0, 0x09, 0xA6, 0xB5,
                              0xA4, 0xB6, 0x20, div & 255, div >> 8, 0x86, 0xB5)))


def main():
    checked = 0
    for name, edition in EDITIONS.items():
        path = os.environ.get(edition["env"])
        if not path:
            continue
        verify(path, edition)
        print(f"PASS: {name} original Track 02 body armor averaging projection")
        checked += 1
    if not checked:
        print("SKIP: private Theron Track 02 BINs are not staged")
        return 77
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
