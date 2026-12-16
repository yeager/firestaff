#!/usr/bin/env python3
"""Verify the bounded scene tail against the original JP instruction bytes."""
import hashlib
import os
from pathlib import Path
import sys


def main():
    path = os.environ.get("FIRESTAFF_THERON_TRACK02_JP_RAW")
    if not path:
        print("SKIP: private JP Track 02 is not staged")
        return 77
    raw = Path(path).read_bytes()
    if (len(raw) % 2352 or hashlib.sha256(raw).hexdigest() !=
            "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb"):
        raise ValueError("Unexpected JP Track 02 identity")
    start = 0x81800 + 2 * 0x2000 + (0xda5b & 0x1fff)
    code = bytes(raw[p // 2048 * 2352 + 16 + p % 2048]
                 for p in range(start, start + 0x2a))
    if hashlib.sha256(code).hexdigest() != (
            "f81f945556e7215d925e4314edc9a8ecf8b2db1b6c62b720b5b56edcc9d5d95b"):
        raise ValueError("Unexpected JP scene tail")
    start = 0x81800 + 2 * 0x2000 + (0xdade & 0x1fff)
    code = bytes(raw[p // 2048 * 2352 + 16 + p % 2048]
                 for p in range(start, start + 0x27))
    if hashlib.sha256(code).hexdigest() != (
            "1b7a54a5c7c4e71f1ebfd3c25c1d37537758e525d6820e0920addf17d9913572"):
        raise ValueError("Unexpected JP scene tail continuation")
    print("PASS: authentic JP scene tail instruction windows")
    return 0


if __name__ == "__main__":
    sys.exit(main())
