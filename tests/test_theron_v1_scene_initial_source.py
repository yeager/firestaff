#!/usr/bin/env python3
"""Verify the initial canvas branch and optionally its native VDC execution."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys


def main():
    binary = os.environ.get("FIRESTAFF_THERON_V1_SCENE_INITIAL_TEST_BINARY")
    found = False
    for region, md5 in (("JP", "b7afb338ad31be1025b53f9aff12d73a"),
                        ("US", "f23601102138f87c33025877767ebf76")):
        path = os.environ.get("FIRESTAFF_THERON_TRACK02_JP_RAW" if region == "JP"
                              else "FIRESTAFF_THERON_TRACK02_RAW")
        if not path:
            continue
        found = True
        raw = Path(path).read_bytes()
        if len(raw) % 2352 or hashlib.md5(raw).hexdigest() != md5:
            raise ValueError(f"Unexpected {region} Track 02 identity")
        if binary:
            subprocess.run([binary, path, md5], check=True)
    if not found:
        print("SKIP: private Track 02 is not staged")
        return 77
    print("PASS: authenticated initial canvas source")
    return 0


if __name__ == "__main__":
    sys.exit(main())
