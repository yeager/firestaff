"""Compare spell lookup with the retail RHIFIX table and Ymir registers."""
import csv
import hashlib
import os
from pathlib import Path
import struct
import subprocess
import sys

FILES = {
    "compose-control/wram-hi.bin": "d266e69750fc9ceead51c0df8ddbae7fb3dd0b2b7d69a121b20c0daa9868da0f",
    "valid-spell/sh2-memory-read-register-snapshots.csv": "9fe183a0f355dcce36832ebe1c3c13fafa62b19184078328a26f29d2852341d6",
    "RHIFIX.BIN": "472cfeb21b9023dde9d4857c6faad90b4794ee2a3195b2e100f4aedd007235e3",
}


def main():
    root = os.environ.get("FIRESTAFF_NEXUS_MAGIC_SUBMIT_EVIDENCE")
    if len(sys.argv) != 2 or not root:
        return 77
    root = Path(root)
    for name, digest in FILES.items():
        path = root / name
        if not path.is_file():
            return 77
        if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            raise SystemExit(f"Capture identity mismatch: {name}")
    rhifix = (root / "RHIFIX.BIN").read_bytes()
    ram = (root / "compose-control/wram-hi.bin").read_bytes()
    with (root / "valid-spell/sh2-memory-read-register-snapshots.csv").open(newline="") as stream:
        reads = list(csv.DictReader(stream))
    assert len(reads) == 1
    packed = int(reads[0]["r6"], 0)
    key = int(reads[0]["r7"], 0)
    assert packed == 0xdae0e980 and key == 0x80e0e980
    assert int(reads[0]["r4"], 0) == 0x60c7934

    def resolve(actions):
        return subprocess.check_output(
            [sys.argv[1], str(root / "RHIFIX.BIN"), actions.hex()], text=True).strip()

    for index in range(25):
        row = rhifix[0xe7c + index * 28:0xe7c + (index + 1) * 28]
        assert row[:12] == ram[0xc7934 + index * 28:0xc7934 + index * 28 + 12]
        assert row[0] == 0x80
        actions = bytes([0xda]) + row[1:4]
        assert resolve(actions) == f"1 {index} {row[:12].hex()}"
    assert resolve(struct.pack(">I", packed)) == f"1 0 {rhifix[0xe7c:0xe88].hex()}"
    assert resolve(bytes.fromhex("da808080")) == "0"
    assert resolve(bytes.fromhex("da e0 80 ec")) == "0"
    print("All 25 retail records and the captured spell lookup agree")
    return 0


if __name__ == "__main__":
    sys.exit(main())
