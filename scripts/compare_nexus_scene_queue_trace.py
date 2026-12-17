#!/usr/bin/env python3
"""Compare source queue texture coordinates with a Ymir command trace."""
import argparse
import collections
import csv


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("queue")
    parser.add_argument("trace")
    parser.add_argument("--frame", type=int, required=True)
    parser.add_argument("--require-matches", type=int, default=0)
    args = parser.parse_args()
    with open(args.queue, newline="") as f:
        source = collections.Counter(
            (int(row["source"]), int(row["size"]),
             *(int(row[f"{axis}{i}"]) for i in range(4) for axis in ("x", "y")))
            for row in csv.DictReader(f))
    captured = collections.Counter()
    with open(args.trace, newline="") as f:
        for row in csv.DictReader(f):
            if int(row["frame"]) != args.frame or int(row["word0"], 0) & 15 != 2:
                continue
            captured[(int(row["word4"], 0), int(row["word5"], 0),
                      *(int(row[f"word{i}"], 0) for i in range(6, 14)))] += 1
    matches = sum((source & captured).values())
    print(f"Source: {sum(source.values())}, captured: {sum(captured.values())}, "
          f"exact texture and corner matches: {matches}")
    return 0 if matches >= args.require_matches else 1


if __name__ == "__main__":
    raise SystemExit(main())
