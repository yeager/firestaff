#!/usr/bin/env python3
"""Compare a native 320x224 VDP1 word surface with a Ymir framebuffer bank."""
import argparse
import collections
import csv
from pathlib import Path
import struct

WIDTH, HEIGHT, STRIDE = 320, 224, 512
BANK_BYTES = 0x40000


def compare(native, capture, bank, owners=None):
    if len(native) != WIDTH * HEIGHT * 2 or len(capture) != 2 * BANK_BYTES or bank not in (0, 1):
        raise ValueError("Expected a 320x224 word surface and a two-bank Ymir framebuffer")
    if owners is not None and len(owners) != len(native):
        raise ValueError("Owner surface must have the same size as the native surface")
    by_owner = collections.Counter()
    counts = collections.Counter()
    rows = []
    for y in range(HEIGHT):
        row = collections.Counter()
        for x in range(WIDTH):
            a = struct.unpack_from(">H", native, (y * WIDTH + x) * 2)[0]
            b = struct.unpack_from(">H", capture, bank * BANK_BYTES + (y * STRIDE + x) * 2)[0]
            kind = ("equal_nonzero" if a == b and a else "equal_zero" if a == b else
                    "native_only" if not b else "capture_only" if not a else "different_nonzero")
            row[kind] += 1
            if owners is not None and kind == "different_nonzero":
                owner = struct.unpack_from(">H", owners, (y * WIDTH + x) * 2)[0]
                by_owner[owner] += 1
        counts.update(row)
        rows.append(row)
    return counts, rows, by_owner


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("native", type=Path)
    parser.add_argument("capture", type=Path)
    parser.add_argument("--bank", type=int, choices=(0, 1), default=0)
    parser.add_argument("--rows", action="store_true", help="print rows containing differences")
    parser.add_argument("--owners", type=Path, help="native last-writer word surface")
    parser.add_argument("--queue", type=Path, help="native queue CSV for owner attribution")
    parser.add_argument("--first-command", type=int, default=7)
    args = parser.parse_args()
    if args.queue and not args.owners:
        parser.error("--queue requires --owners")
    counts, rows, by_owner = compare(args.native.read_bytes(), args.capture.read_bytes(), args.bank,
                                     args.owners.read_bytes() if args.owners else None)
    print(" ".join(f"{key}={counts[key]}" for key in
                   ("equal_nonzero", "equal_zero", "native_only", "capture_only", "different_nonzero")))
    if args.owners:
        queue = {}
        if args.queue:
            with args.queue.open(newline="") as file:
                queue = {int(row["order"]) + args.first_command: row for row in csv.DictReader(file)}
        for owner, count in by_owner.most_common():
            row = queue.get(owner)
            detail = f" node={row['node']} face={row['face']}" if row else ""
            print(f"owner={owner} different_nonzero={count}{detail}")
    if args.rows:
        for y, row in enumerate(rows):
            if row["native_only"] or row["capture_only"] or row["different_nonzero"]:
                print(f"y={y} native_only={row['native_only']} capture_only={row['capture_only']} "
                      f"different_nonzero={row['different_nonzero']}")


if __name__ == "__main__":
    main()
