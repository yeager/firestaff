#!/usr/bin/env python3
"""Find constrained source-vertex / projected-pixel correspondences in a Ymir face join.

The face join must be produced by analyze_nexus_ymir_face_to_command.py. Shared
projected edges are hypotheses for a common instance, not proof of ownership.
"""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
import math
from collections import Counter, defaultdict
from itertools import permutations
from pathlib import Path

from analyze_nexus_ymir_face_to_command import (
    be16, be32, face_indices_match_cyclically, load_hashes,
)


def find_solution(domains, faces, node_limit=10000):
    """Return a solution, None for contradiction, or raise on search exhaustion."""
    nodes = 0

    def search(current):
        nonlocal nodes
        nodes += 1
        if nodes > node_limit:
            raise RuntimeError("vertex correspondence search limit")
        while True:
            changed = False
            for vertices, points in faces:
                options = [p for p in permutations(points)
                           if all(p[i] in current[v] for i, v in enumerate(vertices))]
                if not options:
                    return None
                for i, vertex in enumerate(vertices):
                    reduced = current[vertex] & {p[i] for p in options}
                    if reduced != current[vertex]:
                        current[vertex] = reduced
                        changed = True
            if not changed:
                break
        choices = [v for v in current if len(current[v]) > 1]
        if not choices:
            return {v: next(iter(points)) for v, points in current.items()}
        vertex = min(choices, key=lambda v: (len(current[v]), v))
        for point in sorted(current[vertex]):
            child = {v: set(points) for v, points in current.items()}
            child[vertex] = {point}
            solution = search(child)
            if solution is not None:
                return solution
        return None

    return search({v: set(points) for v, points in domains.items()})


def connected_faces(faces):
    """Group faces sharing at least two source vertices and projected points."""
    adjacency = [set() for _ in faces]
    for i, (vertices, points, _) in enumerate(faces):
        for j, (other_vertices, other_points, _) in enumerate(faces[:i]):
            if len(set(vertices) & set(other_vertices)) >= 2 and len(points & other_points) >= 2:
                adjacency[i].add(j)
                adjacency[j].add(i)
    seen = set()
    for i in range(len(faces)):
        if i in seen:
            continue
        component, pending = set(), [i]
        while pending:
            index = pending.pop()
            if index not in component:
                component.add(index)
                pending.extend(adjacency[index] - component)
        seen.update(component)
        yield [faces[index] for index in sorted(component)]


def fit_projection(samples):
    """Fit a normalized projective hypothesis and measure held-out pixel error.

    Samples are ordered by source vertex index. A singular fit is inconclusive.
    """
    if len(samples) < 20:
        return None
    train = [s for i, s in enumerate(samples) if i % 5 != 0]
    check = [s for i, s in enumerate(samples) if i % 5 == 0]
    center = [sum(x[i] for x, _ in train) / len(train) for i in range(3)]
    scale = [max(abs(x[i] - center[i]) for x, _ in train) for i in range(3)]
    if min(scale) == 0:
        return None

    def normalized(x):
        return [(x[i] - center[i]) / scale[i] for i in range(3)] + [1.0]

    # Normalize output coordinates as well, keeping the normal equations
    # well-conditioned for large screen offsets.
    uv_center = [sum(uv[i] for _, uv in train) / len(train) for i in range(2)]
    uv_scale = [max(abs(uv[i] - uv_center[i]) for _, uv in train) for i in range(2)]
    if min(uv_scale) == 0:
        return None
    normal = [[0.0] * 12 for _ in range(11)]
    for xyz, uv in train:
        x = normalized(xyz)
        u, v = [(uv[i] - uv_center[i]) / uv_scale[i] for i in range(2)]
        for row, target in ((x + [0.0] * 4 + [-u * q for q in x[:3]], u),
                            ([0.0] * 4 + x + [-v * q for q in x[:3]], v)):
            for i in range(11):
                for j in range(11):
                    normal[i][j] += row[i] * row[j]
                normal[i][11] += row[i] * target
    for col in range(11):
        pivot = max(range(col, 11), key=lambda r: abs(normal[r][col]))
        if abs(normal[pivot][col]) < 1e-10:
            return None
        normal[col], normal[pivot] = normal[pivot], normal[col]
        divisor = normal[col][col]
        normal[col] = [value / divisor for value in normal[col]]
        for r in range(11):
            if r != col:
                factor = normal[r][col]
                normal[r] = [a - factor * b for a, b in zip(normal[r], normal[col])]
    coefficients = [row[11] for row in normal]
    model = {"source_center": center, "source_scale": scale,
             "screen_center": uv_center, "screen_scale": uv_scale,
             "normalized_rows": [coefficients[0:4], coefficients[4:8],
                                 coefficients[8:11] + [1.0]]}
    errors = []
    for xyz, uv in check:
        x = normalized(xyz)
        denominator = 1.0 + sum(a * b for a, b in zip(coefficients[8:11], x))
        if abs(denominator) < 1e-10:
            return None
        predicted = [
            sum(a * b for a, b in zip(coefficients[start:start + 4], x)) /
            denominator * uv_scale[i] + uv_center[i]
            for i, start in enumerate((0, 4))
        ]
        errors.append(math.hypot(*(predicted[i] - uv[i] for i in range(2))))
    return {"model": model, "training_vertices": len(train), "held_out_vertices": len(check),
            "held_out_max_pixel_error": max(errors),
            "held_out_rms_pixel_error": math.sqrt(sum(e * e for e in errors) / len(errors))}


