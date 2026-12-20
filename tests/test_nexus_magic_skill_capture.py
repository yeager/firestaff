"""Verify the retail spell skill check against Ymir's failed cast."""
import csv
import hashlib
import os
from pathlib import Path
import subprocess
import sys

HASHES = {
    "skill.csv": "3a83e4e25b2bde198fc7233da98b662a4cb4315b932cba5f2efbb946315be944",
    "roll.csv": "10bcc611a7864269a58f2cf603d7cb50149d15fb0300257142735825e177a304",
    "wram-hi.bin": "bf83dbbc253791a5f9c8cf14f974d27699d762e4911acf086067845910ca0adc",
}


def main():
    root = os.environ.get("FIRESTAFF_NEXUS_MAGIC_SUBMIT_EVIDENCE")
    if not root or len(sys.argv) != 2:
        return 77
    root = Path(root)
    if not (root / "RHIFIX.BIN").is_file():
        return 77
    for name, digest in HASHES.items():
        path = root / "skill-gate" / name
        if not path.is_file():
            return 77
        assert hashlib.sha256(path.read_bytes()).hexdigest() == digest, name
    def row(name):
        with (root / "skill-gate" / name).open(newline="") as stream:
            rows = list(csv.DictReader(stream))
        assert len(rows) == 1
        return rows[0]
    skill, roll = row("skill.csv"), row("roll.csv")
    assert int(skill["instruction_pc"], 0) == 0x0602c642
    assert int(roll["instruction_pc"], 0) == 0x0602c6a0
    skill_value = int(skill["r0"], 0)
    champion = int(skill["r14"], 0)
    ram = (root / "skill-gate/wram-hi.bin").read_bytes()
    aptitude = ram[champion - 0x06000000 + 0x64]
    random_value = int(roll["r0"], 0)
    assert skill_value == 1 and aptitude == 57 and random_value == 126
    assert int(roll["r4"], 0) == aptitude + 15
    def check(level, apt, rolls):
        return subprocess.check_output(
            [sys.argv[1], str(root / "RHIFIX.BIN"), "dae0e980",
             str(level), str(apt), bytes(rolls).hex()], text=True).strip()
    assert check(skill_value, aptitude, [random_value]) == "1 1"
    assert check(1, 57, []) == "0 0"
    assert check(1, 57, [72]) == "0 1"
    assert check(1, 57, [72, 72]) == "2 2"
    assert check(1, 57, [73]) == "1 1"
    assert check(1, 57, [0x80 | 72, 0x80 | 72]) == "2 2"
    assert check(0, 57, [72]) == "0 1"
    assert check(0, 57, [72, 73]) == "1 2"
    assert check(2, 57, []) == "0 0"
    assert check(2, 57, [72]) == "2 1"
    assert check(3, 57, []) == "2 0"
    assert check(1, 255, [115, 115]) == "2 2"
    assert check(1, 255, [116]) == "1 1"
    print("Retail skill failure and skill-check boundaries agree")
    return 0


if __name__ == "__main__":
    sys.exit(main())
