#!/usr/bin/env python3
"""Compare same-capture Nexus vertex projections with recorded SH-2 table stores."""
import argparse
import csv
import json
import struct
from collections import defaultdict
from pathlib import Path

from analyze_nexus_ymir_bound_projection import STORE_OFFSETS, STORE_PCS
from analyze_nexus_ymir_matrix_projection import native_projector, project, signed32
from analyze_nexus_ymir_scene_nodes import signature, retail_index

WRAM_BASE = 0x06000000
MATRIX_SLOTS = range(0x06097114, 0x060971D4, 48)
VERTEX_PC = 0x0608ED2C
TABLE_HIGH_PC = 0x0608EDD2
TABLE_LOW_PC = 0x0608EE3E


def receipt(path):
    return dict(line.split("=", 1) for line in path.read_text().splitlines() if "=" in line)


def checked_receipt(dump, kind, frame):
    data = receipt(dump / f"sh2-memory-{kind}-trace-bundle.txt")
    if (data.get("bundle_complete") != "1" or data.get("trace_file_complete") != "1"
            or data.get("master_dropped") != "0" or data.get("slave_dropped") != "0"):
        raise ValueError(f"Incomplete {kind} trace")
    if kind == "read":
        if (data.get("register_snapshot_file_complete") != "1"
                or int(data.get("instruction_pc", "0"), 16) != VERTEX_PC):
            raise ValueError("Unexpected vertex read trace")
    begin = int(data.get(f"sh2_ram_{kind}_frame_begin", "-1"))
    end = int(data.get(f"sh2_ram_{kind}_frame_end_exclusive", "-1"))
    if not begin <= frame < end:
        raise ValueError(f"Frame outside {kind} trace")
    return data


def source_streams(ram, index, addresses):
    """Match runtime mesh headers using retail vertex and face signatures."""
    streams = defaultdict(list)
    if not addresses:
        return streams
    low, high = min(addresses), max(addresses)
    for offset in range(0, len(ram) - 24 + 1, 4):
        nv, nf = struct.unpack_from(">HH", ram, offset + 4)
        if not nv or not nf or nv > 4096 or nf > 4096:
            continue
        vertex, face = struct.unpack_from(">I", ram, offset + 8)[0], struct.unpack_from(">I", ram, offset + 16)[0]
        if vertex > high or vertex + nv * 12 <= low or (vertex - low) % 4:
            continue
        v, f = vertex - WRAM_BASE, face - WRAM_BASE
        if v < 0 or f < 0 or v + nv * 12 > len(ram) or f + nf * 12 > len(ram):
            continue
        matches = index.get(signature(ram[v:v + nv * 12], ram[f:f + nf * 12]), [])
        if len(matches) == 1:
            streams[vertex].append((nv, matches[0][0], matches[0][1]))
    return {start: list(set(items)) for start, items in streams.items()}


