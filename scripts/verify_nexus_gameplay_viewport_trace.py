#!/usr/bin/env python3
"""Verify the bounded Ymir gameplay viewport initialization trace."""
import argparse
import csv
import hashlib
import io
import os
from pathlib import Path
import sys

TRACE_HASH = "89a3d461bfe5c1c2b5352fc0bf9ebc491f7689c33c3c7402b82c38a833f52e55"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace", nargs="?", type=Path,
                        default=os.environ.get("FIRESTAFF_NEXUS_GAMEPLAY_VIEWPORT_TRACE"))
    args = parser.parse_args()
    if not args.trace:
        print("SKIP: authenticated gameplay viewport trace unavailable")
        return 77
    data = args.trace.read_bytes()
    if hashlib.sha256(data).hexdigest() != TRACE_HASH:
        raise ValueError("Gameplay viewport trace identity mismatch")
    rows = list(csv.DictReader(io.StringIO(data.decode("ascii"))))
    if len(rows) != 163:
        raise ValueError("Unexpected viewport trace row count")
    writes = [r for r in rows if r["caller_target"] == "0x6025200"]
    expected = [(0x6025230, 0x6049af8, 160), (0x6025232, 0x6049afa, 112),
                (0x602523a, 0x6049afc, 0), (0x602523c, 0x6049afe, 0),
                (0x6025242, 0x6049b00, 320), (0x6025244, 0x6049b02, 224),
                (0x602524a, 0x6049b04, 256)]
    actual = [(int(r["instruction_pc"], 0), int(r["address"], 0), int(r["value"], 0))
              for r in writes if r["sh2"] == "master" and r["origin"] == "cpu"
              and r["width"] == "2" and r["vdp1_frame"] == "13134"
              and r["caller_return_address"] == "0x602e5ee"
              and r["caller_stack_targets"] == "0x6025200|0x602e598"]
    if actual != expected or len(writes) != len(expected):
        raise ValueError("Gameplay viewport initializer writes differ")
    print("PASS: gameplay viewport words and caller observed in Ymir")
    return 0


if __name__ == "__main__":
    sys.exit(main())
