#!/usr/bin/env python3
"""Verify bounded CD_PAUSE continuation against private System Card 3."""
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
for start, end, expected in (
    (0xefd2, 0xefdf, "8c106708fb3a30b10baff3519d2a72988842f2b7afed403a589593271b86705e"),
    (0xea27, 0xea79, "08cd80177da981d6cca9d77fdaf6ec9220be8dea7035bf9d6eb55fed66b928d8"),
):
    offset = 512 + start - 0xe000
    if hashlib.sha256(rom[offset:offset + end - start]).hexdigest() != expected:
        raise SystemExit(f"System Card source mismatch at {start:04x}")
print("System Card CD_PAUSE continuation source windows verified")
