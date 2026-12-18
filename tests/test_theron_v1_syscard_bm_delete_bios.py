#!/usr/bin/env python3
"""Check private System Card 3 identity and the delete/scan/move spans."""
import hashlib
import os
from pathlib import Path
import sys

path = os.environ.get("FIRESTAFF_THERON_SYSCARD3_RAW")
if not path:
    print("SKIP: private System Card 3 firmware not staged")
    sys.exit(77)
data = Path(path).read_bytes()
if len(data) != 262656 or hashlib.md5(data).hexdigest() != "ff1a674273fe3540ccef576376407d1d":
    raise ValueError("Unexpected System Card 3 identity")
for lo, hi, digest in (
    (0xfa1a, 0xfa70, "ff64abdea1802ee545459f5460e53235c3d60dcd0de63d080b2ae914562d523e"),
    (0xfb96, 0xfbfc, "9034aaa75d2c35b2e9e59f3458986bcdff26c4cf496fed9a8dec38cd7dcb84bd"),
    (0xfcd3, 0xfd17, "efa359d248a65c223cfa55fa6ce2ff2e3d369f93021461c7e6e9076f0443540b"),
):
    if hashlib.sha256(data[512+lo-0xe000:512+hi-0xe000]).hexdigest() != digest:
        raise ValueError(f"Unexpected BIOS span {lo:04x}")
print("PASS: authentic System Card 3 BM_DELETE, scan and move spans")
