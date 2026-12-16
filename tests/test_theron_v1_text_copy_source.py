#!/usr/bin/env python3
"""Verify the bounded JP copy loop and optional authentic write observations."""
import hashlib
import os
from pathlib import Path
import re
import sys


def main():
    path = os.environ.get("FIRESTAFF_THERON_TRACK02_JP_RAW")
    if not path:
        print("SKIP: private JP Track 02 is not staged")
        return 77
    raw = Path(path).read_bytes()
    if len(raw) % 2352 or hashlib.sha256(raw).hexdigest() != (
        "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb"
    ):
        raise ValueError("Unexpected JP Track 02 identity")
    payload = b"".join(raw[i + 16:i + 2064] for i in range(0, len(raw), 2352))
    expected = bytes.fromhex(
        "b1b7f01c100ac89df327e8b1b7c8800ac8c90ad005ee7628a5b99df327e880e0"
        "62a4bbc000d002a981bcf227c4b9f003ee76289df3279df42760"
    )
    offset = 0x81800 + (0x6d - 0x68) * 0x2000 + (0xdabb & 0x1fff)
    if payload[offset:offset + len(expected)] != expected:
        raise ValueError("Unexpected JP text copy loop")
    trace = os.environ.get("FIRESTAFF_THERON_V1_TEXT_COPY_WRITES")
    if trace:
        data = Path(trace).read_bytes()
        if hashlib.sha256(data).hexdigest() != (
            "5b2b7bd62952b27ab1f79d9b60f988b17ac47956e306e81b2f6913f64bb3bc26"
        ):
            raise ValueError("Unexpected text copy write trace identity")
        rows = [dict(re.findall(rb"(\w+)=(\w+)", l)) for l in data.splitlines()]
        writes = [r for r in rows if r[b"frame"] == b"4232" and r[b"pc"] == b"dad5"]
        first = writes[:32]
        source_offset = 0x81800 + (0x75 - 0x68) * 0x2000 + (0x71d8 & 0x1fff)
        source = payload[source_offset:source_offset + 32]
        if len(first) != 32:
            raise ValueError("Incomplete observed copy")
        for i, row in enumerate(first):
            if (int(row[b"address"], 16) != 0x27f3 + i or
                    int(row[b"value"], 16) != source[i]):
                raise ValueError("Observed copy differs from source")
    print("PASS: authentic JP text copy loop" + (" and write trace" if trace else ""))
    return 0


if __name__ == "__main__":
    sys.exit(main())
