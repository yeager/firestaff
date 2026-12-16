"""Verify bounded regional palette uploads using private original media."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys


def main():
    checked = 0
    for fmt, env, md5 in (
        ("bin", "FIRESTAFF_THERON_TRACK02_JP_RAW", "b7afb338ad31be1025b53f9aff12d73a"),
        ("iso", "FIRESTAFF_THERON_TRACK02_JP_ISO", "62a39bbf43415c9739c41c2481080a49"),
        ("us-bin", "FIRESTAFF_THERON_TRACK02_RAW", "f23601102138f87c33025877767ebf76"),
        ("us-iso", "FIRESTAFF_THERON_TRACK02_US_ISO", "ceb02343868f80cec899e9b239aff2da"),
    ):
        path = os.environ.get(env)
        if not path:
            continue
        if hashlib.md5(Path(path).read_bytes()).hexdigest() != md5:
            raise ValueError(f"Unexpected {env} identity")
        subprocess.run([sys.executable, sys.argv[1], fmt, path, sys.argv[2]], check=True)
        checked += 1
    return 0 if checked else 77


if __name__ == "__main__":
    sys.exit(main())
