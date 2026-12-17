"""Optional source-byte verification against an independently supplied ROM."""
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
for pc, code in {
    0xe7b3: "6f f2 0f",
    0xe7c5: "5f f2 65",
    0xe82d: "4f f2 12",
    0xe842: "3f f2 21",
}.items():
    off = 0x200 + pc - 0xe000
    expected = bytes.fromhex(code)
    assert rom[off:off + len(expected)] == expected
print("PASS: System Card IRQ2 clear branch source")
