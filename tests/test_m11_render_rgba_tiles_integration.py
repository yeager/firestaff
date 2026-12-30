#!/usr/bin/env python3
"""Compare production tiled presentation using the pinned Theron dungeon state."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from inspect_theron_mednafen_pce_fast_state import read_state, _var_bytes

STATE_SHA = "d9f596eaeee63a88ec2b955b296b8358a08c9b96d310119c5fe48114415c3791"


def main():
    path = os.environ.get("FIRESTAFF_THERON_DUNGEON_STATE")
    if not path or not Path(path).is_file():
        return 77
    if hashlib.sha256(Path(path).read_bytes()).hexdigest() != STATE_SHA:
        raise ValueError("Dungeon state hash mismatch")
    _, state = read_state(Path(path), allow_empty_preview_diagnostic=True)
    if state.big_endian_variables or state.version != 0x00103201:
        raise ValueError("Unsupported state encoding")

    def var(section, name, size):
        return _var_bytes(state, section, name, size)

    if int.from_bytes(var("VDC0", "HDR", 2), "little") & 0x7f != 39 or \
       int.from_bytes(var("VDC0", "VDR", 2), "little") & 0x1ff != 199:
        raise ValueError("Unsupported active raster")
    payload = (var("VDC0", "VRAM", 65536) + var("VDC0", "SAT", 512) +
               var("VCE", "color_table", 1024) +
               b"".join(var("VDC0", n, 2) for n in ("CR", "BXR", "BYR", "MWR")))
    return subprocess.run([sys.argv[1]], input=payload, timeout=120).returncode


if __name__ == "__main__":
    sys.exit(main())
