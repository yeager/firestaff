#!/usr/bin/env python3
"""Compare retained scene data from private authentic JP BIN and CUE ISO."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys


def main():
    paths = [os.environ.get("FIRESTAFF_THERON_TRACK02_JP_RAW"),
             os.environ.get("FIRESTAFF_THERON_TRACK02_JP_ISO")]
    if not all(paths):
        return 77
    for path, expected in zip(paths, ("b7afb338ad31be1025b53f9aff12d73a",
                                      "62a39bbf43415c9739c41c2481080a49")):
        if hashlib.md5(Path(path).read_bytes()).hexdigest() != expected:
            raise ValueError("Unexpected JP Track 02 identity")
    subprocess.run([sys.argv[1], *paths], check=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
