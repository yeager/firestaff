#!/usr/bin/env python3
"""Verify System Card 3 CD input source windows."""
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
    (0xec51, 0xec5f, "2dd743682e9a790f7dd2abf0ee5746475820617614325d921db420dfebd6dba7"),
    (0xea79, 0xeabe, "3c1178486296272cab41d0911d7d41d96b8e968af346275c5437a7bc28441b8e"),
):
    if hashlib.sha256(rom[512+start-0xe000:512+end-0xe000]).hexdigest() != digest:
        raise SystemExit(f"Source mismatch at {start:04X}")
print("System Card CD input source windows verified")
