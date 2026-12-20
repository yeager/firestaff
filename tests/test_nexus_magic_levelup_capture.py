"""Verify the parent level transition against an instrumented retail run."""
import csv
import hashlib
import os
from pathlib import Path
import subprocess
import sys

HASHES = {
    "initial-row.bin": "ff2664a9fce4d4b7cdacaa8c64e5839e4e04a1754b30e1ee8457c299899d4d1e",
    "sh2-memory-write-trace.csv": "434496c54bd03c7ffd519a064a7d9c970aaa2b53a002a214eb781144229d3fe0",
    "sh2-memory-write-trace-bundle.txt": "0de1e28acdb40cd50b8b470262c7ed4dc42eeba2d1b3e842c64f7153546426d6",
}


def main():
    root = os.environ.get("FIRESTAFF_NEXUS_MAGIC_SUBMIT_EVIDENCE")
    if not root or len(sys.argv) != 2:
        return 77
    root = Path(root)
    evidence = root / "spell-levelup"
    if not (root / "RHIFIX.BIN").is_file() or any(
        not (evidence / name).is_file() for name in HASHES
    ):
        return 77
    assert hashlib.sha256((root / "RHIFIX.BIN").read_bytes()).hexdigest() == (
        "472cfeb21b9023dde9d4857c6faad90b4794ee2a3195b2e100f4aedd007235e3"
    )
    for name, digest in HASHES.items():
        assert hashlib.sha256((evidence / name).read_bytes()).hexdigest() == digest, name
    bundle = (evidence / "sh2-memory-write-trace-bundle.txt").read_text()
    assert "bundle_complete=1" in bundle and "master_dropped=0" in bundle
    with (evidence / "sh2-memory-write-trace.csv").open(newline="") as stream:
        writes = {
            int(r["instruction_pc"], 0): (int(r["address"], 0), int(r["value"], 0))
            for r in csv.DictReader(stream)
            if int(r["caller_target"], 0) == 0x603a094
        }
    assert writes[0x603a10e] == (0x607fc8c, 32)
    assert writes[0x603a134] == (0x607fc88, 4)
    assert writes[0x603a14c] == (0x607fc24, 531)
    result, selected, parent, previous, current = subprocess.check_output(
        [sys.argv[1], str(root / "RHIFIX.BIN"), "dae0e980", "--award-levels",
         str(evidence / "initial-row.bin"), "0", "16", "1"], text=True
    ).split()
    assert result == "1" and (previous, current) == ("1", "2")
    selected, parent = bytes.fromhex(selected), bytes.fromhex(parent)
    assert int.from_bytes(selected[:2], "big") == 4
    assert int.from_bytes(selected[4:], "big") == 32
    assert int.from_bytes(parent[4:], "big") == 531
    print("Retail parent level transition agrees")
    return 0


if __name__ == "__main__":
    sys.exit(main())
