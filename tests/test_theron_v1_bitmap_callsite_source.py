#!/usr/bin/env python3
"""Check the observed bitmap call sites in authenticated regional media."""
import hashlib
import os
from pathlib import Path

EDITIONS = {
    "JP": ("b7afb338ad31be1025b53f9aff12d73a",
           "62a39bbf43415c9739c41c2481080a49", 224, 0x81800, 0xb920, 0x44fb,
           (0xc800,0xc871,0xda3a,0xda42,0xdac7)),
    "US": ("f23601102138f87c33025877767ebf76",
           "ceb02343868f80cec899e9b239aff2da", 225, 0x82000, 0xb9a3, 0x4501,
           (0xc80e,0xc87f,0xdb83,0xdb8b,0xdada)),
}
BANKS = (0x6b,0x6b,0x6d,0x6d,0x6a)
RECORDS = ((0,0,0,0x60,0x28),(0,0x0a,0x16,0x45,9),
           (0,0,0,0xa0,0x10),(0,0xa0,0,0xa0,0x10),(2,0,0,0x2b,7))


def verify(path, kind, edition):
    raw_md5, iso_md5, pregap, base, target, mapper, returns = edition
    data = Path(path).read_bytes()
    if hashlib.md5(data).hexdigest() != (raw_md5 if kind == "RAW" else iso_md5):
        raise ValueError(f"Unexpected {kind} identity: {path}")

    def check(offset, expected):
        if kind == "RAW":
            actual = bytes(data[(i // 2048) * 2352 + 16 + i % 2048]
                           for i in range(offset, offset + len(expected)))
        else:
            start = offset - pregap * 2048
            actual = data[start:start+len(expected)]
        if actual != expected:
            raise ValueError(f"Unexpected {kind} call site at {offset:#x}")

    check(base + (mapper & 0x1fff), bytes.fromhex("08 48 18 65 00 53 20 68 28 60"))
    for i, (bank, ret, record) in enumerate(zip(BANKS, returns, RECORDS)):
        if target != 0xb920 and i in (2,3):
            record = record[:4] + (6,)
        offset = base + (bank - 0x68)*8192 + (ret & 0x1fff) - 2
        check(offset, b"\x20" + target.to_bytes(2, "little") + bytes(record))
        if i in (0,1,2,4) and not (target != 0xb920 and i==2):
            check(offset-5, b"\xa9\x08\x20" + mapper.to_bytes(2, "little"))
    if target != 0xb920:
        check(base+5*8192+0x1b62, bytes.fromhex("a9 08 20 01 45 a9 0b 85 07"))


def main():
    checked = 0
    for region, edition in EDITIONS.items():
        for kind in ("RAW", "ISO"):
            path = os.environ.get(f"FIRESTAFF_THERON_TRACK02_{region}_{kind}")
            if not path and kind == "RAW":
                env = "FIRESTAFF_THERON_TRACK02_JP_RAW" if region == "JP" else "FIRESTAFF_THERON_TRACK02_RAW"
                path = os.environ.get(env)
            if path:
                verify(path, kind, edition)
                print(f"PASS: {region} {kind} bitmap call sites")
                checked += 1
    return 0 if checked else 77


if __name__ == "__main__":
    raise SystemExit(main())
