#!/usr/bin/env python3
"""Verify scheduled Shuttle Mouse reports in the two Ymir capture bundles."""

import argparse
import csv
from pathlib import Path


def require(condition, message):
    if not condition:
        raise ValueError(message)


def read_reports(path):
    with path.open(newline="") as stream:
        return list(csv.DictReader(stream))


def verify_port(directory, port):
    capture = directory / f"port{port}"
    bundle = dict(line.split("=", 1) for line in
                  (capture / "ymir-debug-trace-bundle.txt").read_text().splitlines()
                  if "=" in line)
    require(bundle.get("smpc_trace_file_complete") == "1" and
            bundle.get("smpc_trace_dropped_total") == "0",
            f"port {port}: incomplete SMPC trace")
    rows = read_reports(capture / "smpc-input-trace.csv")
    require(len(rows) == int(bundle["smpc_trace_rows"]), "SMPC row count mismatch")
    mouse = [row for row in rows if row["peripheral_type"] == "shuttle_mouse"]
    require(mouse and all(int(row["port"]) == port and row["value_count"] == "6"
                          for row in mouse), f"port {port}: wrong peripheral")
    require(any(int(row["port"]) == 3 - port and row["peripheral_type"] == "control_pad"
                for row in rows), "other port is not a control pad")
    active = [(int(row["emulation_frame"]), tuple(int(row[f"value{i}"]) for i in range(6)))
              for row in mouse if any(int(row[f"value{i}"]) for i in range(6))]
    require(active == [(6, (0, 1, 0, 0, 40, 0)),
                       (7, (0, 1, 0, 0, 0, 0)),
                       (8, (0, 1, 0, 0, 0, 0))],
            f"port {port}: unexpected scheduled reports {active}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture_directory", type=Path)
    args = parser.parse_args()
    for port in (1, 2):
        verify_port(args.capture_directory, port)
    rows = read_reports(args.capture_directory / "port2" / "negative-smpc-input-trace.csv")
    active = [(int(row["emulation_frame"]), tuple(int(row[f"value{i}"]) for i in range(6)))
              for row in rows if row["peripheral_type"] == "shuttle_mouse" and
              any(int(row[f"value{i}"]) for i in range(6))]
    require(active == [(6, (0, 0, 0, 1, -15, 7)), (7, (0, 0, 0, 1, 0, 0))],
            f"unexpected signed movement reports {active}")
    print("Verified both Saturn mouse ports and signed movement")


if __name__ == "__main__":
    main()
