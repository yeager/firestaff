#!/usr/bin/env python3
"""Compare native camera-space scene transforms with captured SH-2 projection."""
import argparse
import csv
import ctypes
import json
from pathlib import Path
import struct

from analyze_nexus_ymir_scene_dma import analyze as analyze_dma, SceneCamera, SceneTransform
from analyze_nexus_ymir_scene_nodes import retail_index, signature, be32, be16
from analyze_nexus_ymir_scene_projection import checked_receipt, matrix_writes, table_writes
from analyze_nexus_ymir_matrix_projection import native_projector

BASE = 0x06000000


def csv_rows(path):
    with path.open(newline="") as stream:
        return list(csv.DictReader(stream))


def command_corners(scene, frame):
    receipt = {}
    for line in (scene / "vdp1-capture-bundle.txt").read_text().splitlines():
        key, value = line.split("=", 1)
        if key in receipt:
            raise ValueError("Duplicate VDP1 receipt field")
        receipt[key] = value
    if (receipt.get("trace_enabled") != "1" or receipt.get("trace_file_complete") != "1"
            or receipt.get("trace_dropped_total") != "0"
            or not int(receipt["trace_first_frame"]) <= frame <= int(receipt["trace_last_frame"])):
        raise ValueError("Incomplete VDP1 command trace")
    commands, count = {}, 0
    with (scene / "vdp1-command-trace.csv").open(newline="") as stream:
        for row in csv.DictReader(stream):
            count += 1
            if int(row["frame"]) != frame or int(row["word0"], 0) & 15 not in (2, 4):
                continue
            words = [int(row[f"word{i}"], 0) for i in range(6, 14)]
            corners = tuple((words[i] << 16) | words[i + 1] for i in (0, 2, 4, 6))
            commands.setdefault(corners, []).append(int(row["index"]))
    if count != int(receipt["trace_rows"]):
        raise ValueError("VDP1 trace row count mismatch")
    return commands


