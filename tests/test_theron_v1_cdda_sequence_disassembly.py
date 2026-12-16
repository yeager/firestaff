#!/usr/bin/env python3
"""Verify the CDDA sequence projection against private original Track 02 BINs."""
import hashlib
import os
from pathlib import Path

EDITIONS = {
    "JP": {
        "env": "FIRESTAFF_THERON_TRACK02_JP_RAW",
        "md5": "b7afb338ad31be1025b53f9aff12d73a",
        "base": 0x81800, "entry": 0x43D7, "end": 0x447B,
        "irq": 0x42D0, "poll": 0x4411, "subq": 0x4461,
        "poll_counter": 0x42BA, "fade_counter": 0x42BB,
        "hash": "bb8c321fa6d8a614334296cfb71601cdbac5c2c59c627f047be51af930fa5d6d",
    },
    "US": {
        "env": "FIRESTAFF_THERON_TRACK02_RAW",
        "md5": "f23601102138f87c33025877767ebf76",
        "base": 0x82000, "entry": 0x43DA, "end": 0x4481,
        "irq": 0x42D3, "poll": 0x4415, "subq": 0x4467,
        "poll_counter": 0x42BD, "fade_counter": 0x42BE,
        "hash": "9aa97045ee243cf201fac44f20ea05ac7cfb5b67314ad4f053afd196850552e6",
    },
}


def verify(path, edition):
    raw = Path(path).read_bytes()
    if len(raw) % 2352 or hashlib.md5(raw).hexdigest() != edition["md5"]:
        raise ValueError(f"Unexpected original Track 02 identity: {path}")

    def read(address, count):
        start = edition["base"] + (address & 8191)
        return bytes(raw[(i // 2048) * 2352 + 16 + i % 2048]
                     for i in range(start, start + count))

    def check(address, expected):
        if read(address, len(expected)) != expected:
            raise ValueError(f"Unexpected source instructions at {address:#x}")

    entry = edition["entry"]
    if hashlib.sha256(read(entry, edition["end"] - entry)).hexdigest() != edition["hash"]:
        raise ValueError("Unexpected CDDA sequence span")
    poll, fade = edition["poll_counter"], edition["fade_counter"]
    check(edition["irq"], bytes((0xAD, poll & 255, poll >> 8, 0xF0, 3,
                                 0xCE, poll & 255, poll >> 8,
                                 0xAD, fade & 255, fade >> 8, 0xF0, 3,
                                 0xCE, fade & 255, fade >> 8)))
    check(edition["poll"], bytes((0xE6, 8, 0xAD, poll & 255, poll >> 8)))
    check(edition["subq"] + 8, bytes.fromhex("20 1e e0 c9 00 f0 07 68 68"))
    # Both the initial play and the alternate track use the same setup.
    data = read(entry, edition["end"] - entry)
    for pattern in ("a9 0c 20 2d e0", "a9 03 a2 17", "20 18 e0 62 20 2d e0"):
        if bytes.fromhex(pattern) not in data:
            raise ValueError(f"Missing source sequence {pattern}")


def main():
    checked = 0
    for name, edition in EDITIONS.items():
        path = os.environ.get(edition["env"])
        if not path:
            continue
        verify(path, edition)
        print(f"PASS: {name} original Track 02 CDDA sequence")
        checked += 1
    if not checked:
        print("SKIP: private Theron Track 02 BINs are not staged")
        return 77
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
