"""Verify the parent level transition against an instrumented retail run."""
import csv
import hashlib
import os
from pathlib import Path
import subprocess
import sys

HASHES = {
    "rng-write-trace.csv": "de088669ffb60d04872f93342e6d858454cde7d76ac21d4a6b6770dffb8164fd",
    "rng-write-trace-bundle.txt": "647f45f389a5a3bb0495674f13681b69e96e6413dd7b790b8870d2cabb15c543",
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
    with (evidence / "rng-write-trace.csv").open(newline="") as stream:
        states = [int(r["value"], 0) for r in csv.DictReader(stream)
                  if "0x603a094" in r["caller_stack_targets"]]
    assert len(states) == 8
    mask = (1 << 32) - 1
    seed = ((states[0] - 11) * pow(0xbb40e62d, -1, 1 << 32)) & mask
    state = seed
    for expected in states:
        state = (state * 0xbb40e62d + 11) & mask
        assert state == expected
    output = subprocess.check_output(
        [sys.argv[1], str(root / "RHIFIX.BIN"), "dae0e980", "--priest-level",
         str(evidence / "initial-row.bin"), "0", "16", "1", str(seed), "0xc56"],
        text=True).split()
    assert int(output[0]) == states[-1]
    row = bytes.fromhex(output[1])
    for pc, offset, width in (
        (0x603a1c2, 0x66, 1), (0x603a1da, 0x6c, 1),
        (0x603a298, 0x63, 1), (0x603a2ba, 0x14, 4),
        (0x603a2d4, 0x69, 1), (0x603a2f0, 0x04, 4),
        (0x603a314, 0x0c, 4), (0x603a32e, 0x33, 1),
    ):
        address, value = writes[pc]
        assert address == 0x607fba0 + offset
        assert int.from_bytes(row[offset:offset + width], "big") == value, hex(pc)
    assert int.from_bytes(row[0x54:0x58], "big") & 0x100
    print("Retail parent level transition and priest writes agree")
    return 0


if __name__ == "__main__":
    sys.exit(main())
