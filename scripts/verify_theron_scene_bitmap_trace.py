#!/usr/bin/env python3
"""Verify the private cold JP scene bitmap trace before native comparison."""
import argparse
import hashlib
import os
from pathlib import Path
import subprocess
import sys

SHA256 = "f2fe8b00d02c6f8a52bdde2ab33d862fe2c7a8bb2bd4b5b6247a93d7c3c63825"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--test", required=True, type=Path)
    args = parser.parse_args()
    path = os.environ.get("FIRESTAFF_THERON_DRAW_FLOW_TRACE")
    if not path or not os.environ.get("FIRESTAFF_THERON_TRACK02_JP_RAW"):
        return 77
    digest = hashlib.sha256()
    with open(path, "rb") as trace:
        for chunk in iter(lambda: trace.read(1024 * 1024), b""):
            digest.update(chunk)
    if digest.hexdigest() != SHA256:
        print("FAIL: unexpected scene bitmap trace SHA-256", file=sys.stderr)
        return 1
    return subprocess.run([str(args.test.resolve())], check=False).returncode


if __name__ == "__main__":
    sys.exit(main())
