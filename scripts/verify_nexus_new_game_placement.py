#!/usr/bin/env python3
"""Verify the retail New Game placement against the Ymir startup writes."""
import argparse
import csv
import hashlib
from pathlib import Path
import struct


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path)
    parser.add_argument("dm_bin", type=Path)
    parser.add_argument("--level", type=Path, help="verify the starting cell height against retail LEV01")
    args = parser.parse_args()
    dm = args.dm_bin.read_bytes()
    if hashlib.md5(dm).hexdigest() != "e88d60859f65f08fa622e1992b02280f":
        raise SystemExit("unexpected DM.BIN identity")
    start = dm[0x39550 + 8:0x39550 + 16]
    if len(start) != 8 or start[:4] != b"\x00\x01\x00\x01" or start[6:] != b"\x80\x00":
        raise SystemExit("unexpected New Game entry")
    expected = bytes((0, start[4], 0, start[5], 0, 0xc0, 0xff, 0xff)) + bytes(8)
    with (args.capture / "placement-writes.csv").open(newline="", encoding="utf-8") as source:
        rows = list(csv.DictReader(source))
    pcs = [int(row["instruction_pc"], 0) for row in rows]
    if pcs != [0x601896a, 0x601896e, 0x6018972, 0x6018976, 0x6018984, 0x6018990]:
        raise SystemExit("unexpected startup write sequence")
    base = int(rows[0]["address"], 0)
    placement = bytearray(16)
    for row in rows:
        offset = int(row["address"], 0) - base
        width = int(row["width"])
        if width not in (1, 2, 4) or offset < 0 or offset + width > len(placement):
            raise SystemExit("write outside placement")
        placement[offset:offset + width] = int(row["value"], 0).to_bytes(width, "big")
    ram = (args.capture / "wram-hi.bin").read_bytes()
    if (ram[0x21088:0x2108a] != bytes.fromhex("d327") or
            ram[0x21090:0x21092] != bytes.fromhex("1f35") or
            ram[0x21128:0x2112c] != bytes.fromhex("0000e666") or
            ram[0x792b4:0x792b8] != bytes.fromhex("0000e666")):
        raise SystemExit("unexpected retail New Game vertical offset")
    address = int.from_bytes(ram[0x64564:0x64568], "big") - 0x06000000
    if placement != expected or address != base - 0x06000000 or ram[address:address + 16] != expected:
        raise SystemExit("startup placement disagrees with retail data or WRAM")
    # The camera origin in the same frame independently confirms the
    # placement-to-world conversion. Its vertical value has a separate owner.
    camera = struct.unpack_from(">6i3H2xI", ram, 0x9707c)
    if (camera[3], camera[5]) != (start[4] * 0x14000 + 0xa000,
                                   start[5] * 0x14000 + 0xa000):
        raise SystemExit("startup camera origin disagrees with placement")
    if camera[6:10] != (0, int.from_bytes(start[6:], "big"), 0, 0):
        raise SystemExit("startup camera heading or order disagrees with retail")
    if args.level:
        level = args.level.read_bytes()
        if hashlib.md5(level).hexdigest() != "751e1442bf7dccbd41bf146b5be144ab":
            raise SystemExit("unexpected LEV01 identity")
        base = int.from_bytes(level[12:14], "big") * 2048
        grid = base + int.from_bytes(level[base + 0x14:base + 0x18], "big")
        cell = grid + (start[5] * 64 + start[4]) * 8
        height = int.from_bytes(level[cell + 2:cell + 4], "big") & 0x3ff
        if height & 0x200:
            height -= 0x400
        adjacent = height
        flags = level[cell + 1]
        if flags & 0x20 and (start[5] < 63 if flags & 0x10 else start[4] < 63):
            next_cell = cell + (512 if flags & 0x10 else 8)
            adjacent = int.from_bytes(level[next_cell + 2:next_cell + 4], "big") & 0x3ff
            if adjacent & 0x200:
                adjacent -= 0x400
        # Actor placement uses half the terrain vertex scale at SH-2 0601ac76.
        if camera[4] != (height + adjacent) * 1024 + 0xe666:
            raise SystemExit("startup camera height disagrees with the retail cell")
    print("Verified retail New Game placement, WRAM and camera origin")


if __name__ == "__main__":
    main()
