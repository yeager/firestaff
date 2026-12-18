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
    (0xf053, 0xf066, "2e92cec5abca33fb2dfd625568608c3abec72881dc757e201c27fe516649e50b"),
    (0xf0ee, 0xf104, "b8fc7afaf38d9daa9c94236bcae1adb02d0854d5f250fdcf25f941843316b40f"),
    (0xe20b, 0xe267, "4ca77bdb5d16c47ababe8fe75379c1c6076135a51fa13e05c84dd34d18d7a8be"),
    (0xefa7, 0xefbe, "2a4f40dac4d2c337a53fd5d3a12277c285e74038e95b1b71b69d065cb58552e7"),
    (0xefdf, 0xeff1, "1425f0b81275f68aab2fb7b7e46e7b935cbe977330cad474d87c0865e719382d"),
    (0xefd2, 0xefdf, "8c106708fb3a30b10baff3519d2a72988842f2b7afed403a589593271b86705e"),
    (0xea27, 0xea79, "08cd80177da981d6cca9d77fdaf6ec9220be8dea7035bf9d6eb55fed66b928d8"),
):
    offset = 512 + start - 0xe000
    if hashlib.sha256(rom[offset:offset + end - start]).hexdigest() != expected:
        raise SystemExit(f"System Card source mismatch at {start:04x}")
print("System Card CD_PAUSE continuation source windows verified")