def analyze(scene, projection, dm_bin, retail, repo, frame, root, library, verify_commands=False):
    # This validates DMA receipts, ordering, source inputs and native matrices.
    dma = analyze_dma(scene, dm_bin, frame, root, library, True)
    starts = csv_rows(scene / "scu-dsp-dma-trace.csv")
    data = csv_rows(scene / "scu-dsp-dma-data.csv")
    writes = csv_rows(scene / "sh2-memory-write-trace.csv")

    def initial_matrix(pc):
        addresses = [int(r["value"], 0) << 2 for r in writes
                     if r["sh2"] == "master" and int(r["instruction_pc"], 0) == pc]
        if not addresses:
            raise ValueError(f"No matrix address at {pc:#x}")
        address = addresses[0]
        transfers = [r for r in starts if int(r["bus_address"], 0) == address
                     and r["to_bus"] == "0"]
        if not transfers:
            raise ValueError(f"No matrix read at {address:#x}")
        words = [int(r["value"], 0) for r in data if r["transfer"] == transfers[0]["transfer"]]
        if len(words) != 12:
            raise ValueError("Invalid initial matrix")
        return words

    ram = (scene / "wram-hi.bin").read_bytes()
    target_ram = (projection / "wram-hi.bin").read_bytes()
    dm = dm_bin.read_bytes()
    lib = ctypes.CDLL(str(library.resolve()))
    decode = lib.nexus_v1_scene_camera_decode
    decode.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(SceneCamera)]
    camera = SceneCamera()
    offset = 0x609707c - BASE
    if not decode(ram[offset:], len(ram) - offset, ctypes.byref(camera)):
        raise ValueError("Invalid camera state")
    matrix = ctypes.c_int32 * 12
    transform = lib.nexus_v1_scene_view_transforms
    transform.argtypes = [ctypes.POINTER(SceneCamera), ctypes.POINTER(ctypes.c_int32),
                          ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32, ctypes.c_uint32,
                          ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_int32),
                          ctypes.POINTER(SceneTransform), ctypes.c_size_t,
                          ctypes.POINTER(ctypes.c_size_t)]
    args = (ctypes.byref(camera), matrix(*initial_matrix(0x608a0ce)), ram, len(ram),
            BASE, root, dm, len(dm), matrix(*initial_matrix(0x6089b32)))
    count = ctypes.c_size_t()
    if not transform(*args, None, 0, ctypes.byref(count)):
        raise ValueError("Cannot count scene nodes")
    nodes = (SceneTransform * count.value)()
    if not transform(*args, nodes, count.value, ctypes.byref(count)):
        raise ValueError("Cannot transform scene nodes")

    read_receipt = checked_receipt(projection, "read", frame)
    write_receipt = checked_receipt(projection, "write", frame)
    reads = csv_rows(projection / "sh2-memory-read-register-snapshots.csv")
    writes = csv_rows(projection / "sh2-memory-write-trace.csv")
    if len(reads) != int(read_receipt["register_snapshot_rows"]) or len(writes) != int(write_receipt["trace_rows"]):
        raise ValueError("Projection trace row count mismatch")
    matrices, tables = matrix_writes(writes, frame), table_writes(writes, frame)
    index = retail_index(retail, repo)
    project = native_projector(library)
    commands = command_corners(scene, frame) if verify_commands else None
    if verify_commands:
        bounds = (ctypes.c_int32 * 4)(*struct.unpack_from(">4i", ram, 0x97450))
        order = lib.nexus_v1_fixed_face_order
        order.argtypes = [ctypes.POINTER(ctypes.c_uint32), ctypes.POINTER(ctypes.c_int32),
                          ctypes.POINTER(ctypes.c_uint32)]
    results = []
    for node in nodes:
        offset = node.mesh - BASE
        if offset < 0 or offset + 24 > len(ram):
            continue
        header = ram[offset:offset + 24]
        nv, nf = be16(header, 4), be16(header, 6)
        v, f = be32(header, 8) - BASE, be32(header, 16) - BASE
        if not nv or not nf or min(v, f) < 0 or v + nv * 12 > len(ram) or f + nf * 12 > len(ram):
            continue
        matches = index.get(signature(ram[v:v + nv * 12], ram[f:f + nf * 12]), [])
        observed, bound, exact = set(), set(), set()
        for row in reads:
            if row["vdp1_frame"] != str(frame):
                continue
            ptr = int(row["address"], 16)
            relative = ptr - BASE - v
            if relative < 0 or relative % 12 or relative // 12 >= nv:
                continue
            i = relative // 12
            if (ptr - BASE + 12 > len(target_ram) or
                    ram[v + relative:v + relative + 12] != target_ram[ptr - BASE:ptr - BASE + 12]):
                continue
            if (row["origin"] != "cpu" or row["width"] != "4" or row["registers_available"] != "1"
                    or int(row["pc"], 16) != 0x608ed2c or int(row["r1"], 16) != ptr
                    or int(row["r5"], 16) != ptr):
                raise ValueError("Unexpected projection vertex read")
            observed.add(i)
            slot = int(row["r4"], 16) - 32
            if list(node.matrix) not in matrices.get(slot, []):
                continue
            bound.add(i)
            xy = project(struct.unpack_from(">3i", ram, v + 12 * i), list(node.matrix))
            if xy is None or any(not -32768 <= n <= 32767 for n in xy):
                continue
            packed = ((xy[0] & 65535) << 16) | (xy[1] & 65535)
            table = int(row["r7"], 16)
            if packed in tables.get((row["sh2"], table), ()):
                exact.add(i)
        command_stats = {}
        if commands is not None:
            projected = []
            for i in range(nv):
                xy = project(struct.unpack_from(">3i", ram, v + 12 * i), list(node.matrix))
                if xy is None or any(not -32768 <= n <= 32767 for n in xy):
                    projected.append(None)
                else:
                    projected.append(((xy[0] & 65535) << 16) | (xy[1] & 65535))
            matched, unique, ambiguous, rejected = 0, 0, 0, 0
            for i in range(nf):
                indices = struct.unpack_from(">4H", ram, f + 12 * i)
                if max(indices) >= nv or any(projected[j] is None for j in indices):
                    rejected += 1
                    continue
                corners = (ctypes.c_uint32 * 4)(*(projected[j] for j in indices))
                ordered = (ctypes.c_uint32 * 4)()
                status = order(corners, bounds, ordered)
                if status < 0:
                    raise ValueError("Invalid face ordering")
                if status == 0:
                    rejected += 1
                    continue
                candidates = commands.get(tuple(ordered), ())
                matched += bool(candidates)
                unique += len(candidates) == 1
                ambiguous += len(candidates) > 1
            command_stats = {"faces": nf, "command_corner_matches": matched,
                             "unique_command_matches": unique, "ambiguous_command_matches": ambiguous,
                             "rejected_faces": rejected}
        results.append({"node": hex(node.address), "mesh": hex(node.mesh),
                        "sources": [{"file": name, "entry": entry} for name, entry in matches],
                        "vertices": nv, "observed": len(observed), "matrix_bound": len(bound),
                        "exact_projected": len(exact), **command_stats})
    return {"frame": frame, "camera_words": dma["camera_matrix_words"],
            "scene_matrices": dma["native_matrix_matches"], "nodes": results,
            "limits": "Scene DMA and projection traces are separate runs. Matching matrix and "
                      "table and VDP1 corner values does not establish temporal ownership or draw order."}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("scene", "projection", "dm-bin", "retail", "repo", "library"):
        parser.add_argument("--" + name, type=Path, required=True)
    parser.add_argument("--frame", type=int, required=True)
    parser.add_argument("--root", type=lambda s: int(s, 0), required=True)
    parser.add_argument("--require-node", type=lambda s: int(s, 0))
    parser.add_argument("--verify-commands", action="store_true")
    parser.add_argument("--require-command-faces", type=int)
    args = parser.parse_args()
    if args.require_command_faces is not None and (not args.verify_commands or args.require_node is None):
        parser.error("--require-command-faces requires --verify-commands and --require-node")
    result = analyze(args.scene, args.projection, args.dm_bin, args.retail, args.repo,
                     args.frame, args.root, args.library, args.verify_commands)
    print(json.dumps(result, indent=2))
    if args.require_node is not None:
        candidates = [n for n in result["nodes"] if int(n["node"], 16) == args.require_node]
        if (len(candidates) != 1 or len(candidates[0]["sources"]) != 1 or
                not candidates[0]["vertices"] == candidates[0]["observed"] ==
                candidates[0]["matrix_bound"] == candidates[0]["exact_projected"]):
            raise SystemExit(1)
        if (args.require_command_faces is not None and
                candidates[0]["unique_command_matches"] != args.require_command_faces):
            raise SystemExit(1)


if __name__ == "__main__":
    main()
