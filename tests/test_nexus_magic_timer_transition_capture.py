"""Verify the bounded timer cast transition using two retail captures."""
import csv
import hashlib
import os
from pathlib import Path
import subprocess
import sys

from test_nexus_magic_levelup_capture import WIZARD_HASHES


def main():
    root = os.environ.get("FIRESTAFF_NEXUS_MAGIC_SUBMIT_EVIDENCE")
    if not root or len(sys.argv) != 2:
        return 77
    root = Path(root)
    hashes = {
        "RHIFIX.BIN": "472cfeb21b9023dde9d4857c6faad90b4794ee2a3195b2e100f4aedd007235e3",
        "timer-effect/DM.BIN": "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124",
        "timer-effect/0602c8f8.csv": "caa6e4fe2afaa320d778a9d976d09b239ded38de7c87ea303544b898bbf98af0",
        "timer-effect/timer-writes.csv": "be23b6c2c99893e2328a25ee59d76b619dbb35b50462d2b35fd13000b0a8e6f2",
    }
    hashes.update({"spell-wizard-levelup/" + name: digest
                   for name, digest in WIZARD_HASHES.items()})
    for name, digest in hashes.items():
        path = root / name
        if not path.is_file():
            return 77
        assert hashlib.sha256(path.read_bytes()).hexdigest() == digest, name

    def first(name):
        with (root / name).open(newline="") as stream:
            return next(csv.DictReader(stream))

    old = int(first("timer-effect/0602c8f8.csv")["r0"], 0)
    new = int(first("timer-effect/timer-writes.csv")["value"], 0)
    evidence = root / "spell-wizard-levelup"
    with (evidence / "rng.csv").open(newline="") as stream:
        first_state = next(int(r["value"], 0) for r in csv.DictReader(stream)
                           if "0x603a094" in r["caller_stack_targets"])
    seed = ((first_state - 11) * pow(0xbb40e62d, -1, 1 << 32)) & 0xffffffff
    common = [sys.argv[1], str(root / "RHIFIX.BIN"), "dae38080"]
    row = str(evidence / "initial-row.bin")
    timer_result = subprocess.check_output(
        common + ["--timer-transition", row, "0", str(root / "timer-effect/DM.BIN"),
                  str(old), "1", "43", "0", str(seed), "0xc56"], text=True).split()
    award_result = subprocess.check_output(
        common + ["--spell-award", row, "0", "43", "1", str(seed), "0xc56"],
        text=True).split()
    assert int(timer_result[0]) == new
    assert timer_result[1] == award_result[0]
    assert timer_result[2:4] == ["4", "5"]
    assert timer_result[4] == award_result[1]
    assert bytes.fromhex(timer_result[4])[0x3d:0x43] == b"\x00" + b"\x80" * 5
    print("Retail timer, cleanup and wizard award writes agree")
    return 0


if __name__ == "__main__":
    sys.exit(main())
