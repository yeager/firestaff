#!/usr/bin/env python3
"""Compare staged Nexus vertices with observed projected-table writes."""
import argparse
import csv
import json
import hashlib
from collections import Counter, defaultdict
from pathlib import Path

from analyze_nexus_ymir_vertex_reads import join_reads
from analyze_nexus_ymir_face_to_command import be16, be32, face_indices_match_cyclically, load_hashes
from analyze_nexus_ymir_vertex_correspondence import connected_faces, fit_projection


def read_receipt(path):
    fields = {}
    for line in path.read_text().splitlines():
        key, value = line.split("=", 1)
        if key in fields:
            raise ValueError("duplicate receipt field")
        fields[key] = value
    if (fields.get("format") != "ymir-sh2-memory-write-trace-bundle-v1"
            or fields.get("trace_file_complete") != "1"
            or fields.get("bundle_complete") != "1"
            or fields.get("master_dropped") != "0"
            or fields.get("slave_dropped") != "0"):
        raise ValueError("incomplete or unsupported write receipt")
    return fields


def projected_writes(rows, receipt, frame):
    """Pair the two word stores in each CPU's trace order."""
    pending, values, count = {}, defaultdict(set), 0
    begin = int(receipt["address_begin"], 16)
    end = int(receipt["address_end_exclusive"], 16)
    for row in rows:
        count += 1
        cpu = row["sh2"]
        pc, address, value = (int(row[k], 16) for k in ("pc", "address", "value"))
        if cpu not in ("master", "slave") or row["width"] != "2" or not 0 <= value <= 65535:
            raise ValueError("unexpected projected-table write")
        if not begin <= address < end or int(row["vdp1_frame"]) != frame:
            if cpu in pending:
                raise ValueError("interrupted projected coordinate")
            continue
        if pc == 0x608edd2 and address % 4 == 0 and cpu not in pending:
            pending[cpu] = (address, value)
        elif pc == 0x608ee3e and cpu in pending and pending[cpu][0] + 2 == address:
            base, x = pending.pop(cpu)
            values[(base, (x << 16) | value)].add(cpu)
        else:
            raise ValueError("unpaired projected coordinate")
    if pending or count != int(receipt["trace_rows"]):
        raise ValueError("incomplete projected write rows")
    return values


def compare(records, faces, writes):
    by_pointer = defaultdict(list)
    for face in faces:
        by_pointer[(face["cpu"], int(face["face_wram_address"], 16))].append(face)
    counts, results = Counter(), []
    for record in records:
        key = record["cpu"], int(record["face_address"], 16)
        if len(by_pointer[key]) != 1:
            raise ValueError("ambiguous face")
        face = by_pointer[key][0]
        indices = [int(x, 16) for x in face["vertex_indices"].split()]
        xy = [int(x) for x in face["staged_xy_signed"].split()]
        if len(indices) != 4 or len(xy) != 8 or any(not -32768 <= x <= 32767 for x in xy):
            raise ValueError("invalid face coordinates")
        base = int(record["table_address"], 16)
        matches = []
        for index, x, y in zip(indices, xy[::2], xy[1::2]):
            writers = writes.get((base + 4 * index, ((x & 65535) << 16) | (y & 65535)), set())
            matches.append(sorted(writers))
            counts["matching_vertices" if writers else "unmatched_vertices"] += 1
            if record["cpu"] in writers:
                counts["same_cpu_vertices"] += 1
        counts["fully_matching_faces" if all(matches) else "partial_faces"] += 1
        results.append({"cpu": key[0], "face_address": hex(key[1]), "writer_cpus": matches})
    return dict(counts), results



