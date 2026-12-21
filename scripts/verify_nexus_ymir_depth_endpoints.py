#!/usr/bin/env python3
"""Check signed depth endpoint selections in the pinned Ymir trace."""
import argparse
import csv
import hashlib
from pathlib import Path

HASHES = {
    "wram-hi.bin": "a3dc01276c0fe49c8764d8fade772f386165b7a3a21cdf4454eda4e5f78c3dde",
    "sh2-memory-read-register-snapshots.csv": "6f93773820f8bace83ae65e73fb7b292097e3aa75a4be91213ea4f673b56f160",
    "sh2-memory-read-trace.csv": "4c414a3e60ce6179144afb7d8b95e0c9af8248a358d26b91c3441a559a44c26b",
    "sh2-memory-read-trace-bundle.txt": "f3bca26ec2efd0ca7e4eaeca91c40c8e59d835d56291c88f050d6dfc54232815",
    "sh2-memory-write-trace.csv": "0c9b44898809cb2ba4a3e424cacc6d888ae5b1af8162e7a0f7ab95b1a63a4c5c",
    "sh2-memory-write-trace-bundle.txt": "434baf046c2dbbe7047791430405393f90944a8dd46efa284fd3064c7528e341",
}


def signed(value):
    return (int(value, 0) + 0x80000000) % 0x100000000 - 0x80000000


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    directory = parser.parse_args().directory
    for name, digest in HASHES.items():
        if hashlib.sha256((directory / name).read_bytes()).hexdigest() != digest:
            raise ValueError(f"Trace identity mismatch: {name}")
    with (directory / "sh2-memory-read-register-snapshots.csv").open(newline="") as stream:
        reads = list(csv.DictReader(stream))
    with (directory / "sh2-memory-write-trace.csv").open(newline="") as stream:
        writes = list(csv.DictReader(stream))
    lower = [r for r in reads if r["instruction_pc"] == "0x6089e40"]
    upper = [r for r in reads if r["instruction_pc"] == "0x6089e42"]
    minima = [r for r in writes if r["instruction_pc"] == "0x6089e3e"]
    maxima = [r for r in writes if r["instruction_pc"] == "0x6089e8c"]
    if any(len(rows) != 61 for rows in (lower, upper, minima, maxima)):
        raise ValueError("Unexpected endpoint trace length")
    previous_min, previous_max = 0x7fffffff, -0x80000000
    for index, (lo, hi, minimum, maximum) in enumerate(zip(lower, upper, minima, maxima)):
        if any(r["sh2"] != "master" for r in (lo, hi, minimum, maximum)):
            raise ValueError("Unexpected CPU owner")
        if (int(lo["address"], 0), int(hi["address"], 0),
                int(minimum["address"], 0), int(maximum["address"], 0)) != (
                0x06096934, 0x06096964, 0x060970c0, 0x060970c4):
            raise ValueError("Unexpected endpoint address")
        if min(signed(lo["r4"]), signed(lo["r5"])) != signed(lo["r2"]) or \
                signed(lo["r2"]) != signed(minimum["value"]):
            raise ValueError("Lower endpoint selection differs")
        if (index and signed(lo["r5"]) != previous_min) or signed(minimum["value"]) > previous_min or \
                signed(maximum["value"]) < previous_max:
            raise ValueError("Depth accumulator did not retain its bounds")
        # The read snapshot precedes the second upper load. The trace
        # establishes this inequality, while the SH-2 verifier checks both inputs.
        if signed(maximum["value"]) < signed(hi["r5"]):
            raise ValueError("Upper endpoint is below the first candidate")
        previous_min, previous_max = signed(minimum["value"]), signed(maximum["value"])
    ram = (directory / "wram-hi.bin").read_bytes()
    if len(ram) != 0x100000 or (
            int.from_bytes(ram[0x970c0:0x970c4], "big", signed=True),
            int.from_bytes(ram[0x970c4:0x970c8], "big", signed=True)) != (
            previous_min, previous_max):
        raise ValueError("Final depth bounds differ from the captured work RAM")
    print("PASS: 61 Ymir lower selections and upper candidate bounds")


if __name__ == "__main__":
    main()
