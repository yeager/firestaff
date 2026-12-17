#!/usr/bin/env python3
"""Verify System Card 3 CD_READ initialization source windows."""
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
    (0xe009, 0xe00c, "3ee2ad420056993f66d127b06a52a82c786ddf0f095c5ea09fe1d5af50edb72f"),
    (0xec05, 0xec16, "127efd7f0408532cc2f9cc78d2db2d1f687a6d6e24111691a95127a20497724c"),
    (0xf309, 0xf318, "f95b09a3dec74eaf8aa3b3faeecf4f8a536eec3ea1a04b3a4bd6728331941bd8"),
    (0xf0ee, 0xf0f9, "70c3f7d98d36a0f13786e76b14413212cc47ebb65f8b3fe0d016b0a4120f7c7f"),
):
    if hashlib.sha256(rom[512+start-0xe000:512+end-0xe000]).hexdigest() != digest:
        raise SystemExit(f"Source mismatch at {start:04X}")
print("System Card CD initialization source windows verified")
