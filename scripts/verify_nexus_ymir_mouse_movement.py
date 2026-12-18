#!/usr/bin/env python3
"""Verify the paired Nexus pad and late-mouse movement trace receipts."""

import argparse
import csv
from pathlib import Path


def verify(directory):
    counts = {}
    for name in ("pad", "late-mouse"):
        capture = directory / name
        bundle = dict(line.split("=", 1) for line in
                      (capture / "sh2-memory-read-trace-bundle.txt").read_text().splitlines()
                      if "=" in line)
        required = {
            "bundle_complete": "1",
            "trace_file_complete": "1",
            "register_snapshot_file_complete": "1",
            "master_dropped": "0",
            "slave_dropped": "0",
            "instruction_pc": "0x601947c",
            "sh2_ram_read_frame_begin": "1353",
            "sh2_ram_read_frame_end_exclusive": "1540",
        }
        if any(bundle.get(key) != value for key, value in required.items()):
            raise ValueError(f"{name}: incomplete or unexpected trace")
        with (capture / "sh2-memory-read-register-snapshots.csv").open(newline="") as stream:
            rows = list(csv.DictReader(stream))
        if len(rows) != int(bundle["trace_rows"]):
            raise ValueError(f"{name}: row count mismatch")
        if any(row["sh2"] != "master" or row["origin"] != "cpu" or
               int(row["instruction_pc"], 0) != 0x601947C or
               not 1353 <= int(row["vdp1_frame"]) < 1540 for row in rows):
            raise ValueError(f"{name}: unexpected read")
        counts[name] = len(rows)
    if counts != {"pad": 2420, "late-mouse": 0}:
        raise ValueError(f"Unexpected movement comparison {counts}")
    return counts


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture_directory", type=Path)
    args = parser.parse_args()
    print("Verified movement reads:", verify(args.capture_directory))


if __name__ == "__main__":
    main()
