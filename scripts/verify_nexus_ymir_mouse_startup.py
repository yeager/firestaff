#!/usr/bin/env python3
"""Verify the retained Japanese retail Ymir mouse startup experiments."""

import argparse
import csv
import hashlib
from pathlib import Path


def require(condition, message):
    if not condition:
        raise ValueError(message)


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def screenshot(directory, expected):
    images = list(directory.glob("*.png"))
    require(len(images) == 1 and digest(images[0]) == expected,
            f"{directory}: unexpected screenshot")


def reports(directory):
    with (directory / "smpc-input-trace.csv").open(newline="") as stream:
        return list(csv.DictReader(stream))


def mouse_reports(rows):
    return [(int(row["emulation_frame"]),
             tuple(int(row[f"value{i}"]) for i in range(6)))
            for row in rows if row["peripheral_type"] == "shuttle_mouse"
            and any(int(row[f"value{i}"]) for i in range(6))]


def verify(root):
    cold = root / "coldboot-start"
    screenshot(cold / "screenshots",
               "2b64c0baeb8f006f68176eb1f70bc7e4c626db9ec77f2157a1d20daef89387ec")
    require(digest(cold / "wram-hi.bin") ==
            "cdb06bacfbc61b7a8976b0d3e68a17ddbf5254e4c9e8890e728f935af93322e9",
            "cold boot WRAM differs")
    states = list((cold / "savestates").glob("*/*.savestate"))
    require(len(states) == 1 and digest(states[0]) ==
            "c43f3a58ddbb01df8f45d0dcb239b35bc0a204ea6b917a07dde2408d239b36e4",
            "cold boot save state differs")
    require(mouse_reports(reports(cold)) ==
            [(15001, (1, 0, 0, 0, 0, 0)), (15002, (1, 0, 0, 0, 0, 0)),
             (15501, (0, 1, 0, 0, 0, 0)), (15502, (0, 1, 0, 0, 0, 0))],
            "cold boot mouse reports differ")

    screenshots = "bbd1bde187883430843e1d73a85f4e9feb1c59f123ca1effc2f2e85e0e8b8bcf"
    snapshots = []
    for name in ("menu-connected-control", "menu-connected-move"):
        directory = root / name
        screenshot(directory / "screenshots", screenshots)
        rows = reports(directory)
        require(len(rows) == 91 and
                sum(row["peripheral_type"] == "shuttle_mouse" for row in rows) == 87,
                f"{name}: peripheral trace differs")
        expected = [] if name.endswith("control") else [(11, (0, 0, 0, 0, 0, 20))]
        require(mouse_reports(rows) == expected, f"{name}: mouse reports differ")
        receipt = dict(line.split("=", 1) for line in
                       (directory / "sh2-memory-write-trace-bundle.txt").read_text().splitlines()
                       if "=" in line)
        require(receipt.get("bundle_complete") == "1" and
                receipt.get("master_dropped") == receipt.get("slave_dropped") == "0",
                f"{name}: incomplete write trace")
        with (directory / "sh2-memory-write-trace.csv").open(newline="") as stream:
            require(not list(csv.DictReader(stream)), f"{name}: cursor writes occurred")
        snapshots.append((directory / "wram-hi.bin").read_bytes())
    require(all(len(data) == 0x100000 for data in snapshots), "invalid WRAM size")
    differences = [i for i, (a, b) in enumerate(zip(*snapshots)) if a != b]
    require(differences == [0x9722d, 0x97234], "menu WRAM differences changed")
    screenshot(root / "menu-pad-down",
               "70ef5517ba73309fb63722a2af3c553e7863e02ab10ebf1414bc19a1cf9548a1")
    print("Verified cold boot, mouse reports, unchanged menu and pad selection evidence")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture_directory", type=Path)
    verify(parser.parse_args().capture_directory)


if __name__ == "__main__":
    main()
