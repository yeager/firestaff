#!/usr/bin/env python3
"""Exercise the JP cold presentation bridge with authenticated media."""
import os
from pathlib import Path
import subprocess
import sys


def main():
    ran = False
    for kind, suffix in (("bin", "RAW"), ("iso", "ISO")):
        path = os.environ.get("FIRESTAFF_THERON_TRACK02_JP_" + suffix)
        if not path:
            continue
        if not Path(path).is_file():
            raise FileNotFoundError(path)
        result = subprocess.run([sys.argv[1], kind, path])
        if result.returncode:
            return 1
        ran = True
    if not ran:
        print("SKIP: authenticated JP media required")
        return 77
    return 0


if __name__ == "__main__":
    sys.exit(main())
