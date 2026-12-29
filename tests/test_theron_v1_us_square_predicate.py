"""Run the controlled US square predicate test with authenticated local media."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys

track = os.environ.get("FIRESTAFF_THERON_TRACK02_US_ISO")
probe = os.environ.get("THERON_US_SQUARE_PROBE")
if not track or not probe:
    sys.exit(77)
digest = hashlib.md5()
with Path(track).open("rb") as stream:
    for block in iter(lambda: stream.read(1024 * 1024), b""):
        digest.update(block)
if digest.hexdigest() != "ceb02343868f80cec899e9b239aff2da":
    raise SystemExit("Unexpected US Track 02 image")
subprocess.run([probe, track], check=True)
