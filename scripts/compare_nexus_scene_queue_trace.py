#!/usr/bin/env python3
"""Compare source queue texture coordinates with a Ymir command trace."""
import argparse
import collections
import csv
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("queue")
    parser.add_argument("trace")
    parser.add_argument("--frame", type=int, required=True)
    parser.add_argument("--vdp1-vram", type=Path,
                        help="compare the eight Gouraud table bytes at each address")
    parser.add_argument("--require-matches", type=int, default=0)
    parser.add_argument("--require-ordered", type=int, default=0)
    parser.add_argument("--require-shading", type=int, default=0)
    parser.add_argument("--require-packet", type=int, default=0,
                        help="require matching geometry, shading and VDP1 packet fields")
    parser.add_argument("--require-bucket-order", action="store_true",
                        help="require unique matches and no inversions across depth buckets")
    parser.add_argument("--ignore-clipped-capture", action="store_true",
                        help="exclude captured commands with four clip sentinel corners")
    parser.add_argument("--require-clipped-capture", type=int,
                        help="require this many excluded captured commands")
    parser.add_argument("--details", action="store_true",
                        help="report unmatched commands with source ownership")
    args = parser.parse_args()
    vram = args.vdp1_vram.read_bytes() if args.vdp1_vram else None
    if vram is not None and len(vram) != 0x80000:
        parser.error("VDP1 VRAM must contain 0x80000 bytes")

    def shade(address):
        if vram is None:
            return address
        offset = address * 8
        if offset < 0 or offset + 8 > len(vram):
            parser.error("Gouraud table address exceeds VDP1 VRAM")
        return vram[offset:offset + 8]
    with open(args.queue, newline="") as f:
        rows = list(csv.DictReader(f))
    source_order = [
        (int(row["source"]), int(row["size"]),
         *(int(row[f"{axis}{i}"]) for i in range(4) for axis in ("x", "y")))
        for row in rows]
    source_shading = collections.Counter(
        (*key, shade(int(row["gouraud"]))) for key, row in zip(source_order, rows)
        if "gouraud" in row)
    source_packets = collections.Counter(
        (*key, int(row["control"]) & 0x0fff, int(row["pmod"]),
         int(row["colour"]), shade(int(row["gouraud"])))
        for key, row in zip(source_order, rows)
        if all(field in row for field in ("control", "pmod", "colour", "gouraud")))
    captured_order = []
    clipped = 0
    captured_indices = []
    captured_shading = collections.Counter()
    captured_packets = collections.Counter()
    with open(args.trace, newline="") as f:
        for row in csv.DictReader(f):
            if int(row["frame"]) != args.frame or int(row["word0"], 0) & 15 != 2:
                continue
            key = (int(row["word4"], 0), int(row["word5"], 0),
                   *(int(row[f"word{i}"], 0) for i in range(6, 14)))
            if args.ignore_clipped_capture and key[2:] == (0xffff, 0xff80) * 4:
                clipped += 1
                continue
            captured_order.append(key)
            captured_indices.append(int(row["index"], 0))
            captured_shading[(*key, shade(int(row["word14"], 0)))] += 1
            captured_packets[(*key, int(row["word0"], 0) & 0x0fff,
                              int(row["word2"], 0), int(row["word3"], 0),
                              shade(int(row["word14"], 0)))] += 1
    source, captured = map(collections.Counter, (source_order, captured_order))
    matches = sum((source & captured).values())
    # Longest common subsequence also accounts for duplicate commands.
    lengths = [0] * (len(captured_order) + 1)
    for command in source_order:
        previous = lengths[:]
        for j, actual in enumerate(captured_order, 1):
            lengths[j] = previous[j - 1] + 1 if command == actual else max(previous[j], lengths[j - 1])
    shading = sum((source_shading & captured_shading).values())
    packets = sum((source_packets & captured_packets).values())
    # Only unique geometry keys establish a command's position unambiguously.
    positions = {key: i for i, key in enumerate(captured_order) if captured[key] == 1}
    ranked = [(int(row["bucket"]), positions[key])
              for key, row in zip(source_order, rows)
              if source[key] == 1 and key in positions]
    cross = within = 0
    for i, (bucket, position) in enumerate(ranked):
        for other_bucket, other_position in ranked[i + 1:]:
            if position > other_position:
                if bucket == other_bucket:
                    within += 1
                else:
                    cross += 1
    if args.require_bucket_order or args.details:
        print(f"Unique ordered pairs: {len(ranked)}, cross-bucket inversions: {cross}, "
              f"within-bucket inversions: {within}")
    print(f"Source: {sum(source.values())}, captured: {sum(captured.values())}, "
          f"exact texture and corner matches: {matches}, ordered matches: {lengths[-1]}, "
          f"Gouraud matches: {shading}, full packet matches: {packets}")
    if args.ignore_clipped_capture:
        print(f"Excluded clipped capture commands: {clipped}")
    if args.details:
        remaining = captured.copy()
        for key, row in zip(source_order, rows):
            if remaining[key]:
                remaining[key] -= 1
            else:
                print(f"Source only: order={row['order']} node={row['node']} "
                      f"face={row['face']} texture={key[:2]} corners={key[2:]}")
        remaining = source.copy()
        for key, index in zip(captured_order, captured_indices):
            if remaining[key]:
                remaining[key] -= 1
            else:
                print(f"Capture only: command={index} texture={key[:2]} corners={key[2:]}")
                related = [(candidate, row) for candidate, row in zip(source_order, rows)
                           if candidate[:2] == key[:2]]
                def distance(item):
                    candidate, _ = item
                    deltas = [abs(((a - b + 32768) & 65535) - 32768)
                              for a, b in zip(candidate[2:], key[2:])]
                    return sum(d != 0 for d in deltas), sum(deltas)
                if related:
                    candidate, row = min(related, key=distance)
                    print(f"  Nearest source: node={row['node']} face={row['face']} "
                          f"corners={candidate[2:]} distance={distance((candidate, row))}")
    bucket_order_ok = (len(ranked) == len(source_order) == len(captured_order) and
                       cross == 0 and all(a[0] <= b[0] for a, b in zip(ranked, ranked[1:])))
    return 0 if (matches >= args.require_matches and lengths[-1] >= args.require_ordered
                 and shading >= args.require_shading
                 and packets >= args.require_packet
                 and (args.require_clipped_capture is None or
                      (args.ignore_clipped_capture and clipped == args.require_clipped_capture))
                 and (not args.require_bucket_order or bucket_order_ok)) else 1


if __name__ == "__main__":
    raise SystemExit(main())
