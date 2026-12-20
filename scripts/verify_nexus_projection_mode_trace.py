#!/usr/bin/env python3
"""Verify the bounded Ymir cold-boot projection-mode write trace."""
import argparse
import csv
import hashlib
import io
import os
from pathlib import Path
import sys

TRACE_HASH = "c0dde05e3a57d5389ef2814e38ed4d81de8099d0d28989e824b58dbaedfd282e"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace", nargs="?", type=Path,
                        default=os.environ.get("FIRESTAFF_NEXUS_PROJECTION_MODE_TRACE"))
    args = parser.parse_args()
    if not args.trace:
        print("SKIP: authenticated projection mode trace unavailable")
        return 77
    data = args.trace.read_bytes()
    if hashlib.sha256(data).hexdigest() != TRACE_HASH:
        raise ValueError("Projection mode trace identity mismatch")
    rows = list(csv.DictReader(io.StringIO(data.decode("ascii"))))
    if len(rows) != 67 or any(not 0x060970e0 <= int(r["address"], 0) < 0x060970e4
                              for r in rows):
        raise ValueError("Unexpected projection mode trace rows")
    selected = [r for r in rows if r["instruction_pc"] == "0x608964e"]
    expected = [(str(frame), ret, stack)
                for frame in (6895, 11514)
                for ret, stack in (
                    ("0x6089116", "0x6089644|0x6089038|0x60116b0"),
                    ("0x60116c4", "0x6089644|0x60116b0"))]
    actual = [(r["vdp1_frame"], r["caller_return_address"], r["caller_stack_targets"])
              for r in selected
              if r["sh2"] == "master" and r["origin"] == "cpu"
              and r["caller_target"] == "0x6089644"
              and r["width"] == "4" and r["value"] == "0x2"]
    if actual != expected or len(selected) != len(expected):
        raise ValueError("Title projection mode writes differ")
    resets = [r for r in rows if r["instruction_pc"] == "0x60125d2"
              and r["width"] == "4" and r["value"] == "0x0"]
    if len(resets) != 57 or not any(6895 < int(r["vdp1_frame"]) < 11514 for r in resets):
        raise ValueError("Projection mode resets differ")
    print("PASS: title mode-two writes and intervening mode-zero resets in Ymir")
    return 0


if __name__ == "__main__":
    sys.exit(main())
