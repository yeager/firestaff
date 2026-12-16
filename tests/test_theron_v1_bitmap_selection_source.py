#!/usr/bin/env python3
"""Verify the bounded bitmap selection source in authentic regional media."""
import hashlib
import os
from pathlib import Path

EDITIONS = {
    "JP": ("b7afb338ad31be1025b53f9aff12d73a",
           "62a39bbf43415c9739c41c2481080a49", 224, 0x93191, 0xB991),
    "US": ("f23601102138f87c33025877767ebf76",
           "ceb02343868f80cec899e9b239aff2da", 225, 0x93A14, 0xBA14),
}


def verify(path, kind, edition):
    raw_md5, iso_md5, pregap, offset, table = edition
    data = Path(path).read_bytes()
    if hashlib.md5(data).hexdigest() != (raw_md5 if kind == "RAW" else iso_md5):
        raise ValueError(f"Unexpected {kind} identity: {path}")

    def read(start, length):
        if kind == "RAW":
            return bytes(data[(i // 2048) * 2352 + 16 + i % 2048]
                         for i in range(start, start + length))
        start -= pregap * 2048
        if start < 0:
            raise ValueError("Invalid ISO projection")
        return data[start:start+length]

    expected = bytes.fromhex(
        "ff 7f 3f 1f 0f 07 03 01 80 c0 e0 f0 f8 fc fe ff "
        "a5 b1 05 ba d0 12 a5 ad c9 08 90 0c a5 b8 c9 08 90 06 "
        "a5 a7 87 a7 d0 37 "
        "78 03 01 73 b4 20 02 00 02 00 03 02 f3 02 00 62 20 20 00 58 a6 b1"
    ) + b"\xbd" + table.to_bytes(2, "little") + bytes.fromhex(
        "85 a9 49 ff 85 a8 a5 b1 18 65 ad 3a c9 08 b0 0c aa bd"
    ) + (table+8).to_bytes(2, "little") + bytes.fromhex(
        "25 a9 85 a9 49 ff 85 a8 44 15 78 03 00"
    )
    if read(offset, len(expected)) != expected:
        raise ValueError(f"Unexpected {kind} selection instructions")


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
                print(f"PASS: {region} {kind} bitmap selection")
                checked += 1
    return 0 if checked else 77


if __name__ == "__main__":
    raise SystemExit(main())
