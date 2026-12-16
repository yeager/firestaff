#!/usr/bin/env python3
"""Verify the pinned private cold trace against the native stride helper."""

import argparse
import hashlib
import os
import pathlib
import subprocess
import sys

SHA256 = "bf3f41062ffaa7512d1bbbd97a3e9a805ebb59576472a1179649ced5ffacef2c"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--trace", default=os.environ.get("FIRESTAFF_THERON_GROUND_STRIDE_TRACE"), type=pathlib.Path)
    parser.add_argument("--test", required=True, type=pathlib.Path,
                        help="compiled test_theron_v1_scene_ground_stride")
    args = parser.parse_args()
    if args.trace is None:
        print("SKIP: private cold ground stride trace is not configured.")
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
