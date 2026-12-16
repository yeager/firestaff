#!/usr/bin/env python3
"""Verify the bounded A097 prelude and A000 call on original media."""
import hashlib
import os
from pathlib import Path

EDITIONS = (
    ("jp", "FIRESTAFF_THERON_TRACK02_JP_RAW", "b7afb338ad31be1025b53f9aff12d73a",
     0x81800, "99a881361a8d8463f6d092c2f33692cf625fe338bf42278af09ba7596f170d0c",
     "209ea93b2ddbb7b669993c0bca520f7c8738df812a0b8655ecc3abc42b497b46"),
    ("us", "FIRESTAFF_THERON_TRACK02_RAW", "f23601102138f87c33025877767ebf76",
     0x82000, "4fbf7908c3cf1dce6b906d939c5c49c34cacf4f0d922cd30d949b3fe3d63a31a",
     "fe04c2a09a20b961ed45108c79da934a95a0abe67746c5f60d9c7962f50625e9"),
)


def verify(e, path):
    name, _, md5, base, prelude_hash, call_hash = e
    raw = Path(path).read_bytes()
    if len(raw) % 2352 or hashlib.md5(raw).hexdigest() != md5:
        raise ValueError(f"{name}: unexpected Track 02 identity")

    def read(bank, pc, n):
        start = base + (bank-0x68)*8192 + (pc & 8191)
        return bytes(raw[(i//2048)*2352 + 16 + i%2048] for i in range(start, start+n))

    for bank, pc, n, digest in (
        (0x68, 0x411d, 2, "96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7"),
        (0x70, 0xa097, 0x32, prelude_hash), (0x70, 0xa000, 0x1b, call_hash),
    ):
        if hashlib.sha256(read(bank, pc, n)).hexdigest() != digest:
            raise ValueError(f"{name}: unexpected source at {pc:04x}")
    if read(0x70, 0xa0c9, 7) != bytes.fromhex("03 fe 8e 02 27 20 00") or \
       read(0x70, 0xa0d0, 3) != bytes.fromhex("a0 03 02"):
        raise ValueError(f"{name}: inline call arguments differ")


def main():
    count = 0
    for edition in EDITIONS:
        path = os.environ.get(edition[1])
        if path:
            verify(edition, path)
            print(f"PASS: {edition[0]} original A097/A000 instructions")
            count += 1
    if not count:
        print("SKIP: private Track 02 BINs are not staged")
        return 77
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
