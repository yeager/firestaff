#!/usr/bin/env python3
"""Run the bounded JP cold composition with private authenticated inputs."""
import os
from pathlib import Path
import subprocess
import sys


def main():
    prefix = os.environ.get("FIRESTAFF_THERON_COLD_CAPTURE_PREFIX")
    tracks = [(kind, os.environ.get("FIRESTAFF_THERON_TRACK02_JP_" + suffix))
              for kind, suffix in (("bin", "RAW"), ("iso", "ISO"))]
    if not prefix or not Path(prefix + ".before.ram").is_file() or not any(
            path for _, path in tracks):
        print("SKIP: authenticated JP media and cold RAM required")
        return 77
    for kind, path in tracks:
        if path:
            result = subprocess.run([sys.argv[1], kind, path, prefix + ".before.ram"])
            if result.returncode:
                return result.returncode if result.returncode == 77 else 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
