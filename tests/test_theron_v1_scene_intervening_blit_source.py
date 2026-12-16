#!/usr/bin/env python3
"""Verify the $B920 geometry and masks against private source media."""
import hashlib
import os
import sys


def main():
    found = False
    for region, suffix, md5 in (
        ("JP", "RAW", "b7afb338ad31be1025b53f9aff12d73a"),
        ("US", "RAW", "f23601102138f87c33025877767ebf76"),
        ("JP", "ISO", "62a39bbf43415c9739c41c2481080a49"),
        ("US", "ISO", "ceb02343868f80cec899e9b239aff2da"),
    ):
        path = os.environ.get(f"FIRESTAFF_THERON_TRACK02_{region}_{suffix}")
        if not path:
            continue
        found = True
        digest = hashlib.md5()
        with open(path, "rb") as f:
            for chunk in iter(lambda: f.read(1024 * 1024), b""):
                digest.update(chunk)
        if digest.hexdigest() != md5:
            raise ValueError(f"Unexpected {region} media identity")
        jp = region == "JP"
        base = 0x81800 if jp else 0x82000
        checks = [
            (0xb920 if jp else 0xb9a3,
             "73 a7 20 2c 2f 15 00 20 81 59 86 b7 84 bb a0 03 b1 01 85 ba c8 b1 01 f0 4c 85 b9 c8 b1 01 f0 45 85 b8 c8 20 c3 b8" if jp else
             "73 a7 20 09 2f 15 00 20 83 59 86 b7 84 bb a0 03 b1 01 85 ba c8 b1 01 f0 4c 85 b9 c8 b1 01 f0 45 85 b8 c8 20 46 b9"),
            (0xb8c3 if jp else 0xb946,
             "a5 07 0a 0a 0a 85 b6 aa bd 42 48 64 b3 0a 26 b3" if jp else
             "a5 07 0a 0a 0a 85 b6 aa bd 48 48 64 b3 0a 26 b3"),
            (0xb8df if jp else 0xb962,
             "a6 b6 bd 44 48 85 aa bd 45 48 85 ab" if jp else
             "a6 b6 bd 4a 48 85 aa bd 4b 48 85 ab"),
            (0xba05 if jp else 0xba88,
             "a5 ba 0a aa a5 b8 18 65 ba c9 09 90 02 a9 08 38 e5 ba a8 b5 62 25 a8 0f b7 02 05 a9 95 62"),
        ]
        with open(path, "rb") as f:
            for pc, expected in checks:
                expected = bytes.fromhex(expected)
                user = base + (0x70 - 0x68) * 8192 + (pc & 8191)
                if suffix == "ISO":
                    f.seek(user - (224 if jp else 225) * 2048)
                else:
                    sector, offset = divmod(user, 2048)
                    f.seek(sector * 2352 + 16 + offset)
                if f.read(len(expected)) != expected:
                    raise ValueError(f"{region} source mismatch at $70:{pc:04x}")
    if not found:
        print("SKIP: authenticated Track 02 media unavailable")
        return 77
    print("PASS: intervening rectangle source")
    return 0


if __name__ == "__main__":
    sys.exit(main())
