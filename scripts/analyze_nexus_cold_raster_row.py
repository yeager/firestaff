#!/usr/bin/env python3
"""Join native cold-game scanline owners to Ymir command corner candidates."""

import argparse
import csv
import json
from pathlib import Path


def signed_word(value):
    return (value + 0x8000) % 0x10000 - 0x8000


def read_csv(path):
    with path.open(newline="") as stream:
        return list(csv.DictReader(stream))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("row", type=Path, help="Native scanline CSV from the cold-game test")
    parser.add_argument("trace", type=Path, help="Ymir VDP1 command trace")
    parser.add_argument("--frame", required=True, type=int)
    parser.add_argument("--x", required=True, action="append", type=int)
    args = parser.parse_args()
    native = {int(r["x"]): r for r in read_csv(args.row)}
    commands = {int(r["ordinal"]): r for r in read_csv(Path(str(args.row) + ".commands"))}
    trace = [r for r in read_csv(args.trace) if int(r["frame"]) == args.frame
             and int(r["word0"], 0) & 15 == 2]
    if not trace or any(x not in native for x in args.x):
        parser.error("requested frame or scanline positions are unavailable")
    result = []
    for x in args.x:
        pixel = native[x]
        owner = int(pixel["owner"])
        command = commands.get(owner)
        matches = []
        if command and command["flat"] == "0":
            corners = [int(command[f"corner{i}"]) for i in range(4)]
            xy = [(signed_word(c >> 16), signed_word(c)) for c in corners]
            for entry in trace:
                other = [(signed_word(int(entry[f"word{i}"], 0)),
                          signed_word(int(entry[f"word{i+1}"], 0))) for i in (6, 8, 10, 12)]
                if xy == other:
                    matches.append(int(entry["index"]))
        result.append({"x": x, "y": int(pixel["y"]), "word": int(pixel["word"]),
                       "owner": owner, "native_node": int(command["node"]) if command else None,
                       "native_face": int(command["face"]) if command else None,
                       "ymir_ordered_corner_candidates": matches})
    print(json.dumps(result, indent=2))


if __name__ == "__main__":
    main()
