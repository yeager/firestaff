"""Check US scene records against authenticated private Track 02 images."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys


def main():
    paths = [os.environ.get("FIRESTAFF_THERON_TRACK02_RAW"),
             os.environ.get("FIRESTAFF_THERON_TRACK02_JP_RAW")]
    if not all(paths):
        return 77
    for path, expected in zip(paths, ("f23601102138f87c33025877767ebf76",
                                      "b7afb338ad31be1025b53f9aff12d73a")):
        if hashlib.md5(Path(path).read_bytes()).hexdigest() != expected:
            raise ValueError("Unexpected Track 02 identity")
    iso_path = os.environ.get("FIRESTAFF_THERON_TRACK02_US_ISO")
    if iso_path:
        iso = Path(iso_path).read_bytes()
        if hashlib.md5(iso).hexdigest() != "ceb02343868f80cec899e9b239aff2da":
            raise ValueError("Unexpected US ISO identity")
        raw = Path(paths[0]).read_bytes()
        projected = b"".join(raw[i + 16:i + 2064]
                             for i in range(0, len(raw), 2352))
        if projected[225 * 2048:225 * 2048 + len(iso)] != iso:
            raise ValueError("US ISO does not match raw user data after pregap")
        paths.append(iso_path)
    subprocess.run([sys.argv[1], *paths], check=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
