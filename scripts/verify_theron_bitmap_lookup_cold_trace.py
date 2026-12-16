#!/usr/bin/env python3
"""Check the pinned private cold trace before running the native comparison."""

import argparse
import hashlib
import os
import pathlib
import subprocess
import sys

SHA256 = "2680998e66c0ecc8fd19da5761da2ed38d548105765bc1857614663bce0e726b"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--trace", type=pathlib.Path,
                        default=os.environ.get("FIRESTAFF_THERON_BITMAP_LOOKUP_COLD_TRACE"))
    parser.add_argument("--test", required=True, type=pathlib.Path,
                        help="compiled test_theron_v1_bitmap_lookup_cold_trace")
    args = parser.parse_args()
    if not args.trace or not os.environ.get("FIRESTAFF_THERON_TRACK02_JP_RAW"):
        return 77
    digest = hashlib.sha256()
    with args.trace.open("rb") as trace:
        for chunk in iter(lambda: trace.read(1024 * 1024), b""):
            digest.update(chunk)
    if digest.hexdigest() != SHA256:
        print("FAIL: unexpected cold trace SHA-256", file=sys.stderr)
        return 1
    return subprocess.run([str(args.test.resolve()), str(args.trace.resolve())],
                          check=False).returncode


if __name__ == "__main__":
    sys.exit(main())
