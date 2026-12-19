#!/usr/bin/env python3
"""Verify the observed player placement route in paired Ymir Down captures."""

import argparse
import csv
import hashlib
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("evidence", type=Path)
    args = parser.parse_args()
    hashes = {
        "new-game-wram-hi.bin": "06fac81b301048a6ff958a983c463eca2222791870861653b538542ec9a0ea11",
        "collision-wram-hi.bin": "343fe9d7cc597aa6011943cd191d0a16970e15831e833101933afea7286a73d7",
        "down-body-writes.csv": "0a165f822e7c8938d515d7732b2c445404f75ed051bd5265ff160241a0ce2904",
        "down-mode-history.csv": "35753fc0d0c79f1e8b6a28e5d41ab001720d4cd84f7c0c867ebeb3fd5fd25f38",
        "down-body-writes-bundle.txt": "bfe1c6a544e1b27c6aa4b1b2f197759621fb2d1b208cfe264d1e74af8eea21ee",
        "down-mode-history-bundle.txt": "0f60fb4cf46e69d46b0999066b7fdba8e35e4680ef85f93dabd021504e7de74e",
    }
    for name, digest in hashes.items():
        if hashlib.sha256((args.evidence / name).read_bytes()).hexdigest() != digest:
            raise ValueError(f"Unexpected evidence: {name}")
    for name in ("new-game-wram-hi.bin", "collision-wram-hi.bin"):
        ram = (args.evidence / name).read_bytes()
        body = int.from_bytes(ram[0x64568:0x6456c], "big") - 0x6000000
        if body != 0x746c0 or ram[body + 1] != 0 or ram[body + 14:body + 16] != b"\x00\x24":
            raise ValueError("Unexpected player body")
        if ram[0x494e0:0x494e4] != b"\x00\x00\x00\x01":
            raise ValueError("Unexpected global route flag")
        if ram[0x18d28:0x18d2c] != bytes.fromhex("b1ea7428"):
            raise ValueError("Unexpected direct placement call")
    with (args.evidence / "down-body-writes.csv").open() as f:
        writes = list(csv.DictReader(f))
    direct = [r for r in writes if r["caller_return_address"] == "0x6018d2c"
              and r["caller_target"] == "0x6019100"]
    with (args.evidence / "down-mode-history.csv").open() as f:
        history = list(csv.DictReader(f))
    mode_writes = [r for r in history if int(r["address"], 0) <= 0x60746c1 <
                   int(r["address"], 0) + int(r["width"])]
    if (len(writes) != 298 or len(direct) != 92 or len(mode_writes) != 1 or
        mode_writes[0]["instruction_pc"] != "0x6018944" or
        mode_writes[0]["value"] != "0x0"):
        raise ValueError("Unexpected placement route or mode history")
    print("Verified 92 direct placement writes and the player mode initialization")


if __name__ == "__main__":
    main()
