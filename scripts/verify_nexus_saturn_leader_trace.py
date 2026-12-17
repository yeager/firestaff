#!/usr/bin/env python3
"""Verify the retail Nexus leader field and SH-2 selection writes."""
import argparse
import csv
import hashlib
from pathlib import Path
import struct

DM_SHA = "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124"
RAM_SHA = (
    "0ad09871c3193b91aaa0a39b3275df8a47630ca8aa4ed36b2cb988d9a3583a72",
    "a1a67240a907030f37ca97aab85885b5238f27248fb6c59bda4a313ccc47e6db",
    "135bc27b412f115f2309f891b4bdb62892a8ea20c8d46307ff9e7efea10be440",
    "a481c567b87a287075c220b887123b5adcd3f4c61aa76ff725e45a6b342f13da",
)
TRACE_SHA = "6ac3c9fd6e2f912ba40408fc88a6e10d60feba094dc1acc5790dfdf686ddf3d0"


def checked(path, expected):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != expected:
        raise SystemExit(f"Unexpected SHA-256: {path}")
    return data


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("evidence", type=Path)
    args = parser.parse_args()
    dm = checked(args.dm, DM_SHA)
    for address, expected in {
        0x06036c10: "0316", 0x06036c6e: "0316", 0x06036c70: "1e43",
        0x06036c78: "2402", 0x06036cd0: "0607fba0",
        0x06036cd4: "04008000", 0x06036cd8: "04008080",
        0x06036cdc: "060798e0",
    }.items():
        offset = address - 0x06010000
        if dm[offset:offset + len(expected) // 2].hex() != expected:
            raise SystemExit(f"Unexpected instruction or literal at {address:#x}")
    for leader, digest in enumerate(RAM_SHA):
        ram = checked(args.evidence / f"leader{leader}-wram-hi.bin", digest)
        if len(ram) != 0x100000 or struct.unpack_from(">H", ram, 0x80090)[0] != 4 or \
                struct.unpack_from(">I", ram, 0x8009c)[0] != leader:
            raise SystemExit(f"Unexpected runtime context for leader {leader}")
    trace = args.evidence / "trace" / "roster-write-trace.csv"
    checked(trace, TRACE_SHA)
    with trace.open(newline="") as stream:
        rows = list(csv.DictReader(stream))
    actual = [(int(r["instruction_pc"], 0), int(r["address"], 0),
               int(r["width"], 0), int(r["value"], 0))
              for r in rows if r["instruction_pc"] in
              ("0x6036c10", "0x6036c6e", "0x6036c70")]
    expected = [(0x06036c10, 0x0607ffa8, 4, 0x04008000),
                (0x06036c6e, 0x0607fe6c, 4, 0x04008080),
                (0x06036c70, 0x0608009c, 4, 2)]
    if actual != expected:
        raise SystemExit(f"Unexpected selection writes: {actual}")
    redraw = args.evidence / "trace" / "redraw-write-trace.csv"
    checked(redraw, "15a702ffdf499a4da4ac6c4e9d8424912e3844251f42e1a0006ba41fe810c6fd")
    with redraw.open(newline="") as stream:
        writes = [(int(r["instruction_pc"], 0), int(r["address"], 0),
                   int(r["width"], 0), int(r["value"], 0))
                  for r in csv.DictReader(stream) if r["instruction_pc"] == "0x6036c78"]
    if writes != [(0x06036c78, 0x060798e0, 4, 0x50)]:
        raise SystemExit(f"Unexpected redraw write: {writes}")
    print("PASS: four runtime indices and retail selection and redraw writes")


if __name__ == "__main__":
    main()
