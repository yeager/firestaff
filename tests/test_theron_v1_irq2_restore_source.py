import hashlib
import os
import sys
from pathlib import Path

path=os.environ.get("FIRESTAFF_THERON_TEST_SYSCARD_PATH")
if not path:
    sys.exit(77)
rom=Path(path).read_bytes()
assert hashlib.md5(rom).hexdigest()=="ff1a674273fe3540ccef576376407d1d"
offset=0x200+0xe73e-0xe000
assert rom[offset:offset+4]==bytes.fromhex("7a fa 68 40")
print("PASS: System Card PLY/PLX/PLA/RTI source")
