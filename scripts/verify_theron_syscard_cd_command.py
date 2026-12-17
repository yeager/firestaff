#!/usr/bin/env python3
"""Check source windows against an explicitly supplied System Card 3 ROM."""
import argparse
import hashlib
import os
from pathlib import Path

parser = argparse.ArgumentParser()
parser.add_argument("rom", type=Path, nargs="?")
args = parser.parse_args()
path = args.rom or os.environ.get("FIRESTAFF_THERON_SYSCARD3_RAW")
if not path:
    print("SKIP: private System Card 3 firmware not staged")
    raise SystemExit(77)
rom = Path(path).read_bytes()
if len(rom) != 262656 or hashlib.sha256(rom).hexdigest() != (
    "df4f75feebb95e53dfef72dea0787df743e3474ba046ff5a4cb88e34dda93ff1"
):
    raise SystemExit("Unexpected System Card image")
windows = {
    0xEC13: "20 04 f1 a2 04 a0 01 20 27 f3",
    0xF104: "ad 73 22 0a 18 6d 73 22 a8 a5 fe 18 79 76 22 85 fe "
            "a5 fd 79 75 22 85 fd a5 fc 79 74 22 85 fc 60",
    0xF327: "b5 f8 99 4c 22 b5 f9 99 4d 22 b5 fa 99 4e 22 60",
    0xEC05: "9c 73 22 20 09 f3 20 ee f0 a9 08 8d 4c 22",
}
for address, expected in windows.items():
    expected = bytes.fromhex(expected)
    offset = 512 + address - 0xE000
    if rom[offset:offset + len(expected)] != expected:
        raise SystemExit(f"Source mismatch at {address:04X}")
print("System Card CD command source windows verified")
