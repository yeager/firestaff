#!/usr/bin/env python3
"""Check all Nexus texture uploads using hash-verified retail levels."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts" / "fixtures"))
from nexus_v1_disc_file_hashes import DISC_HASH


def main():
    directory = os.environ.get("FIRESTAFF_NEXUS_DATA_DIR")
    if not directory or len(sys.argv) != 2:
        return 77
    for level in range(16):
        name = f"LEV{level:02}.DGN"
        if hashlib.sha256((Path(directory) / name).read_bytes()).hexdigest() != DISC_HASH[name]:
            raise ValueError(f"Unexpected retail identity for {name}")
    return subprocess.run([sys.argv[1], directory], check=False).returncode


if __name__ == "__main__":
    sys.exit(main())
