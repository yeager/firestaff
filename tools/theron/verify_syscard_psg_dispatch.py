#!/usr/bin/env python3
"""Check PSG dispatch against a user-supplied authentic System Card 3 ROM."""
import argparse
import hashlib
from pathlib import Path

p = argparse.ArgumentParser(description=__doc__)
p.add_argument("rom", type=Path)
args = p.parse_args()
rom = args.rom.read_bytes()
if len(rom) == 262656:
    rom = rom[512:]
if len(rom) != 262144:
    p.error("expected a 256 KiB System Card ROM, optionally with a 512-byte header")
checks = {
    0x00d8: "4c 0c fe",
    0x1e0c: "da 5a 43 40 48 a9 02 53 40 a5 ff c9 15 b0 07 0a aa a5 f8 20 2a fe a8 68 53 40 98 7a fa 60 7c 2d fe",
    0x4019: "a5 e7 30 03 20 21 c2 a5 e7 29 01 d0 03 9c 01 0c 60",
    0x4221: "a5 e7 09 80 85 e7 a9 c0 8d de 22 ac df 22 a2 05 c0 01 f0 05 9e 7c 24 90 03 9e 07 26 8e ed 22 8e 00 08 9c 04 08 ca 10 e8 60",
    0x1e2f: "19 c0",
    0x1e4d: "21 c2",
}
for offset, expected in checks.items():
    data = bytes.fromhex(expected)
    if rom[offset:offset+len(data)] != data:
        raise SystemExit(f"System Card bytes differ at file offset {offset:#06x}")
print("System Card PSG paths verified; SHA256", hashlib.sha256(rom).hexdigest())
