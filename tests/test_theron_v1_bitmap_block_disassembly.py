#!/usr/bin/env python3
"""Verify the bounded block resolver against private original Track 02 media."""
import hashlib
import os
from pathlib import Path

EDITIONS = {
    "JP": ("FIRESTAFF_THERON_TRACK02_JP_RAW",
           "b7afb338ad31be1025b53f9aff12d73a", 0x81800, 0x4fb,
           "e213d5bfd77c1af8dceae03ed4c095b06189a0b2dec0c42df80108ee17a3fc1a",
           bytes.fromhex("0058")),
    "US": ("FIRESTAFF_THERON_TRACK02_RAW",
           "f23601102138f87c33025877767ebf76", 0x82000, 0x501,
           "01b965450659e80fc68d50b44bef252b34189dfbd3fa65648fac33eaf948c967",
           bytes.fromhex("7080")),
}


def verify(path, edition):
    _, md5, base, bank_helper, resolver_hash, pointer = edition
    raw = Path(path).read_bytes()
    if len(raw) % 2352 or hashlib.md5(raw).hexdigest() != md5:
        raise ValueError(f"Unexpected original Track 02 identity: {path}")

    def read(offset, size):
        return bytes(raw[(i // 2048) * 2352 + 16 + i % 2048]
                     for i in range(base + offset, base + offset + size))

    resolver = read(0x25e1, 0x31)
    if hashlib.sha256(resolver).hexdigest() != resolver_hash:
        raise ValueError("Unexpected $69:C5E1 resolver")
    jsr = bytes((0x20, (bank_helper + 0x4000) & 255,
                 (bank_helper + 0x4000) >> 8))
    if resolver[0x12:0x15] != jsr:
        raise ValueError("Unexpected MPR5 helper call")
    if read(bank_helper, 10) != bytes.fromhex("08481865005320682860"):
        raise ValueError("Unexpected bank helper")
    if hashlib.sha256(read(0x264b, 0x68)).hexdigest() != (
        "d6940859d45416a98437bd0de609c169d4f6cfee38be9df8320d857e1b64bd88"
    ):
        raise ValueError("Unexpected block dispatch")
    for delta, destination in ((0, 0x62), (0x13, 0x6a),
                               (0x26, 0x72), (0x39, 0x7a)):
        if read(0x2672 + delta, 7) != bytes((0x73, 0, 0xa0,
                                            destination, 0x20, 8, 0)):
            raise ValueError("Unexpected TII")
    # $7E0C is in bank $69 under the observed JP MPR3 mapping.
    if read(0x2000 + 0x1e0c, 2) != pointer:
        raise ValueError("Unexpected source pointer fixture")


def main():
    checked = 0
    for name, edition in EDITIONS.items():
        path = os.environ.get(edition[0])
        if path:
            verify(path, edition)
            print(f"PASS: {name} original Track 02 block source")
            checked += 1
    if not checked:
        print("SKIP: private Theron Track 02 BINs are not staged")
        return 77
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
