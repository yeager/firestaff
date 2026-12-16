#!/usr/bin/env python3
"""Verify the cold source-owned base palette copy and deferred publication."""
import hashlib
import os
from pathlib import Path
import sys

SHA256 = "a32e24c845f875d0c5c44cc009632a58d2008e02da9f9a243a48280fba41b9a4"


def main():
    path = os.environ.get("FIRESTAFF_THERON_PALETTE_POST_TRACE")
    if not path:
        print("SKIP: private palette post trace not staged")
        return 77
    try:
        raw = Path(path).read_bytes()
        if hashlib.sha256(raw).hexdigest() != SHA256:
            raise ValueError("unexpected capture hash")
        lines = raw.decode("ascii").splitlines()
        if lines[0] != "FIRESTAFF_THERON_COLD_PALETTE_POST_TRACE_V1" or lines[-1] != "end complete=1":
            raise ValueError("incomplete trace")
        rows = [dict(x.split("=", 1) for x in line.split()) for line in lines[1:-1]]
        if [int(r["seq"]) for r in rows] != list(range(4296)):
            raise ValueError("invalid event sequence")
        expected = (
            (0, "4229", "d9b5", "6d", "64d3a9"),
            (22, "4230", "435d", "68", None),
            (181, "4231", "435d", "68", None),
            (199, "4231", "d9fe", "6d", None),
            (2959, "4232", "c1d1", "6a", "daa90c"),
            (2964, "4232", "c1d9", "6a", "bd3d69"),
            (2965, "4232", "c1dc", "6a", "d0069c"),
            (2966, "4232", "c1de", "6a", "9cfd2d"),
            (2968, "4232", "c27c", "6a", "20dd45"),
            (2969, "4232", "461f", "68", "20ffd9"),
            (2970, "4232", "d9ff", "6d", "adfd2d"),
            (2980, "4232", "da15", "6d", "73f76b"),
            (2981, "4232", "da1c", "6d", "eefe2d"),
            (2982, "4232", "da1f", "6d", None),
            (4295, "4233", "c7de", "6b", "ad392e"),
        )
        for i, frame, pc, bank, opcode in expected:
            r = rows[i]
            if (r["frame"], r["pc"], r["bank"]) != (frame, pc, bank) or (
                    opcode is not None and r["bytes"] != opcode):
                raise ValueError(f"unexpected source event at {i}")
        for i, queue, selector, count, mpr3 in (
            (0, "28bc,0120,00", "00", "00", "76"),
            (20, "28bc,0010,20", "00", "00", "76"),
            (179, "28bc,0030,10", "00", "00", "76"),
            (199, "28bc,0030,00", "00", "00", "76"),
            (2964, "28bc,0030,00", "00", "00", "74"),
            (2981, "28bc,0030,00", "00", "00", "76"),
            (2982, "28bc,0030,00", "00", "01", "76"),
            (4295, "28bc,0030,00", "00", "01", "74"),
        ):
            r = rows[i]
            if (r["queue"], r["selector"], r["count"], r["mpr3"]) != (
                    queue, selector, count, mpr3):
                raise ValueError(f"unexpected live state at {i}")
        if rows[2964]["x"] != "00" or rows[2965]["a"] != "00":
            raise ValueError("unexpected base selection")
        if (rows[4295]["redraw"], rows[4295]["gate"], rows[4295]["busy"],
                rows[4295]["da"]) != ("01", "01", "00", "01"):
            raise ValueError("unexpected draw entry")
    except (OSError, ValueError, KeyError, IndexError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        return 1
    print("PASS: authenticated cold palette copy and deferred publication boundary")
    return 0


if __name__ == "__main__":
    sys.exit(main())
