#!/usr/bin/env python3
"""Verify the $C71A continuation against original regional media."""
import hashlib
import os
import sys
from pathlib import Path

SPAN_SHA256 = "dcb719239f9cfbcd6a1074b25ec4412ae432739880e75162b392fc76a2d3989c"
IDENTITIES = {
    "JP": ("b7afb338ad31be1025b53f9aff12d73a", 0x81800, 224),
    "US": ("f23601102138f87c33025877767ebf76", 0x82000, 225),
}


def main():
    checked = 0
    for region, (md5, base, pregap) in IDENTITIES.items():
        for kind in ("RAW", "ISO"):
            path = os.environ.get(f"FIRESTAFF_THERON_TRACK02_{region}_{kind}")
            if not path:
                continue
            data = Path(path).read_bytes()
            expected = md5 if kind == "RAW" else {
                "JP": "62a39bbf43415c9739c41c2481080a49",
                "US": "ceb02343868f80cec899e9b239aff2da",
            }[region]
            if hashlib.md5(data).hexdigest() != expected:
                raise ValueError(f"Unexpected {region} {kind} identity")
            start = base + 0x2000 + (0xc71a & 0x1fff)
            span = bytes(data[(i // 2048) * 2352 + 16 + i % 2048]
                         if kind == "RAW" else data[i - pregap * 2048]
                         for i in range(start, start + 44))
            if hashlib.sha256(span).hexdigest() != SPAN_SHA256:
                raise ValueError(f"Unexpected {region} continuation")
            checked += 1
    return 0 if checked else 77


if __name__ == "__main__":
    sys.exit(main())
