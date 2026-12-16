#!/usr/bin/env python3
"""Check the JP source step and an optional paired CPU trace."""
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
    def at(address, length):
        offset = 0x81800 + (address & 0x1fff)
        return payload[offset:offset + length]
    if at(0x5084, 8) != bytes.fromhex("000100ffff000100"):
        raise ValueError("Unexpected cardinal delta table")
    code = bytes.fromhex("86328433a8b984501865328532aab988501865338533a860")
    if at(0x50af, len(code)) != code:
        raise ValueError("Unexpected source step instructions")
    trace = os.environ.get("FIRESTAFF_THERON_V1_GRID_STEP_FLOW")
    if trace:
        data = Path(trace).read_bytes()
        if hashlib.sha256(data).hexdigest() != (
            "aefca0d2f607f4ac0228c2dd4c6d58d22f803417c1c5d21f283ff5a9469938c3"
        ):
            raise ValueError("Unexpected grid step trace identity")
        rows = [dict(re.findall(rb"(\w+)=(\w+)", l))
                for l in data.splitlines()]
        if not rows or len(rows) % 2:
            raise ValueError("Incomplete step trace")
        checked = 0
        for start, end in zip(rows[::2], rows[1::2]):
            if start[b"pc"] != b"50af" or end[b"pc"] != b"50c6":
                raise ValueError("Unpaired source step")
            direction = int(start[b"a"], 16)
            if direction >= 4:
                continue
            x, y = int(start[b"x"], 16), int(start[b"y"], 16)
            dx, dy = ((0, -1), (1, 0), (0, 1), (-1, 0))[direction]
            x, y = (x + dx) & 255, (y + dy) & 255
            if (int(end[b"x"], 16) != x or int(end[b"y"], 16) != y or
                    int(end[b"scratch_x"], 16) != x or
                    int(end[b"scratch_y"], 16) != y or int(end[b"a"], 16) != y):
                raise ValueError("Source step result mismatch")
            checked += 1
        if not checked:
            raise ValueError("No cardinal source steps")
    print("PASS: authentic JP cardinal step" + (" and paired trace" if trace else ""))
    return 0


if __name__ == "__main__":
    sys.exit(main())
