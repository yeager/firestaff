#!/usr/bin/env python3
"""Verify the bounded wait and main-loop paths in private original media."""
import hashlib
import os
from pathlib import Path

EDITIONS = (
    ("jp", "FIRESTAFF_THERON_TRACK02_JP_RAW", "b7afb338ad31be1025b53f9aff12d73a",
     0x81800, 0x4526, 0x4d69, 0x4346,
     "18d3ebbdfcc8e3f1f1f25364c4a9328791b5168e58e06c5cd3f54dd21a78f4d5",
     "eb7473d0a21ea1c8fa96f8f29b874b21ec7d295cf7e5c7eca2a0d1d3174aad61",
     "40b3fc5226ed3030cd23b8c1fccd6ab3bc9bee484f41168e95b9eda91291ca64"),
    ("us", "FIRESTAFF_THERON_TRACK02_RAW", "f23601102138f87c33025877767ebf76",
     0x82000, 0x452c, 0x4d68, 0x4349,
     "12c5fb929fffab1c8feb340e6d5febf00ce3fd4ef89a52f14c240854639611bf",
     "0e89b432fd05f332a0590924d7bc9c0fd7e744bd19419853375207ce00501e02",
     "1df19e6d08954a5a3b9025bc3bc93ee6513c0ed0df7c8bcdecf30693e65fb2d5"),
)


def verify(edition, path):
    name, _, md5, base, wait, caller, irq, main_hash, caller_hash, irq_hash = edition
    raw = Path(path).read_bytes()
    if len(raw) % 2352 or hashlib.md5(raw).hexdigest() != md5:
        raise ValueError(f"{name}: unexpected Track 02 identity")

    def read(pc, size):
        start = base + (pc & 8191)
        return bytes(raw[(i // 2048) * 2352 + 16 + i % 2048]
                     for i in range(start, start + size))

    expected = bytes.fromhex("08 58 ad b7 28 cd b7 28 f0 fb 28 60 f0 05 44 f0 ca d0 f9 60")
    if read(wait, 20) != expected:
        raise ValueError(f"{name}: wait instructions differ")
    for pc, size, digest in ((0x4031, 0x130, main_hash),
                            (caller, 10, caller_hash), (irq, 9, irq_hash)):
        if hashlib.sha256(read(pc, size)).hexdigest() != digest:
            raise ValueError(f"{name}: unexpected source span at {pc:04x}")
    if read(0x4050, 6) != bytes((0x20, wait & 255, wait >> 8, 0x9c, 0xb7, 0x28)):
        raise ValueError(f"{name}: main wait/clear instructions differ")
    if read(caller + 2, 6) != bytes((0xa2, 10, 0x20, (wait + 12) & 255,
                                     (wait + 12) >> 8, 0x60)):
        raise ValueError(f"{name}: counted caller differs")


def main():
    count = 0
    for edition in EDITIONS:
        path = os.environ.get(edition[1])
        if path:
            verify(edition, path)
            print(f"PASS: {edition[0]} original wait and main-loop instructions")
            count += 1
    if not count:
        print("SKIP: private Theron Track 02 BINs are not staged")
        return 77
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
