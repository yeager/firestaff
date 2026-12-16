#!/usr/bin/env python3
"""Check the JP font boundary on original BIN and ISO media."""
import os
import subprocess
import sys

def main():
    raw = os.environ.get("FIRESTAFF_THERON_TRACK02_JP_RAW")
    iso = os.environ.get("FIRESTAFF_THERON_TRACK02_JP_ISO")
    if not raw or not iso:
        return 77
    subprocess.run([sys.argv[1], raw, "b7afb338ad31be1025b53f9aff12d73a",
                    iso, "62a39bbf43415c9739c41c2481080a49"], check=True)
    return 0

if __name__ == "__main__":
    sys.exit(main())
