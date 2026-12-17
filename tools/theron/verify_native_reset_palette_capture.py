#!/usr/bin/env python3
"""Compare the native reset colors with the pinned, optional VCE capture."""
import hashlib
import os
from pathlib import Path
import re
import sys

capture = sys.argv[1] if len(sys.argv) > 1 else os.environ.get("FIRESTAFF_THERON_RESET_VCE_CAPTURE")
if not capture or not Path(capture).is_file():
    raise SystemExit(77)
data = Path(capture).read_bytes()
assert len(data) == 1024
assert hashlib.sha256(data).hexdigest() == "50d46db824249f29842026b69488b8db7fa636bbc115438f75a1a2e421490730"
source = Path(__file__).resolve().parents[2] / "src/theron/theron_v1_native_reset_irq.c"
match = re.search(r"reset_vce_colors\[64\]=\{([^}]+)\}", source.read_text())
assert match
colors = [int(value, 16) for value in re.findall(r"0x[0-9a-f]+", match.group(1))]
assert len(colors) == 64 and all(0 <= color < 512 for color in colors)
for base in (0, 256):
    observed = [int.from_bytes(data[2*i:2*i+2], "little") for i in range(base, base+64)]
    assert colors == observed
