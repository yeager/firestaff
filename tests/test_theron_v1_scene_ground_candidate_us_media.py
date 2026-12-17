#!/usr/bin/env python3
"""Check the US static ground lookup candidate on original media."""
import os
import subprocess
import sys


def main():
    checked = 0
    for kind in ("bin", "iso"):
        suffix = "RAW" if kind == "bin" else "ISO"
        path = os.environ.get("FIRESTAFF_THERON_TRACK02_RAW" if kind == "bin" else "FIRESTAFF_THERON_TRACK02_US_ISO")
        if path:
            subprocess.run([sys.argv[1], kind, path], check=True)
            checked += 1
    return 0 if checked else 77


if __name__ == "__main__":
    sys.exit(main())
