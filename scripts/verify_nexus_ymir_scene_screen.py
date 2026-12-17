#!/usr/bin/env python3
"""Compare Nexus scene vertex workspace and screen writes with the native SH-2 transform."""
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


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("scene", "vertices", "dm-bin", "retail", "repo", "library"):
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

    class VertexResult(ctypes.Structure):
        _fields_ = [("xyz", vector), ("written", ctypes.c_uint)]

    class ScreenResult(ctypes.Structure):
        _fields_ = [("workspace", VertexResult), ("screen", ctypes.c_uint16 * 2),
                    ("screen_written", ctypes.c_uint)]

    vertex_transform = lib.nexus_v1_scene_screen_vertex
    vertex_transform.argtypes = [ctypes.POINTER(ctypes.c_int32)] * 2 + [
        ctypes.c_int32] * 6 + [ctypes.POINTER(ScreenResult)]
    index = retail_index(args.retail, args.repo)
    streams = collections.defaultdict(list)
    for node in nodes:
        h = node.mesh - BASE
        if h < 0 or h + 24 > len(ram):
            continue
        nv, nf = struct.unpack_from(">HH", ram, h + 4)
        v, f = (be32(ram, h + k) - BASE for k in (8, 16))
        if not nv or not nf or min(v, f) < 0 or max(v + 12 * nv, f + 12 * nf) > len(ram):
            continue
        retail_matches = index.get(signature(ram[v:v + 12 * nv], ram[f:f + 12 * nf]), ())
        for i in range(nv):
            streams[BASE + v + 12 * i].append((list(node.matrix), len(retail_matches) == 1))
    from analyze_nexus_ymir_scene_projection import checked_receipt
    read_meta = checked_receipt(args.vertices, "read", args.frame)
    write_meta = checked_receipt(args.vertices, "write", args.frame)
    read_rows = rows(args.vertices / "sh2-memory-read-register-snapshots.csv")
    write_rows = rows(args.vertices / "sh2-memory-write-trace.csv")
    if len(read_rows) != int(read_meta["register_snapshot_rows"]) or len(write_rows) != int(write_meta["trace_rows"]):
        raise ValueError("Vertex trace row count mismatch")
    reads = [r for r in read_rows if r["sh2"] == "master"
             and r["vdp1_frame"] == str(args.frame)
             and 0x605c000 <= int(r["r6"], 0) <= 0x605fff4]
    if len(reads) % 2:
        raise ValueError("Unpaired vertex reads")
    reads = reads[::2]
    groups, group = [], None
    for row in write_rows:
        if row["sh2"] != "master" or row["vdp1_frame"] != str(args.frame):
            continue
        pc = row["instruction_pc"]
        address, value = int(row["address"], 0), signed(int(row["value"], 0))
        if pc in ("0x608ed50", "0x608ed5c"):
            if group is not None:
                groups.append(group)
            group = {2: (address, value)}
        elif group is not None and pc in ("0x608ed7e", "0x608edf0", "0x608edae", "0x608ee34", "0x608edd2", "0x608ee3e"):
            axis = {"0x608ed7e": 0, "0x608edf0": 1, "0x608edae": 2, "0x608ee34": 2, "0x608edd2": 3, "0x608ee3e": 4}[pc]
            group[axis] = (address, value)
    if group is not None:
        groups.append(group)
    if len(reads) != len(groups):
        raise ValueError("Vertex reads and writes differ in count")
    capture_ram = (args.vertices / "wram-hi.bin").read_bytes()
    stats = collections.Counter()
    for read, group in zip(reads, groups):
        dest, src = int(read["r6"], 0), int(read["r5"], 0)
        if group[2][0] != dest + 8:
            raise ValueError("Vertex write sequence differs")
        actual = {axis: value for axis, (address, value) in group.items()
                  if axis < 3 and address == dest + axis * 4}
        screen_dest = int(read["r7"], 0)
        actual_screen = {axis - 3: value & 0xffff for axis, (address, value) in group.items()
                         if axis >= 3 and address == screen_dest + (axis - 3) * 2}
        if src < BASE or src - BASE + 12 > len(ram) or ram[src - BASE:src - BASE + 12] != capture_ram[src - BASE:src - BASE + 12]:
            stats["unbound"] += 1
            continue
        vertex = vector(*struct.unpack_from(">3i", ram, src - BASE))
        bounds = [signed(int(read[k], 0)) for k in ("r13", "r14", "r11", "r12")]
        matches = 0
        retail_bound = False
        for m, source_bound in streams.get(src, ()):
            result = ScreenResult()
            if not vertex_transform(matrix(*m), vertex, *bounds, *[signed(int(read[k], 0)) for k in ("r9", "r10")], ctypes.byref(result)):
                raise ValueError("Vertex transform failed")
            expected = {i: result.workspace.xyz[i] for i in range(3) if result.workspace.written & (1 << i)}
            expected_screen = {i: result.screen[i] for i in range(2) if result.screen_written & (1 << i)}
            if expected == actual and expected_screen == actual_screen:
                matches += 1
                retail_bound = source_bound
        if matches == 1:
            stats["exact"] += 1
            stats["retail_geometry_bound" if retail_bound else "runtime_geometry_only"] += 1
            stats["write_mask_" + str(sum(1 << i for i in actual))] += 1
            stats["screen_words" if actual_screen else "screen_skipped"] += len(actual_screen) if actual_screen else 1
        else:
            stats["ambiguous" if matches else "unbound"] += 1
    print("Scene vertex workspace and screen", dict(stats))
    return int(stats["exact"] < args.require_matches)


if __name__ == "__main__":
    raise SystemExit(main())
