#!/usr/bin/env python3
"""Compare a pointer-bound Nexus projection with recorded projected-table writes."""
import argparse
import csv
import json
from pathlib import Path

from analyze_nexus_ymir_face_to_command import be16, be32
from analyze_nexus_ymir_matrix_projection import native_projector, project, signed32
from analyze_nexus_ymir_projected_writes import projected_writes, read_receipt
from analyze_nexus_ymir_projection_sources import analyze as analyze_sources

STORE_PCS = (0x6088C94, 0x6088CA8, 0x6088CBC, 0x6088CDE, 0x6088CF2, 0x6088D06,
             0x6088D28, 0x6088D3C, 0x6088D50, 0x6088D7A, 0x6088D8E, 0x6088DAA)
STORE_OFFSETS = (0, 16, 32, 4, 20, 36, 8, 24, 40, 12, 28, 44)


def matrix_candidates(dump, address, frame):
    receipt = dict(line.split("=", 1) for line in
                   (dump / "sh2-memory-write-trace-bundle.txt").read_text().splitlines() if "=" in line)
    if (receipt.get("bundle_complete") != "1" or receipt.get("trace_file_complete") != "1"
            or receipt.get("master_dropped") != "0" or receipt.get("slave_dropped") != "0"
            or int(receipt["address_begin"], 16) > address
            or int(receipt["address_end_exclusive"], 16) < address + 48):
        raise ValueError("Incomplete matrix trace")
    matrices, pending, rows = [], {}, 0
    with (dump / "sh2-memory-write-trace.csv").open() as stream:
        for row in csv.DictReader(stream):
            rows += 1
            if (int(row["vdp1_frame"]) != frame or int(row["caller_target"], 16) != 0x6088C72
                    or not address <= int(row["address"], 16) < address + 48):
                continue
            cpu = row["sh2"]
            if cpu not in ("master", "slave") or row["width"] != "4":
                raise ValueError("Unexpected matrix store")
            words = pending.setdefault(cpu, {})
            step = len(words)
            if (step >= 12 or int(row["instruction_pc"], 16) != STORE_PCS[step]
                    or int(row["address"], 16) != address + STORE_OFFSETS[step]):
                raise ValueError("Unexpected matrix store order")
            words[STORE_OFFSETS[step]] = signed32(int(row["value"], 16))
            if len(words) == 12:
                matrices.append((cpu, [words[4 * i] for i in range(12)]))
                del pending[cpu]
    if pending or rows != int(receipt["trace_rows"]) or not matrices:
        raise ValueError("Incomplete matrix stores")
    return matrices


def analyze(projection_dump, table_dump, retail, repo, level, entry, frame, matrix, table, projector=project):
    source = analyze_sources(projection_dump, retail, repo, level, entry, frame)
    reads = sum(r["vertices"] for r in source["matrix_reads"] if int(r["matrix"], 16) == matrix)
    if not reads:
        raise ValueError("Matrix was not observed with the source vertices")
    raw = (retail / source["file"]).read_bytes()
    base = be16(raw, 0x1C) * 2048
    header = base + be32(raw, base + 4 + 4 * entry)
    offset = base + be32(raw, header + 8)
    vertices = [[int.from_bytes(raw[offset + 12 * i + j:offset + 12 * i + j + 4],
                                "big", signed=True) for j in (0, 4, 8)]
                for i in range(source["vertex_count"])]
    receipt = read_receipt(table_dump / "sh2-memory-write-trace-bundle.txt")
    with (table_dump / "sh2-memory-write-trace.csv").open() as stream:
        written = projected_writes(csv.DictReader(stream), receipt, frame)
    candidates = []
    for index, (cpu, words) in enumerate(matrix_candidates(projection_dump, matrix, frame)):
        exact = 0
        for i, vertex in enumerate(vertices):
            xy = projector(vertex, words)
            if xy is None or any(not -32768 <= n <= 32767 for n in xy):
                continue
            packed = ((xy[0] & 65535) << 16) | (xy[1] & 65535)
            exact += bool(written.get((table + 4 * i, packed)))
        candidates.append({"index": index, "writer": cpu, "exact_vertices": exact})
    return {"frame": frame, "file": source["file"], "entry": entry, "matrix": hex(matrix),
            "table": hex(table), "source_vertices": source["vertex_count"],
            "observed_vertex_reads": source["unique_vertices_read"], "matrix_vertex_reads": reads,
            "candidates": candidates,
            "limits": "Projection reads and matrix stores share a run, while table writes come "
                      "from a separate run. Store order relative to each read is not established."}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("projection-dump", "table-dump", "retail"):
        parser.add_argument("--" + name, type=Path, required=True)
    parser.add_argument("--repo", type=Path, default=Path(__file__).resolve().parents[1])
    for name in ("level", "entry", "frame"):
        parser.add_argument("--" + name, type=int, required=True)
    for name in ("matrix", "table"):
        parser.add_argument("--" + name, type=lambda s: int(s, 0), required=True)
    parser.add_argument("--native-library", type=Path)
    parser.add_argument("--require-all", action="store_true")
    args = parser.parse_args()
    projector = native_projector(args.native_library) if args.native_library else project
    result = analyze(args.projection_dump, args.table_dump, args.retail, args.repo, args.level,
                     args.entry, args.frame, args.matrix, args.table, projector)
    print(json.dumps(result, indent=2))
    if args.require_all and not any(c["exact_vertices"] == result["source_vertices"]
                                    for c in result["candidates"]):
        raise SystemExit(1)


if __name__ == "__main__":
    main()
