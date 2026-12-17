#!/usr/bin/env python3
"""Verify the cold CD hardware prefix source against System Card 3."""
import argparse
import hashlib
import os
from pathlib import Path
p = argparse.ArgumentParser()
p.add_argument("rom", type=Path, nargs="?")
args = p.parse_args()
path = args.rom or os.environ.get("FIRESTAFF_THERON_SYSCARD3_RAW")
if not path:
    print("SKIP: private System Card 3 firmware not staged")
    raise SystemExit(77)
rom = Path(path).read_bytes()
if len(rom) != 262656 or hashlib.sha256(rom).hexdigest() != (
    "df4f75feebb95e53dfef72dea0787df743e3474ba046ff5a4cb88e34dda93ff1"
):
    raise SystemExit("Unexpected System Card image")
for addr, expected in {
    0xE900: "ad a4 22 d0 fb 9c 9b 22 a9 81 8d 01 18 93 80 00 18 f0 31",
    0xE944: "8d 00 18 82 ad 00 18 29 40 d0 0b",
}.items():
    data = bytes.fromhex(expected)
    off = 512 + addr - 0xE000
    if rom[off:off + len(data)] != data:
        raise SystemExit(f"Source mismatch at {addr:04X}")
print("System Card CD hardware prefix verified")
