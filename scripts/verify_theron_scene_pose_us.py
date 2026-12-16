#!/usr/bin/env python3
"""Check US source spans and run the private-media pose test."""
import argparse
import hashlib
from pathlib import Path
import subprocess


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("format", choices=("bin", "iso"))
    parser.add_argument("track", type=Path)
    parser.add_argument("test", type=Path, nargs="?")
    args = parser.parse_args()
    data = args.track.read_bytes()
    identities = {"bin": "f23601102138f87c33025877767ebf76",
                  "iso": "ceb02343868f80cec899e9b239aff2da"}
    if hashlib.md5(data).hexdigest() != identities[args.format]:
        raise SystemExit("Unrecognized US Track 02")

    def check(bank, pc, code):
        offset = 0x82000 + (bank - 0x68) * 8192 + (pc & 0x1fff)
        expected = bytes.fromhex(code)
        if args.format == "iso":
            start = offset - 225 * 2048
            actual = data[start:start + len(expected)]
        else:
            actual = bytes(data[(i // 2048) * 2352 + 16 + i % 2048]
                           for i in range(offset, offset + len(expected)))
        if actual != expected:
            raise SystemExit(f"Instruction mismatch at {bank:02x}:{pc:04x}")

    check(0x68, 0x41f5, "853f a200 8640 a000 8441")
    check(0x6a, 0xcbc4, "a6da 86ba")
    check(0x6a, 0xcbd7, "a640 a441 203950")
    check(0x6a, 0xcc30, "a640 a441 a53f 18 6902 2903 85b8 a53f 20b450 203950")
    check(0x68, 0x50b4, "8632 8433 a8 b98950 18 6532 8532 aa b98d50 18 6533 8533 a8 60")
    check(0x68, 0x5089, "000100ffff000100")
    check(0x6e, 0xc2af, "73b42040200200")
    if args.test:
        subprocess.run([str(args.test.resolve()), str(args.track), args.format], check=True)


if __name__ == "__main__":
    main()
