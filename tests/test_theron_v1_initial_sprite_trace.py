#!/usr/bin/env python3
"""Verify optional private sprite replay inputs before native comparison."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys

CAPTURES = {
    "FIRESTAFF_THERON_COLD_BEFORE_VRAM": "477e185bbb73344786bb09fa5e36eec7da41f75fab3719dc99df2b30ad21a4b2",
    "FIRESTAFF_THERON_COLD_VWR": "e8e8e1ba88369cebea352cfe85623c045340524a5f5662e474c326857293d8c3",
}


def main():
    if len(sys.argv) != 2:
        return 2
    paths = [os.environ.get(name) for name in CAPTURES]
    if any(paths):
        if not all(paths):
            raise SystemExit("Both private sprite capture paths are required")
        for path, digest in zip(paths, CAPTURES.values()):
            if hashlib.sha256(Path(path).read_bytes()).hexdigest() != digest:
                raise SystemExit("Unexpected private sprite capture identity")
    return subprocess.run([sys.argv[1]], check=False).returncode


if __name__ == "__main__":
    sys.exit(main())
