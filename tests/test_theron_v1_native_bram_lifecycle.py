#!/usr/bin/env python3
"""Run the native BRAM lifecycle test on private copies of original assets."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile


def main():
    keys = ("TRACK02", "TRACK19", "CUE", "REFERENCE")
    paths = [os.environ.get("FIRESTAFF_THERON_BRAM_LIFECYCLE_" + key)
             for key in keys]
    if len(sys.argv) != 2 or not all(p and Path(p).is_file() for p in paths):
        return 77
    # The reference is the pre-existing JP Mednafen save. The game media
    # and CUE are independently authenticated by the native open path.
    if hashlib.md5(Path(paths[3]).read_bytes()).hexdigest() != "dbdedb0ec809227b289c2bc5b18b9c9d":
        print("Unexpected JP BRAM reference", file=sys.stderr)
        return 1
    with tempfile.TemporaryDirectory(prefix="theron-bram-lifecycle-",
            dir=os.environ.get("FIRESTAFF_TEST_SCRATCH_ROOT")) as scratch:
        return subprocess.run([sys.argv[1], *paths, str(Path(scratch) / "private.bram")],
                              timeout=60, check=False).returncode


if __name__ == "__main__":
    sys.exit(main())
