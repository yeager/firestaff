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


def signed_long(value):
    return (value + 0x80000000) % 0x100000000 - 0x80000000


def depth_bucket(command, near):
    depths = [int(command[f"depth{i}"]) for i in range(4)]
    mode, flags = int(command["mode"]), int(command["flags"]) & 0x3000
    choice = (1 if mode == 1 else 2 if mode == 0x1001 else 3) if mode else (
        1 if flags == 0 else 2 if flags == 0x1000 else 3)
    selected = min(depths) if choice == 1 else max(depths) if choice == 2 else signed_long(sum(depths)) >> 2
    delta = (selected - near) & 0xffffffff if selected > near else 0
    return min(delta >> int(command["shift"]), int(command["buckets"]) - 1)


def compare_order(commands, trace, alternate_near=None):
    """Compare only uniquely matched ordered corners, retaining native order."""
    by_corners = {}
    for entry in trace:
        corners = tuple((signed_word(int(entry[f"word{i}"], 0)),
                         signed_word(int(entry[f"word{i+1}"], 0))) for i in (6, 8, 10, 12))
        by_corners.setdefault(corners, []).append(int(entry["index"]))
    matched = []
    ambiguous = unmatched = 0
    for ordinal, command in sorted(commands.items()):
        if command["flat"] != "0":
            unmatched += 1
            continue
        corners = tuple((signed_word(int(command[f"corner{i}"]) >> 16),
                         signed_word(int(command[f"corner{i}"]))) for i in range(4))
        candidates = by_corners.get(corners, [])
        if len(candidates) == 1:
            matched.append({"ordinal": ordinal, "ymir_index": candidates[0],
                            "node": int(command["node"]), "face": int(command["face"]),
                            "bucket": int(command["bucket"]) if "bucket" in command else None,
                            "pass": int(command["pass"]) if "pass" in command else None})
        elif candidates:
            ambiguous += 1
        else:
            unmatched += 1
    inversions = [{"earlier_native": a, "later_native": b}
                  for i, a in enumerate(matched) for b in matched[i + 1:]
                  if a["ymir_index"] > b["ymir_index"]]
    result = {"matched": len(matched), "ambiguous": ambiguous, "unmatched": unmatched,
              "inversion_count": len(inversions), "inversions": inversions}
    if alternate_near is not None:
        # Verify the exported native buckets before evaluating the alternate.
        if any(depth_bucket(c, int(c["near"])) != int(c["bucket"]) for c in commands.values()):
            raise ValueError("exported depth inputs do not reproduce native buckets")
        lookup = {m["ordinal"]: m for m in matched}
        ordered = sorted((c for c in commands.values() if int(c["ordinal"]) in lookup),
                         key=lambda c: ((-1 if int(c["descending"]) else 1) *
                                        depth_bucket(c, alternate_near),
                                        int(c["pass"]), int(c["submission"])))
        indices = [lookup[int(c["ordinal"])]["ymir_index"] for c in ordered]
        original_pairs = {(v["earlier_native"]["ymir_index"], v["later_native"]["ymir_index"])
                          for v in inversions}
        alternate_pairs = {(a, b) for i, a in enumerate(indices) for b in indices[i+1:] if a > b}
        result["alternate_near"] = alternate_near
        result["alternate_inversion_count"] = len(alternate_pairs)
        result["resolved_pairs"] = sorted(original_pairs - alternate_pairs)
        result["introduced_pairs"] = sorted(alternate_pairs - original_pairs)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("row", type=Path, help="Native scanline CSV from the cold-game test")
    parser.add_argument("trace", type=Path, help="Ymir VDP1 command trace")
    parser.add_argument("--frame", required=True, type=int)
    parser.add_argument("--x", action="append", type=int, default=[])
    parser.add_argument("--compare-order", action="store_true")
    depth = parser.add_mutually_exclusive_group()
    depth.add_argument("--alternate-near", type=int, help="Evaluate a depth value as a diagnostic")
    depth.add_argument("--ymir-wram", type=Path, help="Read the alternate depth from a matching Ymir high WRAM dump")
    args = parser.parse_args()
    native = {int(r["x"]): r for r in read_csv(args.row)}
    commands = {int(r["ordinal"]): r for r in read_csv(Path(str(args.row) + ".commands"))}
    trace = [r for r in read_csv(args.trace) if int(r["frame"]) == args.frame
             and int(r["word0"], 0) & 15 == 2]
    if not args.x and not args.compare_order:
        parser.error("select scanline positions or --compare-order")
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
    alternate_near = args.alternate_near
    if args.ymir_wram:
        ram = args.ymir_wram.read_bytes()
        if len(ram) != 0x100000:
            parser.error("expected a 1 MiB high WRAM dump")
        alternate_near = int.from_bytes(ram[0x96880:0x96884], "big", signed=True)
    if args.compare_order:
        result = {"pixels": result, "order": compare_order(commands, trace, alternate_near)}
    print(json.dumps(result, indent=2))


if __name__ == "__main__":
    main()
