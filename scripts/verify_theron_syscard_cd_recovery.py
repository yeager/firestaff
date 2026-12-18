#!/usr/bin/env python3
"""Verify System Card 3 CD recovery source windows."""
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
    (0xe8e3, 0xe900, "d780d74a4cf47f5468db4dda091c86d714428c7242d2fbadf69c0b1adfc69035"),
    (0xe20b, 0xe267, "4ca77bdb5d16c47ababe8fe75379c1c6076135a51fa13e05c84dd34d18d7a8be"),
    (0xecf1, 0xed03, "bc528a786549293d93f892286402612a3aba58a211de4842400c9de1db35d887"),
    (0xf053, 0xf091, "301cb7a5613c18013c60e3215aef361b8bf5ec21e455679c66e3c551a705344d"),
    (0xea67, 0xea79, "3dde0813112a0686e90f82047d669c98aead8f4640d8a2ea1a7ec40034d6d3ee"),
    (0xf318, 0xf327, "e1f05aaf2922e98e9e802ffb33695ea193f6517a0b7e4a370327dc268cdb2bc2"),
):
    if hashlib.sha256(rom[512+start-0xe000:512+end-0xe000]).hexdigest() != digest:
        raise SystemExit(f"Source mismatch at {start:04X}")
print("System Card CD recovery source windows verified")
