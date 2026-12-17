import hashlib
import os
import sys
from pathlib import Path
path=os.environ.get("FIRESTAFF_THERON_TEST_SYSCARD_PATH")
if not path:
    sys.exit(77)
rom=Path(path).read_bytes()
assert hashlib.md5(rom).hexdigest()=="ff1a674273fe3540ccef576376407d1d"
def at(pc,n):
    offset=0x200+pc-0xe000
    return rom[offset:offset+n]
assert at(0xfff8,2)==bytes.fromhex("70 e8")
assert at(0xe870,3)==bytes.fromhex("9f f5 fa")
assert at(0xe73e,4)==bytes.fromhex("7a fa 68 40")
print("PASS: System Card IRQ1 vector and RTI source")
