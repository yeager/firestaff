#!/usr/bin/env python3
"""Verify the bounded IRQ display paths on private original Track 02 BINs."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys

EDITIONS = (
    ("jp", "FIRESTAFF_THERON_TRACK02_JP_RAW", "b7afb338ad31be1025b53f9aff12d73a",
     0x81800, 0,
     "690a3d531aa2215c9bd743b752a7f1e96f5d0e1c7564bf35a867256817f95f93"),
    ("us", "FIRESTAFF_THERON_TRACK02_RAW", "f23601102138f87c33025877767ebf76",
     0x82000, 3,
     "b25dc315f4aafab0bb6f3a75ca51ab47f33f5c8fbcfbe0097b4250dae5f49e94"),
)


def verify(path, edition):
    name, _, md5, base, delta, irq_hash = edition
    raw = Path(path).read_bytes()
    if len(raw) % 2352 or hashlib.md5(raw).hexdigest() != md5:
        raise ValueError(f"{name}: unexpected Track 02 identity")

    def read(pc, size):
        start = base + (pc & 8191)
        return bytes(raw[(i // 2048) * 2352 + 16 + i % 2048]
                     for i in range(start, start + size))

    spans = (
        (0x42e7 + delta, 95, irq_hash),
        (0x4359 + delta, 33,
         "6ad2640fd52849a7f0667b153239c98464f60db9815a388846889863b38a036f"),
        (0x4398 + delta, 19,
         "5b53ee6ef8c34394994b501a348c6c52fbd3dcbb26f3d1a359c64fdae226e57a"),
    )
    for pc, length, digest in spans:
        if hashlib.sha256(read(pc, length)).hexdigest() != digest:
            raise ValueError(f"{name}: unexpected source span at {pc:04x}")
    irq = read(0x42e7 + delta, 95)
    assert irq[:2] == bytes.fromhex("44 70")  # palette flush
    assert irq[7:14] == bytes.fromhex("20 ed d6 a5 05 f0 4f")
    assert bytes.fromhex("03 12 13 fd 23 06 64 05") in irq
    assert irq[-2:] == bytes.fromhex("03 02")  # VWR selected


def main():
    if len(sys.argv) > 2:
        return 2
    count = 0
    for edition in EDITIONS:
        path = os.environ.get(edition[1])
        if path:
            verify(path, edition)
            if len(sys.argv) == 2:
                subprocess.run([sys.argv[1], edition[0], path], check=True)
            print(f"PASS: {edition[0]} original IRQ display instructions")
            count += 1
    if not count:
        print("SKIP: private Theron Track 02 BINs are not staged")
        return 77
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
