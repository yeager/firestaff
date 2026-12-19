#!/usr/bin/env python3
"""Check the bounded post-flush reset against retail code and a WRAM trace.

The trace records WRAM writes. It does not record the VDP1 writes or prove
that snapshot globals had the same values at every instruction.
"""
import argparse
import csv
import hashlib
from pathlib import Path

PINS = {
    "japanese-retail/DM.BIN": "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124",
    "scene-combined-evidence/dumps/wram-hi.bin": "58fe3672bf632710c980f17615672ef265ebd67f388c89769e377e2100d87fda",
    "scene-combined-evidence/dumps/sh2-memory-write-trace.csv": "996f58420bb64511788c793e331cece50519be00f34f9443e46feda3b4e51912",
    "scene-combined-evidence/dumps/sh2-memory-write-trace-bundle.txt": "b66e2de179e73b2e8b2f2c04706f8efe07da02ea1bef43136a344a5fa79f2248",
}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    args = parser.parse_args()
    for path, digest in PINS.items():
        if hashlib.sha256((args.root / path).read_bytes()).hexdigest() != digest:
            raise ValueError(f"Hash mismatch: {path}")
    ram = (args.root / "scene-combined-evidence/dumps/wram-hi.bin").read_bytes()
    dm = (args.root / "japanese-retail/DM.BIN").read_bytes()
    start, stop = 0x7362c, 0x73738
    code = dm[start:stop]
    if hashlib.sha256(code).hexdigest() != "772adb7169f8d2505417621af878d762d8d6fa24a949cbc57d2a6ed37b62650a":
        raise ValueError("Unexpected reset instructions")
    if code != ram[start+0x10000:stop+0x10000]:
        raise ValueError("Reset code differs in WRAM")
    # PC-relative literal loads use aligned PC+4. The literals lie beyond
    # the instruction range, so check both their addresses and values.
    def literal(pc):
        offset = pc - 0x06000000
        op = int.from_bytes(ram[offset:offset+2], "big")
        if op >> 12 != 13:
            raise ValueError("Expected MOV.L literal")
        target = ((offset + 4) & ~3) + (op & 255)*4
        return int.from_bytes(ram[target:target+4], "big")
    for pc, value in ((0x6083640, 0x60951cc), (0x6083642, 0x60951c0),
                      (0x608364c, 0x6095208), (0x6083660, 0x609524e)):
        if literal(pc) != value:
            raise ValueError("Reset global address differs")
    def word(address, size):
        offset = address - 0x06000000
        return int.from_bytes(ram[offset:offset+size], "big")
    # Snapshot values support the selector and VRAM base. They are not
    # per-instruction register observations.
    if word(0x609524e, 2) != 0xffff or word(0x6095208, 4) != 0x25c00000:
        raise ValueError("Unexpected snapshot selector or VDP1 base")
    with (args.root / "scene-combined-evidence/dumps/sh2-memory-write-trace.csv").open(newline="") as stream:
        rows = list(csv.DictReader(stream))
    pcs = (0x6083670, 0x60836a6, 0x60836c8, 0x60836f4)
    seen = []
    for row in rows:
        pc = int(row["instruction_pc"], 0)
        if pc not in pcs:
            continue
        if row["sh2"] != "master" or row["caller_target"] != "0x608362c" or (
                int(row["address"], 0), int(row["width"])) != (0x60951c0, 4):
            raise ValueError("Unexpected count writer")
        seen.append((pc, int(row["value"], 0)))
    if seen != list(zip(pcs, range(4))):
        raise ValueError(f"Unexpected reset count sequence {seen}")
    print("PASS: retail reset code and WRAM count sequence 0,1,2,3")
    print("Snapshot selector 0xffff and VDP1 base 0x25c00000 match.")
    print("VDP1 writes at 06083658/5e and command contents remain source-derived.")

if __name__ == "__main__":
    main()
