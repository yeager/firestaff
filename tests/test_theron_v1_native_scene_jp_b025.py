"""Check the bounded JP self-modified JSR against authenticated media."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys

track = os.environ.get("FIRESTAFF_THERON_TRACK02_JP_ISO")
probe = os.environ.get("THERON_JP_B025_PROBE")
if not track or not probe:
    sys.exit(77)
digest = hashlib.md5()
with Path(track).open("rb") as stream:
    for block in iter(lambda: stream.read(1024 * 1024), b""):
        digest.update(block)
if digest.hexdigest() != "62a39bbf43415c9739c41c2481080a49":
    raise SystemExit("Unexpected JP Track 02 image")
subprocess.run([probe, track], check=True)
