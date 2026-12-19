"""Check the Magic ring's direction selection against paired Ymir inputs."""
import gzip
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys

DIRECTIONS = {
    "up": 1, "up-right": 3, "right": 2, "down-right": 6,
    "down": 4, "down-left": 12, "left": 8, "up-left": 9,
}
MANIFEST_HASH = "d8d1bee09b6d127bf4c6cf70860c00b5e13f93b9796a5db1e01b01bcf8923574"


def main():
    root = os.environ.get("FIRESTAFF_NEXUS_MAGIC_DIRECTION_EVIDENCE")
    if len(sys.argv) != 2 or not root:
        return 77
    root = Path(root) / "captures"
    manifest_bytes = (root / "manifest.json").read_bytes()
    if hashlib.sha256(manifest_bytes).hexdigest() != MANIFEST_HASH:
        raise SystemExit("Direction manifest identity mismatch")
    manifest = json.loads(manifest_bytes)
    for first in DIRECTIONS:
        for second, mask in DIRECTIONS.items():
            name = first + "--" + second
            with gzip.open(root / (name + ".wram.gz"), "rb") as capture:
                ram = capture.read()
            if hashlib.sha256(ram).hexdigest() != manifest[name]["sha256"]:
                raise SystemExit(f"WRAM identity mismatch: {name}")
            pointer = int.from_bytes(ram[0x79e50:0x79e54], "big")
            if not 0x06000000 <= pointer < 0x060ff000:
                raise SystemExit("Invalid menu pointer")
            offset = pointer - 0x06000000
            index = int.from_bytes(ram[offset + 8:offset + 12], "big")
            if index != manifest[name]["index"]:
                raise SystemExit(f"Menu index mismatch: {name}")
            result, selection = map(int, subprocess.check_output(
                [sys.argv[1], "--direction", str(mask)], text=True).split())
            if result != 1 or selection != index:
                raise SystemExit(f"Direction selection differs from Ymir: {name}")
    for mask in (0, 5, 10, 15, 16):
        result = subprocess.check_output(
            [sys.argv[1], "--direction", str(mask)], text=True).split()
        if result != ["0", "255"]:
            raise SystemExit("Invalid direction changed the selection")
    print("PASS: 64 paired direction selections match Ymir")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
