#!/usr/bin/env python3
"""Verify native projected face gathers against retail Ymir staging records."""
import argparse
import csv
import ctypes
import hashlib
import json
from pathlib import Path
import struct

from analyze_nexus_ymir_bound_projection import analyze as bound_projection, matrix_candidates
from analyze_nexus_ymir_face_to_command import be16, be32, face_indices_match_cyclically, load_hashes
from analyze_nexus_ymir_matrix_projection import native_projector
from analyze_nexus_ymir_player_state import receipt, require
from analyze_nexus_ymir_vertex_reads import join_reads


def analyze(projection, table_dump, face_dump, faces_path, retail, repo,
            level, entry, frame, matrix, table_address, library):
    lib = ctypes.CDLL(str(library.resolve()))
    i32, u32, u16 = ctypes.c_int32, ctypes.c_uint32, ctypes.c_uint16
    lib.nexus_v1_fixed_project_table.argtypes = [
        ctypes.POINTER(i32 * 3), ctypes.c_size_t, ctypes.POINTER(i32),
        ctypes.POINTER(u32), ctypes.c_size_t]
    lib.nexus_v1_fixed_face.argtypes = [
        ctypes.POINTER(u32), ctypes.c_size_t, ctypes.POINTER(u16), ctypes.POINTER(u32)]
    bound = bound_projection(projection, table_dump, retail, repo, level, entry, frame,
                             matrix, table_address, native_projector(library))
    candidates = [c["index"] for c in bound["candidates"]
                  if c["exact_vertices"] == bound["source_vertices"]]
    require(len(candidates) == 1, "Projected table does not identify a unique matrix")
    words = matrix_candidates(projection, matrix, frame)[candidates[0]][1]
    name = bound["file"]
    raw = (retail / name).read_bytes()
    require(hashlib.sha256(raw).hexdigest() == load_hashes(repo).get(name), "Retail hash mismatch")
    base = be16(raw, 0x1c) * 2048
    header = base + be32(raw, base + 4 + 4 * entry)
    count, face_count = be16(raw, header + 4), be16(raw, header + 6)
    vertex_offset, face_offset = base + be32(raw, header + 8), base + be32(raw, header + 16)
    require(count == bound["source_vertices"] and vertex_offset + count * 12 <= len(raw)
            and face_offset + face_count * 12 <= len(raw), "Invalid retail spans")
    vertices = ((i32 * 3) * count)()
    for i in range(count):
        vertices[i][:] = struct.unpack_from(">3i", raw, vertex_offset + 12 * i)
    projected = (u32 * count)()
    require(lib.nexus_v1_fixed_project_table(vertices, count, (i32 * 12)(*words),
                                            projected, count) == 1, "Native projection failed")

    read_receipt = receipt(face_dump / "sh2-memory-read-trace-bundle.txt",
                           "ymir-sh2-memory-read-trace-bundle-v3")
    require(read_receipt.get("instruction_pc") == "0x608f0c2" and
            read_receipt.get("register_snapshot_file_complete") == "1", "Invalid face read trace")
    with faces_path.open(newline="") as stream:
        faces = list(csv.DictReader(stream))
    with (face_dump / "sh2-memory-read-register-snapshots.csv").open(newline="") as stream:
        row_count = 0

        def counted_rows():
            nonlocal row_count
            for row in csv.DictReader(stream):
                row_count += 1
                yield row

        _, records = join_reads(counted_rows(), faces, frame)
    require(row_count == int(read_receipt["register_snapshot_rows"]), "Read row count mismatch")
    by_face = {(f["cpu"], int(f["face_wram_address"], 16)): f for f in faces}
    # join_reads excludes keys that occur more than once in either input.
    matched = 0
    for record in records:
        if (record["source_dgn"] != name or record["source_entry"] != str(entry)
                or int(record["table_address"], 16) != table_address):
            continue
        face = by_face[(record["cpu"], int(record["face_address"], 16))]
        ordinal = int(face["source_face_ordinal"])
        require(0 <= ordinal < face_count, "Invalid source face")
        indices = tuple(int(v, 16) for v in face["vertex_indices"].split())
        source = struct.unpack_from(">4H", raw, face_offset + 12 * ordinal)
        require(face_indices_match_cyclically(indices, source) and max(indices) < count,
                "Face indices do not match retail")
        corners = (u32 * 4)()
        require(lib.nexus_v1_fixed_face(projected, count, (u16 * 4)(*indices), corners) == 1,
                "Native face gather failed")
        xy = list(map(int, face["staged_xy_signed"].split()))
        require(len(xy) == 8 and all(-32768 <= n <= 32767 for n in xy), "Invalid staged XY")
        staged = [((x & 65535) << 16) | (y & 65535) for x, y in zip(xy[::2], xy[1::2])]
        require(list(corners) == staged, "Staging differs from ordered native face gather")
        matched += 1
    require(matched > 0, "No matching retail faces")
    return {"file": name, "entry": entry, "frame": frame, "vertices": count,
            "matrix_candidate": candidates[0], "ordered_faces": matched,
            "limits": "The staged faces and projected-table writes come from separate runs. "
                      "This does not prove clipping, winding or command submission."}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("projection", "table-dump", "face-dump", "faces", "retail", "library"):
        parser.add_argument("--" + name, type=Path, required=True)
    parser.add_argument("--repo", type=Path, default=Path(__file__).resolve().parents[1])
    for name in ("level", "entry", "frame"):
        parser.add_argument("--" + name, type=int, required=True)
    for name in ("matrix", "table"):
        parser.add_argument("--" + name, type=lambda s: int(s, 0), required=True)
    args = parser.parse_args()
    try:
        result = analyze(args.projection, args.table_dump, args.face_dump, args.faces, args.retail,
                         args.repo, args.level, args.entry, args.frame, args.matrix, args.table,
                         args.library)
        print(json.dumps(result, indent=2))
    except (ValueError, KeyError, OSError, struct.error) as error:
        parser.exit(1, str(error) + "\n")


if __name__ == "__main__":
    main()
