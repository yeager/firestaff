#!/usr/bin/env python3
"""Verify the area damage roll projection against private original Track 02 BINs."""
import hashlib
import os
from pathlib import Path

EDITIONS = {
    "JP": {
        "env": "FIRESTAFF_THERON_TRACK02_JP_RAW",
        "md5": "b7afb338ad31be1025b53f9aff12d73a",
        "pit": 0x8DB8B, "area": 0x8EB52, "rng": 0x81E2A,
        "trampoline": 0xDD, "rng_next": 0x4661, "rng_mod": 0x462A,
        "pit_hash": "33dec07a580cfbd1c8a40415c96ebb16db43c7e655efbf7b1ddacc9b38c45667",
        "area_hash": "d7fe17ff6a59498ec6316e3b249c34cb4b564c22f42fd8b81bcf3ca64f9db506",
        "rng_hash": "08afa122dd38431b390e71702dc99511bc409d612e816ea0f97b5ec2677cbc8c",
    },
    "US": {
        "env": "FIRESTAFF_THERON_TRACK02_RAW",
        "md5": "f23601102138f87c33025877767ebf76",
        "pit": 0x8E38B, "area": 0x8F352, "rng": 0x82630,
        "trampoline": 0xE3, "rng_next": 0x4667, "rng_mod": 0x4630,
        "pit_hash": "734e0b3f1d8c8ed19429be1bef637558a91117267f52013cf90e1b7e061837d0",
        "area_hash": "c0139582eecc96ffc1cde4d789e53e94d2a1dba4b65d80fcc0b5d8d1c784b890",
        "rng_hash": "8fff5fbf5a249e7b2963f9a5a638a29799c3a43e3fc07be5b335ee617d541c48",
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

    pit, area, rng = edition["pit"], edition["area"], edition["rng"]
    check_hash(pit, 13, edition["pit_hash"])
    check_hash(area, 125, edition["area_hash"])
    check_hash(rng, 20, edition["rng_hash"])
    # $C38B passes base 20, attack parameter 48 and type 2 to $D352.
    check(pit, bytes((0xA9, 0x14, 0xA2, 0x30, 0xA0, 0x02, 0x20,
                      edition["trampoline"], 0x45, 0x52, 0xD3)))
    # $D36B–$D393 shifts the base, increments, subtracts and doubles.
    check(area + 0x19, bytes.fromhex(
        "73 b6 20 b4 20 02 00 46 b5 66 b4 46 b5 66 b4 46 b5 66 b4 "
        "e6 b4 d0 02 e6 b5 a5 b6 38 e5 b4 85 b6 a5 b7 e5 b5 85 b7 "
        "06 b4 26 b5"))
    # $D39F calls the bounded RNG; $D3AC–$D3B7 clamps zero to one.
    check(area + 0x4D, bytes((0xA5, 0xB4, 0x20,
                              edition["rng_mod"] & 255,
                              edition["rng_mod"] >> 8)))
    check(area + 0x5A, bytes.fromhex(
        "c9 00 d0 07 e0 00 d0 03 a9 01 82 85 8a 86 8b"))
    check(rng, bytes((0xC9, 0, 0xF0, 0x0F, 0x85, 0xC4, 0x20,
                      edition["rng_next"] & 255, edition["rng_next"] >> 8,
                      0xC5, 0xC4, 0x90, 0x06, 0xE5, 0xC4, 0xB0,
                      0xFC, 0x65, 0xC4, 0x60)))


def main():
    checked = 0
    for name, edition in EDITIONS.items():
        path = os.environ.get(edition["env"])
        if not path:
            continue
        verify(path, edition)
        print(f"PASS: {name} original Track 02 area damage projection")
        checked += 1
    if not checked:
        print("SKIP: private Theron Track 02 BINs are not staged")
        return 77
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
