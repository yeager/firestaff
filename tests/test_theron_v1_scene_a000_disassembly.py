#!/usr/bin/env python3
"""Verify the bounded A000 map probe against private original media."""
import hashlib
import os
from pathlib import Path

EDITIONS = (
    ("jp", "FIRESTAFF_THERON_TRACK02_JP_RAW", "b7afb338ad31be1025b53f9aff12d73a",
     0x81800, 0x4fb2, 0x50f1,
     "39c20469097517964b38eafd313542e04980486b29decf3f819e72fac853c013",
     "209ea93b2ddbb7b669993c0bca520f7c8738df812a0b8655ecc3abc42b497b46"),
    ("us", "FIRESTAFF_THERON_TRACK02_RAW", "f23601102138f87c33025877767ebf76",
     0x82000, 0x4fb7, 0x50f6,
     "4f81559b3dea5dcf60f2a40a7f8b068c194d0987b0c8cdb61dd5d7d0d02cd27b",
     "fe04c2a09a20b961ed45108c79da934a95a0abe67746c5f60d9c7962f50625e9"),
)


def verify(e, path):
    name, _, md5, base, bounds, probe, ph, ah = e
    raw = Path(path).read_bytes()
    if len(raw) % 2352 or hashlib.md5(raw).hexdigest() != md5:
        raise ValueError(f"{name}: unexpected Track 02 identity")

    def read(bank, pc, n):
        start = base + (bank-0x68)*8192 + (pc & 8191)
        return bytes(raw[(i//2048)*2352 + 16 + i%2048] for i in range(start, start+n))

    for bank, pc, n, digest in ((0x68, probe, 19, ph), (0x70, 0xa000, 27, ah),
                               (0x68, bounds, 17, "41fb4fd61884fd413753d3cbc3b5be09d7c2ae10aef64963bb6f207af41f61d8")):
        if hashlib.sha256(read(bank, pc, n)).hexdigest() != digest:
            raise ValueError(f"{name}: unexpected source at {pc:04x}")
    if hashlib.sha256(read(0x70, 0xa0c6, 13)).hexdigest() != \
            "1e68b1f5fd209668530349fe59045efa5aaed2fe267108edbe407269525aba8a":
        raise ValueError(f"{name}: unexpected call sites")


def main():
    count = 0
    for edition in EDITIONS:
        path = os.environ.get(edition[1])
        if path:
            verify(edition, path)
            print(f"PASS: {edition[0]} original A000 map probe")
            count += 1
    if not count:
        print("SKIP: private Track 02 BINs are not staged")
        return 77
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
