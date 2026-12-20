"""Verify spell rejection status writes against Ymir."""
import csv
import hashlib
import os
from pathlib import Path
import subprocess
import sys

HASHES = {
    "skill.csv": "0ef78da65e5d95890cfba7ff891eba2d82908ac81bfe9066d3ade3485acea53c",
    "unknown.csv": "d631e64f597080dc0f310760b3ff6594f4ade317d525c14c97fed86de6d58b2d",
    "target.csv": "4dde933290d7e99d57cde4810394391ffcc54bce25511f7093e22343b574e6d9",
}


def main():
    root = os.environ.get("FIRESTAFF_NEXUS_MAGIC_SUBMIT_EVIDENCE")
    if not root or len(sys.argv) != 2:
        return 77
    root = Path(root)
    if not (root / "RHIFIX.BIN").is_file():
        return 77
    for name, digest in HASHES.items():
        path = root / "rejection" / name
        if not path.is_file():
            return 77
        assert hashlib.sha256(path.read_bytes()).hexdigest() == digest
    def values(name):
        with (root / "rejection" / name).open(newline="") as stream:
            rows = [r for r in csv.DictReader(stream)
                    if r["caller_target"] == "0x602c438"]
        return {int(r["address"], 0): int(r["value"], 0) for r in rows}
    def reject(reason):
        return subprocess.check_output(
            [sys.argv[1], str(root / "RHIFIX.BIN"), "dae0e980", "--reject",
             str(reason)], text=True).strip().split()
    for reason, name in [(0, "skill.csv"), (1, "unknown.csv"), (10, "target.csv")]:
        writes = values(name)
        assert writes[0x6079af0] == 120
        assert reject(reason) == ["1", "120", str(writes[0x6079af2]), "0", "80808080"]
    assert reject(99) == ["0", "999", "999", "3", "dae0e980"]
    print("Retail rejection status writes and composer clears agree")
    return 0


if __name__ == "__main__":
    sys.exit(main())
