#!/usr/bin/env python3
"""Check bounded message layouts with authenticated regional media."""
import os
import subprocess
import sys


def main():
    args = []
    for region, kind, md5 in (
        ("JP", "RAW", "b7afb338ad31be1025b53f9aff12d73a"),
        ("JP", "ISO", "62a39bbf43415c9739c41c2481080a49"),
        ("US", "RAW", "f23601102138f87c33025877767ebf76"),
        ("US", "ISO", "ceb02343868f80cec899e9b239aff2da"),
    ):
        path = os.environ.get(f"FIRESTAFF_THERON_TRACK02_{region}_{kind}")
        if not path:
            return 77
        args.extend((path, md5))
    subprocess.run([sys.argv[1], *args], check=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
