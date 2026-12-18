#!/usr/bin/env python3
"""Check the CD_PLAY continuation against private System Card 3 firmware."""
import hashlib
import os
from pathlib import Path

path = os.environ.get("FIRESTAFF_THERON_SYSCARD3_RAW")
if not path:
    print("SKIP: private System Card 3 firmware not staged")
    raise SystemExit(77)
rom = Path(path).read_bytes()
if len(rom) != 262656 or hashlib.sha256(rom).hexdigest() != (
    "df4f75feebb95e53dfef72dea0787df743e3474ba046ff5a4cb88e34dda93ff1"
):
    raise SystemExit("Unexpected System Card 3 identity")
windows = (
    (0xee43, 0xef02, "03ad9ea2e6dad8bf09b5214a30b5a49064b9fffd32d1a0a6a0fa86a84da1df74"),
    (0xf0ee, 0xf0f9, "70c3f7d98d36a0f13786e76b14413212cc47ebb65f8b3fe0d016b0a4120f7c7f"),
    (0xf327, 0xf337, "c1cf028d386a1e7d153b86c68caadc42d0d204b109dd061d4202fb959f23bac4"),
)
for start, end, expected in windows:
    offset = 512 + start - 0xe000
    if hashlib.sha256(rom[offset:offset + end - start]).hexdigest() != expected:
        raise SystemExit(f"System Card source mismatch at {start:04x}")
print("System Card CD_PLAY continuation source windows verified")
