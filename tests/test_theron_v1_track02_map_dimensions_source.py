#!/usr/bin/env python3
"""Run the map dimension regression against privately staged authentic media."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys

IDENTITIES = {
    "jp": ("FIRESTAFF_THERON_TRACK02_JP_RAW",
           "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb"),
    "us": ("FIRESTAFF_THERON_TRACK02_RAW",
           "f0474eae8f7c660b94dba7053b2a8e32b7c41330d7e7d3f255b113489731f565"),
}


def main():
    if len(sys.argv) != 2:
        raise ValueError("Pass the compiled map-dimensions test executable")
    count = 0
    for variant, (variable, digest) in IDENTITIES.items():
        path = os.environ.get(variable)
        if not path:
            continue
        if hashlib.sha256(Path(path).read_bytes()).hexdigest() != digest:
            raise ValueError(f"Unexpected {variant} Track 02 identity")
        subprocess.run([sys.argv[1], path, variant], check=True)
        count += 1
    if not count:
        print("SKIP: private Track 02 media is not staged")
        return 77
    return 0


if __name__ == "__main__":
    sys.exit(main())
