#!/usr/bin/env python3
"""Compare retail Nexus scene normals and transforms with SH-2 face flags."""
import argparse
import collections
import ctypes
import csv
from pathlib import Path
import struct

from analyze_nexus_ymir_scene_dma import analyze as analyze_dma, SceneCamera, SceneTransform
from analyze_nexus_ymir_scene_nodes import retail_index, signature, be16, be32

BASE = 0x06000000


def rows(path):
    with path.open(newline="") as stream:
        return list(csv.DictReader(stream))


def signed(value):
    return value - (1 << 32) if value >= (1 << 31) else value


def point(matrix, vertex):
    return [signed(((sum(matrix[4 * r + k] * vertex[k] for k in range(3)) >> 16)
                    + matrix[4 * r + 3]) & 0xffffffff) for r in range(3)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("scene", "visibility", "dm-bin", "retail", "repo", "library"):
        parser.add_argument("--" + name, type=Path, required=True)
    parser.add_argument("--frame", type=int, required=True)
    parser.add_argument("--root", type=lambda x: int(x, 0), required=True)
    parser.add_argument("--require-matches", type=int, default=1)
    args = parser.parse_args()
    analyze_dma(args.scene, args.dm_bin, args.frame, args.root, args.library, True)
    ram = (args.scene / "wram-hi.bin").read_bytes()
    dm = args.dm_bin.read_bytes()
    writes = rows(args.scene / "sh2-memory-write-trace.csv")
    starts = rows(args.scene / "scu-dsp-dma-trace.csv")
    data = rows(args.scene / "scu-dsp-dma-data.csv")

    def initial_matrix(pc):
        addresses = [int(r["value"], 0) << 2 for r in writes
                     if r["sh2"] == "master" and int(r["instruction_pc"], 0) == pc]
        if not addresses:
            raise ValueError("Missing initial matrix address")
        transfers = [r for r in starts if int(r["bus_address"], 0) == addresses[0]
                     and r["to_bus"] == "0"]
        if not transfers:
            raise ValueError("Missing initial matrix transfer")
        words = [int(r["value"], 0) for r in data if r["transfer"] == transfers[0]["transfer"]]
        if len(words) != 12:
            raise ValueError("Invalid initial matrix")
        return [signed(x) for x in words]

    lib = ctypes.CDLL(str(args.library.resolve()))
    vector, matrix = ctypes.c_int32 * 3, ctypes.c_int32 * 12
    decode = lib.nexus_v1_scene_camera_decode
    decode.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(SceneCamera)]
    camera = SceneCamera()
    offset = 0x609707c - BASE
    if not decode(ram[offset:], len(ram) - offset, ctypes.byref(camera)):
        raise ValueError("Invalid camera")
    transform = lib.nexus_v1_scene_view_transforms
    transform.argtypes = [ctypes.POINTER(SceneCamera), ctypes.POINTER(ctypes.c_int32),
                          ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32, ctypes.c_uint32,
                          ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_int32),
                          ctypes.POINTER(SceneTransform), ctypes.c_size_t,
                          ctypes.POINTER(ctypes.c_size_t)]
    inputs = (ctypes.byref(camera), matrix(*initial_matrix(0x608a0ce)), ram, len(ram),
              BASE, args.root, dm, len(dm), matrix(*initial_matrix(0x6089b32)))
    count = ctypes.c_size_t()
    if not transform(*inputs, None, 0, ctypes.byref(count)):
        raise ValueError("Cannot count scene nodes")
    nodes = (SceneTransform * count.value)()
    if not transform(*inputs, nodes, count.value, ctypes.byref(count)):
        raise ValueError("Cannot transform scene nodes")
    normal_transform = lib.nexus_v1_face_transform_normal
    normal_transform.argtypes = [ctypes.POINTER(ctypes.c_int32)] * 3
    flags_fn = lib.nexus_v1_face_visibility_flags
    flags_fn.argtypes = [ctypes.POINTER(ctypes.c_int32)] * 4 + [ctypes.POINTER(ctypes.c_uint32)]
    class SourceVector(ctypes.Structure):
        _fields_ = [(k, ctypes.c_int32) for k in ("x", "y", "z")]

    class SourceFace(ctypes.Structure):
        _fields_ = [("indices", ctypes.c_uint16 * 4), ("flags", ctypes.c_uint8),
                    ("raw_byte_9", ctypes.c_uint8), ("fill_selector", ctypes.c_uint16),
                    ("triangle", ctypes.c_int)]

    class SourceReceipt(ctypes.Structure):
        _fields_ = [(k, ctypes.c_int) for k in (
            "entry_index", "vertex_count", "face_count", "normal_count",
            "vertex_capacity_sufficient", "face_capacity_sufficient",
            "normal_capacity_sufficient", "source_identity_valid", "valid",
            "transform_or_draw_semantics_proven")]

    scene_flags = lib.nexus_v1_scene_face_flags
    scene_flags.argtypes = [ctypes.POINTER(SourceReceipt), ctypes.POINTER(SourceFace),
                            ctypes.c_size_t, ctypes.POINTER(SourceVector), ctypes.c_size_t,
                            ctypes.POINTER(SourceVector), ctypes.c_size_t,
                            ctypes.POINTER(ctypes.c_int32), ctypes.POINTER(ctypes.c_int32),
                            ctypes.POINTER(ctypes.c_uint32), ctypes.c_size_t]
    mesh_cache = {}

    def mesh_flags(m, raw, rv, rf, rn, nv, nf, face_index, direction):
        key = (tuple(m), id(raw), rv, rf, rn, nv, nf, tuple(direction))
        if key not in mesh_cache:
            source_faces = (SourceFace * nf)()
            normals = (SourceVector * nf)()
            vertices = (SourceVector * nv)()
            for j in range(nf):
                indices = struct.unpack_from(">4H", raw, rf + 12 * j)
                source_faces[j].indices[:] = indices
                normals[j] = SourceVector(*struct.unpack_from(">3i", raw, rn + 12 * j))
            for j in range(nv):
                vertices[j] = SourceVector(*point(m, struct.unpack_from(">3i", raw, rv + 12 * j)))
            receipt = SourceReceipt(0, nv, nf, nf, 1, 1, 1, 1, 1, 0)
            output = (ctypes.c_uint32 * nf)()
            if not scene_flags(ctypes.byref(receipt), source_faces, nf, normals, nf,
                               vertices, nv, matrix(*m), vector(*direction), output, nf):
                raise ValueError("Scene face flags rejected verified mesh")
            mesh_cache[key] = list(output)
        return mesh_cache[key][face_index]

    index = retail_index(args.retail, args.repo)
    files = {}
    faces = collections.defaultdict(list)
    for node in nodes:
        h = node.mesh - BASE
        if h < 0 or h + 24 > len(ram):
            continue
        nv, nf = struct.unpack_from(">HH", ram, h + 4)
        v, f, n = (be32(ram, h + k) - BASE for k in (8, 16, 20))
        if not nv or not nf or min(v, f, n) < 0 or max(v + 12 * nv, f + 12 * nf, n + 12 * nf) > len(ram):
            continue
        matches = index.get(signature(ram[v:v + 12 * nv], ram[f:f + 12 * nf]), ())
        source_candidates = []
        for name, entry in matches:
            if name not in files:
                files[name] = (args.retail / name).read_bytes()
            raw = files[name]
            base = be16(raw, 0x1c) * 2048
            header = base + be32(raw, base + 4 + 4 * entry)
            rv, rf, rn = (base + be32(raw, header + k) for k in (8, 16, 20))
            if ram[n:n + 12 * nf] == raw[rn:rn + 12 * nf]:
                source_candidates.append((raw, rv, rf, rn))
        if not source_candidates:
            continue
        # Identical geometry and normals can occur in multiple retail levels.
        # Such a match establishes geometry equivalence, not a unique owner.
        raw, rv, rf, rn = source_candidates[0]
        for i in range(nf):
            faces[BASE + f + 12 * i].append((list(node.matrix), raw, rv, rf + 12 * i,
                                              rn + 12 * i, nv, rf, rn, nf, i))
    read_meta = (args.visibility / "sh2-memory-read-trace-bundle.txt").read_text()
    write_meta = (args.visibility / "sh2-memory-write-trace-bundle.txt").read_text()
    for meta in (read_meta, write_meta):
        fields = dict(line.split("=", 1) for line in meta.splitlines() if "=" in line)
        if any(fields.get(k) != "0" for k in ("master_dropped", "slave_dropped")):
            raise ValueError("Incomplete SH-2 trace")
    reads = [r for r in rows(args.visibility / "sh2-memory-read-register-snapshots.csv")
             if r["sh2"] == "master" and r["vdp1_frame"] == str(args.frame)
             and r["instruction_pc"] == "0x608ef82"]
    if len(reads) % 2:
        raise ValueError("Unpaired MAC snapshots")
    reads = reads[::2]
    memory = {}
    normal_writes = []
    position = 0
    stats = collections.Counter()
    for row in rows(args.visibility / "sh2-memory-write-trace.csv"):
        if row["sh2"] != "master" or row["vdp1_frame"] != str(args.frame):
            continue
        address, value, pc = int(row["address"], 0), int(row["value"], 0), row["instruction_pc"]
        if row["width"] == "4":
            memory[address] = value
        if pc == "0x608ef2c":
            normal_writes = [value]
        elif pc in ("0x608ef40", "0x608ef54"):
            normal_writes.append(value)
        elif pc == "0x608ef92":
            if len(normal_writes) == 3:
                if position >= len(reads):
                    raise ValueError("Missing MAC snapshot")
                read = reads[position]
                position += 1
                if int(read["r7"], 0) != address:
                    raise ValueError("MAC and flag sequences differ")
                accumulator = (int(read["mach"], 0) << 32) | int(read["macl"], 0)
                candidates = []
                for m, raw, v, f, n, nv, rf, rn, nf, face_index in faces.get(int(read["r5"], 0), ()):
                    indices = struct.unpack_from(">4H", raw, f)
                    if max(indices) >= nv:
                        raise ValueError("Invalid face indices")
                    normal = struct.unpack_from(">3i", raw, n)
                    transformed = vector()
                    if not normal_transform(matrix(*m), vector(*normal), transformed):
                        raise ValueError("Normal transform failed")
                    if list(transformed) != [signed(x) for x in normal_writes]:
                        continue
                    vertex = point(m, struct.unpack_from(">3i", raw, v + 12 * indices[0]))
                    if not vertex[2]:
                        vertex = point(m, struct.unpack_from(">3i", raw, v + 12 * indices[1]))
                    if not vertex[2]:
                        continue
                    expected = sum(transformed[i] * vertex[i] for i in range(2)) & ((1 << 64) - 1)
                    if expected == accumulator:
                        candidates.append((list(transformed), vertex, m, raw, v, rf, rn, nv, nf, face_index))
                if len(candidates) != 1:
                    stats["unbound" if not candidates else "ambiguous"] += 1
                else:
                    direction_address = int(read["r8"], 0)
                    try:
                        direction = [signed(memory[direction_address + 4 * i]) for i in range(3)]
                    except KeyError:
                        stats["unbound_direction"] += 1
                    else:
                        normal, vertex, m, raw, rv, rf, rn, nv, nf, face_index = candidates[0]
                        flags = ctypes.c_uint32()
                        if not flags_fn(vector(*normal), vector(*direction), vector(*vertex),
                                        vector(0, 0, 0), ctypes.byref(flags)):
                            raise ValueError("Visibility calculation failed")
                        combined = mesh_flags(m, raw, rv, rf, rn, nv, nf, face_index, direction)
                        if combined != flags.value:
                            raise ValueError("Mesh and individual face flags differ")
                        stats["exact" if combined == value else "mismatch"] += 1
            normal_writes = []
    if position != len(reads):
        raise ValueError("Unconsumed MAC snapshots")
    print("Scene visibility", dict(stats))
    return int(stats["exact"] < args.require_matches or stats["mismatch"] != 0)


if __name__ == "__main__":
    raise SystemExit(main())
