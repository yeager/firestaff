#!/usr/bin/env python3
"""Verify the private cold JP clipping trace before native comparison."""
import argparse
import hashlib
import os
from pathlib import Path
import subprocess
import sys

SHA256 = "c487985bd6835469e6d6ccb9a9d8de145f2620cf30528bc6817a56d92d4f44ae"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--test", required=True, type=Path)
    args = parser.parse_args()
    path = os.environ.get("FIRESTAFF_THERON_CLIP_PREFIX_TRACE")
    if not path or not os.environ.get("FIRESTAFF_THERON_TRACK02_JP_RAW"):
        return 77
    digest = hashlib.sha256()
    with open(path, "rb") as trace:
        for chunk in iter(lambda: trace.read(1024 * 1024), b""):
            digest.update(chunk)
    if digest.hexdigest() != SHA256:
        print("FAIL: unexpected clipping trace SHA-256", file=sys.stderr)
        return 1
    return subprocess.run([str(args.test.resolve()), "--trace"], check=False).returncode


if __name__ == "__main__":
    sys.exit(main())
