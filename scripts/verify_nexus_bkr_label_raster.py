#!/usr/bin/env python3
"""Verify the Japanese retail Load label against its SH-2 and VRAM captures."""
import argparse
import csv
import hashlib
from pathlib import Path

from analyze_nexus_load_nbg0_menu_trace import read_receipt

RLOWFIX_SHA256 = "f2686bf3d6b971c5eaa613b2619b7e1bb7958a8045876296a83509f137be18b0"
BKR_SHA256 = "3d60856119df55ffa4937d13b5dc7487157c7c6b131a999a2e61683316679634"
VRAM_SHA256 = "1fee56a536e09babb178a12f3aa4709a668e7bbef09c06c2ed4ed934222720d2"


def checked(path, expected):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != expected:
        raise ValueError(f"Unexpected source identity: {path}")
    return data


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rlowfix", type=Path, required=True)
    parser.add_argument("--bkr", type=Path, required=True)
    parser.add_argument("--trace", type=Path, required=True,
                        help="selection-write-trace.csv")
    parser.add_argument("--bundle", type=Path, required=True,
                        help="selection-write-trace-bundle.txt")
    parser.add_argument("--vram", type=Path, required=True)
    args = parser.parse_args()
    font = checked(args.rlowfix, RLOWFIX_SHA256)
    card = checked(args.bkr, BKR_SHA256)
    vram = checked(args.vram, VRAM_SHA256)
    bundle = read_receipt(args.bundle, "ymir-sh2-memory-write-trace-bundle-v1")
    if (bundle.get("trace_file_complete") != "1" or
            bundle.get("master_dropped") != "0" or
            bundle.get("slave_dropped") != "0"):
        raise ValueError("Incomplete SH-2 trace")
    comment = card[0x90:0x9a].decode("ascii").rstrip("\0")
    label = comment[:-1] + {"N": " NORMAL", "E": " EASY"}[comment[-1]]
    expected = {}
    for ordinal, ch in enumerate(label):
        glyph = ord(ch) - 32
        if not 0 <= glyph < 291:
            raise ValueError("Label glyph outside FONT012")
        start = 0xc0 + 36 + glyph * 24
        packed = font[start:start + 24]
        if len(packed) != 24:
            raise ValueError("Truncated FONT012 glyph")
        for y in range(12):
            for x in range(6):
                value = (packed[y * 2 + x // 4] >> (6 - 2 * (x % 4))) & 3
                if value:
                    expected[(56 + y) * 512 + 26 + ordinal * 6 + x] = value
    observed = {}
    rows = 0
    with args.trace.open(encoding="ascii", newline="") as stream:
        for row in csv.DictReader(stream):
            rows += 1
            address = int(row["address"], 16)
            pc = int(row["pc"], 16)
            if (row["sh2"] == "master" and row["vdp1_frame"] == "6" and
                    "0x6027132" in row["caller_stack_targets"] and
                    0x5e00000 <= address < 0x5e20000 and
                    0x6022a00 <= pc < 0x6022d00):
                if row["width"] != "1":
                    raise ValueError("Unexpected text write width")
                observed[address - 0x5e00000] = int(row["value"], 16)
    if rows != int(bundle.get("trace_rows", "-1")) or observed != expected:
        raise ValueError("Retail text writer differs from the source glyph raster")
    if any(vram[offset] != value for offset, value in expected.items()):
        raise ValueError("Retained VRAM differs from the source glyph raster")
    print(f"verified {len(label)} glyphs, {len(expected)} nonzero NBG0 pixels")


if __name__ == "__main__":
    main()
