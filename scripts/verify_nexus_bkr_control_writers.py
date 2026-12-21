#!/usr/bin/env python3
"""Identify the writers of the live Continue control from a Ymir trace."""
import argparse
from collections import Counter
import hashlib
from pathlib import Path

from verify_nexus_bkr_level_table_trace import retail_payload, trace, require

BASE = 0x06064544
SIZE = 20


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("card", type=Path)
    parser.add_argument("dumps", type=Path)
    args = parser.parse_args()
    payload = retail_payload(args.card)
    rows = trace(args.dumps)
    ram = (args.dumps / "wram-hi.bin").read_bytes()
    offset = BASE - 0x06000000
    require(hashlib.sha256(ram).hexdigest() ==
            "6df780e7dd423f0f5a6953ac03785f02686b3361b60797f52d72847456d59c46",
            "Unexpected captured WorkRAM")
    require(len(ram) == 0x100000 and ram[offset:offset + SIZE] == payload[0x10:0x24],
            "Complete Continue control was not installed")
    expected = [(0x0602254a + 4 * i, BASE + 4 * i, 4,
                 int.from_bytes(payload[0x10 + 4*i:0x14 + 4*i], "big"))
                for i in range(5)]
    actual = [tuple(int(row[k], 0) for k in ("instruction_pc", "address", "width", "value"))
              for row in rows if row["sh2"] == "master" and row["origin"] == "cpu"
              and int(row["caller_target"], 0) == 0x0602250e]
    require(actual == expected, "Continue control copy stores changed")
    writers = [None] * SIZE
    counts = Counter()
    for row in rows:
        if row["sh2"] != "master" or row["origin"] != "cpu":
            continue
        address, width, value, pc = (int(row[k], 0) for k in
            ("address", "width", "value", "instruction_pc"))
        require(width in (1, 2, 4), "Unexpected write width")
        for i in range(width):
            byte_address = address + i
            if BASE <= byte_address < BASE + SIZE:
                index = byte_address - BASE
                byte = (value >> (8 * (width - 1 - i))) & 255
                writers[index] = (pc, byte)
                counts[pc] += 1
    for i, writer in enumerate(writers):
        if writer is not None:
            require(writer[1] == ram[offset + i], f"Final byte differs at +{i:#x}")
        print(f"+{i:02x} {ram[offset+i]:02x} " +
              (f"last PC {writer[0]:08x}" if writer else "no CPU write"))
    require(all(w is not None for w in writers[:8]), "Missing tuple writes")
    print("Written bytes by PC:", " ".join(f"{pc:08x}={n}" for pc, n in counts.most_common()))


if __name__ == "__main__":
    main()
