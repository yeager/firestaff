#!/usr/bin/env python3
"""Exercise startup display against authentic regional Track 02 images."""
import os
import subprocess
import sys


def main():
    checked = 0
    for region, variable in (("jp", "FIRESTAFF_THERON_TRACK02_JP_RAW"),
                             ("us", "FIRESTAFF_THERON_TRACK02_US_RAW")):
        path = os.environ.get(variable)
        if path:
            subprocess.run([sys.argv[1], path, region], check=True)
            checked += 1
    return 0 if checked else 77


if __name__ == "__main__":
    sys.exit(main())
