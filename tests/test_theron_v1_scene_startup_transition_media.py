#!/usr/bin/env python3
"""Exercise the bounded startup transition with each available original image."""
import os
import subprocess
import sys


def main():
    checked = 0
    for region in ("jp", "us"):
        for kind, suffix in (("bin", "RAW"), ("iso", "ISO")):
            path = os.environ.get(f"FIRESTAFF_THERON_TRACK02_{region.upper()}_{suffix}")
            if path:
                subprocess.run([sys.argv[1], region, kind, path], check=True)
                checked += 1
    writes = os.environ.get("FIRESTAFF_THERON_V1_STARTUP_WRITES_TRACE")
    gates = os.environ.get("FIRESTAFF_THERON_V1_STARTUP_GATES_TRACE")
    if writes and gates:
        from test_theron_scene_startup_trace import verify
        verify(writes, gates)
        checked += 1
    return 0 if checked else 77


if __name__ == "__main__":
    sys.exit(main())
