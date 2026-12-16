#!/usr/bin/env python3
"""Run a scene test with each available authenticated regional image."""
import os
import subprocess
import sys


def main():
    checked = 0
    for variable, md5 in (
        ("FIRESTAFF_THERON_TRACK02_JP_RAW", "b7afb338ad31be1025b53f9aff12d73a"),
        ("FIRESTAFF_THERON_TRACK02_JP_ISO", "62a39bbf43415c9739c41c2481080a49"),
        ("FIRESTAFF_THERON_TRACK02_RAW", "f23601102138f87c33025877767ebf76"),
        ("FIRESTAFF_THERON_TRACK02_US_ISO", "ceb02343868f80cec899e9b239aff2da"),
    ):
        path = os.environ.get(variable)
        if path:
            subprocess.run([sys.argv[1], path, md5], check=True)
            checked += 1
    return 0 if checked else 77


if __name__ == "__main__":
    sys.exit(main())
