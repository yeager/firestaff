"""Run the initial scene-ground join against authentic JP and US tracks."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys


def main():
    paths = [os.environ.get("FIRESTAFF_THERON_TRACK02_JP_RAW"),
             os.environ.get("FIRESTAFF_THERON_TRACK02_JP_ISO"),
             os.environ.get("FIRESTAFF_THERON_TRACK02_RAW")]
    if not all(paths):
        return 77
    for path, expected in zip(paths, ("b7afb338ad31be1025b53f9aff12d73a",
                                      "62a39bbf43415c9739c41c2481080a49",
                                      "f23601102138f87c33025877767ebf76")):
        if hashlib.md5(Path(path).read_bytes()).hexdigest() != expected:
            raise ValueError("Unexpected Track 02 identity")
    us_iso = os.environ.get("FIRESTAFF_THERON_TRACK02_US_ISO")
    if us_iso:
        if hashlib.md5(Path(us_iso).read_bytes()).hexdigest() != "ceb02343868f80cec899e9b239aff2da":
            raise ValueError("Unexpected US ISO identity")
        paths.append(us_iso)
    subprocess.run([sys.argv[1], *paths], check=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
