#!/usr/bin/env python3
"""Check bounded outline-list inputs against private JP Track 02."""
import hashlib
import os
from pathlib import Path
import subprocess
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
    payload = b"".join(raw[i+16:i+2064] for i in range(0, len(raw), 2352))
    binary = os.environ.get("FIRESTAFF_THERON_V1_OUTLINE_LIST_TEST_BINARY")
    # Call sites observed in the isolated cold frame-4300 trace.
    for address, count, admitted in ((0x4933, 5, True), (0x4e57, 1, True),
                                    (0x4e6b, 1, True), (0x4ea4, 3, True),
                                    (0x4175, 3, False)):
        offset = 0x81800 + (address & 0x1fff)
        if payload[offset:offset+3] != bytes.fromhex("204aba"):
            raise ValueError(f"Unexpected JSR at 68:{address:04x}")
        start = offset + 3
        data = payload[start:start+4*count+1]
        if len(data) != 4*count+1 or data[-1] != 255:
            raise ValueError("Missing source terminator")
        records = [data[i:i+4] for i in range(0, 4*count, 4)]
        if any(r[0] == 255 for r in records):
            raise ValueError("Premature terminator")
        ordered = all(r[1] >= r[0] and r[3] > r[2] for r in records)
        if ordered != admitted:
            raise ValueError("Unexpected record domain")
        if binary:
            subprocess.run([binary, "--stdin" if admitted else "--reject-stdin"],
                           input=data, check=True)
    print("PASS: authentic JP contour lists" + (" through native VDC" if binary else ""))
    return 0


if __name__ == "__main__":
    sys.exit(main())
