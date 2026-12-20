"""Verify the class-3 effect-5 timer write against retail Ymir traces."""
import csv
import hashlib
import os
from pathlib import Path
import subprocess
import sys

HASHES = {
    "DM.BIN": "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124",
    "0602c8f0.csv": "69ceb33bd9734a03935f7a4c61eafd08357b3a5f2fa4e33a02121526daeaef36",
    "0602c8f8.csv": "caa6e4fe2afaa320d778a9d976d09b239ded38de7c87ea303544b898bbf98af0",
    "alternate-class.csv": "20a50919eb1aaf87d7f18e894e77f2c574c43f26550766d3c7c842d3b8f9f240",
    "timer-writes.csv": "be23b6c2c99893e2328a25ee59d76b619dbb35b50462d2b35fd13000b0a8e6f2",
}


def main():
    root = os.environ.get("FIRESTAFF_NEXUS_MAGIC_SUBMIT_EVIDENCE")
    if not root or len(sys.argv) != 2:
        return 77
    root = Path(root)
    evidence = root / "timer-effect"
    if not (root / "RHIFIX.BIN").is_file():
        return 77
    for name, digest in HASHES.items():
        path = evidence / name
        if not path.is_file():
            return 77
        assert hashlib.sha256(path.read_bytes()).hexdigest() == digest, name
    def row(name):
        with (evidence / name).open(newline="") as stream:
            rows = list(csv.DictReader(stream))
        assert len(rows) == 1
        return rows[0]
    before = row("0602c8f0.csv")
    amount = row("0602c8f8.csv")
    write = row("timer-writes.csv")
    dispatch = row("alternate-class.csv")
    assert int(dispatch["r13"], 0) == 0x60c7934 + 5 * 28
    assert int(before["address"], 0) == int(write["address"], 0) == 0x60800a4
    assert int(write["instruction_pc"], 0) == 0x602c8fe
    assert int(amount["r4"], 0) == 0x6046aff
    old = int(amount["r0"], 0)
    value = int(write["value"], 0)
    dm = (evidence / "DM.BIN").read_bytes()
    assert old == 0 and dm[0x36aff] == value == 24
    def check(actions, timer):
        return subprocess.check_output(
            [sys.argv[1], str(root / "RHIFIX.BIN"), actions, "--effect5",
             str(evidence / "DM.BIN"), str(timer)], text=True).strip()
    assert check("dae38080", old) == f"1 {value}"
    assert check("dae38080", 65535) == "1 23"
    for power in range(6):
        actions = bytes([0xda + power, 0xe3, 0x80, 0x80]).hex()
        assert check(actions, 100) == f"1 {100 + dm[0x36aff + power]}"
    assert check("dae0e980", 100) == "0 0"
    print("Retail effect-5 timer write and table boundaries agree")
    return 0


if __name__ == "__main__":
    sys.exit(main())
