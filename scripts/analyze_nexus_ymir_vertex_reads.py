#!/usr/bin/env python3
"""Join observed SH-2 projected-table reads to Nexus face/staging records."""
import argparse
import csv
import json
from collections import Counter
from pathlib import Path


def join_reads(reads, faces, frame):
    """Only join pointers occurring once in both captures for the selected frame."""
    read_groups, face_groups = {}, {}
    for row in reads:
        if int(row["vdp1_frame"]) != frame:
            continue
        if row["pc"].lower() != "0x608f0c2" or row["registers_available"] != "1":
            raise ValueError("unexpected instruction or unavailable registers")
        if row["origin"] != "cpu" or row["width"] != "4":
            raise ValueError("expected a CPU long read")
        key = row["sh2"], int(row["r9"], 16)
        read_groups.setdefault(key, []).append(row)
    for row in faces:
        key = row["cpu"], int(row["face_wram_address"], 16)
        face_groups.setdefault(key, []).append(row)
    counts, records = Counter(), []
    for key, group in sorted(face_groups.items()):
        candidates = read_groups.get(key, [])
        if len(group) != 1 or len(candidates) != 1:
            counts["ambiguous_or_missing"] += len(group)
            continue
        face, read = group[0], candidates[0]
        indices = [int(v, 16) for v in face["vertex_indices"].split()]
        xy = [int(v) for v in face["staged_xy_signed"].split()]
        if len(indices) != 4 or len(xy) != 8:
            raise ValueError("invalid face or staging record")
        table, offset, address = (int(read[k], 16) for k in ("r3", "r0", "address"))
        if offset != indices[0] * 4 or address != (table + offset) & 0x7ffffff:
            raise ValueError("projected-table read does not match face index")
        if int(read["r7"], 16) != key[1] + 2:
            raise ValueError("face cursor does not follow the first index")
        counts["joined"] += 1
        if face["source_dgn"]:
            counts["retail_bound"] += 1
        records.append({"cpu": key[0], "face_address": hex(key[1]),
                        "table_address": hex(table), "read_address": hex(address),
                        "vertex_index": indices[0], "staged_first_xy": xy[:2],
                        "source_dgn": face["source_dgn"],
                        "source_entry": face["source_entry"]})
    return dict(counts), records


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--reads", type=Path, required=True)
    parser.add_argument("--faces", type=Path, required=True)
    parser.add_argument("--frame", type=int, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    with args.reads.open(newline="") as reads, args.faces.open(newline="") as faces:
        counts, records = join_reads(csv.DictReader(reads), csv.DictReader(faces), args.frame)
    report = {"frame": args.frame, "counts": counts, "records": records,
              "limits": "Separate deterministic captures joined by CPU and unique face pointer. "
                        "The read address is observed. Its value at read time is not captured, "
                        "so the staged coordinate is a candidate correspondence."}
    args.output.write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps(counts, sort_keys=True))


if __name__ == "__main__":
    main()
