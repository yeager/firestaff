"""Optional source verification against the caller's original System Card."""
import hashlib
import os
from pathlib import Path
import sys

path = os.environ.get("FIRESTAFF_THERON_TEST_SYSCARD_PATH")
if not path:
    sys.exit(77)
rom = Path(path).read_bytes()
assert len(rom) == 0x40200
assert hashlib.md5(rom).hexdigest() == "ff1a674273fe3540ccef576376407d1d"
assert rom[0x21f6:0x21f8] == bytes.fromhex("36 e7")
assert rom[0x936:0x94f] == bytes.fromhex(
    "8f f5 fa 48 da 5a 44 04 7a fa 68 40 "
    "ad 02 18 2d 03 18 05 f2 85 f2 2f f2 64")
print("PASS: System Card IRQ2 prefix source")
