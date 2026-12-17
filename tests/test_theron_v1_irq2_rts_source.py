import hashlib
import os
import sys
from pathlib import Path

path = os.environ.get("FIRESTAFF_THERON_TEST_SYSCARD_PATH")
if not path:
    sys.exit(77)
rom = Path(path).read_bytes()
assert hashlib.md5(rom).hexdigest() == "ff1a674273fe3540ccef576376407d1d"
def at(pc, size):
    offset = 0x200 + pc - 0xe000
    return rom[offset:offset+size]
assert at(0xe73c, 6) == bytes.fromhex("44 04 7a fa 68 40")
assert at(0xe866, 1) == bytes.fromhex("60")
print("PASS: System Card IRQ2 BSR/RTS source")
