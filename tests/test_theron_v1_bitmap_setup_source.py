#!/usr/bin/env python3
"""Verify the bitmap setup instructions against authenticated Track 02."""
import hashlib
import os
from pathlib import Path

EDITIONS = {
    "JP": ("b7afb338ad31be1025b53f9aff12d73a",
           "62a39bbf43415c9739c41c2481080a49", 224, 0x930a9, 0x4842),
    "US": ("f23601102138f87c33025877767ebf76",
           "ceb02343868f80cec899e9b239aff2da", 225, 0x9392c, 0x4848),
}


def verify(path, kind, edition):
    raw_md5, iso_md5, pregap, code, table = edition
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
            raise ValueError(f"Unexpected {kind} setup source at {offset:#x}")

    check(code, bytes.fromhex("a5 aa 18 65 b2 85 aa a5 ab 65 b3 85 ab 60 "
                             "a5 b4 18 69 10 85 b4 90 02 e6 b5 60"))
    check(code+0x1a, bytes.fromhex("a5 07 0a 0a 0a 85 b6 aa bd") +
          table.to_bytes(2, "little") + bytes.fromhex(
          "64 b3 0a 26 b3 0a 26 b3 0a 26 b3 0a 26 b3 85 b2 60 a6 b6 bd") +
          (table+2).to_bytes(2, "little") + bytes.fromhex("85 aa bd") +
          (table+3).to_bytes(2, "little") + bytes.fromhex(
          "85 ab a5 ba 4a 4a 4a a8 f0 05 44 b4 88 d0 fb "
          "73 aa 20 b4 20 02 00 a5 bb 4a 4a 4a a8 f0 0c "
          "44 ae 88 d0 fb 73 b4 20 aa 20 02 00 "
          "a5 ba 29 07 85 ba a5 bb 29 07 85 bb 60"))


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
                print(f"PASS: {region} {kind} bitmap setup")
                checked += 1
    return 0 if checked else 77


if __name__ == "__main__":
    raise SystemExit(main())
