#!/usr/bin/env python3
"""Verify startup timer projections against private original Track 02 BINs."""
import hashlib
import os
from pathlib import Path

EDITIONS = {
    "JP": {
        "env": "FIRESTAFF_THERON_TRACK02_JP_RAW",
        "md5": "b7afb338ad31be1025b53f9aff12d73a",
        "base": 0x81800, "irq": 0x42BC, "tick": 0x4349,
        "wait": 0x4526, "seed": 0x464A,
    },
    "US": {
        "env": "FIRESTAFF_THERON_TRACK02_RAW",
        "md5": "f23601102138f87c33025877767ebf76",
        "base": 0x82000, "irq": 0x42BF, "tick": 0x434C,
        "wait": 0x452C, "seed": 0x4650,
    },
}


def verify(path, edition):
    raw = Path(path).read_bytes()
    if len(raw) % 2352 or hashlib.md5(raw).hexdigest() != edition["md5"]:
        raise ValueError(f"Unexpected original Track 02 identity: {path}")

    def check(address, expected):
        offset = edition["base"] + (address & 8191)
        actual = bytes(raw[(i // 2048) * 2352 + 16 + i % 2048]
                       for i in range(offset, offset + len(expected)))
        if actual != expected:
            raise ValueError(f"Unexpected source instructions at {address:#x}")

    seed, wait = edition["seed"], edition["wait"]
    check(0x4031, bytes((0x58, 0x9C, 0x01, 0x14, 0x20, seed & 255, seed >> 8)))
    check(0x4050, bytes((0x20, wait & 255, wait >> 8, 0x9C, 0xB7, 0x28)))
    check(edition["irq"], bytes.fromhex("48 5a da ad 00 00 29 04 f0 04 fa 7a 68 40"))
    check(edition["tick"], bytes.fromhex("ee b7 28"))
    check(wait, bytes.fromhex("08 58 ad b7 28 cd b7 28 f0 fb 28 60"))
    check(seed, bytes.fromhex("ad b7 28 0a 69 42 8d b9 28 ad b7 28 69 64 49 4d "
                              "8d ba 28 8d bb 28 60"))


def main():
    checked = 0
    for name, edition in EDITIONS.items():
        path = os.environ.get(edition["env"])
        if not path:
            continue
        verify(path, edition)
        print(f"PASS: {name} original Track 02 startup timer projection")
        checked += 1
    if not checked:
        print("SKIP: private Theron Track 02 BINs are not staged")
        return 77
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
