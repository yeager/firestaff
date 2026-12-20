#!/usr/bin/env python3
"""Verify the SH-2 depth-shift calculation against a pinned Ymir trace."""

import argparse
import csv
import hashlib
import os
from pathlib import Path
import struct


HASHES = {
    "sh2-memory-write-trace.csv": "a7eebba889bbce930802d8f613df7edf3857d17c49824c6c5d08af2bfef4f079",
    "sh2-memory-write-trace-bundle.txt": "f694948603e8492e8c48969f6478b29b901c0ec35f83611a083274af6dea364f",
    "wram-hi.bin": "2316d9c121c7339edd569efeb60638786fbfb62eb808102ce0ed25db2ed0b981",
}


def signed_word(value):
    return (value + 0x80000000) % 0x100000000 - 0x80000000


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", nargs="?", type=Path,
                        default=os.environ.get("FIRESTAFF_NEXUS_DEPTH_SHIFT_EVIDENCE"))
    directory = parser.parse_args().directory
    if not directory:
        print("SKIP: depth-shift capture directory unavailable")
        return 77
    directory = Path(directory)
    for name, digest in HASHES.items():
        if hashlib.sha256((directory / name).read_bytes()).hexdigest() != digest:
            raise SystemExit(f"Capture identity mismatch: {name}")
    ram = (directory / "wram-hi.bin").read_bytes()
    if len(ram) != 0x100000:
        raise SystemExit("Unexpected high WRAM size")
    base = struct.unpack_from(">i", ram, 0x970d8)[0]
    with (directory / "sh2-memory-write-trace.csv").open(newline="") as stream:
        rows = list(csv.DictReader(stream))
    for frame in range(25, 30):
        writes = {}
        for row in rows:
            if row["vdp1_frame"] != str(frame):
                continue
            pc = int(row["instruction_pc"], 0)
            if pc in (0x60899b6, 0x60899ba, 0x60899e8):
                if row["sh2"] != "master" or row["width"] != "4" or pc in writes:
                    raise SystemExit(f"Unexpected write in frame {frame}")
                writes[pc] = (int(row["address"], 0), int(row["value"], 0))
        expected_addresses = (0x60970c8, 0x60970cc, 0x60970dc)
        pcs = (0x60899b6, 0x60899ba, 0x60899e8)
        if any(pc not in writes or writes[pc][0] != address
               for pc, address in zip(pcs, expected_addresses)):
            raise SystemExit(f"Missing depth writes in frame {frame}")
        low, high, observed = (writes[pc][1] for pc in pcs)
        low, high = signed_word(low), signed_word(high)
        if low > high:
            raise SystemExit(f"Invalid bounds in frame {frame}")
        span = ((high - low) << 1) & 0xffffffff
        count = 0
        while not span & 0x80000000 and count < 32:
            span = (span << 1) & 0xffffffff
            count += 1
        calculated = max(0, base + 17 - count)
        if calculated != observed:
            raise SystemExit(f"Shift mismatch in frame {frame}: {calculated} != {observed}")
    print("PASS: five captured SH-2 depth shifts match")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
