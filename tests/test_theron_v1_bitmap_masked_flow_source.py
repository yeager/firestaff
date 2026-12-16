#!/usr/bin/env python3
"""Verify masked lookup dispatch and mapping in authenticated Track 02."""
import hashlib
import os
from pathlib import Path

EDITIONS = {
    "JP": ("b7afb338ad31be1025b53f9aff12d73a",
           "62a39bbf43415c9739c41c2481080a49", 224, 0x81800),
    "US": ("f23601102138f87c33025877767ebf76",
           "ceb02343868f80cec899e9b239aff2da", 225, 0x82000),
}


def verify(path, kind, edition):
    raw_md5, iso_md5, pregap, base = edition
    data = Path(path).read_bytes()
    if hashlib.md5(data).hexdigest() != (raw_md5 if kind == "RAW" else iso_md5):
        raise ValueError(f"Unexpected {kind} identity: {path}")

    def check(address, expected):
        offset = base + 0x2000 + (address & 0x1fff)
        if kind == "RAW":
            actual = bytes(data[(i // 2048) * 2352 + 16 + i % 2048]
                           for i in range(offset, offset + len(expected)))
        else:
            offset -= pregap * 2048
            actual = data[offset:offset+len(expected)]
        if actual != expected:
            raise ValueError(f"Unexpected {kind} source at {address:#x}")

    check(0xc5a5, bytes.fromhex("0f 27 38") + b"".join(
        bytes((0xa6, i, 0xbd, 0x00, 0xa0, 0x85, i)) for i in range(0x82, 0x8a)
    ) + b"\x60")
    check(0xc6ec, bytes.fromhex(
        "03 01 a5 21 18 65 92 a6 22 8d 02 00 8e 03 00 03 00 "
        "8d 02 00 8e 03 00 03 02 18 69 08 85 99 86 9a 82 0f 9b 07 "
        "20 a5 c5 82 4c 99 c7 4c 56 c9"))
    def half(lo, hi):
        return bytes.fromhex("ad 02 00 35") + bytes((0x82, 0xb4, lo)) + bytes.fromhex(
            "19 00 a0 8d 02 00 ad 03 00 35") + bytes((0x82, 0xb4, hi)) + bytes.fromhex(
            "19 00 a0 8d 03 00 e8 e0 08 d0 e1")
    check(0xc758, b"\x82" + half(0x62, 0x6a) + b"\x82" + half(0x72, 0x7a) + b"\x60")
    check(0xc799, bytes.fromhex("20 58 c7 4c 1a c7"))
    check(0xc748, bytes.fromhex("99 9f ba d5 f0 0b 26 41 c7 c7 c7 c7 c7 c8 c8 c8"))
    check(0xc876, bytes.fromhex("86 86 a1 bc d7 f2 0d 28 c8 c8 c8 c8 c8 c8 c9 c9"))
    check(0xc71a, bytes.fromhex("a5 92 f0 03 20 98 ca"))


def main():
    checked = 0
    for region, edition in EDITIONS.items():
        for kind in ("RAW", "ISO"):
            path = os.environ.get(f"FIRESTAFF_THERON_TRACK02_{region}_{kind}")
            if not path and kind == "RAW":
                env = "FIRESTAFF_THERON_TRACK02_JP_RAW" if region == "JP" else "FIRESTAFF_THERON_TRACK02_RAW"
                path = os.environ.get(env)
            if path:
                verify(path, kind, edition)
                print(f"PASS: {region} {kind} masked flow")
                checked += 1
    return 0 if checked else 77


if __name__ == "__main__":
    raise SystemExit(main())
