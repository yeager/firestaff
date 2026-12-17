#!/usr/bin/env python3
"""Verify the D312 continuation against private original Track 02 media."""
import os
import subprocess
import sys

def main():
    variants = (
        ("JP_RAW", "b7afb338ad31be1025b53f9aff12d73a"),
        ("JP_ISO", "62a39bbf43415c9739c41c2481080a49"),
        ("US_RAW", "f23601102138f87c33025877767ebf76"),
        ("US_ISO", "ceb02343868f80cec899e9b239aff2da"),
    )
    args = []
    for name, md5 in variants:
        path = os.environ.get("FIRESTAFF_THERON_TRACK02_" + name)
        if not path or not os.path.isfile(path):
            print("SKIP: private Track 02 media unavailable")
            return 77
        args.extend((path, md5))
    return subprocess.call([sys.argv[1], *args])

if __name__ == "__main__":
    sys.exit(main())
