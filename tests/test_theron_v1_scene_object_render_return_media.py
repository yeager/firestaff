#!/usr/bin/env python3
"""Check the bounded JP object render return on original media."""
import os
import subprocess
import sys


def main():
    checked = 0
    for kind in ("bin", "iso"):
        suffix = "RAW" if kind == "bin" else "ISO"
        path = os.environ.get(f"FIRESTAFF_THERON_TRACK02_JP_{suffix}")
        if path:
            subprocess.run([sys.argv[1], kind, path], check=True)
            checked += 1
    return 0 if checked else 77


if __name__ == "__main__":
    sys.exit(main())
