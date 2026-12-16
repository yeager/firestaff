#!/usr/bin/env python3
"""Check bounded sprite and joypad paths on private original Track 02 BINs."""
import hashlib
import os
from pathlib import Path

EDITIONS = (
    ("jp", "FIRESTAFF_THERON_TRACK02_JP_RAW", "b7afb338ad31be1025b53f9aff12d73a",
     0x81800, 0,
     "74ad1f78f09c54cdef4bddb6096f9c19732a2a340c69510100b16ab5c4f111d0",
     "870257c1ac9234102ed685da364e4ccb5033b623e86036ee99723939d05a89c6"),
    ("us", "FIRESTAFF_THERON_TRACK02_RAW", "f23601102138f87c33025877767ebf76",
     0x82000, 1,
     "3271b0ee6540d20571912b94cba936e0b90dcdc673400f22d9a6ce91e8116b1b",
     "5d717cb51f9c524dbe757982e754e3679d0b92e851eebe9a8037b64b58f07608"),
)


def verify(path, edition):
    name, _, md5, base, us, sprite_hash, joy_hash = edition
    raw = Path(path).read_bytes()
    if len(raw) % 2352 or hashlib.md5(raw).hexdigest() != md5:
        raise ValueError(f"{name}: unexpected Track 02 identity")

    def read(bank, pc, n):
        start = base + (bank - 0x68) * 8192 + (pc & 8191)
        return bytes(raw[(i // 2048) * 2352 + 16 + i % 2048]
                     for i in range(start, start + n))

    for bank, pc, length, digest in (
        (0x6d, 0xd64d, 191, sprite_hash),
        (0x68, 0x4701 + 6*us, 125, joy_hash),
        (0x68, 0x44b0 + 6*us, 55,
         "a78591997fc796a314642d42f7bcee2445de2b1e6e90b81479e2afc554f5d837"),
    ):
        if hashlib.sha256(read(bank, pc, length)).hexdigest() != digest:
            raise ValueError(f"{name}: unexpected span at {bank:02x}:{pc:04x}")
    irq = read(0x68, 0x4346 + 3*us, 9)
    expected = bytes((0x20, 0xb6 if us else 0xb0, 0x44, 0xee, 0xb7, 0x28,
                      0x20, 0x07 if us else 0x01, 0x47))
    if irq != expected:
        raise ValueError(f"{name}: unexpected IRQ tail")


def main():
    count = 0
    for edition in EDITIONS:
        path = os.environ.get(edition[1])
        if path:
            verify(path, edition)
            print(f"PASS: {edition[0]} original sprite and joypad instructions")
            count += 1
    if not count:
        print("SKIP: private Theron Track 02 BINs are not staged")
        return 77
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
