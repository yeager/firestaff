#!/usr/bin/env python3
"""Verify the Ymir projection-mode read and its register context."""
import argparse
import csv
import hashlib
import io
import os
from pathlib import Path
import sys

HASHES = {
    "sh2-memory-read-trace.csv": "d5abadf0e9daae6ad8646e354127382f0aa7e5dfc464a83acc5a60c504e35695",
    "sh2-memory-read-register-snapshots.csv": "13c0819150495a999c3a182b68b9d4d2a9bed29b5ea5840aece09f645e9373f5",
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", nargs="?", type=Path,
                        default=os.environ.get("FIRESTAFF_NEXUS_PROJECTION_READ_TRACE_DIR"))
    args = parser.parse_args()
    if not args.directory:
        print("SKIP: authenticated projection read trace unavailable")
        return 77
    files = {}
    for name, digest in HASHES.items():
        data = (args.directory / name).read_bytes()
        if hashlib.sha256(data).hexdigest() != digest:
            raise ValueError(f"Projection read trace identity mismatch: {name}")
        files[name] = list(csv.DictReader(io.StringIO(data.decode("ascii"))))
    reads = files["sh2-memory-read-trace.csv"]
    registers = files["sh2-memory-read-register-snapshots.csv"]
    if len(reads) != 5 or len(registers) != 5:
        raise ValueError("Unexpected projection read count")
    for i, (read, regs) in enumerate(zip(reads, registers)):
        if (read["sh2"] != "master" or read["origin"] != "cpu"
                or read["instruction_pc"] != "0x60896b4" or read["address"] != "0x60970e0"
                or read["width"] != "4" or regs["read_row"] != str(i)
                or regs["vdp1_frame"] != read["vdp1_frame"]
                or regs["pc"] != read["instruction_pc"] or regs["r1"] != "0x60970e0"
                or regs["r3"] != "0x2" or regs["r4"] != "0x100" or regs["r5"] != "0x100"
                or regs["pr"] != read["caller_return_address"]):
            raise ValueError("Projection read context differs")
    gameplay = reads[-1]
    if (gameplay["vdp1_frame"] != "13134" or gameplay["caller_target"] != "0x6025200"
            or gameplay["caller_return_address"] != "0x602e5ee"):
        raise ValueError("Gameplay projection read caller differs")
    print("PASS: gameplay reads the mode word with both projection arguments at 256")
    return 0


if __name__ == "__main__":
    sys.exit(main())
