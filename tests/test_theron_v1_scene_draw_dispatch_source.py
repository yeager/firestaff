#!/usr/bin/env python3
"""Verify indexed scene draw dispatch against private original media."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys


def main():
    binary = os.environ.get("FIRESTAFF_THERON_V1_SCENE_DRAW_DISPATCH_TEST_BINARY")
    found = False
    for variable, md5 in (("FIRESTAFF_THERON_TRACK02_JP_RAW", "b7afb338ad31be1025b53f9aff12d73a"),
                          ("FIRESTAFF_THERON_TRACK02_RAW", "f23601102138f87c33025877767ebf76")):
        path = os.environ.get(variable)
        if not path:
            continue
        found = True
        raw = Path(path).read_bytes()
        if len(raw) % 2352 or hashlib.md5(raw).hexdigest() != md5:
            raise ValueError("Unexpected Track 02 identity")
        if binary:
            subprocess.run([binary, path, md5], check=True)
    if not found or not binary:
        print("SKIP: private Track 02 or native test binary is not staged")
        return 77
    return 0


if __name__ == "__main__":
    sys.exit(main())