def retail_projections(records, faces, data_dir, repo):
    """Fit hypotheses from directly ordered, write-matched retail vertices."""
    expected, files, groups = load_hashes(repo), {}, defaultdict(list)
    by_pointer = {(f["cpu"], int(f["face_wram_address"], 16)): f for f in faces}
    counts = Counter()
    for record in records:
        face = by_pointer[(record["cpu"], int(record["face_address"], 16))]
        name = face["source_dgn"]
        if not name or not all(record["writer_cpus"]):
            continue
        if name not in {f"LEV{i:02d}.DGN" for i in range(16)}:
            raise ValueError("unexpected retail DGN")
        if name not in files:
            raw = (data_dir / name).read_bytes()
            if hashlib.sha256(raw).hexdigest() != expected.get(name):
                raise ValueError("retail DGN hash mismatch")
            base, size = be16(raw, 0x1c) * 2048, be16(raw, 0x1e) * 2048
            if not base or base + size > len(raw):
                raise ValueError("invalid Structure3 envelope")
            files[name] = raw, base, size
        raw, base, size = files[name]
        entry, ordinal = int(face["source_entry"]), int(face["source_face_ordinal"])
        if not 0 <= entry < be32(raw, base):
            raise ValueError("invalid Structure3 entry")
        header = be32(raw, base + 4 + entry * 4)
        if header + 40 > size:
            raise ValueError("invalid Structure3 header")
        vertex_count, face_count = be16(raw, base + header + 4), be16(raw, base + header + 6)
        vo, fo = be32(raw, base + header + 8), be32(raw, base + header + 16)
        if not 0 <= ordinal < face_count or vo + vertex_count * 12 > size or fo + face_count * 12 > size:
            raise ValueError("invalid Structure3 spans")
        source_face = tuple(be16(raw, base + fo + ordinal * 12 + i * 2) for i in range(4))
        indices = tuple(int(v, 16) for v in face["vertex_indices"].split())
        if not face_indices_match_cyclically(indices, source_face) or any(v >= vertex_count for v in indices):
            raise ValueError("retail face mismatch")
        coords = list(map(int, face["staged_xy_signed"].split()))
        points = list(zip(coords[::2], coords[1::2]))
        vertices = {}
        for v in indices:
            offset = base + vo + v * 12
            vertices[v] = tuple(int.from_bytes(raw[offset+i:offset+i+4], "big", signed=True)
                                for i in (0, 4, 8))
        groups[(record["cpu"], name, entry)].append((indices, set(points), (vertices, points)))
        counts["retail_faces"] += 1
    models = []
    for (cpu, name, entry), faces_in_group in sorted(groups.items()):
        for component in connected_faces(faces_in_group):
            samples = {}
            consistent = True
            for indices, _, (vertices, points) in component:
                for v, point in zip(indices, points):
                    value = vertices[v], point
                    if v in samples and samples[v] != value:
                        consistent = False
                    samples[v] = value
            if not consistent:
                counts["inconsistent_components"] += 1
                continue
            counts["consistent_components"] += 1
            model = fit_projection([samples[v] for v in sorted(samples)])
            if model:
                models.append(dict(cpu=cpu, dgn=name, entry=entry, vertices=len(samples), **model))
    counts["fitted_components"] = len(models)
    return dict(counts), models

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("reads", "faces", "writes", "receipt", "output"):
        parser.add_argument("--" + name, type=Path, required=True)
    parser.add_argument("--frame", type=int, required=True)
    parser.add_argument("--retail-data", type=Path)
    parser.add_argument("--firestaff-repo", type=Path)
    args = parser.parse_args()
    if bool(args.retail_data) != bool(args.firestaff_repo):
        parser.error("retail data and Firestaff repository must be supplied together")
    receipt = read_receipt(args.receipt)
    with args.reads.open(newline="") as reads, args.faces.open(newline="") as faces:
        read_counts, records = join_reads(csv.DictReader(reads), csv.DictReader(faces), args.frame)
    with args.faces.open(newline="") as faces, args.writes.open(newline="") as writes:
        counts, results = compare(records, csv.DictReader(faces),
                                  projected_writes(csv.DictReader(writes), receipt, args.frame))
    report = {"frame": args.frame, "read_counts": read_counts, "write_counts": counts,
              "faces": results, "limits": "Separate runs. Matching writes occur in the same frame; "
              "their order relative to the read is not established."}
    if args.retail_data:
        with args.faces.open(newline="") as faces:
            stats, models = retail_projections(results, csv.DictReader(faces),
                                              args.retail_data, args.firestaff_repo)
        report["retail_projection_hypotheses"] = {"counts": stats, "models": models}
    args.output.write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps({"reads": read_counts, "writes": counts}, sort_keys=True))


if __name__ == "__main__":
    main()
