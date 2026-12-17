#!/usr/bin/env python3
"""Authenticate the evidence before comparing title graph projections."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys


def main():
    bundle = os.environ.get("FIRESTAFF_NEXUS_TITLE_CAMERA_BUNDLE")
    lev00 = os.environ.get("FIRESTAFF_NEXUS_TITLE_CAMERA_LEV00")
    dm = os.environ.get("FIRESTAFF_NEXUS_TITLE_CAMERA_DM_BIN")
    vram = os.environ.get("FIRESTAFF_NEXUS_TITLE_CAMERA_VDP1_VRAM")
    if not all((bundle, lev00, dm, vram)) or len(sys.argv) != 2:
        print("Nexus title scene evidence not configured")
        return 77
    paths = (Path(bundle) / "wram-hi.bin", Path(lev00), Path(dm), Path(vram))
    hashes = (
        "f61d104f5aff5715ef61fce7fe69d3759ae09be7a8e1a251672c3e0ced1bde39",
        "24e3b3cdf2496b53f489df456d822ba85593a67325f90dd414c6af26bf683d9a",
        "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124",
        "807d5f5eb7314e58c4c1207695e0bb5752aedeac6f58999aeb21848600cda84a",
    )
    for path, expected in zip(paths, hashes):
        if hashlib.sha256(path.read_bytes()).hexdigest() != expected:
            raise ValueError(f"Unexpected SHA-256: {path}")
    return subprocess.run([sys.argv[1], *map(str, paths)], check=False).returncode


if __name__ == "__main__":
    sys.exit(main())
