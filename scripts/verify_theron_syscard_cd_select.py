#!/usr/bin/env python3
"""Verify System Card 3 source windows for CD selection."""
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
    (0xe913, 0xe944, "304306bc766bfdae5bec92c9882d950e4dfecded04c22a06f36d65dd16663e55"),
    (0xe944, 0xe98a, "84e508f6a15608e739b5b3fe9ff3dbc4d68e44d05f97372bb3120a05ed405752"),
):
    window = rom[512+start-0xe000:512+end-0xe000]
    if hashlib.sha256(window).hexdigest() != digest:
        raise SystemExit(f"Source mismatch at {start:04X}")
print("System Card CD selection source windows verified")
