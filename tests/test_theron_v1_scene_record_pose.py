#!/usr/bin/env python3
"""Exercise the bounded record pose projection with original Track 02 media."""
import hashlib
import os
import re
from pathlib import Path
import subprocess
import sys


def verify_trace(path):
    data = Path(path).read_bytes()
    if hashlib.sha256(data).hexdigest() != (
            "62679a49b6a5b9f6006070339e4b41d894acd926cbfd74f9cf70549b60a8ea4b"):
        raise ValueError("Unexpected JP live pose capture")
    text = data.decode("ascii")
    record = re.search(r"^record frame=4238 ptr=75b7 bank=74 b2=([0-9a-f]{2}) "
                       r"b3=([0-9a-f]{2}) b5=([0-9a-f]{2}) ", text, re.M)
    if not record:
        raise ValueError("Missing JP source record")
    b2, b3, b5 = (int(value, 16) for value in record.groups())
    x, y = b2 & 31, (b2 >> 5) | ((b3 & 3) << 3)
    if (x, y) != (2, 3):
        raise ValueError("Unexpected JP record projection")
    position = record.end()
    for event in (
        f"write frame=4238 addr=20b4 old=00 value={x:02x} pc=c295 ",
        f"write frame=4238 addr=20b5 old=00 value={y:02x} pc=c297 ",
        f"write frame=4238 addr=2040 old=00 value={x:02x} pc=c2af ",
        f"write frame=4238 addr=2041 old=00 value={y:02x} pc=c2af ",
    ):
        found = text.find(event, position)
        if found < 0:
            raise ValueError("Missing ordered JP pose write")
        position = found + len(event)
    return b5


def main():
    variants = (
        ("JP_RAW", "b7afb338ad31be1025b53f9aff12d73a"),
        ("JP_ISO", "62a39bbf43415c9739c41c2481080a49"),
        ("US_RAW", "f23601102138f87c33025877767ebf76"),
        ("US_ISO", "ceb02343868f80cec899e9b239aff2da"),
    )
    args = []
    for suffix, md5 in variants:
        path = os.environ.get("FIRESTAFF_THERON_TRACK02_" + suffix)
        if not path:
            return 77
        args.extend((path, md5))
    trace = os.environ.get("THERON_LIVE_POSE_TRACE")
    if trace:
        verify_trace(trace)
    subprocess.run([sys.argv[1], *args], check=True)
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        sys.exit(1)
