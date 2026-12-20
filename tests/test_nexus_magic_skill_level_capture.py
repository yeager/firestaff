"""Compare the retail skill-row lookup with the captured SH-2 result."""
import csv
import hashlib
import os
from pathlib import Path
import subprocess
import sys


def main():
    root = os.environ.get("FIRESTAFF_NEXUS_MAGIC_SUBMIT_EVIDENCE")
    if not root or len(sys.argv) != 2:
        return 77
    root = Path(root)
    paths = [root / "RHIFIX.BIN", root / "skill-gate/wram-hi.bin",
             root / "skill-gate/skill.csv"]
    hashes = [
        "472cfeb21b9023dde9d4857c6faad90b4794ee2a3195b2e100f4aedd007235e3",
        "bf83dbbc253791a5f9c8cf14f974d27699d762e4911acf086067845910ca0adc",
        "3a83e4e25b2bde198fc7233da98b662a4cb4315b932cba5f2efbb946315be944",
    ]
    for path, digest in zip(paths, hashes):
        if not path.is_file():
            return 77
        assert hashlib.sha256(path.read_bytes()).hexdigest() == digest
    with paths[2].open(newline="") as stream:
        trace = list(csv.DictReader(stream))[0]
    offset = int(trace["r14"], 0) - 0x06000000
    ram = paths[1].read_bytes()
    rhifix = paths[0].read_bytes()
    row = ram[offset:offset + 0x116]
    fixed = ram[0x800c1]
    assert fixed == 0
    def be16(pos):
        return int.from_bytes(row[pos:pos + 2], "big")
    def entry(index):
        pos = 0x70 + index * 8
        return be16(pos) + int.from_bytes(row[pos + 4:pos + 8], "big", signed=True)
    def signed_long(value):
        value &= 0xffffffff
        return value if value < 0x80000000 else value - 0x100000000
    def expected(index):
        xp = signed_long(entry(index))
        if index >= 4:
            total = signed_long(xp + entry((index - 4) >> 2))
            xp = abs(total) // 2 * (-1 if total < 0 else 1)
        level = 1
        while xp >= 500:
            level += 1
            xp //= 2
        equipment = be16(0x110)
        bonus = ((index == 2 and equipment == 0xa5) or
                 (index == 3 and equipment == 0xa2) or
                 (index == 13 and (equipment == 0xa2 or be16(0x114) == 0x33)) or
                 (index == 14 and equipment == 0xa4) or
                 (index == 15 and equipment == 0xa3))
        return level + int(bonus)
    parents = set()
    for index in range(25):
        header = rhifix[0xe7c + index * 28:0xe88 + index * 28]
        skill = header[5]
        assert skill < 20
        parents.add(skill if skill < 4 else (skill - 4) >> 2)
        actions = (bytes([0xda]) + header[1:4]).hex()
        result = subprocess.check_output(
            [sys.argv[1], str(paths[0]), actions, "--skill-row", str(paths[1]),
             hex(offset)], text=True).strip()
        assert int(result) == expected(header[5]), index
        if index == 0:
            assert header[5] == 15 and int(result) == int(trace["r0"], 0)
    # Every retail spell uses the priest or wizard parent. Other skill
    # level-up handlers remain necessary for non-spell gameplay.
    assert parents == {2, 3}
    print("Retail skill lookup agrees with the captured result and all spell rows")
    return 0


if __name__ == "__main__":
    sys.exit(main())
