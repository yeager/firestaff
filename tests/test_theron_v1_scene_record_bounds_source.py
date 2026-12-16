#!/usr/bin/env python3
"""Exercise the bounded JP record reader with private original tracks."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys


def main():
    binary = sys.argv[1]
    count = 0
    for variable, md5 in (("FIRESTAFF_THERON_TRACK02_JP_RAW", "b7afb338ad31be1025b53f9aff12d73a"),
                          ("FIRESTAFF_THERON_TRACK02_RAW", "f23601102138f87c33025877767ebf76")):
        path = os.environ.get(variable)
        if not path:
            continue
        if hashlib.md5(Path(path).read_bytes()).hexdigest() != md5:
            raise ValueError(f"Unexpected {variable} identity")
        subprocess.run([binary, path, md5], check=True)
        count += 1
    return 0 if count else 77


if __name__ == "__main__":
    sys.exit(main())
