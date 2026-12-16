#!/usr/bin/env python3
"""Check the bitmap iterator and address helpers in authenticated Track 02."""
import hashlib
import os
from pathlib import Path

EDITIONS = {
    "JP": ("b7afb338ad31be1025b53f9aff12d73a",
           "62a39bbf43415c9739c41c2481080a49", 224, 0x93148, 0x930a9, 0xb8b7, 0xb8a9, 0x59a3),
    "US": ("f23601102138f87c33025877767ebf76",
           "ceb02343868f80cec899e9b239aff2da", 225, 0x939cb, 0x9392c, 0xb93a, 0xb92c, 0x59a5),
}


def verify(path, kind, edition):
    raw_md5, iso_md5, pregap, code, helpers, column, row, continuation = edition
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
            raise ValueError(f"Unexpected {kind} iterator source at {offset:#x}")

    backup = 0x2f2c if continuation == 0x59a3 else 0x2f09
    init = 0x5981 if continuation == 0x59a3 else 0x5983
    check(code-0x28, bytes.fromhex("73 a7 20") + backup.to_bytes(2, "little")
          + bytes.fromhex("15 00 20") + init.to_bytes(2, "little")
          + bytes.fromhex("86 b7 84 bb a0 03 b1 01 85 ba c8 b1 01 f0 4c "
                          "85 b9 c8 b1 01 f0 45 85 b8 c8 20")
          + (row+0x1a).to_bytes(2, "little"))
    check(helpers, bytes.fromhex("a5 aa 18 65 b2 85 aa a5 ab 65 b3 85 ab 60 "
                                  "a5 b4 18 69 10 85 b4 90 02 e6 b5 60"))
    check(code, bytes.fromhex(
        "64 a7 a5 bb 85 b1 a5 b9 85 ad 73 aa 20 b4 20 02 00 44 46 "
        "a5 ad 18 65 b1 38 e9 08 90 0b f0 09 85 ad 64 b1 20"
    ) + column.to_bytes(2, "little") + bytes.fromhex(
        "80 e9 a5 b8 18 65 ba 38 e9 08 90 0b f0 09 85 b8 64 ba 20"
    ) + row.to_bytes(2, "little") + bytes.fromhex("80 c3 73")
      + (0x2f2c if continuation == 0x59a3 else 0x2f09).to_bytes(2, "little")
      + bytes.fromhex("a7 20 15 00 a9 06 4c") + continuation.to_bytes(2, "little"))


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
                print(f"PASS: {region} {kind} bitmap iterator")
                checked += 1
    return 0 if checked else 77


if __name__ == "__main__":
    raise SystemExit(main())
