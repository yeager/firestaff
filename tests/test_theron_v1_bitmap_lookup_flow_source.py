#!/usr/bin/env python3
"""Verify the bounded lookup flow against original regional media."""
import hashlib
import os
from pathlib import Path

EDITIONS = {
    "JP": ("b7afb338ad31be1025b53f9aff12d73a",
           "62a39bbf43415c9739c41c2481080a49", 224, 0x81800, 0x91800),
    "US": ("f23601102138f87c33025877767ebf76",
           "ceb02343868f80cec899e9b239aff2da", 225, 0x82000, 0x92000),
}
SETUP = bytes.fromhex("03 01 a5 21 18 65 92 a6 22 8d 02 00 8e 03 00 "
    "03 00 8d 02 00 8e 03 00 03 02 18 69 08 85 99 86 9a "
    "82 0f 9b 07 20 a5 c5 82 4c 99 c7 4c 56 c9")
LOOKUP = bytes.fromhex("82 b4 62 b9 00 a0 8d 02 00 b4 6a b9 00 a0 8d 03 00 "
    "e8 e0 08 d0 eb 82 b4 72 b9 00 a0 8d 02 00 b4 7a b9 00 a0 8d 03 00 "
    "e8 e0 08 d0 eb 4c 1a c7")
ADVANCE = bytes.fromhex("a5 92 f0 03 20 98 ca a5 20 c9 c8 90 0b 64 20 "
    "18 65 a0 85 a0 90 02 e6 a1 18 a5 96 30 08 65 21 90 0a e6 22 "
    "80 06 65 21 b0 02 c6 22 85 21 60")


def verify(path, kind, edition):
    raw_md5, iso_md5, pregap, code_base, tile_base = edition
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
            raise ValueError(f"Unexpected {kind} code at {offset:#x}")

    for address, code in ((0xc6ec, SETUP), (0xc956, LOOKUP), (0xc71a, ADVANCE),
                          (0xca98, bytes.fromhex("03 01 a5 21 18 65 94 aa a5 22 65 95")),
                          (0xc717, bytes.fromhex("4c 56 c9"))):
        check(code_base + 0x2000 + (address & 0x1fff), code)
    # $C4DA installs the row-indexed jump operands. Index zero selects
    # the loop, while indices 1..7 select the unrolled suffixes.
    patch = bytes.fromhex("a5 92 38 e5 24 29 07 85 92 aa bd 48 c7 8d 15 c7 "
        "bd 50 c7 8d 16 c7 bd 76 c8 8d 74 c8 bd 7e c8 8d 75 c8 "
        "bd 46 c9 8d 18 c7 bd 4e c9 8d 19 c7 bd 0e ca 8d 0c ca "
        "bd 16 ca 8d 0d ca 60")
    check(code_base + 0x2000 + (0xc4da & 0x1fff), patch)
    check(code_base + 0x2000 + (0xc946 & 0x1fff),
          bytes.fromhex("56 85 96 a7 b8 c9 da eb c9 c9 c9 c9 c9 c9 c9 c9"))
    check(code_base + 0x2000 + (0xca0e & 0x1fff),
          bytes.fromhex("1e 1e 2f 40 51 62 73 84 ca ca ca ca ca ca ca ca"))
    # $B959 calls $B9A1 from the tile iterator.
    tile_call = 0xb959 if tile_base == 0x91800 else 0xb9dc
    check(tile_base + (tile_call & 0x1fff), bytes.fromhex("44 46"))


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
                print(f"PASS: {region} {kind} lookup flow")
                checked += 1
    return 0 if checked else 77


if __name__ == "__main__":
    raise SystemExit(main())
