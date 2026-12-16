#!/usr/bin/env python3
"""Exercise the retained US payload against each available authentic image."""
import os
import subprocess
import sys


def main():
    checked = 0
    for kind, variable in (("bin", "FIRESTAFF_THERON_TRACK02_US_RAW"),
                           ("iso", "FIRESTAFF_THERON_TRACK02_US_ISO")):
        path = os.environ.get(variable)
        if path:
            subprocess.run([sys.argv[1], kind, path], check=True)
            checked += 1
    return 0 if checked else 77


if __name__ == "__main__":
    sys.exit(main())
