"""Verify the JP neighbor offset tables and $50AF instruction span."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys


def main():
    path = os.environ.get("FIRESTAFF_THERON_TRACK02_JP_RAW")
    if not path:
        return 77
    raw = Path(path).read_bytes()
    if hashlib.md5(raw).hexdigest() != "b7afb338ad31be1025b53f9aff12d73a":
        raise ValueError("Unexpected JP Track 02 identity")
    def user(offset, count):
        return bytes(raw[(i // 2048) * 2352 + 16 + i % 2048]
                     for i in range(offset, offset + count))
    base = 0x81800
    assert user(base + 0x5084 - 0x4000, 8) == bytes.fromhex("000100ffff000100")
    code = bytes.fromhex("86328433a8b984501865328532aab988501865338533a860")
    assert user(base + 0x50af - 0x4000, len(code)) == code
    if len(sys.argv) > 1:
        subprocess.run([sys.argv[1]], check=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
