#!/usr/bin/env python3
"""Verify the paired Nexus Ymir mouse-hotplug debug capture."""
import argparse
import csv
from pathlib import Path


def require(condition, message):
    if not condition:
        raise ValueError(message)


def receipt(path):
    return dict(line.split("=", 1) for line in path.read_text().splitlines()
                if "=" in line)


def rows(path):
    with path.open(newline="") as stream:
        return list(csv.DictReader(stream))


def verify(root):
    captures = []
    for name in ("game-baseline", "game-hotplug"):
        directory = root / name
        smpc = receipt(directory / "ymir-debug-trace-bundle.txt")
        writes = receipt(directory / "sh2-memory-write-trace-bundle.txt")
        require(smpc.get("smpc_trace_file_complete") == "1" and
                smpc.get("smpc_trace_dropped_total") == "0",
                f"{name}: incomplete peripheral trace")
        require(writes.get("bundle_complete") == "1" and
                writes.get("trace_file_complete") == "1" and
                writes.get("master_dropped") == writes.get("slave_dropped") == "0",
                f"{name}: incomplete SH-2 trace")
        reports = rows(directory / "smpc-input-trace.csv")
        stores = rows(directory / "sh2-memory-write-trace.csv")
        require(len(reports) == int(smpc["smpc_trace_rows"]) and
                len(stores) == int(writes["trace_rows"]), f"{name}: row count mismatch")
        require(stores and all(row["instruction_pc"] == "0x6034f6c" and
                               row["address"] == "0x607fb64" for row in stores),
                f"{name}: cursor writer differs from the observed pad path")
        captures.append((reports, stores))
    baseline, hotplug = captures
    require(all(row["peripheral_type"] == "control_pad" for row in baseline[0]),
            "baseline did not retain the control pad")
    mouse = [row for row in hotplug[0] if row["peripheral_type"] == "shuttle_mouse"]
    require(mouse and all(row["port"] == "1" and row["value_count"] == "6"
                          for row in mouse), "wrong mouse port or packet")
    active = [(int(row["emulation_frame"]), tuple(int(row[f"value{i}"]) for i in range(6)))
              for row in mouse if any(int(row[f"value{i}"]) for i in range(6))]
    require(active == [(16, (0, 0, 0, 0, 20, -12)),
                       (46, (0, 1, 0, 0, -8, 4)),
                       (47, (0, 1, 0, 0, 0, 0))], "unexpected mouse reports")
    require(baseline[1] == hotplug[1], "cursor writes differ between captures")
    print("Verified mouse reports and unchanged pad-path cursor writes")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture_directory", type=Path)
    verify(parser.parse_args().capture_directory)


if __name__ == "__main__":
    main()
