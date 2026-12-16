#!/usr/bin/env python3
"""Check main display source windows on private original media."""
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
    count = 0
    for suffix, md5 in variants:
        path = os.environ.get("FIRESTAFF_THERON_TRACK02_" + suffix)
        if path:
            subprocess.run([sys.argv[1], path, md5], check=True)
            count += 1
    return 0 if count else 77

if __name__ == "__main__":
    sys.exit(main())
