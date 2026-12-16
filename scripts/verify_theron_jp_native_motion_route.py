#!/usr/bin/env python3
"""Verify the JP Track 02 movement anchors, then run the native route test."""
import argparse
import hashlib
import os
from pathlib import Path
import subprocess
import sys

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("track02", type=Path, nargs="?")
parser.add_argument("test", type=Path, nargs="?")
parser.add_argument("--test", dest="test_option", type=Path)
args = parser.parse_args()
test = args.test_option or args.test
if test is None:
    parser.error("a native test executable is required")
track = args.track02 or Path(os.environ.get("FIRESTAFF_THERON_TRACK02_JP_RAW",
    str(Path.home() / ".firestaff/data/theron/TQJP02.bin")))
if not track.is_file():
    print(f"Authentic JP Track 02 unavailable at {track}")
    sys.exit(77)
raw = track.read_bytes()
if len(raw) != 8102640 or hashlib.md5(raw).hexdigest() != "b7afb338ad31be1025b53f9aff12d73a":
    raise SystemExit("Expected authentic JP Rev. 1 raw Track 02")
# Local overlay projection, raw offset minus $96820. The anchors include
# the coordinate copy, party mask and unchanged-facing read.
for offset, expected in (
    (0xA2A1C, bytes.fromhex("73 b4 20 40 20 02 00")),
    (0xA2A23, bytes.fromhex("a9 02 85 b3")),
    (0xA2A32, bytes.fromhex("a5 3f 85 b1")),
):
    if raw[offset:offset + len(expected)] != expected:
        raise SystemExit(f"JP source anchor mismatch at {offset:#x}")
subprocess.run([str(test.resolve()), str(track.resolve())], check=True)
