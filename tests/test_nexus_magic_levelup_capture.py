"""Verify the parent level transition against an instrumented retail run."""
import csv
import hashlib
import os
from pathlib import Path
import subprocess
import sys

PRIEST_HASHES = {
    "rng-write-trace.csv": "de088669ffb60d04872f93342e6d858454cde7d76ac21d4a6b6770dffb8164fd",
    "rng-write-trace-bundle.txt": "647f45f389a5a3bb0495674f13681b69e96e6413dd7b790b8870d2cabb15c543",
    "initial-row.bin": "ff2664a9fce4d4b7cdacaa8c64e5839e4e04a1754b30e1ee8457c299899d4d1e",
    "sh2-memory-write-trace.csv": "434496c54bd03c7ffd519a064a7d9c970aaa2b53a002a214eb781144229d3fe0",
    "sh2-memory-write-trace-bundle.txt": "0de1e28acdb40cd50b8b470262c7ed4dc42eeba2d1b3e842c64f7153546426d6",
}
WIZARD_HASHES = {
    "initial-row.bin": "e56abdad1546709b8b5b1c56b4aaf3db50666e5ef87926414861963fa6207c9f",
    "row.csv": "5423eb14a6a66683fd493302d7d6bcd48a10b3a77c0e693c0f5238011ad1c11b",
    "row-bundle.txt": "cbbda4f0b5a53b25f75082bb1e3b9b4e990e26d57f94a1abdaef676a98349617",
    "rng.csv": "5cc81382c296e7a3a95a8c1e8339bc1a726d03f34e0c3ef988b5f5c52497f939",
    "rng-bundle.txt": "445aa7dc93a652bb3681a4273bca5bd42650760f081a893aa8148e16fd4bcc47",
}


def main():
    root = os.environ.get("FIRESTAFF_NEXUS_MAGIC_SUBMIT_EVIDENCE")
    if not root or len(sys.argv) not in (2, 3):
        return 77
    root = Path(root)
    wizard = len(sys.argv) == 3 and sys.argv[2] == "wizard"
    evidence = root / ("spell-wizard-levelup" if wizard else "spell-levelup")
    hashes = WIZARD_HASHES if wizard else PRIEST_HASHES
    if not (root / "RHIFIX.BIN").is_file() or any(
        not (evidence / name).is_file() for name in hashes
    ):
        return 77
    assert hashlib.sha256((root / "RHIFIX.BIN").read_bytes()).hexdigest() == (
        "472cfeb21b9023dde9d4857c6faad90b4794ee2a3195b2e100f4aedd007235e3"
    )
    for name, digest in hashes.items():
        path = evidence / name
        assert hashlib.sha256(path.read_bytes()).hexdigest() == digest, name
    bundle = (evidence / ("row-bundle.txt" if wizard else "sh2-memory-write-trace-bundle.txt")).read_text()
    assert "bundle_complete=1" in bundle and "master_dropped=0" in bundle
    with (evidence / ("row.csv" if wizard else "sh2-memory-write-trace.csv")).open(newline="") as stream:
        trace = list(csv.DictReader(stream))
        writes = {
            int(r["instruction_pc"], 0): (int(r["address"], 0), int(r["value"], 0))
            for r in trace
            if int(r["caller_target"], 0) == 0x603a094
        }
    clears = {int(r["address"], 0): int(r["value"], 0) for r in trace
              if int(r["instruction_pc"], 0) == 0x6041fbc}
    finished = bytes.fromhex(subprocess.check_output(
        [sys.argv[1], str(root / "RHIFIX.BIN"), "dae38080", "--finish-row",
         str(evidence / "initial-row.bin"), "0"], text=True).strip())
    assert finished[0] == 0
    assert finished[1:] == bytes(clears[0x607fbde + i] for i in range(5))
    if wizard:
        assert any(int(r["instruction_pc"], 0) == 0x602ca94 and
                   int(r["address"], 0) == 0x607fbdd and int(r["value"], 0) == 0
                   for r in trace)
    assert writes[0x603a10e] == ((0x607fc94, 586) if wizard else (0x607fc8c, 32))
    assert writes[0x603a134] == ((0x607fc90, 10) if wizard else (0x607fc88, 4))
    assert writes[0x603a14c] == ((0x607fc2c, 4085) if wizard else (0x607fc24, 531))
    result, selected, parent, previous, current = subprocess.check_output(
        [sys.argv[1], str(root / "RHIFIX.BIN"), "dae38080" if wizard else "dae0e980", "--award-levels",
         str(evidence / "initial-row.bin"), "0", "43" if wizard else "16", "1"], text=True
    ).split()
    assert result == "1" and (previous, current) == (("4", "5") if wizard else ("1", "2"))
    selected, parent = bytes.fromhex(selected), bytes.fromhex(parent)
    assert int.from_bytes(selected[:2], "big") == (10 if wizard else 4)
    assert int.from_bytes(selected[4:], "big") == (586 if wizard else 32)
    assert int.from_bytes(parent[4:], "big") == (4085 if wizard else 531)
    with (evidence / ("rng.csv" if wizard else "rng-write-trace.csv")).open(newline="") as stream:
        states = [int(r["value"], 0) for r in csv.DictReader(stream)
                  if "0x603a094" in r["caller_stack_targets"]]
    assert len(states) == (9 if wizard else 8)
    mask = (1 << 32) - 1
    seed = ((states[0] - 11) * pow(0xbb40e62d, -1, 1 << 32)) & mask
    state = seed
    for expected in states:
        state = (state * 0xbb40e62d + 11) & mask
        assert state == expected
    output = subprocess.check_output(
        [sys.argv[1], str(root / "RHIFIX.BIN"), "dae38080" if wizard else "dae0e980",
         "--wizard-level" if wizard else "--priest-level",
         str(evidence / "initial-row.bin"), "0", "43" if wizard else "16",
         "1", str(seed), "0xc56"],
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
    combined = subprocess.check_output(
        [sys.argv[1], str(root / "RHIFIX.BIN"), "dae38080" if wizard else "dae0e980",
         "--spell-award", str(evidence / "initial-row.bin"), "0",
         "43" if wizard else "16", "1", str(seed), "0xc56"], text=True
    ).split()
    combined_row = bytes.fromhex(combined[1])
    assert int(combined[0]) == states[-1]
    assert combined_row[:0x70] == row[:0x70]
    for pc, offset, width in (
        (0x603a10e, 0xf4 if wizard else 0xec, 4),
        (0x603a134, 0xf0 if wizard else 0xe8, 2),
        (0x603a14c, 0x8c if wizard else 0x84, 4),
    ):
        address, value = writes[pc]
        assert address == 0x607fba0 + offset
        assert int.from_bytes(combined_row[offset:offset + width], "big") == value
    print("Retail parent level transition and casting writes agree")
    return 0


if __name__ == "__main__":
    sys.exit(main())
