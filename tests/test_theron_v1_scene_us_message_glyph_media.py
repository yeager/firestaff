#!/usr/bin/env python3
"""Check the US message glyph bridge on authenticated BIN and ISO media."""
import os
import subprocess
import sys


def main():
    raw = os.environ.get("FIRESTAFF_THERON_TRACK02_US_RAW")
    iso = os.environ.get("FIRESTAFF_THERON_TRACK02_US_ISO")
    if not raw or not iso:
        return 77
    subprocess.run([sys.argv[1], raw, "f23601102138f87c33025877767ebf76",
                    iso, "ceb02343868f80cec899e9b239aff2da"], check=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
