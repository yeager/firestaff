#!/usr/bin/env python3
"""Authenticate the evidence for the flat-grid projection comparison."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys


def main():
    bundle = os.environ.get("FIRESTAFF_NEXUS_TITLE_CAMERA_BUNDLE")
    lev00 = os.environ.get("FIRESTAFF_NEXUS_TITLE_CAMERA_LEV00")
    if not bundle or not lev00 or len(sys.argv) != 2:
        print("Nexus title scene evidence not configured")
        return 77
    paths = (Path(bundle) / "wram-hi.bin", Path(lev00))
    hashes = (
        "f61d104f5aff5715ef61fce7fe69d3759ae09be7a8e1a251672c3e0ced1bde39",
        "24e3b3cdf2496b53f489df456d822ba85593a67325f90dd414c6af26bf683d9a",
    )
    for path, expected in zip(paths, hashes):
        if hashlib.sha256(path.read_bytes()).hexdigest() != expected:
            raise ValueError(f"Unexpected SHA-256: {path}")
    args = [sys.argv[1], *map(str, paths)]
    level01 = os.environ.get("FIRESTAFF_NEXUS_GRID_LEVEL01")
    if level01:
        path = Path(level01)
        if hashlib.sha256(path.read_bytes()).hexdigest() != (
                "b359a89ffa344439b6d0d15de223f3211caa7725b13dfdb4461b579c48f06723"):
            raise ValueError(f"Unexpected LEV01 SHA-256: {path}")
        args.append(str(path))
    return subprocess.run(args, check=False).returncode


if __name__ == "__main__":
    sys.exit(main())
