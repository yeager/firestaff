#!/usr/bin/env python3
"""Verify the bounded CD_PAUSE source against private System Card 3."""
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
    (0xe018, 0xe01b, "49cc4503b81a22e7db9a34ecef77e0292ee321ab062c3bec5696d1aa2276e9e2"),
    (0xef94, 0xefd2, "884917d76d2d97eb10a70754f9b5b45789cc3be1fa196824d7e590cb657cd10f"),
    (0xf309, 0xf318, "f95b09a3dec74eaf8aa3b3faeecf4f8a536eec3ea1a04b3a4bd6728331941bd8"),
    (0xf0ee, 0xf0f9, "70c3f7d98d36a0f13786e76b14413212cc47ebb65f8b3fe0d016b0a4120f7c7f"),
)
for start, end, expected in windows:
    offset = 512 + start - 0xe000
    if hashlib.sha256(rom[offset:offset + end - start]).hexdigest() != expected:
        raise SystemExit(f"System Card source mismatch at {start:04x}")
print("System Card CD_PAUSE prefix source windows verified")
