#!/usr/bin/env python3
"""Check the signed comparisons observed at SH-2 06017724 in a Ymir trace."""
import csv
import sys


def signed_word(value):
    value = int(value, 0) & 0xffff
    return value - 0x10000 if value & 0x8000 else value


def main():
    if len(sys.argv) != 2:
        raise SystemExit("usage: verify_nexus_saturn_point_bounds.py register-snapshots.csv")
    calls = []
    with open(sys.argv[1], newline="", encoding="utf-8") as source:
        for row in csv.DictReader(source):
            pc = int(row["instruction_pc"], 0)
            if pc == 0x06017724:
                calls.append({})
            if not calls:
                raise SystemExit("trace starts outside the comparison")
            calls[-1][pc] = row
    if not calls:
        raise SystemExit("no comparisons")
    for call in calls:
        required = (0x6017724, 0x6017726, 0x601772c, 0x6017732,
                    0x6017736, 0x601773c, 0x6017740, 0x6017820)
        if tuple(call) != required:
            raise SystemExit("unexpected path through the captured comparison")
        x = signed_word(call[0x6017726]["r6"])
        x1 = signed_word(call[0x601772c]["r3"])
        x2 = signed_word(call[0x6017732]["r0"])
        z = signed_word(call[0x6017736]["r0"])
        z1 = signed_word(call[0x601773c]["r0"])
        # The upper Z word is consumed without a subsequent register read
        # before return. The caller's observed return confirms acceptance.
        if not (x1 <= x <= x2 and z >= z1 and int(call[0x6017820]["r0"], 0) == 1):
            raise SystemExit("comparison disagrees with the observed return")
    print(f"Verified {len(calls)} accepted SH-2 point comparisons")


if __name__ == "__main__":
    main()
