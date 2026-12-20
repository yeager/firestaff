"""Verify the class-2 effect amount against the retail Ymir result."""
import csv
import hashlib
import os
from pathlib import Path
import subprocess
import sys

HASHES = {
    "skill-final.csv": "f6d5b6b2eb49b3c943b39f6d3c84fb44ff8def68b814f1f9246b5435c9d6af1c",
    "result-final.csv": "186742ac4782b50d6c18d4f63557af94cbd0bbb97119d06d4316058a92ad3b06",
}


def main():
    root = os.environ.get("FIRESTAFF_NEXUS_MAGIC_SUBMIT_EVIDENCE")
    if not root or len(sys.argv) != 2:
        return 77
    root = Path(root)
    if not (root / "RHIFIX.BIN").is_file():
        return 77
    evidence = root / "spell-class2"
    for name, digest in HASHES.items():
        path = evidence / name
        if not path.is_file():
            return 77
        assert hashlib.sha256(path.read_bytes()).hexdigest() == digest, name

    def row(name):
        with (evidence / name).open(newline="") as stream:
            entry, = csv.DictReader(stream)
            return entry

    skill, result = row("skill-final.csv"), row("result-final.csv")
    assert int(skill["instruction_pc"], 0) == 0x602c642
    assert int(result["instruction_pc"], 0) == 0x602c84c
    assert int(skill["r13"], 0) == 0x60c7934 + 12 * 28
    assert skill["r13"] == result["r13"]
    level, amount = int(skill["r0"], 0), int(result["r0"], 0)

    def probe(actions, level):
        return subprocess.check_output(
            [sys.argv[1], str(root / "RHIFIX.BIN"), actions, "--effect2", str(level)],
            text=True).strip()

    assert level == 3 and amount == 48
    assert probe("dae58080", level) == f"1 {amount}"
    assert probe("dae58080", 0) == "1 21"
    assert probe("dae58080", 100) == "1 255"
    assert probe("dae38080", level) == "0 999"
    print("Retail class-2 effect amount and clamp agree")
    return 0


if __name__ == "__main__":
    sys.exit(main())
