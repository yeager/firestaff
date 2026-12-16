#!/usr/bin/env python3
"""Check an optional private bitmap-chain trace against authenticated JP media."""
import os
import subprocess
import sys


def main():
    trace = os.environ.get("FIRESTAFF_THERON_V1_BITMAP_CHAIN_TRACE")
    raw = os.environ.get("FIRESTAFF_THERON_TRACK02_JP_RAW")
    if not trace or not raw:
        return 77
    subprocess.run([sys.argv[1], trace, raw], check=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
