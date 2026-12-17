#!/usr/bin/env python3
"""Verify System Card 3 CD handshake source windows."""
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
for start, end, digest in (
    (0xe98a, 0xe9c5, "f738ec3cca22ceb1da2cdb3c933369af373df15deb53a6d0a38a7471a0495a63"),
    (0xea27, 0xea3b, "f19455179a9ebb516f05c1feb3d64062d1f898fd0e38cb2136a03c0e176bdbe9"),
):
    if hashlib.sha256(rom[512+start-0xe000:512+end-0xe000]).hexdigest() != digest:
        raise SystemExit(f"Source mismatch at {start:04X}")
print("System Card CD handshake source windows verified")
