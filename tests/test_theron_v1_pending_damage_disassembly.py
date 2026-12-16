#!/usr/bin/env python3
"""Verify pending damage source projections against private Track 02 BINs."""
import hashlib
import os
from pathlib import Path

EDITIONS = {
    "JP": {
        "env": "FIRESTAFF_THERON_TRACK02_JP_RAW",
        "md5": "b7afb338ad31be1025b53f9aff12d73a",
        "overlay": 0x8D800, "delta": 0,
        "add_hash": "2b5d080f3ae8f68c2d60aa307c569f08f89940644fbd653763d447f2422711fe",
        "consume_hash": "7ab7c5ddd31c47607dd1948eb30a50481cd963abc96a3bbf2609f6822213420d",
        "death_hash": "d440e2449cfb054e5bc1e2621c909591d300f95b2ba5a0e100a27e00e06a9121",
    },
    "US": {
        "env": "FIRESTAFF_THERON_TRACK02_RAW",
        "md5": "f23601102138f87c33025877767ebf76",
        "overlay": 0x8E000, "delta": 1,
        "add_hash": "76f24b1682b15a49b9dce54cd17971e03eced5f9235077cc7cc75efc83ac6375",
        "consume_hash": "16b353534c7da529e084005ce729122426f3769f09772b36a5e37693366619f3",
        "death_hash": "6dab4fa549611754eeecde252c626b7cef3684d8c38c50e5502e9b53ae1ffdf8",
    },
}


def verify(path, edition):
    raw = Path(path).read_bytes()
    if len(raw) % 2352 or hashlib.md5(raw).hexdigest() != edition["md5"]:
        raise ValueError(f"Unexpected original Track 02 identity: {path}")

    def read(address, count):
        offset = edition["overlay"] + (address & 8191)
        return bytes(raw[(i // 2048) * 2352 + 16 + i % 2048]
                     for i in range(offset, offset + count))

    def check(address, expected):
        if read(address, len(expected)) != expected:
            raise ValueError(f"Unexpected source instructions at {address:#x}")

    def check_hash(address, count, expected):
        if hashlib.sha256(read(address, count)).hexdigest() != expected:
            raise ValueError(f"Unexpected source span at {address:#x}")

    delta = edition["delta"]
    check_hash(0xD30A, 40, edition["add_hash"])
    check_hash(0xD5C7, 100, edition["consume_hash"])
    check_hash(0xD420, 14, edition["death_hash"])
    # Sign clamp, low-byte addition and high-byte carry, without saturation.
    low, high = 0xCB + delta, 0xCF + delta
    check(0xD30A, bytes((0xA5, 0xB4, 0x10, 4, 0x64, 0xB3, 0x64, 0xB4,
                         0xA6, 0xBB, 0xA5, 0xB3, 0x18, 0x7D, low, 0x29,
                         0x9D, low, 0x29, 0xA5, 0xB4, 0x7D, high, 0x29,
                         0x9D, high, 0x29)))
    # Bound slot by count, merge/clear wounds, load and clear pending damage.
    check(0xD5CD, bytes.fromhex("a6 bb e4 da 90 03 4c 9f d6") +
          bytes((0xBD, 0xD3 + delta, 0x29, 0x85, 0xBA, 0x1D, 0x73 + delta,
                 0x29, 0x9D, 0x73 + delta, 0x29, 0x62, 0x9D,
                 0xD3 + delta, 0x29)))
    check(0xD5E5, bytes((0xBD, low, 0x29, 0x85, 0xB8, 0xBD, high, 0x29,
                         0x85, 0xB9, 0x05, 0xB8, 0xF0, 0x2B, 0x62,
                         0x9D, low, 0x29, 0x9D, high, 0x29)))
    check(0xD608, bytes.fromhex(
        "a5 b6 38 e5 b8 85 b6 a5 b7 e5 b9 85 b7 90 04 05 b6 d0 06 "
        "20 20 d4 4c 9a d6"))


def main():
    checked = 0
    for name, edition in EDITIONS.items():
        path = os.environ.get(edition["env"])
        if not path:
            continue
        verify(path, edition)
        print(f"PASS: {name} original Track 02 pending damage projection")
        checked += 1
    if not checked:
        print("SKIP: private Theron Track 02 BINs are not staged")
        return 77
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
