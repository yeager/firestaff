#!/usr/bin/env python3
"""Verify the defense tail projection against private original Track 02 BINs."""
import hashlib
import os
from pathlib import Path

EDITIONS = {
    "JP": {
        "env": "FIRESTAFF_THERON_TRACK02_JP_RAW",
        "md5": "b7afb338ad31be1025b53f9aff12d73a",
        "tail": 0x86C8A, "table": 0x833BE, "delta": 0,
        "rng": 0x4661,
        "hash": "be3dbe2c952d055a96eed69d5c084eba4bbf3687bc238c6307c3b827005bcbd0",
    },
    "US": {
        "env": "FIRESTAFF_THERON_TRACK02_RAW",
        "md5": "f23601102138f87c33025877767ebf76",
        "tail": 0x8749D, "table": 0x83BC0, "delta": 1,
        "rng": 0x4667,
        "hash": "bf20bf1e6982d26bf12529b6ade2422355d0c5a0e607ae6a8758819baaeb48d8",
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

    tail, delta, rng = edition["tail"], edition["delta"], edition["rng"]
    if hashlib.sha256(read(tail, 0x89)).hexdigest() != edition["hash"]:
        raise ValueError(f"Unexpected source span at {tail:#x}")
    check(edition["table"], bytes.fromhex("01 02 04 08 10 20 40 80"))
    # Split-word additions and the byte contribution propagate carry.
    check(tail, bytes((0x18, 0xA5, 0xB5, 0x7D, 0xA7 + delta, 0x29, 0x85, 0xB5,
                       0xA5, 0xB6, 0x7D, 0xAB + delta, 0x29, 0x85, 0xB6)))
    # Wound check consumes RNG, writes scratch, then subtracts B5 from B5.
    check(tail + 0x58, bytes((0x20, rng & 255, rng >> 8, 0x29, 0x03, 0x18,
                              0x69, 0x08, 0x85, 0x8A, 0xA5, 0xB5, 0x38,
                              0xE5, 0xB5, 0x85, 0xB5)))
    # The optional word shift precedes the 100 cap.
    check(tail + 0x73, bytes((0xAD, 0xFA + delta, 0x2D, 0xF0, 0x04, 0x46,
                              0xB6, 0x66, 0xB5, 0xA5, 0xB6, 0xD0, 0x06,
                              0xA5, 0xB5, 0xC9, 0x64, 0x90, 0x02, 0xA9,
                              0x64, 0x60)))


def main():
    checked = 0
    for name, edition in EDITIONS.items():
        path = os.environ.get(edition["env"])
        if not path:
            continue
        verify(path, edition)
        print(f"PASS: {name} original Track 02 defense tail projection")
        checked += 1
    if not checked:
        print("SKIP: private Theron Track 02 BINs are not staged")
        return 77
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
