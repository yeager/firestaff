#!/usr/bin/env python3
"""Check the inline bitmap calling convention in authenticated Track 02."""
import hashlib
import os
from pathlib import Path

EDITIONS = {
    "JP": ("b7afb338ad31be1025b53f9aff12d73a",
           "62a39bbf43415c9739c41c2481080a49", 224, 0x83181, 0x93120, 0x5981, 0xb920, 0x2f2c),
    "US": ("f23601102138f87c33025877767ebf76",
           "ceb02343868f80cec899e9b239aff2da", 225, 0x83983, 0x939a3, 0x5983, 0xb9a3, 0x2f09),
}


def verify(path, kind, edition):
    raw_md5, iso_md5, pregap, code, tile, entry, iterator, backup = edition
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
            raise ValueError(f"Unexpected {kind} chain source at {offset:#x}")

    check(code, bytes.fromhex("fa 7a e8 d0 01 c8 86 03 84 04 a6 01 a4 02 68 85 "
                             "01 68 85 02 5a da a0 01 b1 01 aa c8 b1 01 a8 6c 03 20 "
                             "18 65 01 85 03 90 02 e6 02 a5 02 85 04 68 85 01 "
                             "68 85 02 6c 03 20"))
    check(tile, bytes.fromhex("73 a7 20") + backup.to_bytes(2, "little") +
          bytes.fromhex("15 00 20") + entry.to_bytes(2, "little") +
          bytes.fromhex("86 b7 84 bb a0 03 b1 01 85 ba c8 b1 01 f0 4c "
                        "85 b9 c8 b1 01 f0 45 85 b8 c8 20") +
          (iterator-0x5d).to_bytes(2, "little") + bytes.fromhex("44 97"))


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
                print(f"PASS: {region} {kind} bitmap chain")
                checked += 1
    return 0 if checked else 77


if __name__ == "__main__":
    raise SystemExit(main())
