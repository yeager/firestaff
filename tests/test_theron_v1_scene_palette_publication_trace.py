#!/usr/bin/env python3
"""Check the cold draw return and deferred palette queue/IRQ ordering."""
import hashlib
import os
from pathlib import Path
import sys

SHA256 = "a6d6cd0c76e2619feae408ab4009400ff81f4a7e54e2119bccafacd93f39c47e"


def main():
    path = os.environ.get("FIRESTAFF_THERON_PALETTE_PUBLICATION_TRACE")
    if not path:
        print("SKIP: private palette publication trace not staged")
        return 77
    try:
        raw = Path(path).read_bytes()
        if hashlib.sha256(raw).hexdigest() != SHA256:
            raise ValueError("unexpected capture hash")
        lines = raw.decode("ascii").splitlines()
        if lines[0] != "FIRESTAFF_THERON_PALETTE_PUBLICATION_TRACE_V1" or lines[-1] != "end complete=1":
            raise ValueError("incomplete trace")
        rows = [dict(x.split("=", 1) for x in line.split()) for line in lines[1:-1]]
        if [int(r["seq"]) for r in rows] != list(range(33)):
            raise ValueError("invalid event sequence")
        expected = (
            (0, "4233", "c7de", "6b", "ad392e", "28bc,0030,00", "01"),
            (7, "4248", "422a", "68", "20c543", "28bc,0030,00", "01"),
            (8, "4248", "43c5", "68", "78e605", "28bc,0030,00", "01"),
            (10, "4248", "43c8", "68", "e60658", "28bc,0030,00", "01"),
            (13, "4248", "422d", "68", "ada027", "28bc,0030,00", "01"),
            (17, "4248", "4239", "68", "adfe2d", "28bc,0030,00", "01"),
            (19, "4248", "423e", "68", "209843", "28bc,0030,00", "01"),
            (20, "4248", "4398", "68", "64d3a9", "28bc,0030,00", "01"),
            (26, "4248", "43a4", "68", "64d2a9", "28bc,0000,00", "01"),
            (29, "4248", "43aa", "68", "60a900", "28bc,0000,10", "01"),
            (30, "4248", "4241", "68", "9cfe2d", "28bc,0000,10", "01"),
            (31, "4248", "4244", "68", "60ad7c", "28bc,0000,10", "00"),
            (32, "4249", "435d", "68", "64d3a5", "28bc,0000,10", "00"),
        )
        for i, frame, pc, bank, code, queue, count in expected:
            r = rows[i]
            if (r["frame"], r["pc"], r["bank"], r["bytes"], r["queue"], r["count"]) != (
                    frame, pc, bank, code, queue, count):
                raise ValueError(f"unexpected source event at {i}")
        for r in rows[7:]:
            if r["pending"] != "00" or r["scratch"] != "00009200":
                raise ValueError("unexpected live pending or scratch state")
    except (OSError, ValueError, KeyError, IndexError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        return 1
    print("PASS: authenticated draw return, deferred queue and IRQ flush")
    return 0


if __name__ == "__main__":
    sys.exit(main())
