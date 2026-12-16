#!/usr/bin/env python3
"""Check the CDDA scheduling gates against private original Track 02 media."""
import hashlib
import os
from pathlib import Path

EDITIONS = {
    "JP": ("FIRESTAFF_THERON_TRACK02_JP_RAW",
           "b7afb338ad31be1025b53f9aff12d73a", 0x81800, 0x42bd, 0x4114, 0x42ba),
    "US": ("FIRESTAFF_THERON_TRACK02_RAW",
           "f23601102138f87c33025877767ebf76", 0x82000, 0x42c0, 0x4114, 0x42bd),
}


def verify(path, edition):
    _, md5, base, irq, gate, counter = edition
    raw = Path(path).read_bytes()
    if len(raw) % 2352 or hashlib.md5(raw).hexdigest() != md5:
        raise ValueError(f"Unexpected original Track 02 identity: {path}")

    def check(address, expected):
        start = base + (address & 0x1fff)
        actual = bytes(raw[(i // 2048) * 2352 + 16 + i % 2048]
                       for i in range(start, start + len(expected)))
        if actual != expected:
            raise ValueError(f"Unexpected scheduling instructions at {address:04x}")

    check(irq, bytes.fromhex("5a da ad 00 00 29 04 f0 04 fa 7a 68 40 43 08 48 43 40 48"))
    fade = counter + 1
    check(irq + 19, bytes((0xad, counter & 255, counter >> 8, 0xf0, 3,
                           0xce, counter & 255, counter >> 8, 0xad,
                           fade & 255, fade >> 8, 0xf0, 3,
                           0xce, fade & 255, fade >> 8)))
    poll = 0x4411 if irq == 0x42bd else 0x4415
    check(gate, bytes((0x0f, 0x3d, 0xc7, 0x20, poll & 255, poll >> 8,
                       0x4c, 0x50, 0x40)))


def main():
    checked = 0
    for name, edition in EDITIONS.items():
        path = os.environ.get(edition[0])
        if path:
            verify(path, edition)
            print(f"PASS: {name} original Track 02 CDDA scheduling gates")
            checked += 1
    if not checked:
        print("SKIP: private Theron Track 02 BINs are not staged")
        return 77
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
