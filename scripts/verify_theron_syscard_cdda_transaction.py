#!/usr/bin/env python3
"""Verify the bounded CDDA transaction source windows against private firmware."""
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
    (0xe02d, 0xe030, "f5a021bf3f2c5c51b3df235d1bdd46cd8488d67603ce928a31af6b47d9752f05"),
    (0xee10, 0xee43, "59040d09587bf560b4769a9b8fd0c305cd1df6ac77e2e2c84a58d4bb0a838de3"),
    (0xee55, 0xeec1, "6c0f970df6fbee8238b3958e54d15c4e2933fef0fd59307aa42be9161b35d871"),
    (0xef94, 0xefbf, "70118772d883566c3c34bc05ec0e523e53979eca726bf36df7380282d843558b"),
    (0xefbf, 0xeff1, "af7db4eb7d99ded25247cae8b832a115839bb6dd7803c55d6d907634a891e3f9"),
    (0xf327, 0xf337, "c1cf028d386a1e7d153b86c68caadc42d0d204b109dd061d4202fb959f23bac4"),
    (0xf379, 0xf37f, "847c3bf32a5005f9d11755e99fa1231f919e001ccf8c18acf3fb8a321d7411a2"),
    (0xea3b, 0xea79, "6b1d3fa3906f7821eeff7d55440c4171904a84831aa6ce764c18de7072c8217e"),
)
for start, end, expected in windows:
    offset = 512 + start - 0xe000
    if hashlib.sha256(rom[offset:offset + end - start]).hexdigest() != expected:
        raise SystemExit(f"System Card source mismatch at {start:04x}")
print("System Card CDDA transaction source windows verified")
