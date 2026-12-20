"""Compare the spell skill callback value with two retail Ymir traces."""
import csv
import hashlib
import os
from pathlib import Path
import subprocess
import sys

HASHES = {
    "score-rng.csv": "25c0d37f107f71783090e2eaea7da03640531fa8f474e30ef432e6c6362d72fb",
    "score-registers.csv": "8d402dc90c6607dcf30982f40be6a31bed8a24240ec5a6de24b26bffbf0c7dc8",
    "score-write.csv": "3ea86ccade5351021397f6f7f0a088c9c79ef82da3d19aad74dd7cbd17ca4641",
    "other-rng.csv": "03999f58e6f3c2008a338b6c6528da89f7661c2e3745ec77812836c1d92701f2",
    "other-write.csv": "720b985962ff89a501d94175a86b101fca00096466a60345282affa91aa25627",
}


def main():
    root = os.environ.get("FIRESTAFF_NEXUS_MAGIC_SUBMIT_EVIDENCE")
    if not root or len(sys.argv) != 2:
        return 77
    root = Path(root)
    evidence = root / "spell-skill-value"
    if not (root / "RHIFIX.BIN").is_file():
        return 77
    for name, digest in HASHES.items():
        path = evidence / name
        if not path.is_file():
            return 77
        assert hashlib.sha256(path.read_bytes()).hexdigest() == digest, name

    def rows(name, pc):
        with (evidence / name).open(newline="") as stream:
            return [r for r in csv.DictReader(stream)
                    if int(r["instruction_pc"], 0) == pc]

    def probe(actions, *args):
        return subprocess.check_output(
            [sys.argv[1], str(root / "RHIFIX.BIN"), actions, *args],
            text=True).strip().split()

    for actions, rng_file, write_file, index in [
        ("dae38080", "score-rng.csv", "score-write.csv", 5),
        ("dae5e680", "other-rng.csv", "other-write.csv", 21),
    ]:
        rng, = rows(rng_file, 0x602c61c)
        write, = rows(write_file, 0x602c634)
        found, record_index, header = probe(actions)
        assert found == "1" and int(record_index) == index
        requirement = bytes.fromhex(header)[4]
        power = bytes.fromhex(actions)[0] - 0xda + 1
        combined = power + requirement
        partial = int(rng["r0"], 0)
        assert int(rng["r8"], 0) == power
        assert int(rng["r10"], 0) == combined
        assert partial // 16 == combined
        random_low = partial & 7
        expected = int(write["value"], 0)
        assert expected == (partial + (power - 1) * requirement * 8 + combined ** 2) & 0xffff
        assert probe(actions, "--skill-value", str(random_low)) == ["1", str(expected)]
        assert probe(actions, "--skill-value", str(random_low + 128)) == ["1", str(expected)]
    after, = rows("score-registers.csv", 0x602c636)
    assert int(after["r0"], 0) == 43
    print("Retail spell skill callback values agree")
    return 0


if __name__ == "__main__":
    sys.exit(main())
