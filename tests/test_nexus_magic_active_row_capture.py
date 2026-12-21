"""Verify the active Magic row against four retail leader captures."""
import hashlib
import os
from pathlib import Path
import struct
import subprocess
import sys

HASHES = (
    "0ad09871c3193b91aaa0a39b3275df8a47630ca8aa4ed36b2cb988d9a3583a72",
    "a1a67240a907030f37ca97aab85885b5238f27248fb6c59bda4a313ccc47e6db",
    "135bc27b412f115f2309f891b4bdb62892a8ea20c8d46307ff9e7efea10be440",
    "a481c567b87a287075c220b887123b5adcd3f4c61aa76ff725e45a6b342f13da",
)


def main():
    root = os.environ.get("FIRESTAFF_NEXUS_LEADER_RAM_DIR")
    if not root or len(sys.argv) != 2:
        return 77
    for leader, digest in enumerate(HASHES):
        path = Path(root) / f"leader{leader}-wram-hi.bin"
        if not path.is_file():
            return 77
        ram = path.read_bytes()
        if len(ram) != 0x100000 or hashlib.sha256(ram).hexdigest() != digest:
            raise SystemExit(f"Leader capture identity mismatch: {path}")
        count = struct.unpack_from(">H", ram, 0x80090)[0]
        selected = struct.unpack_from(">I", ram, 0x8009c)[0]
        if selected != leader or not selected < count <= 4:
            raise SystemExit(f"Unexpected leader context: {path}")
        offset = int(subprocess.check_output([sys.argv[1], "--active-row"], input=ram))
        if offset != 0x7fba0 + leader * 0x13c:
            raise SystemExit(f"Incorrect active row: {path}")
    print("PASS: active Magic rows match all four retail leader captures")
    return 0


if __name__ == "__main__":
    sys.exit(main())
