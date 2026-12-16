#!/usr/bin/env python3
"""Verify the JP raw source spans used by the bounded pose adapter."""
import argparse
import hashlib
import os
from pathlib import Path
import subprocess


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--track", type=Path)
    parser.add_argument("--test", type=Path)
    args = parser.parse_args()
    track = args.track or os.environ.get("FIRESTAFF_THERON_TRACK02_JP_RAW")
    if not track:
        raise SystemExit(77)
    track = Path(track)
    raw = track.read_bytes()
    if hashlib.md5(raw).hexdigest() != "b7afb338ad31be1025b53f9aff12d73a":
        raise SystemExit("Unrecognized JP Track 02")

    def check(bank, pc, code):
        offset = 0x81800 + (bank - 0x68) * 8192 + (pc & 0x1fff)
        expected = bytes.fromhex(code)
        actual = bytes(raw[(i // 2048) * 2352 + 16 + i % 2048]
                       for i in range(offset, offset + len(expected)))
        if actual != expected:
            raise SystemExit(f"Instruction mismatch at {bank:02x}:{pc:04x}")

    check(0x68, 0x41f2, "853f a200 8640 a000 8441")
    check(0x6a, 0xcbb1, "a6da 86ba")
    check(0x6a, 0xcbc4, "a640 a441 203450")
    check(0x6a, 0xcc1d, "a640 a441 a53f 18 6902 2903 85b8 a53f 20af50 203450")
    check(0x68, 0x50af, "8632 8433 a8 b98450 18 6532 8532 aa b98850 18 6533 8533 a8 60")
    check(0x68, 0x5084, "000100ffff000100")
    check(0x6e, 0xc2af, "73b42040200200")
    if args.test:
        subprocess.run([str(args.test.resolve()), str(track)], check=True)


if __name__ == "__main__":
    main()
