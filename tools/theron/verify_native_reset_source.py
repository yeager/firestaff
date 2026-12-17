#!/usr/bin/env python3
"""Verify the source ROM used for the native reset prefix."""
import hashlib
import os
import pathlib
import sys

path = sys.argv[1] if len(sys.argv) > 1 else os.environ.get("FIRESTAFF_THERON_SYSCARD3_RAW")
if not path or not pathlib.Path(path).is_file():
    raise SystemExit(77)
rom = pathlib.Path(path).read_bytes()
assert len(rom) == 262656
assert hashlib.sha256(rom).hexdigest() == "df4f75feebb95e53dfef72dea0787df743e3474ba046ff5a4cb88e34dda93ff1"
def window(address, size):
    offset = 512 + address - 0xe000
    return rom[offset:offset + size]
assert window(0xe0f3, 0x16) == bytes.fromhex(
    "78 d4 d8 a2 ff 9a 8a 53 01 a9 f8 53 02 44 38 a9 01 53 40 20 0f cb")
assert window(0xe13a, 0x12) == bytes.fromhex(
    "ad f5 ff 53 04 1a 53 08 1a 53 10 1a 53 20 1a 53 40 60")
assert rom[512 + 8192 + 0xb0f:512 + 8192 + 0xb22] == bytes.fromhex(
    "64 00 73 00 20 01 20 ff 00 9c 00 22 73 00 22 01 22 ff 1d")
assert window(0xfff5, 1) == b"\x80"
assert window(0xfffe, 2) == b"\xf3\xe0"
print("System Card reset source verified")
