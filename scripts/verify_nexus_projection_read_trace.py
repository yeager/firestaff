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
VALUE_HASHES = {
    "sh2-memory-read-trace.csv": "cffc962cc4d9092e9b1589d80731d7e4846c7e2021101163de5fa70cf2793d25",
    "sh2-memory-read-register-snapshots.csv": "001efe45256edece6828ddeadfb565d3bb33d1de7962e2ec2ed2f058d632fd96",
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--value", action="store_true", help="check the read after the mode comparison")
    parser.add_argument("directory", nargs="?", type=Path,
                        default=None)
    args = parser.parse_args()
    if not args.directory:
        path = os.environ.get("FIRESTAFF_NEXUS_PROJECTION_VALUE_TRACE_DIR" if args.value
                              else "FIRESTAFF_NEXUS_PROJECTION_READ_TRACE_DIR")
        args.directory = Path(path) if path else None
    if not args.directory:
        print("SKIP: authenticated projection read trace unavailable")
        return 77
    files = {}
    for name, digest in (VALUE_HASHES if args.value else HASHES).items():
        data = (args.directory / name).read_bytes()
        if hashlib.sha256(data).hexdigest() != digest:
            raise ValueError(f"Projection read trace identity mismatch: {name}")
        files[name] = list(csv.DictReader(io.StringIO(data.decode("ascii"))))
    reads = files["sh2-memory-read-trace.csv"]
    registers = files["sh2-memory-read-register-snapshots.csv"]
    if len(reads) != 5 or len(registers) != 5:
        raise ValueError("Unexpected projection read count")
    for i, (read, regs) in enumerate(zip(reads, registers)):
        pc = "0x60896c0" if args.value else "0x60896b4"
        address = "0x60970ec" if args.value else "0x60970e0"
        if (read["sh2"] != "master" or read["origin"] != "cpu"
                or read["instruction_pc"] != pc or read["address"] != address
                or read["width"] != "4" or regs["read_row"] != str(i)
                or regs["vdp1_frame"] != read["vdp1_frame"]
                or regs["pc"] != read["instruction_pc"] or regs["r3"] != "0x2"
                or regs["r4"] != "0x100" or regs["r5"] != "0x100"):
            raise ValueError("Projection read context differs")
        if args.value:
            if (regs["r1"] != "0x60873d8" or regs["r2"] != "0x2"
                    or regs["r14"] != "0x60970ec" or regs["pr"] != "0x60896c2"):
                raise ValueError("Loaded projection mode differs")
        elif regs["r1"] != "0x60970e0" or regs["pr"] != read["caller_return_address"]:
            raise ValueError("Projection mode read context differs")
    gameplay = reads[-1]
    if (gameplay["vdp1_frame"] != "13134" or gameplay["caller_target"] != "0x6025200"
            or gameplay["caller_return_address"] != "0x602e5ee"):
        raise ValueError("Gameplay projection read caller differs")
    print("PASS: projection mode two is retained in R2 during the gameplay axis read" if args.value
          else "PASS: gameplay reads the mode word with both projection arguments at 256")
    return 0


if __name__ == "__main__":
    sys.exit(main())
