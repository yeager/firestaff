"""Run the hardware vectors only with authenticated original Track 02 files."""
import hashlib
import os
import subprocess
import sys

paths = [os.environ.get("FIRESTAFF_THERON_TRACK02_JP_RAW"),
         os.environ.get("FIRESTAFF_THERON_TRACK02_RAW")]
if not all(paths):
    sys.exit(77)
for path, expected in zip(paths, ("b7afb338ad31be1025b53f9aff12d73a",
                                  "f23601102138f87c33025877767ebf76")):
    with open(path, "rb") as source:
        digest = hashlib.md5()
        for block in iter(lambda: source.read(1024 * 1024), b""):
            digest.update(block)
    if digest.hexdigest() != expected:
        raise SystemExit("Incorrect original Track 02 MD5")
sys.exit(subprocess.call([sys.argv[1], *paths]))
