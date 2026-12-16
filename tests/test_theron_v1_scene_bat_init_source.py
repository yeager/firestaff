#!/usr/bin/env python3
"""Verify the cold BAT initialization source and run the native regression."""
import argparse
import hashlib
import os
import sys
from pathlib import Path
import subprocess

LOOP = bytes.fromhex(
    "a0 10 44 36 f0 0a 5a 44 56 68 18 69 08 a8 80 f2 "
    "20 26 45 78 03 10 13 00 23 00 03 11 13 40 23 06 "
    "03 12 13 3f 23 06 03 02 58 20 26 45 a0 00 44 0a "
    "a5 8b 18 69 19 85 8b 44 26 60"
)

def user(raw, offset, length):
    return bytes(raw[(i // 2048) * 2352 + 16 + i % 2048]
                 for i in range(offset, offset + length))

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable")
    parser.add_argument("--jp-vram", default=os.environ.get("FIRESTAFF_THERON_V1_SCENE_BAT_JP_VRAM"))
    args = parser.parse_args()
    checked = 0
    cases = (
        ("FIRESTAFF_THERON_TRACK02_JP_RAW", "b7afb338ad31be1025b53f9aff12d73a", 0x81800, 0xd868, 0x483e, 0),
        ("FIRESTAFF_THERON_TRACK02_RAW", "f23601102138f87c33025877767ebf76", 0x82000, 0xd8a3, 0x4844, 0),
        ("FIRESTAFF_THERON_TRACK02_JP_ISO", "62a39bbf43415c9739c41c2481080a49", 0x81800, 0xd868, 0x483e, 224),
        ("FIRESTAFF_THERON_TRACK02_US_ISO", "ceb02343868f80cec899e9b239aff2da", 0x82000, 0xd8a3, 0x4844, 225),
    )
    for variable, digest, base, pc, table, pregap in cases:
        path = os.environ.get(variable)
        if not path:
            continue
        raw = Path(path).read_bytes()
        if hashlib.md5(raw).hexdigest() != digest:
            raise ValueError(f"Incorrect Track 02 MD5: {path}")
        def read_user(offset, length):
            if pregap:
                start = offset - pregap * 2048
                if start < 0:
                    raise ValueError("Invalid ISO coordinate")
                return raw[start:start + length]
            return user(raw, offset, length)
        expected = bytearray(LOOP)
        if base == 0x82000:
            expected[17] = expected[42] = 0x2c
        if read_user(base + 5 * 8192 + (pc & 8191), len(expected)) != expected:
            raise ValueError("Unexpected BAT initialization instructions")
        if read_user(base + table - 0x4000 + 104, 2) != b"\x00\x00":
            raise ValueError("Unexpected BAT sentinel")
        command = [args.executable, path, digest]
        if base == 0x81800 and not pregap and args.jp_vram:
            if hashlib.sha256(Path(args.jp_vram).read_bytes()).hexdigest() != (
                "6d640c063dfb0cdf0c767d650fb80b87d358fc43ef42064218eb5d33b6768f69"
            ):
                raise ValueError("Unexpected JP frame 4300 VRAM")
            command.append(args.jp_vram)
        subprocess.run(command, check=True)
        checked += 1
    return 0 if checked else 77

if __name__ == "__main__":
    sys.exit(main())
