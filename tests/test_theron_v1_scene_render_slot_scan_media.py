#!/usr/bin/env python3
"""Check the bounded JP render slot scan on original media."""
import os
import subprocess
import sys


def main():
    checked = 0
    for region in ("jp", "us"):
        for kind in ("bin", "iso"):
            suffix = "RAW" if kind == "bin" else "ISO"
            name = (f"FIRESTAFF_THERON_TRACK02_JP_{suffix}" if region == "jp" else
                    "FIRESTAFF_THERON_TRACK02_RAW" if kind == "bin" else
                    "FIRESTAFF_THERON_TRACK02_US_ISO")
            path = os.environ.get(name)
            if path:
                subprocess.run([sys.argv[1], f"{region}-{kind}", path], check=True)
                checked += 1
    return 0 if checked else 77


if __name__ == "__main__":
    sys.exit(main())
