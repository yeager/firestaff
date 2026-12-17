#!/usr/bin/env python3
"""Verify the native VBlank wait translation against System Card 3."""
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
for start, end, digest in (
    (0xe07b, 0xe07e, "71f870a3a25d7539be1bff7eec6e68357ba94108eb9adc3cd5ee9e5abdfd2fbe"),
    (0xe3b5, 0xe3e2, "461f78b187a249f5f965bb7ab1c8b3326fb44c30ccd7d062bac1bc68914b6583"),
):
    window = rom[512 + start - 0xe000:512 + end - 0xe000]
    if hashlib.sha256(window).hexdigest() != digest:
        raise SystemExit(f"Source mismatch at {start:04X}")
print("System Card VBlank wait source verified")
