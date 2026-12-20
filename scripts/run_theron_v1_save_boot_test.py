#!/usr/bin/env python3
"""Authenticate original Track 02 before testing the post-save entry."""
import argparse
import hashlib
import os
from pathlib import Path
import subprocess
import sys

parser = argparse.ArgumentParser()
parser.add_argument("--region", choices=("jp", "us"), required=True)
parser.add_argument("--test", required=True)
args = parser.parse_args()
region = args.region.upper()
path = Path(os.environ.get("FIRESTAFF_THERON_TRACK02_" + region + "_RAW", ""))
if not path.is_file():
    sys.exit(77)
digest = hashlib.md5()
with path.open("rb") as track:
    for block in iter(lambda: track.read(1024 * 1024), b""):
        digest.update(block)
expected = "b7afb338ad31be1025b53f9aff12d73a" if args.region == "jp" else "f23601102138f87c33025877767ebf76"
if digest.hexdigest() != expected:
    raise ValueError("Unrecognized " + region + " Track 02")
sys.exit(subprocess.run([args.test, str(path), args.region]).returncode)
