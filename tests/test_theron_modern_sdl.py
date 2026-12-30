#!/usr/bin/env python3
"""Verify Modern SDL presentation using the pinned private dungeon state."""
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
    if not path:
        return 77
    if hashlib.sha256(Path(path).read_bytes()).hexdigest() != STATE_SHA:
        raise ValueError("Dungeon state hash mismatch")
    _, state = read_state(Path(path), allow_empty_preview_diagnostic=True)
    if state.big_endian_variables or state.version != 0x00103201:
        raise ValueError("Unsupported state encoding")

    def var(section, name, size):
        return _var_bytes(state, section, name, size)

    registers = b"".join(var("VDC0", n, 2) for n in ("CR", "BXR", "BYR", "MWR"))
    if int.from_bytes(var("VDC0", "HDR", 2), "little") & 0x7f != 39 or \
       int.from_bytes(var("VDC0", "VDR", 2), "little") & 0x1ff != 199:
        raise ValueError("Unsupported active raster")
    payload = (var("VDC0", "VRAM", 65536) + var("VDC0", "SAT", 512) +
               var("VCE", "color_table", 1024) + registers)
    cases = [(1920, 1200, "16:10"), (2560, 1600, "16:10"),
             (3840, 1600, "21:9"),
             (3840, 2160, "16:9"), (4096, 2160, "16:9"), (3840, 2160, "32:9"),
             (3840, 1080, "32:9"), (3440, 1440, "21:9"),
             (5120, 2160, "21:9"),
             (5120, 1440, "32:9"), (7680, 2160, "32:9")]
    test_env = {key: value for key, value in os.environ.items()
                if key not in ("FIRESTAFF_THERON_TEST_LINEAR",
                               "FIRESTAFF_THERON_TEST_LINEAR_BOUNDARY")}
    for width, height, aspect in cases:
        result = subprocess.run([sys.argv[1], str(width), str(height), aspect],
                                input=payload, env=test_env, timeout=120)
        if result.returncode:
            return result.returncode
    # Exercise SDL linear filtering separately from the exact nearest-pixel
    # comparisons above. The C probe checks alpha, bars and pointer geometry.
    boundary_env = dict(test_env, FIRESTAFF_THERON_TEST_LINEAR_BOUNDARY="1",
                        SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software")
    subprocess.run([sys.argv[1], "3840", "2160", "16:9"], input=payload,
                   env=boundary_env, check=True, timeout=120)
    env = dict(test_env, FIRESTAFF_THERON_TEST_LINEAR="1")
    for width, height, aspect in ((4096, 2160, "16:9"), (7680, 2160, "32:9")):
        result = subprocess.run([sys.argv[1], str(width), str(height), aspect],
                                input=payload, env=env, timeout=120)
        if result.returncode:
            return result.returncode
    return 0


if __name__ == "__main__":
    sys.exit(main())
