#!/usr/bin/env python3
"""Check source-bound main presentation paths against private original media."""
import hashlib
import os
from pathlib import Path

EDITIONS = (
    ("jp", "FIRESTAFF_THERON_TRACK02_JP_RAW", "b7afb338ad31be1025b53f9aff12d73a",
     0x81800, 0x4dbd, 0xb8c3, 0xba4a, 0x44fb,
     "93293f6c7504560a87f800bd2ba5fa2e08fa9894026a7d45edd8b0d18c5191f9",
     "0288bf34d5c2bba25383c59796e3a017a205522a3b1391da1e28e4cc462c9cc4",
     "7e4c87da5e784a664e9277fb305712ec54af597daaadc212549b713b86357153"),
    ("us", "FIRESTAFF_THERON_TRACK02_RAW", "f23601102138f87c33025877767ebf76",
     0x82000, 0x4dbc, 0xb946, 0xbacd, 0x4501,
     "6aab60f08401a08ed11d35a748b4ec941fd6285d266b6351bb497bd22e4f52ac",
     "3a68d9540f22cc22473789a56521e6cb8342422e554d8fe755c198b5d73c7c01",
     "398d6ae09791c8765a000873f8fd2c1ade55378c673c1ea994936d5805248b87"),
)


def verify(e, path):
    name, _, md5, base, main, surface, outline, mapper, mh, sh, oh = e
    raw = Path(path).read_bytes()
    if len(raw) % 2352 or hashlib.md5(raw).hexdigest() != md5:
        raise ValueError(f"{name}: unexpected Track 02 identity")

    def read(bank, pc, n):
        start = base + (bank - 0x68)*8192 + (pc & 8191)
        return bytes(raw[(i//2048)*2352 + 16 + i%2048] for i in range(start, start+n))

    for bank, pc, size, digest in ((0x68, main, 56, mh), (0x70, surface, 11, sh),
                                   (0x70, outline, 16, oh),
                                   (0x68, mapper, 10, "b3ed3c7ba137e415e3e6e8343b0bb52efa05e3d76d3459f5b63f9d543065c46f")):
        if hashlib.sha256(read(bank, pc, size)).hexdigest() != digest:
            raise ValueError(f"{name}: unexpected source at {pc:04x}")
    if read(0x68, main+22, 5) != bytes((10,12,10,12,255)):
        raise ValueError(f"{name}: outline record differs")


def main():
    count = 0
    for edition in EDITIONS:
        path = os.environ.get(edition[1])
        if path:
            verify(edition, path)
            print(f"PASS: {edition[0]} original main presentation instructions")
            count += 1
    if not count:
        print("SKIP: private Track 02 BINs are not staged")
        return 77
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
