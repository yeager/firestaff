#!/usr/bin/env python3
"""Run scene slot selection against each available authentic JP image."""
import os
import subprocess
import sys


def main():
    checked = 0
    for region in ("jp", "us"):
        for kind, suffix in (("bin", "RAW"), ("iso", "ISO")):
            path = os.environ.get(f"FIRESTAFF_THERON_TRACK02_{region.upper()}_{suffix}")
            if path:
                subprocess.run([sys.argv[1], kind, path, region], check=True)
                checked += 1
    return 0 if checked else 77


if __name__ == "__main__":
    sys.exit(main())
