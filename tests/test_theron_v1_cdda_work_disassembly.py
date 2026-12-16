#!/usr/bin/env python3
"""Verify the shared work-byte transitions against original Track 02."""
import hashlib
import os
from pathlib import Path

EDITIONS = {
    "JP": ("FIRESTAFF_THERON_TRACK02_JP_RAW",
           "b7afb338ad31be1025b53f9aff12d73a", 0x81800, 0xfc, 0xdd, 0xba, 0x4349),
    "US": ("FIRESTAFF_THERON_TRACK02_RAW",
           "f23601102138f87c33025877767ebf76", 0x82000, 0xfd, 0xe3, 0xbb, 0x434c),
}


def verify(path, edition):
    _, md5, base, limit, trampoline, inline, irq = edition
    raw = Path(path).read_bytes()
    if len(raw) % 2352 or hashlib.md5(raw).hexdigest() != md5:
        raise ValueError(f"Unexpected original Track 02 identity: {path}")

    def check(address, expected):
        start = base + (address & 0x1fff)
        actual = bytes(raw[(i // 2048) * 2352 + 16 + i % 2048]
                       for i in range(start, start + len(expected)))
        if actual != expected:
            raise ValueError(f"Unexpected work-byte instructions at {address:04x}")

    check(0x4053, bytes.fromhex("9c b7 28"))
    check(irq, bytes.fromhex("ee b7 28"))
    inline_low = 0x4c if trampoline == 0xdd else 0x5f
    check(0x40d7, bytes((0x20, trampoline, 0x45, inline_low, inline, 0x64, 0x3d)))
    check(0x45dd if trampoline == 0xdd else 0x45e3,
          bytes.fromhex("85 d8 84 d9 68 7a 85 d4 84 d5 18 69 02"))
    poll = 0x4411 if limit == 0xfc else 0x4415
    check(0x410a, bytes((0xad, 0xb7, 0x28, 0xcd, limit, 0x2f, 0x90, 2,
                        0x87, 0x3d, 0x0f, 0x3d, 0xc7, 0x20, poll & 255,
                        poll >> 8, 0x4c, 0x50, 0x40)))


def main():
    checked = 0
    for name, edition in EDITIONS.items():
        path = os.environ.get(edition[0])
        if path:
            verify(path, edition)
            print(f"PASS: {name} original Track 02 work-byte transitions")
            checked += 1
    if not checked:
        print("SKIP: private Theron Track 02 BINs are not staged")
        return 77
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
