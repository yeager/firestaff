#!/usr/bin/env python3
"""Verify the last retail New Game camera writes against source media and WRAM."""
import argparse
import csv
import hashlib
from pathlib import Path
import struct


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path)
    parser.add_argument("dm", type=Path)
    parser.add_argument("level", type=Path)
    args = parser.parse_args()
    dm, level = args.dm.read_bytes(), args.level.read_bytes()
    if hashlib.md5(dm).hexdigest() != "e88d60859f65f08fa622e1992b02280f":
        raise SystemExit("unexpected DM.BIN identity")
    if hashlib.md5(level).hexdigest() != "751e1442bf7dccbd41bf146b5be144ab":
        raise SystemExit("unexpected LEV01 identity")
    start = dm[0x39558:0x39560]
    if start[:4] != bytes.fromhex("00010001") or start[6:] != bytes.fromhex("8000"):
        raise SystemExit("unexpected retail start entry")
    base = int.from_bytes(level[12:14], "big") * 2048
    grid = base + int.from_bytes(level[base + 0x14:base + 0x18], "big")
    cell = grid + (start[5] * 64 + start[4]) * 8
    height = int.from_bytes(level[cell + 2:cell + 4], "big") & 0x3ff
    if height & 0x200:
        height -= 0x400
    expected = (0, 0, 0, start[4] * 0x14000 + 0xa000,
                height * 4096 + 0xe666, start[5] * 0x14000 + 0xa000,
                0, 0x8000, 0, 0)
    bundle = dict(line.split("=", 1) for line in
                  (args.capture / "camera-writes-bundle.txt").read_text().splitlines() if "=" in line)
    if any(bundle.get(key) != value for key, value in {
        "bundle_complete": "1", "trace_file_complete": "1",
        "master_dropped": "0", "slave_dropped": "0",
        "address_begin": "0x609707c", "address_end_exclusive": "0x60970a0",
    }.items()):
        raise SystemExit("incomplete or unexpected camera trace")
    with (args.capture / "camera-writes.csv").open(newline="", encoding="utf-8") as source:
        rows = list(csv.DictReader(source))
    if len(rows) != int(bundle["trace_rows"]) or len(rows) < 8:
        raise SystemExit("camera trace row count disagrees with bundle")
    last = rows[-8:]
    pcs = (0x60892e2, 0x6089324, 0x6089328, 0x608932e,
           0x608938a, 0x608938e, 0x6089392, 0x6089398)
    addresses = (0x609709c, 0x6097088, 0x609708c, 0x6097090,
                 0x6097094, 0x6097096, 0x6097098, 0x609709a)
    widths = (4, 4, 4, 4, 2, 2, 2, 2)
    if len({row["vdp1_frame"] for row in last}) != 1:
        raise SystemExit("last camera writes span multiple frames")
    ram = (args.capture / "wram-hi.bin").read_bytes()
    for row, pc, address, width in zip(last, pcs, addresses, widths):
        if (row["sh2"] != "master" or row["origin"] != "cpu" or
                int(row["instruction_pc"], 0) != pc or int(row["address"], 0) != address or
                int(row["width"]) != width):
            raise SystemExit("unexpected final camera writer")
        offset = address - 0x6000000
        if int(row["value"], 0) != int.from_bytes(ram[offset:offset + width], "big"):
            raise SystemExit("camera write disagrees with final WRAM")
    if struct.unpack_from(">6i3H2xI", ram, 0x9707c) != expected:
        raise SystemExit("camera disagrees with retail start geometry")
    print(f"Verified eight camera writes at VDP1 frame {last[0]['vdp1_frame']}")


if __name__ == "__main__":
    main()
