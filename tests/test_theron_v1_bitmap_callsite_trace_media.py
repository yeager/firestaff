#!/usr/bin/env python3
"""Check optional private bitmap call-site captures."""
import os
import subprocess
import sys


def main():
    trace = os.environ.get("FIRESTAFF_THERON_V1_BITMAP_CALLSITE_TRACE")
    if not trace:
        return 77
    subprocess.run([sys.argv[1], trace], check=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
