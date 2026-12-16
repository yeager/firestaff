#!/usr/bin/env python3
"""Compare a recorded SH-2 matrix store with matrices in a Ymir WRAM dump.

The dump is taken at capture end, so input values are candidates, not a
proof of their values at the instant of the call.
"""
import argparse
import ctypes
import csv
import json
import struct
from pathlib import Path


def compose(left, right):
    return [
        (sum(left[4 * row + k] * right[4 * k + col] for k in range(3))
         + (left[4 * row + 3] * 65536 if col == 3 else 0)) >> 16
        for row in range(3) for col in range(4)
    ]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dump", type=Path)
    parser.add_argument("--frame", type=int, required=True)
    parser.add_argument("--destination", type=lambda s: int(s, 0), required=True)
    parser.add_argument("--native-library", type=Path)
    args = parser.parse_args()
    root = args.dump
    receipt = (root / "sh2-memory-write-trace-bundle.txt").read_text()
    fields = dict(line.split("=", 1) for line in receipt.splitlines() if "=" in line)
    if (fields.get("bundle_complete") != "1" or fields.get("master_dropped") != "0"
            or fields.get("slave_dropped") != "0"):
        raise SystemExit("Incomplete write trace")
    dest = args.destination
    with (root / "sh2-memory-read-register-snapshots.csv").open() as stream:
        calls = [r for r in csv.DictReader(stream)
                 if int(r["vdp1_frame"]) == args.frame and r["sh2"] == "master"
                 and int(r["pc"], 16) == 0x6088C8A and int(r["r6"], 16) == dest]
    if not calls:
        raise SystemExit("No matching register snapshots")
    call = calls[-1]
    left, right = (int(call[key], 16) for key in ("r4", "r5"))
    with (root / "sh2-memory-write-trace.csv").open() as stream:
        writes = [r for r in csv.DictReader(stream)
                  if int(r["vdp1_frame"]) == args.frame and r["sh2"] == "master"
                  and int(r["caller_target"], 16) == 0x6088C72
                  and dest <= int(r["address"], 16) < dest + 48]
    if len(writes) < 12:
        raise SystemExit("Insufficient output writes")
    writes = writes[-12:]
    values = {int(r["address"], 16): int(r["value"], 16) for r in writes
              if r["width"] == "4"}
    if set(values) != set(range(dest, dest + 48, 4)):
        raise SystemExit("Last writes do not cover one complete matrix")
    recorded = [values[dest + 4 * i] for i in range(12)]
    ram = (root / "wram-hi.bin").read_bytes()

    def matrix(address):
        offset = address - 0x6000000
        if offset < 0 or offset + 48 > len(ram):
            raise SystemExit("Matrix outside WRAM")
        return struct.unpack_from(">12i", ram, offset)

    final_output = [v & 0xFFFFFFFF for v in matrix(dest)]
    a, b = matrix(left), matrix(right)
    predicted = [v & 0xFFFFFFFF for v in compose(a, b)]
    result = {"frame": args.frame, "left": hex(left), "right": hex(right),
              "destination": hex(dest), "dump_matches_recorded": final_output == recorded,
              "composition_matches_recorded": predicted == recorded,
              "input_provenance": "capture-end WRAM, not call-time values"}
    if args.native_library:
        lib = ctypes.CDLL(str(args.native_library.resolve()))
        words = ctypes.c_int32 * 12
        lib.nexus_v1_fixed_compose.argtypes = [ctypes.POINTER(ctypes.c_int32)] * 3
        lib.nexus_v1_fixed_compose.restype = ctypes.c_int
        output = words()
        ok = lib.nexus_v1_fixed_compose(words(*a), words(*b), output)
        result["native_matches_recorded"] = bool(ok) and [v & 0xFFFFFFFF for v in output] == recorded
    print(json.dumps(result, indent=2))
    if (final_output != recorded or predicted != recorded
            or result.get("native_matches_recorded") is False):
        raise SystemExit(1)


if __name__ == "__main__":
    main()
