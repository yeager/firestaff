#!/usr/bin/env python3
"""Verify the bounded Ymir trace of the Nexus Load control palette pulse."""

import argparse
import csv
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace", type=Path)
    parser.add_argument("bundle", type=Path)
    args = parser.parse_args()
    bundle = dict(line.split("=", 1) for line in args.bundle.read_text().splitlines() if "=" in line)
    if (bundle.get("bundle_complete") != "1" or bundle.get("trace_file_complete") != "1"
            or bundle.get("master_dropped") != "0" or bundle.get("slave_dropped") != "0"
            or int(bundle["address_begin"], 0) != 0x05f00018
            or int(bundle["address_end_exclusive"], 0) != 0x05f0001c):
        raise ValueError("Incomplete or unexpected trace bundle")
    with args.trace.open(newline="") as stream:
        rows = list(csv.DictReader(stream))
    if len(rows) != int(bundle["trace_rows"]) or len(rows) < 3:
        raise ValueError("Unexpected trace length")
    values = []
    for row in rows:
        if (row["sh2"] != "master" or row["origin"] != "cpu"
                or int(row["instruction_pc"], 0) != 0x06038e82
                or int(row["address"], 0) != 0x05f00018 or int(row["width"]) != 2):
            raise ValueError("Unexpected writer")
        word = int(row["value"], 0)
        if word & 0xffe0 != 0x8000:
            raise ValueError("Unexpected scalar color")
        values.append(word & 31)
    direction = values[1] - values[0]
    if direction not in (-1, 1):
        raise ValueError("Unexpected initial step")
    for previous, current in zip(values, values[1:]):
        if previous == 0:
            direction = 1
        elif previous == 31:
            direction = -1
        if current != previous + direction:
            raise ValueError("Unexpected scalar progression")
    print(f"PASS: {len(values)} writes, scalar {values[0]} to {values[-1]}")


if __name__ == "__main__":
    main()
