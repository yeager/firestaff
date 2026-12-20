"""Verify the retail target search against the two observed row reads."""
import csv
import hashlib
import os
from pathlib import Path
import subprocess
import sys

HASHES = {
    "local.csv": "22e73bd5d0b1e3fcb1eab8c2120af68e9c75444f5ea8cb078a452ebd1b89eb1a",
    "skill.csv": "53c018bae477520be01dd64e3f6a9c63c3f94e27496cc06d2856d6d8a0e2f66f",
    "wram-hi.bin": "049e2d3da41cf4f93aa520aaad45d25dd4bf53c36097d7dc254b57ddfb833580",
}


def main():
    root = os.environ.get("FIRESTAFF_NEXUS_MAGIC_SUBMIT_EVIDENCE")
    if not root or len(sys.argv) != 2:
        return 77
    root = Path(root)
    evidence = root / "target-selection"
    if not (root / "RHIFIX.BIN").is_file():
        return 77
    for name, digest in HASHES.items():
        path = evidence / name
        if not path.is_file():
            return 77
        assert hashlib.sha256(path.read_bytes()).hexdigest() == digest, name
    with (evidence / "skill.csv").open(newline="") as stream:
        skill = list(csv.DictReader(stream))[0]
    with (evidence / "local.csv").open(newline="") as stream:
        reads = list(csv.DictReader(stream))
    address = int(skill["r14"], 0)
    assert int(skill["r13"], 0) == 0x60c7934 + 21 * 28
    assert [int(r["address"], 0) for r in reads] == [address + 0x114, address + 0x110]
    ram = (evidence / "wram-hi.bin").read_bytes()
    offset = address - 0x06000000
    assert ram[0x7985c:0x79860] == bytes(4)
    assert all(ram[offset + n:offset + n + 2] != b"\x00\x0a" for n in (0x110, 0x114))
    result = subprocess.check_output(
        [sys.argv[1], str(root / "RHIFIX.BIN"), "dae5e680", "--target",
         str(evidence / "wram-hi.bin"), hex(offset)], text=True).strip()
    assert result == "0 999 999 999"
    print("Retail target search reads both local entries and finds no target")
    return 0


if __name__ == "__main__":
    sys.exit(main())
