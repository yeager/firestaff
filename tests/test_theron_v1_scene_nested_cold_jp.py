#!/usr/bin/env python3
"""Exercise the nested cold JP scene with private authenticated media."""
import os
import subprocess
import sys


def main():
    checked = 0
    for kind, suffix in (("bin", "RAW"), ("iso", "ISO")):
        path = os.environ.get(f"FIRESTAFF_THERON_TRACK02_JP_{suffix}")
        if path:
            subprocess.run([sys.argv[1], kind, path], check=True)
            checked += 1
    return 0 if checked else 77


if __name__ == "__main__":
    sys.exit(main())
