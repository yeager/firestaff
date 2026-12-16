#!/usr/bin/env python3
"""Identify the retail vertex stream and matrix pointer used by SH-2 projection."""
import argparse
import csv
import hashlib
import json
from collections import Counter
from pathlib import Path

from analyze_nexus_ymir_face_to_command import be16, be32, load_hashes


def analyze(dump, retail, repo, level, entry, frame):
    if not 0 <= level < 16:
        raise ValueError("Invalid level")
    name = f"LEV{level:02d}.DGN"
    raw = (retail / name).read_bytes()
    if hashlib.sha256(raw).hexdigest() != load_hashes(repo).get(name):
        raise ValueError("Retail hash mismatch")
    base, size = be16(raw, 0x1C) * 2048, be16(raw, 0x1E) * 2048
    if not base or base + size > len(raw) or not 0 <= entry < be32(raw, base):
        raise ValueError("Invalid Structure3 directory or entry")
    header = be32(raw, base + 4 + 4 * entry)
    if header + 40 > size:
        raise ValueError("Invalid entry header")
    h = base + header
    count, offset = be16(raw, h + 4), be32(raw, h + 8)
    if not count or offset + count * 12 > size:
        raise ValueError("Invalid vertex span")
    vertices = raw[base + offset:base + offset + count * 12]
    ram = (dump / "wram-hi.bin").read_bytes()
    start = ram.find(vertices)
    if start < 0 or ram.find(vertices, start + 1) >= 0:
        raise ValueError("Runtime vertex stream is missing or ambiguous")
    address = 0x06000000 + start
    receipt = dict(line.split("=", 1) for line in
                   (dump / "sh2-memory-read-trace-bundle.txt").read_text().splitlines() if "=" in line)
    if (receipt.get("bundle_complete") != "1" or receipt.get("trace_file_complete") != "1"
            or receipt.get("register_snapshot_file_complete") != "1"
            or receipt.get("master_dropped") != "0" or receipt.get("slave_dropped") != "0"
            or int(receipt.get("instruction_pc", "0"), 16) != 0x608ED2C):
        raise ValueError("Incomplete or unexpected projection trace")
    matrices, indices, rows = Counter(), set(), 0
    with (dump / "sh2-memory-read-register-snapshots.csv").open() as stream:
        for row in csv.DictReader(stream):
            rows += 1
            if int(row["vdp1_frame"]) != frame:
                continue
            ptr = int(row["address"], 16)
            if not address <= ptr < address + count * 12:
                continue
            if (row["origin"] != "cpu" or row["width"] != "4"
                    or row["registers_available"] != "1" or int(row["pc"], 16) != 0x608ED2C
                    or int(row["r1"], 16) != ptr or int(row["r5"], 16) != ptr
                    or (ptr - address) % 12):
                raise ValueError("Unexpected vertex read")
            matrix = int(row["r4"], 16) - 32
            if matrix not in range(0x6097114, 0x60971D4, 48):
                raise ValueError("Unexpected matrix pointer")
            matrices[(row["sh2"], matrix)] += 1
            indices.add((ptr - address) // 12)
    if rows != int(receipt["register_snapshot_rows"]) or not indices:
        raise ValueError("Incomplete trace or no matching vertices")
    return {"frame": frame, "file": name, "entry": entry, "vertex_address": hex(address),
            "vertex_count": count, "unique_vertices_read": len(indices),
            "matrix_reads": [{"cpu": cpu, "matrix": hex(matrix), "vertices": n}
                             for (cpu, matrix), n in sorted(matrices.items())],
            "limits": "Vertex identity uses capture-end WRAM. The read at 0x0608ed2c "
                      "establishes the source and matrix pointer, not the final projected pixels."}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dump", type=Path)
    parser.add_argument("retail", type=Path)
    parser.add_argument("--repo", type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument("--level", type=int, required=True)
    parser.add_argument("--entry", type=int, required=True)
    parser.add_argument("--frame", type=int, required=True)
    args = parser.parse_args()
    print(json.dumps(analyze(args.dump, args.retail, args.repo, args.level, args.entry, args.frame), indent=2))


if __name__ == "__main__":
    main()