def analyze_rows(rows, data_dir, repo):
    expected = load_hashes(repo)
    models, groups = {}, defaultdict(list)
    counts = Counter()
    for row in rows:
        counts["join_rows"] += 1
        name = row["source_dgn"]
        if not name:
            counts["unresolved_face_rows"] += 1
            continue
        if name not in {f"LEV{i:02d}.DGN" for i in range(16)}:
            raise ValueError(f"unexpected DGN name {name!r}")
        if name not in models:
            raw = (data_dir / name).read_bytes()
            if hashlib.sha256(raw).hexdigest() != expected.get(name):
                raise ValueError(f"retail hash mismatch for {name}")
            base, size = be16(raw, 0x1c) * 2048, be16(raw, 0x1e) * 2048
            if not base or base + size > len(raw):
                raise ValueError(f"invalid Structure3 envelope for {name}")
            models[name] = (raw, base, size)
        raw, base, size = models[name]
        entry, ordinal = int(row["source_entry"]), int(row["source_face_ordinal"])
        if not 0 <= entry < be32(raw, base):
            raise ValueError("entry outside Structure3 directory")
        header = be32(raw, base + 4 + entry * 4)
        if header + 40 > size:
            raise ValueError("entry header outside Structure3")
        vertex_count, face_count = be16(raw, base + header + 4), be16(raw, base + header + 6)
        vertex_offset, face_offset = be32(raw, base + header + 8), be32(raw, base + header + 16)
        if (not 0 <= ordinal < face_count or vertex_offset + vertex_count * 12 > size
                or face_offset + face_count * 12 > size):
            raise ValueError("face or vertex span outside Structure3")
        face = tuple(be16(raw, base + face_offset + ordinal * 12 + i * 2) for i in range(4))
        runtime_face = tuple(int(v, 16) for v in row["vertex_indices"].split())
        if not face_indices_match_cyclically(runtime_face, face) or any(v >= vertex_count for v in face):
            raise ValueError("runtime face does not match the retail face")
        coords = list(map(int, row["staged_xy_signed"].split()))
        if len(coords) != 8 or any(not -32768 <= v <= 32767 for v in coords):
            raise ValueError("invalid projected coordinates")
        points = set(zip(coords[::2], coords[1::2]))
        if len(set(face)) != 4 or len(points) != 4:
            counts["degenerate_face_rows"] += 1
            continue
        vertices = {}
        for vertex in face:
            offset = base + vertex_offset + vertex * 12
            vertices[vertex] = tuple(int.from_bytes(raw[offset+i:offset+i+4], "big", signed=True)
                                     for i in (0, 4, 8))
        groups[(row["cpu"], name, entry)].append((face, points, vertices))

    records, projections = [], []
    for (cpu, name, entry), faces in sorted(groups.items()):
        for component in connected_faces(faces):
            counts["components"] += 1
            component_records = []
            constraints = [(face, points) for face, points, _ in component]
            domains, source_vertices = {}, {}
            for face, points, vertices in component:
                source_vertices.update(vertices)
                for vertex in face:
                    domains[vertex] = domains.get(vertex, set(points)) & points
            try:
                solution = find_solution(domains, constraints)
                if solution is None:
                    counts["contradictory_components"] += 1
                    continue
                for vertex in sorted(domains):
                    alternatives = {v: set(points) for v, points in domains.items()}
                    alternatives[vertex].discard(solution[vertex])
                    alternate = find_solution(alternatives, constraints)
                    if alternate is None:
                        counts["unique_under_constraints"] += 1
                        component_records.append({"cpu": cpu, "dgn": name, "entry": entry,
                                        "component": counts["components"], "vertex": vertex,
                                        "source_16_16": source_vertices[vertex],
                                        "projected_xy": solution[vertex]})
                    else:
                        counts["ambiguous_vertices"] += 1
            except RuntimeError:
                counts["search_limited_components"] += 1
            records.extend(component_records)
            samples = [(r["source_16_16"], r["projected_xy"]) for r in component_records]
            projection = fit_projection(samples)
            if projection:
                projections.append({"cpu": cpu, "dgn": name, "entry": entry,
                                    "component": counts["components"], **projection})
    return dict(counts), records, projections


