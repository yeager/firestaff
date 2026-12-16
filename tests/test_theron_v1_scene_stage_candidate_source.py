#!/usr/bin/env python3
"""Run stage candidate selection against each available authentic JP image."""
import os
import subprocess
import sys


def main():
    checked = 0
    for kind, variable in (("bin", "FIRESTAFF_THERON_TRACK02_JP_RAW"),
                           ("iso", "FIRESTAFF_THERON_TRACK02_JP_ISO"),
                           ("us-bin", "FIRESTAFF_THERON_TRACK02_US_RAW"),
                           ("us-iso", "FIRESTAFF_THERON_TRACK02_US_ISO")):
        path = os.environ.get(variable)
        if path:
            subprocess.run([sys.argv[1], kind, path], check=True)
            checked += 1
    return 0 if checked else 77


if __name__ == "__main__":
    sys.exit(main())
