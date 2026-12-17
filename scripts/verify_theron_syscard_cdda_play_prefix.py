#!/usr/bin/env python3
"""Verify the bounded CD_PLAY instruction windows against private System Card 3."""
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
    (0xe012, 0xe021, "29fc33a7afc572abd48f2fed94c3962bb79cd2261716f6b296465b505614eeda"),
    (0xee10, 0xee43, "59040d09587bf560b4769a9b8fd0c305cd1df6ac77e2e2c84a58d4bb0a838de3"),
    (0xf309, 0xf318, "f95b09a3dec74eaf8aa3b3faeecf4f8a536eec3ea1a04b3a4bd6728331941bd8"),
    (0xf0ee, 0xf0f9, "70c3f7d98d36a0f13786e76b14413212cc47ebb65f8b3fe0d016b0a4120f7c7f"),
    (0xf327, 0xf337, "c1cf028d386a1e7d153b86c68caadc42d0d204b109dd061d4202fb959f23bac4"),
    (0xe900, 0xe91b, "83ec2a484f249f986c4cafc0e8dd831f9fe007a7fca379b24a0c9dd942749daf"),
    (0xe944, 0xe947, "591e273c55d94032e1c8c8052c03bc6af6e056e76c724fe4b056949e07b8cd79"),
)
for start, end, expected in windows:
    offset = 512 + start - 0xe000
    actual = hashlib.sha256(rom[offset:offset + end - start]).hexdigest()
    if actual != expected:
        raise SystemExit(f"System Card source mismatch at {start:04x}")
print("System Card CD_PLAY source windows verified")
