"""Compare initial skill award writes with the retail Ymir capture."""
import csv
import hashlib
import os
from pathlib import Path
import subprocess
import sys

HASHES = {
    "skill-gate/wram-hi.bin": "bf83dbbc253791a5f9c8cf14f974d27699d762e4911acf086067845910ca0adc",
    "skill-success/wram-hi.bin": "48a69cc5a22cd0562343f6db804244b43a663556de9b936d1730f07a82c6d040",
    "skill-success/skill.csv": "3c44d4a05982230c7f5d5fe97885354aed21c44b256c0d88cda715d8b0aed77c",
    "spell-award-base/fail-award.csv": "8c9e621cc5c0d7c1a878c1fdc2de9dfdc8b1b66e6c0be657de1772d46f0a4ff3",
    "spell-award-base/award.csv": "c1591f5b49c377d8eade9877256a62d32840c47fbdcf9cdc63fd361dc3476cba",
    "spell-skill-value/score-registers.csv": "8d402dc90c6607dcf30982f40be6a31bed8a24240ec5a6de24b26bffbf0c7dc8",
}


def main():
    root = os.environ.get("FIRESTAFF_NEXUS_MAGIC_SUBMIT_EVIDENCE")
    if not root or len(sys.argv) != 2:
        return 77
    root = Path(root)
    if not (root / "RHIFIX.BIN").is_file():
        return 77
    for name, digest in HASHES.items():
        path = root / name
        if not path.is_file():
            return 77
        assert hashlib.sha256(path.read_bytes()).hexdigest() == digest, name

    def rows(name):
        with (root / name).open(newline="") as stream:
            return list(csv.DictReader(stream))

    skill, = rows("skill-success/skill.csv")
    score, = rows("spell-skill-value/score-registers.csv")
    base = int(skill["r14"], 0) - 0x06000000
    assert base == 0x7fba0
    before = (root / "skill-gate/wram-hi.bin").read_bytes()
    after = (root / "skill-success/wram-hi.bin").read_bytes()
    multiplier = before[0x64570]
    value = int(score["r0"], 0)
    assert multiplier == 1 and value == 43
    writes = {int(r["address"], 0): int(r["value"], 0)
              for r in rows("spell-award-base/award.csv")}
    assert writes == {0x607fc94: 586, 0x607fc90: 10, 0x607fc2c: 2086}
    assert int.from_bytes(before[0x7fc94:0x7fc98], "big") == 500
    assert int.from_bytes(before[0x7fc2c:0x7fc30], "big") == 2000

    def probe(actions, source, score):
        return subprocess.check_output(
            [sys.argv[1], str(root / "RHIFIX.BIN"), actions, "--award-base",
             str(root / source / "wram-hi.bin"), hex(base), str(score), str(multiplier)],
            text=True).strip().split()

    def levels(actions, source, score, parent_index):
        fields = subprocess.check_output(
            [sys.argv[1], str(root / "RHIFIX.BIN"), actions, "--award-levels",
             str(root / source / "wram-hi.bin"), hex(base), str(score), str(multiplier)],
            text=True).split()
        assert fields[0] == "1"
        assert fields[:3] == probe(actions, source, score)
        row = (root / source / "wram-hi.bin").read_bytes()
        offset = base + 0x70 + parent_index * 8
        entry = row[offset:offset + 8]
        def level(entry):
            xp = int.from_bytes(entry[4:8], "big", signed=True) + int.from_bytes(entry[:2], "big")
            result = 1
            while xp >= 500:
                result += 1
                xp //= 2
            return result
        assert list(map(int, fields[3:])) == [level(entry), level(bytes.fromhex(fields[2]))]

    levels("dae38080", "skill-gate", value, 3)
    levels("dae0e980", "skill-success", 16, 2)
    result, selected, parent = probe("dae38080", "skill-gate", value)
    assert result == "1"
    assert bytes.fromhex(selected) == after[base + 0xf0:base + 0xf8]
    assert bytes.fromhex(parent) == after[base + 0x88:base + 0x90]
    state, combined = subprocess.check_output(
        [sys.argv[1], str(root / "RHIFIX.BIN"), "dae38080", "--spell-award",
         str(root / "skill-gate/wram-hi.bin"), hex(base), str(value),
         str(multiplier), "0", "0xc56"], text=True
    ).split()
    combined = bytes.fromhex(combined)
    assert int(state) == 0
    assert combined[:0x70] == before[base:base + 0x70]
    assert combined[0xf0:0xf8] == bytes.fromhex(selected)
    assert combined[0x88:0x90] == bytes.fromhex(parent)
    result, selected, parent = probe("dae38080", "skill-gate", 0)
    assert result == "1"
    assert bytes.fromhex(selected) == before[base + 0xf0:base + 0xf8]
    assert bytes.fromhex(parent) == before[base + 0x88:base + 0x90]
    failed, = rows("spell-award-base/fail-award.csv")
    assert int(failed["r5"], 0) == 15
    failed_value = int(failed["r14"], 0)
    assert failed_value == 16
    result, selected, parent = probe("dae0e980", "skill-success", failed_value)
    assert result == "1"
    assert bytes.fromhex(selected) == before[base + 0xe8:base + 0xf0]
    assert bytes.fromhex(parent) == before[base + 0x80:base + 0x88]
    print("Retail initial skill award writes agree")
    return 0


if __name__ == "__main__":
    sys.exit(main())
