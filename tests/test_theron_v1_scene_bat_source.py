#!/usr/bin/env python3
"""Verify original JP/US instruction spans and run the bounded BAT test."""
import argparse
import hashlib
import os
from pathlib import Path
import subprocess
import sys

HELPER = bytes.fromhex(
    "b9 3e 48 85 a0 b9 3f 48 85 a1 05 a0 f0 16 b9 40 48 85 8a "
    "b9 41 48 85 8b b9 42 48 85 8c b9 43 48 85 8d a9 01 60 "
    "e6 08 a4 8b a6 8a 62 42 4a 42 6a 42 4a 42 6a 86 16 18 65 16 aa "
    "90 01 c8 78 03 00 8e 02 00 8c 03 00 03 02 58 a6 8c a5 a0 8d 02 00 "
    "a5 a1 8d 03 00 e6 a0 d0 02 e6 a1 ca d0 ed e6 8b c6 8d d0 c3 c6 08 60"
)
PAIR = bytes.fromhex(
    "0a 0a 0a a8 8a 0a 0a 0a 0a 85 a3 e6 08 5a 20 a2 d8 a5 a1 29 0f "
    "05 a3 85 a1 20 c7 d8 7a c0 10 d0 02 a0 00 20 a2 d8 a5 8b 18 69 19 "
    "85 8b a5 a1 29 0f 05 a3 85 a1 20 c7 d8 c6 08 60"
)

def user(raw, offset, length):
    return bytes(raw[(i // 2048) * 2352 + 16 + i % 2048]
                 for i in range(offset, offset + length))

def check(path, md5, base, helper_pc, pair_pc, us):
    raw = Path(path).read_bytes()
    if hashlib.md5(raw).hexdigest() != md5:
        raise ValueError(f"Incorrect Track 02 MD5: {path}")
    helper = bytearray(HELPER)
    pair = bytearray(PAIR)
    if us:
        helper[1] = 0x44
        helper[6] = 0x45
        for offset in (15, 20, 25, 30):
            helper[offset] += 6
        for offset in (15, 26, 36, 54):
            pair[offset:offset + 2] = bytes.fromhex("dd d8" if offset in (15, 36) else "02 d9")
    bank = base + 5 * 8192
    if user(raw, bank + (helper_pc & 8191), len(helper)) != helper:
        raise ValueError("Unexpected BAT helper instructions")
    if user(raw, bank + (pair_pc & 8191), len(pair)) != pair:
        raise ValueError("Unexpected BAT pair instructions")
    table = 0x4848 if us else 0x4842
    return user(raw, base + table - 0x4000, 88)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable")
    parser.add_argument("jp", nargs="?", default=os.environ.get("FIRESTAFF_THERON_TRACK02_JP_RAW"))
    parser.add_argument("us", nargs="?", default=os.environ.get("FIRESTAFF_THERON_TRACK02_RAW"))
    parser.add_argument("--jp-vram", default=os.environ.get("FIRESTAFF_THERON_V1_SCENE_BAT_JP_VRAM"))
    args = parser.parse_args()
    if not args.jp or not args.us:
        return 77
    jp = check(args.jp, "b7afb338ad31be1025b53f9aff12d73a",
               0x81800, 0xd8a2, 0xd97a, False)
    us = check(args.us, "f23601102138f87c33025877767ebf76",
               0x82000, 0xd8dd, 0xd9b5, True)
    if args.jp_vram:
        vram = Path(args.jp_vram).read_bytes()
        if hashlib.sha256(vram).hexdigest() != "6d640c063dfb0cdf0c767d650fb80b87d358fc43ef42064218eb5d33b6768f69":
            raise ValueError("Unexpected JP frame 4300 VRAM")
        subprocess.run([args.executable, "--jp-capture"], input=jp + vram, check=True)
    else:
        subprocess.run([args.executable], input=jp, check=True)
    subprocess.run([args.executable], input=us, check=True)
    return 0

if __name__ == "__main__":
    sys.exit(main())