def matrix_writes(rows, frame):
    slots, pending = defaultdict(list), {}
    offsets = dict(zip(STORE_PCS, STORE_OFFSETS))
    for row in rows:
        if row["vdp1_frame"] != str(frame) or row["origin"] != "cpu":
            continue
        pc = int(row["instruction_pc"], 16)
        if pc not in offsets or int(row["caller_target"], 16) != 0x06088C72:
            continue
        address = int(row["address"], 16)
        base = address - offsets[pc]
        if base not in MATRIX_SLOTS:
            continue
        key = row["sh2"], base
        if row["width"] != "4":
            raise ValueError("Unexpected matrix store width")
        if pc == STORE_PCS[0]:
            if key in pending:
                raise ValueError("Interrupted matrix store")
            pending[key] = []
        if key not in pending or pc != STORE_PCS[len(pending[key])]:
            raise ValueError("Unexpected matrix store order")
        pending[key].append(signed32(int(row["value"], 16)))
        if len(pending[key]) == len(STORE_PCS):
            words = [0] * 12
            for offset, value in zip(STORE_OFFSETS, pending.pop(key)):
                words[offset // 4] = value
            if words not in slots[base]:
                slots[base].append(words)
    if pending:
        raise ValueError("Incomplete matrix store")
    return slots


def table_writes(rows, frame):
    values, pending = defaultdict(set), {}
    for row in rows:
        if row["vdp1_frame"] != str(frame) or row["origin"] != "cpu":
            continue
        pc = int(row["instruction_pc"], 16)
        if pc not in (TABLE_HIGH_PC, TABLE_LOW_PC):
            continue
        cpu, address, value = row["sh2"], int(row["address"], 16), int(row["value"], 16)
        if row["width"] != "2" or not 0 <= value <= 65535:
            raise ValueError("Unexpected projected table store")
        if pc == TABLE_HIGH_PC:
            if cpu in pending:
                raise ValueError("Interrupted projected table store")
            pending[cpu] = address, value
        else:
            if cpu not in pending or pending[cpu][0] + 2 != address:
                raise ValueError("Unpaired projected table store")
            base, high = pending.pop(cpu)
            values[cpu, base].add((high << 16) | value)
    if pending:
        raise ValueError("Incomplete projected table store")
    return values


def analyze(dump, retail, repo, frame, projector=project):
    read_receipt = checked_receipt(dump, "read", frame)
    write_receipt = checked_receipt(dump, "write", frame)
    ram = (dump / "wram-hi.bin").read_bytes()
    with (dump / "sh2-memory-read-register-snapshots.csv").open(newline="") as stream:
        reads = list(csv.DictReader(stream))
    if len(reads) != int(read_receipt["register_snapshot_rows"]):
        raise ValueError("Read snapshot row count differs from receipt")
    reads = [r for r in reads if r["vdp1_frame"] == str(frame)]
    if not reads:
        raise ValueError("No vertex reads in the requested frame")
    read_begin = int(read_receipt["address_begin"], 16)
    read_end = int(read_receipt["address_end_exclusive"], 16)
    write_begin = int(write_receipt["address_begin"], 16)
    write_end = int(write_receipt["address_end_exclusive"], 16)
    if write_begin > MATRIX_SLOTS[0] or write_end < MATRIX_SLOTS[-1] + 48:
        raise ValueError("Write trace does not cover the matrix slots")
    streams = source_streams(ram, retail_index(retail, repo),
                             [int(r["address"], 16) for r in reads])
    groups = defaultdict(set)
    unmatched = 0
    for row in reads:
        ptr = int(row["address"], 16)
        if not read_begin <= ptr < read_end:
            raise ValueError("Vertex read outside receipt range")
        if (row["origin"] != "cpu" or row["width"] != "4" or row["registers_available"] != "1"
                or int(row["pc"], 16) != VERTEX_PC or int(row["r1"], 16) != ptr
                or int(row["r5"], 16) != ptr):
            raise ValueError("Unexpected vertex read")
        matches = [(start, nv, name, entry) for start, records in streams.items()
                   for nv, name, entry in records
                   if start <= ptr < start + nv * 12 and (ptr - start) % 12 == 0]
        if len(matches) != 1:
            unmatched += 1
            continue
        start, nv, name, entry = matches[0]
        i = (ptr - start) // 12
        matrix = int(row["r4"], 16) - 32
        if matrix not in MATRIX_SLOTS:
            raise ValueError("Unexpected matrix pointer")
        table = int(row["r7"], 16) - 4 * i
        if not write_begin <= table + 4 * i <= write_end - 4:
            raise ValueError("Projected vertex outside write trace range")
        groups[row["sh2"], start, nv, name, entry, matrix, table].add(i)

    with (dump / "sh2-memory-write-trace.csv").open(newline="") as stream:
        rows = list(csv.DictReader(stream))
    if len(rows) != int(write_receipt["trace_rows"]):
        raise ValueError("Write row count differs from receipt")
    matrices = matrix_writes(rows, frame)
    tables = table_writes(rows, frame)
    results = []
    for (cpu, start, nv, name, entry, matrix, table), indices in sorted(groups.items()):
        vertices = {i: struct.unpack_from(">3i", ram, start - WRAM_BASE + i * 12) for i in indices}
        scores = []
        for words in matrices.get(matrix, []):
            score = 0
            for i, vertex in vertices.items():
                xy = projector(vertex, words)
                if xy is None or any(not -32768 <= n <= 32767 for n in xy):
                    continue
                packed = ((xy[0] & 65535) << 16) | (xy[1] & 65535)
                score += packed in tables.get((cpu, table + 4 * i), ())
            scores.append(score)
        best = max(scores, default=0)
        results.append({"cpu": cpu, "file": name, "entry": entry, "source": hex(start),
                        "source_vertices": nv, "matrix": hex(matrix), "table": hex(table),
                        "observed_vertices": len(indices), "matrix_candidates": len(scores),
                        "best_exact_vertices": best, "best_candidate_count": scores.count(best)})
    return {"frame": frame, "read_rows": len(reads), "unmatched_read_rows": unmatched,
            "groups": results,
            "limits": "Source geometry is from capture-end WRAM. Store values are compared by "
                      "CPU and address within the frame. Reused matrix and table slots can make "
                      "multiple candidates match. Temporal ownership and draw order remain unproven."}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dump", type=Path)
    parser.add_argument("retail", type=Path)
    parser.add_argument("--repo", type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument("--frame", type=int, required=True)
    parser.add_argument("--native-library", type=Path)
    args = parser.parse_args()
    projector = native_projector(args.native_library) if args.native_library else project
    print(json.dumps(analyze(args.dump, args.retail, args.repo, args.frame, projector), indent=2))


if __name__ == "__main__":
    main()
