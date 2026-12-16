#!/usr/bin/env python3
"""Verify the type-2 scaling projection against private original Track 02 BINs."""
import hashlib
import os
from pathlib import Path

EDITIONS = {
    "JP": {
        "env": "FIRESTAFF_THERON_TRACK02_JP_RAW",
        "md5": "b7afb338ad31be1025b53f9aff12d73a",
        "scale": 0x8EA8E, "helper": 0x83156, "multiply": 0x831B9,
        "cap": 0x86D06, "shift_call": 0x5956, "multiply_call": 0x59B9,
        "scale_hash": "0fe05fb5047817e2008cd4bed98cb78ccb29ff35b0ed1643fd94fb0687ddaed2",
        "helper_hash": "3cdd5c76e817417f435a314a89ee8218083ee6cc67ddc71b80485f67dd04c2c5",
    },
    "US": {
        "env": "FIRESTAFF_THERON_TRACK02_RAW",
        "md5": "f23601102138f87c33025877767ebf76",
        "scale": 0x8F28E, "helper": 0x83958, "multiply": 0x839BB,
        "cap": 0x87519, "shift_call": 0x5958, "multiply_call": 0x59BB,
        "scale_hash": "0e41cdb2b8b6bb43b191b9eaa11aefe73fac6f0fdcdc0d97210913138154bf88",
        "helper_hash": "8755dce4611405f5ee193416c6080d0b06110dfad73babd040554b753ef113f6",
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

    scale, helper = edition["scale"], edition["helper"]
    check_hash(scale, 40, edition["scale_hash"])
    check_hash(helper, 31, edition["helper_hash"])
    # Type 2 halves B5, then passes $82-B5 and a shift count of six.
    check(scale, bytes.fromhex("c9 02 d0 02 46 b5 a5 b4 30 76 05 b3 f0 72"))
    call = edition["shift_call"]
    check(scale + 0x15, bytes.fromhex("a0 06 a9 82 38 e5 b5 20") +
          bytes((call & 255, call >> 8)))
    # The helper multiplies, then shifts the low 16-bit product right.
    mul = edition["multiply_call"]
    check(helper + 12, bytes((0x20, mul & 255, mul >> 8, 0xFA, 0xF0, 0x07,
                              0x46, 0x1B, 0x66, 0x1A, 0xCA, 0xD0, 0xF9)))
    check_hash(edition["multiply"], 43,
               "9ee6ed7bb0c634994a44cd95d3a1825ff4badad17017f09817ca44600d2238ed")
    # Candidate armor consumer clamps the high/low defense result to 100.
    check(edition["cap"], bytes.fromhex("a5 b6 d0 06 a5 b5 c9 64 90 02 a9 64 60"))


def main():
    checked = 0
    for name, edition in EDITIONS.items():
        path = os.environ.get(edition["env"])
        if not path:
            continue
        verify(path, edition)
        print(f"PASS: {name} original Track 02 type-2 scaling projection")
        checked += 1
    if not checked:
        print("SKIP: private Theron Track 02 BINs are not staged")
        return 77
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