def multiframe_rows(anchor_rows, staging_path, register_path, first_frame, anchor_frame):
    """Join control staging to face pointers, checking the anchor frame exactly.

    This consumes the outputs of the existing verified staging and face joins.
    Face bytes at intermediate frames are not independently captured here.
    """
    by_pointer, anchor_by_stage = {}, {}
    for row in anchor_rows:
        pointer = (row["cpu"], int(row["face_wram_address"], 16))
        identity = tuple(row[k] for k in ("vertex_indices", "source_dgn", "source_entry",
                                          "source_face_ordinal", "mapping_basis"))
        if pointer in by_pointer and by_pointer[pointer] != identity:
            raise ValueError("conflicting face identities for a runtime pointer")
        by_pointer[pointer] = identity
        stage = int(row["staging_wram_address"], 16)
        if stage in anchor_by_stage:
            raise ValueError("duplicate anchor staging address")
        anchor_by_stage[stage] = (pointer, row)
    stages = {}
    with staging_path.open(newline="", encoding="utf-8") as stream:
        for row in csv.DictReader(stream):
            frame = int(row["frame"])
            if row["run"] != "control" or not first_frame <= frame <= anchor_frame:
                continue
            key = (frame, int(row["staging_address"], 16))
            words = [int(x, 16) for x in row["staged_xy"].split()]
            if key in stages or len(words) != 8 or any(not 0 <= x <= 65535 for x in words):
                raise ValueError("duplicate or invalid control staging record")
            stages[key] = " ".join(str(x if x < 32768 else x - 65536) for x in words)
    frames, used = defaultdict(list), set()
    with register_path.open(newline="", encoding="utf-8") as stream:
        for row in csv.DictReader(stream):
            frame = int(row["vdp1_frame"])
            if row["pc"].lower() != "0x608f364" or not first_frame <= frame <= anchor_frame:
                continue
            if row.get("registers_available") != "1":
                raise ValueError("register snapshot is unavailable")
            key = (frame, int(row["r2"], 16))
            pointer = (row["sh2"], int(row["r9"], 16))
            if key in used or key not in stages or pointer not in by_pointer:
                raise ValueError("missing or duplicate staging/face pointer join")
            used.add(key)
            if frame == anchor_frame:
                if key[1] not in anchor_by_stage:
                    raise ValueError("anchor staging address is missing")
                expected_pointer, anchor = anchor_by_stage[key[1]]
                if expected_pointer != pointer or anchor["staged_xy_signed"] != stages[key]:
                    raise ValueError("anchor staging and face join disagree")
            identity = by_pointer[pointer]
            frames[frame].append(dict(zip(
                ("vertex_indices", "source_dgn", "source_entry", "source_face_ordinal", "mapping_basis"),
                identity), cpu=pointer[0], staged_xy_signed=stages[key]))
    if (used != set(stages) or set(frames) != set(range(first_frame, anchor_frame + 1))
            or {stage for frame, stage in used if frame == anchor_frame} != set(anchor_by_stage)):
        raise ValueError("incomplete multiframe control join")
    return frames


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--face-join", type=Path, required=True)
    parser.add_argument("--retail-data", type=Path, required=True)
    parser.add_argument("--firestaff-repo", type=Path, required=True)
    parser.add_argument("--json-out", type=Path, required=True)
    parser.add_argument("--control-staging-join", type=Path)
    parser.add_argument("--register-trace", type=Path)
    parser.add_argument("--first-frame", type=int)
    parser.add_argument("--anchor-frame", type=int)
    args = parser.parse_args()
    with args.face_join.open(newline="", encoding="utf-8") as stream:
        anchor_rows = list(csv.DictReader(stream))
    multi = (args.control_staging_join, args.register_trace, args.first_frame, args.anchor_frame)
    if any(v is not None for v in multi):
        if any(v is None for v in multi) or args.first_frame > args.anchor_frame:
            parser.error("multiframe mode requires both traces and a valid frame range")
        frames = multiframe_rows(anchor_rows, args.control_staging_join, args.register_trace,
                                 args.first_frame, args.anchor_frame)
    else:
        frames = {"anchor": anchor_rows}
    results = {}
    for frame, rows in sorted(frames.items()):
        counts, records, projections = analyze_rows(rows, args.retail_data, args.firestaff_repo)
        results[str(frame)] = {"counts": counts, "vertices": records,
                               "projection_hypotheses": projections}
    report = {"frames": results,
              "limits": "Conditional on the face join and shared-edge instance hypothesis. "
                        "Intermediate face bytes are not independently verified. Unique constraints "
                        "do not prove the camera transform or pixel ownership."}
    args.json_out.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({frame: r["counts"] for frame, r in results.items()}, sort_keys=True))


if __name__ == "__main__":
    main()
