#!/usr/bin/env python3
"""Verify the gameplay compositor against the pinned Ymir frame 1605."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys

FILES = (
    ("snapshots/vdp1-1605-vdp2-1800-vdp1-fbs.bin",
     "d38b9b7128ef22e78346696f83fd1a7ae4c92ecfcba73aed95786d5125af9e90"),
    ("snapshots/vdp1-1605-vdp2-1800-vdp2-vram.bin",
     "4f80838441586898fc109bcd997adf5202b597cf3542d358e075d40478c51ce7"),
    ("snapshots/vdp1-1605-vdp2-1800-vdp2-cram.bin",
     "3af75bcaa5ef07abadb7f2365df929f71dcfe58cd43c66cb036ad84ef2b48517"),
    ("snapshots/vdp1-1605-vdp2-1800-vdp2-registers.bin",
     "e853e43bfc7d73d3425c56bf9c5258217c6db63d12859d4cbf587662be0799cd"),
    ("rendered/vdp1-1605-vdp2-1800-320x224.rgbx8888le",
     "68ab8f70f910d0e897250b143d8f9d330bbee57549939879e44e9b03751e00bc"),
)


def main():
    root = os.environ.get("FIRESTAFF_NEXUS_FRAME1605_COMPOSITION_DIR")
    if not root or not all((Path(root) / name).is_file() for name, _ in FILES):
        print("SKIP: authentic frame-1605 composition evidence unavailable")
        return 77
    paths = [Path(root) / name for name, _ in FILES]
    for path, (_, expected) in zip(paths, FILES):
        if hashlib.sha256(path.read_bytes()).hexdigest() != expected:
            print(f"FAIL: evidence hash mismatch: {path}")
            return 1
    return subprocess.run([sys.argv[1], *map(str, paths), "--capture"],
                          check=False).returncode


if __name__ == "__main__":
    raise SystemExit(main())
