#!/usr/bin/env python3
"""Compare native collision probe arguments with a live Ymir SH-2 trace."""

import argparse
import csv
import ctypes
from pathlib import Path


def require(condition, message):
    if not condition:
        raise ValueError(message)


def verify(directory, library):
    bundle = dict(
        line.split("=", 1)
        for line in (directory / "sh2-memory-read-trace-bundle.txt").read_text().splitlines()
        if "=" in line
    )
    require(
        bundle.get("bundle_complete") == "1"
        and bundle.get("register_snapshot_file_complete") == "1"
        and bundle.get("master_dropped") == "0"
        and int(bundle["instruction_pc"], 0) == 0x601975E,
        "Incomplete or unexpected trace",
    )
    with (directory / "sh2-memory-read-register-snapshots.csv").open(newline="") as source:
        rows = list(csv.DictReader(source))
    require(
        rows and all(
            row["sh2"] == "master" and row["origin"] == "cpu"
            and int(row["instruction_pc"], 0) == 0x601975E
            for row in rows
        ),
        "Unexpected source read",
    )
    # Other callers use the placement routine too. The five-probe loop
    # returns to 060191ee after each call to 0601974e.
    rows = [row for row in rows if int(row["pr"], 0) == 0x60191EE]
    require(rows and len(rows) % 5 == 0, "Incomplete probe groups")
    lib = ctypes.CDLL(str(library.resolve()))
    probe = lib.nexus_v1_saturn_collision_probe_parameters
    probe.argtypes = [
        ctypes.c_uint16, ctypes.c_int32, ctypes.c_uint,
        ctypes.POINTER(ctypes.c_uint16), ctypes.POINTER(ctypes.c_int32),
    ]
    probe.restype = ctypes.c_int
    for start in range(0, len(rows), 5):
        group = rows[start:start + 5]
        require(len({row["vdp1_frame"] for row in group}) == 1, "Unpaired probes")
        angle = int(group[2]["r0"], 0) & 0xFFFF
        scale = ctypes.c_int32(int(group[2]["r5"], 0)).value
        for index, row in enumerate(group):
            actual_angle, actual_scale = ctypes.c_uint16(), ctypes.c_int32()
            require(
                probe(angle, scale, index, ctypes.byref(actual_angle),
                      ctypes.byref(actual_scale)) == 1
                and actual_angle.value == (int(row["r0"], 0) & 0xFFFF)
                and actual_scale.value == ctypes.c_int32(int(row["r5"], 0)).value,
                f"Probe mismatch at row {start + index}",
            )
    return len(rows) // 5


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace", type=Path)
    parser.add_argument("library", type=Path)
    args = parser.parse_args()
    print(f"Verified {verify(args.trace, args.library)} live collision probe groups")


if __name__ == "__main__":
    main()
