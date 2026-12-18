#!/usr/bin/env python3
"""Join the retained Ymir cell-bound reads to the Japanese retail DGN."""

import argparse
import csv
import hashlib
from pathlib import Path

HASHES = {
    "sh2-memory-read-register-snapshots.csv": "2b1635991560cc5af524de7414f8d46d865967ed3509ebe81a765b7341fcf3f6",
    "sh2-memory-read-trace-bundle.txt": "8de13e2f19a5058f7ee5b97bf0a2ee8669574c98ede76ea50c54e79f08e38344",
    "sh2-memory-read-trace.csv": "978c003c78303d47ab3089f0b67e49b994e970391fc8c491af79d9615883494f",
    "wram-hi.bin": "3ee642a910e59cee979fa3c039ae5f8352fd9db9a45e165f15cf4ec321859100",
}
LEVEL_HASH = "b359a89ffa344439b6d0d15de223f3211caa7725b13dfdb4461b579c48f06723"


def checked(path, expected):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != expected:
        raise ValueError(f"Unexpected SHA-256: {path}")
    return data


def signed32(value):
    value = int(value, 16)
    return value if value < 2**31 else value - 2**32


def verify(directory, level):
    files = {name: checked(directory / name, digest) for name, digest in HASHES.items()}
    dgn = checked(level, LEVEL_HASH)
    block = int.from_bytes(dgn[12:14], "big") * 2048
    table_offset = block + int.from_bytes(dgn[block + 0x18:block + 0x1c], "big")
    table_end = block + int.from_bytes(dgn[block + 0x24:block + 0x28], "big")
    table = dgn[table_offset:table_end]
    ram = files["wram-hi.bin"]
    ram_offset = 0xd1a90
    if len(table) != 52 or ram[ram_offset:ram_offset + len(table)] != table:
        raise ValueError("Structure1C table does not match captured WRAM")
    rows = list(csv.DictReader(files["sh2-memory-read-register-snapshots.csv"].decode().splitlines()))
    if len(rows) != 2380:
        raise ValueError("Unexpected read count")
    refs = set()
    for i in range(0, len(rows), 4):
        group = rows[i:i + 4]
        if [int(r["instruction_pc"], 16) for r in group] != [0x601b224, 0x601b228, 0x601b22c, 0x601b230]:
            raise ValueError(f"Unexpected instruction sequence at row {i}")
        offset = int(group[0]["address"], 16) - 0x60d1a90
        if offset < 4 or offset % 4 or offset + 4 > len(table):
            raise ValueError(f"Invalid table address at row {i}")
        if [int(r["address"], 16) for r in group] != list(range(0x60d1a90 + offset, 0x60d1a94 + offset)):
            raise ValueError(f"Nonconsecutive reads at row {i}")
        refs.add(offset // 4)
        expected = [int.from_bytes(table[offset + j:offset + j + 1], "big", signed=True) for j in range(3)]
        actual = [signed32(group[1]["r2"]), signed32(group[2]["r0"]), signed32(group[3]["r0"])]
        if actual != expected:
            raise ValueError(f"Register mismatch at row {i}")
    if refs != {3, 5}:
        raise ValueError("Unexpected observed references")
    print(f"Verified {len(rows) // 4} reads of records {sorted(refs)} against retail LEV01")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path)
    parser.add_argument("level", type=Path)
    args = parser.parse_args()
    try:
        verify(args.capture, args.level)
    except (OSError, ValueError, KeyError) as error:
        parser.exit(1, f"Verification failed: {error}\n")
