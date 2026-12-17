#!/usr/bin/env python3
"""Verify System Card 3 CD completion source windows."""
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
    (0xe9c5, 0xea27, "be14b8cd3b73753ecbf020262f5d7258c588aed72eae40fe4186649c443b9dfa"),
    (0xea2f, 0xea3b, "d440a5a957a2200e772aed83a7a72531eb9e9f80c5f754c4e56411ad0fb4662e"),
    (0xeb5e, 0xeb8f, "684d373224228bf741093f3b82e4da5154c1374f61b358a8e5d53849bd1b9b2c"),
    (0xec5c, 0xec79, "b0d38dcd15828e7db30808791c850c4043d08c053d1bd3cccc88d7c38f389991"),
):
    if hashlib.sha256(rom[512+start-0xe000:512+end-0xe000]).hexdigest() != digest:
        raise SystemExit(f"Source mismatch at {start:04X}")
print("System Card CD completion source windows verified")
