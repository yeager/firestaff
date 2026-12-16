#!/usr/bin/env python3
"""Compare retained scene data from private authentic US BIN and ISO."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys


def main():
    paths = [os.environ.get("FIRESTAFF_THERON_TRACK02_RAW"),
             os.environ.get("FIRESTAFF_THERON_TRACK02_US_ISO")]
    if not all(paths):
        return 77
    for path, expected in zip(paths, ("f23601102138f87c33025877767ebf76",
                                      "ceb02343868f80cec899e9b239aff2da")):
        if hashlib.md5(Path(path).read_bytes()).hexdigest() != expected:
            raise ValueError("Unexpected US Track 02 identity")
    raw, iso = (Path(path).read_bytes() for path in paths)
    if len(raw) % 2352 or len(iso) % 2048:
        raise ValueError("Unexpected sector size")
    user = b"".join(raw[i + 16:i + 2064] for i in range(0, len(raw), 2352))
    if user[225 * 2048:225 * 2048 + len(iso)] != iso:
        raise ValueError("US ISO differs from the raw user-data projection")
    subprocess.run([sys.argv[1], *paths], check=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
