"""Run the bounded native index test against authenticated local JP media."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys

if not all(os.environ.get(k) for k in (
    "FIRESTAFF_THERON_TRACK02_JP_ISO", "THERON_INDEX_NATIVE_PROBE"
)):
    sys.exit(77)
track = Path(os.environ["FIRESTAFF_THERON_TRACK02_JP_ISO"])
if hashlib.md5(track.read_bytes()).hexdigest() != "62a39bbf43415c9739c41c2481080a49":
    raise SystemExit("Unexpected JP Track 02 image")
subprocess.run([os.environ["THERON_INDEX_NATIVE_PROBE"], str(track)], check=True)
