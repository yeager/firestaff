#!/usr/bin/env python3
"""Verify the private cold JP visibility trace before native comparison."""
import argparse
import hashlib
import os
from pathlib import Path
import subprocess
import sys

SHA256 = "9713690ec69290d6ddcf09ed0e467d4bddb338f9675bc60d956c633f1cc5c498"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--test", required=True, type=Path)
    args = parser.parse_args()
    path = os.environ.get("FIRESTAFF_THERON_VISIBILITY_TRACE")
    if not path or not os.environ.get("FIRESTAFF_THERON_TRACK02_JP_RAW"):
        return 77
    digest = hashlib.sha256()
    with open(path, "rb") as trace:
        for chunk in iter(lambda: trace.read(1024 * 1024), b""):
            digest.update(chunk)
    if digest.hexdigest() != SHA256:
        print("FAIL: unexpected visibility trace SHA-256", file=sys.stderr)
        return 1
    return subprocess.run([str(args.test.resolve()), "--trace"], check=False).returncode


if __name__ == "__main__":
    sys.exit(main())
