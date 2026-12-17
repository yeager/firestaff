#!/usr/bin/env python3
"""Verify the private cold JP object render traces before native comparison."""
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
    descriptor = os.environ.get("FIRESTAFF_THERON_C200_TRACE")
    if not descriptor:
        return 77
    with open(descriptor, "rb") as trace:
        digest = hashlib.sha256(trace.read())
    if digest.hexdigest() != "007287c1e7f37b68c193ebc899a57068fff2f1059f115a98d30a5a1cd79f61e7":
        print("FAIL: unexpected descriptor trace SHA-256", file=sys.stderr)
        return 1
    finish = os.environ.get("FIRESTAFF_THERON_CLIP_FINISH_TRACE")
    if not finish:
        return 77
    digest = hashlib.sha256()
    with open(path, "rb") as trace:
        for chunk in iter(lambda: trace.read(1024 * 1024), b""):
            digest.update(chunk)
    if digest.hexdigest() != SHA256:
        print("FAIL: unexpected clipping trace SHA-256", file=sys.stderr)
        return 1
    with open(finish, "rb") as trace:
        digest = hashlib.sha256(trace.read())
    if digest.hexdigest() != "df79c45816ef580d3397da6fe4028bd68bd0b9cab82774f7a91b4b2487669b9c":
        print("FAIL: unexpected completion trace SHA-256", file=sys.stderr)
        return 1
    draw = os.environ.get("FIRESTAFF_THERON_DRAW_FLOW_TRACE")
    if not draw:
        return 77
    with open(draw, "rb") as trace:
        digest = hashlib.sha256(trace.read())
    if digest.hexdigest() != "f2fe8b00d02c6f8a52bdde2ab33d862fe2c7a8bb2bd4b5b6247a93d7c3c63825":
        print("FAIL: unexpected draw trace SHA-256", file=sys.stderr)
        return 1
    row = os.environ.get("FIRESTAFF_THERON_ROW_CALLBACK_TRACE")
    if not row:
        return 77
    with open(row, "rb") as trace:
        digest = hashlib.sha256(trace.read())
    if digest.hexdigest() != "a4cb80500b19c8f75a6844baf16e7f712332379f4cda25f7ce38aed6960543fd":
        print("FAIL: unexpected row callback trace SHA-256", file=sys.stderr)
        return 1
    return subprocess.run([str(args.test.resolve()), "--trace"], check=False).returncode


if __name__ == "__main__":
    sys.exit(main())
