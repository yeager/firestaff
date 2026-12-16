#!/usr/bin/env python3
"""Check the readback instruction projection against authenticated media."""
import hashlib
import os
from pathlib import Path

EDITIONS = {
    "JP": ("b7afb338ad31be1025b53f9aff12d73a",
           "62a39bbf43415c9739c41c2481080a49", 224, 0x931B9),
    "US": ("f23601102138f87c33025877767ebf76",
           "ceb02343868f80cec899e9b239aff2da", 225, 0x93A3C),
}
CODE = bytes.fromhex("78 03 01 73 b4 20 02 00 02 00 03 02 "
                     "f3 02 00 62 20 20 00 58")


def verify(path, kind, edition):
    raw_md5, iso_md5, pregap, offset = edition
    data = Path(path).read_bytes()
    if hashlib.md5(data).hexdigest() != (raw_md5 if kind == "RAW" else iso_md5):
        raise ValueError(f"Unexpected {kind} identity: {path}")
    if kind == "RAW":
        actual = bytes(data[(i // 2048) * 2352 + 16 + i % 2048]
                       for i in range(offset, offset + len(CODE)))
    else:
        start = offset - pregap * 2048
        actual = data[start:start+len(CODE)]
    if actual != CODE:
        raise ValueError("Unexpected readback instructions")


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
                print(f"PASS: {region} {kind} bitmap readback")
                checked += 1
    return 0 if checked else 77


if __name__ == "__main__":
    raise SystemExit(main())
