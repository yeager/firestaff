#!/usr/bin/env python3
"""Run the native BRAM lifecycle test on private copies of original assets."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile


def main():
    if len(sys.argv) != 2:
        return 2
    # The JP variables retain their existing contract. US is independently
    # optional and uses the original CloneCD descriptor and progressed save.
    groups = [
        ("jp", "FIRESTAFF_THERON_BRAM_LIFECYCLE_",
         ("TRACK02", "TRACK19", "CUE", "REFERENCE"),
         "dbdedb0ec809227b289c2bc5b18b9c9d", "md5"),
        ("us", "FIRESTAFF_THERON_BRAM_LIFECYCLE_US_",
         ("TRACK02", "TRACK19", "CCD", "REFERENCE"),
         "4a0ab947abeb05e8892a5892389def9c64f3122b35b5b2bfe91c7aa009785af5", "sha256"),
    ]
    tested = False
    for region, prefix, keys, digest, algorithm in groups:
        paths = [os.environ.get(prefix + key) for key in keys]
        if not any(paths):
            continue
        if not all(p and Path(p).is_file() for p in paths):
            print(f"Incomplete {region} lifecycle media", file=sys.stderr)
            return 77
        actual = hashlib.new(algorithm, Path(paths[3]).read_bytes()).hexdigest()
        if actual != digest:
            print(f"Unexpected {region} BRAM reference", file=sys.stderr)
            return 1
        with tempfile.TemporaryDirectory(prefix="theron-bram-lifecycle-",
                dir=os.environ.get("FIRESTAFF_TEST_SCRATCH_ROOT")) as scratch:
            args = [sys.argv[1], *paths, str(Path(scratch) / "private.bram")]
            if region == "us":
                args.append("us")
            result = subprocess.run(args, timeout=60, check=False).returncode
            if result:
                return result
        tested = True
    return 0 if tested else 77


if __name__ == "__main__":
    sys.exit(main())
