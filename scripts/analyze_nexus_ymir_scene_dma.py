#!/usr/bin/env python3
"""Join Nexus scene nodes to complete Ymir SCU DSP DMA word captures."""
import argparse
import csv
import ctypes
import json
from pathlib import Path
import struct

from analyze_nexus_ymir_scene_rotations import analyze as analyze_rotations


class SceneTransform(ctypes.Structure):
    _fields_ = [("address", ctypes.c_uint32), ("mesh", ctypes.c_uint32),
                ("parent", ctypes.c_uint32), ("matrix", ctypes.c_int32 * 12)]


class SceneCamera(ctypes.Structure):
    _fields_ = [("first", ctypes.c_int32 * 3), ("origin", ctypes.c_int32 * 3),
                ("angles", ctypes.c_uint16 * 3), ("order", ctypes.c_uint32)]


def verify_camera(library, ram, dm, pairs, writes):
    addresses = [int(row["value"], 0) << 2 for row in writes
                 if int(row["instruction_pc"], 0) == 0x608a0ce
                 and row["sh2"] == "master"]
    if len(addresses) != 1:
        raise ValueError("Expected one camera matrix address")
    camera_pairs = [(before, after) for address, before, after in pairs
                    if address == addresses[0]]
    if len(camera_pairs) != 1:
        raise ValueError("Expected one camera DMA pair")
    decode = library.nexus_v1_scene_camera_decode
    decode.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(SceneCamera)]
    transform = library.nexus_v1_scene_camera_transform
    transform.argtypes = [ctypes.POINTER(SceneCamera), ctypes.c_void_p, ctypes.c_size_t,
                          ctypes.POINTER(ctypes.c_int32), ctypes.POINTER(ctypes.c_int32)]
    offset = 0x609707c - 0x06000000
    camera = SceneCamera()
    raw = ram[offset:offset + 36]
    if not decode(raw, len(raw), ctypes.byref(camera)):
        raise ValueError("Invalid camera state")
    matrix = ctypes.c_int32 * 12
    before, after = camera_pairs[0]
    output = matrix()
    if not transform(ctypes.byref(camera), dm, len(dm), matrix(*before), output):
        raise ValueError("Native camera transform failed")
    if [word & 0xffffffff for word in output] != after:
        raise ValueError("Native camera differs from DSP DMA output")
    return 12


def receipt(path):
    return dict(line.split("=", 1) for line in path.read_text().splitlines() if "=" in line)


def rows(path):
    with path.open(newline="") as stream:
        return list(csv.DictReader(stream))


def analyze(dump, dm_bin, frame, root, native_library=None, check_camera=False):
    rotations = analyze_rotations(dump, dm_bin, frame, native_library, root)
    manifest = receipt(dump / "scu-dsp-dma-trace-bundle.txt")
    if any(manifest.get(key) != "1" for key in
           ("bundle_complete", "trace_file_complete", "data_trace_file_complete")):
        raise ValueError("Incomplete DSP DMA bundle")
    if manifest.get("dropped_rows") != "0" or manifest.get("data_dropped_rows") != "0":
        raise ValueError("Dropped DSP DMA rows")
    if (int(manifest["frame_begin"]) != frame or
            int(manifest["frame_end_exclusive"]) != frame + 1):
        raise ValueError("Scene DMA analysis requires a single-frame capture")
    starts = rows(dump / "scu-dsp-dma-trace.csv")
    data = rows(dump / "scu-dsp-dma-data.csv")
    if len(starts) != int(manifest["trace_rows"]) or len(data) != int(manifest["data_rows"]):
        raise ValueError("DSP DMA row count mismatch")
    transfers, words = {}, {}
    for i, row in enumerate(starts):
        transfer = int(row["transfer"])
        if int(row["row"]) != i or transfer in transfers:
            raise ValueError("Invalid DMA start order")
        transfers[transfer] = row
        words[transfer] = []
    for i, row in enumerate(data):
        transfer = int(row["transfer"])
        if int(row["row"]) != i or transfer not in words:
            raise ValueError("Unbound DMA word")
        words[transfer].append(row)
    matrices = []
    for transfer, start in transfers.items():
        address = int(start["bus_address"], 0)
        count = int(start["count"])
        if (count != 12 or int(start["increment"]) != 4 or int(start["dsp_address"]) != 2 or
                start["hold"] != "0" or start["to_bus"] not in ("0", "1") or
                int(start["vdp1_frame"]) != frame):
            raise ValueError("Unexpected scene DMA shape")
        values = []
        for i, row in enumerate(words[transfer]):
            if (int(row["vdp1_frame"]) != int(start["vdp1_frame"]) or
                    int(row["bus_address"], 0) != address + 4 * i or
                    int(row["bank"]) != 2 or int(row["offset"]) != i or
                    row["to_bus"] != start["to_bus"]):
                raise ValueError("Unexpected scene DMA word")
            values.append(int(row["value"], 0))
        if len(values) != count:
            raise ValueError("Incomplete scene DMA transfer")
        matrices.append((address, int(start["to_bus"]), values))
    if len(matrices) % 2:
        raise ValueError("Unpaired scene DMA")
    pairs = []
    for read, write in zip(matrices[::2], matrices[1::2]):
        if read[0] != write[0] or read[1] != 0 or write[1] != 1:
            raise ValueError("Unpaired scene matrix transfers")
        pairs.append((read[0], read[2], write[2]))

    writes = rows(dump / "sh2-memory-write-trace.csv")
    pointers = []
    for i, row in enumerate(writes):
        if int(row["instruction_pc"], 0) != 0x6089b32:
            continue
        if (row["sh2"] != "master" or int(row["caller_target"], 0) != 0x6089a80 or
                i + 1 >= len(writes) or int(writes[i + 1]["instruction_pc"], 0) != 0x6089b36 or
                row["value"] != writes[i + 1]["value"]):
            raise ValueError("Incomplete scene matrix address")
        pointers.append(int(row["value"], 0) << 2)
    if len(pointers) != rotations["nodes"] or len(pairs) < len(pointers):
        raise ValueError("Scene node and DMA counts differ")
    scene_pairs = pairs[-len(pointers):]
    if [pair[0] for pair in scene_pairs] != pointers:
        raise ValueError("Scene matrix addresses differ from SH-2 port writes")

    ram = (dump / "wram-hi.bin").read_bytes()
    pending, visited, nodes = [(root, 0)], set(), []
    while pending:
        address, depth = pending.pop()
        offset = address - 0x06000000
        if address in visited or offset < 0 or offset + 36 > len(ram) or address % 4:
            raise ValueError("Invalid scene tree")
        visited.add(address)
        if struct.unpack_from(">H", ram, offset + 2)[0] < 6:
            nodes.append((address, depth))
        sibling, child = struct.unpack_from(">II", ram, offset + 28)
        if sibling:
            pending.append((sibling, depth))
        if child:
            pending.append((child, depth + 1))
    if len(nodes) != len(scene_pairs):
        raise ValueError("Scene depth count differs")
    parents = {}
    base = scene_pairs[0][0]
    parent_matches = 0
    for (_, depth), (address, before, after) in zip(nodes, scene_pairs):
        if address != base + depth * 48:
            raise ValueError("Scene matrix stack depth differs")
        if depth:
            if depth - 1 not in parents or before != parents[depth - 1]:
                raise ValueError("Scene matrix differs from its parent")
            parent_matches += 1
        parents[depth] = after
    native_matches = 0
    camera_words = 0
    if native_library:
        library = ctypes.CDLL(str(native_library.resolve()))
        transform = library.nexus_v1_scene_node_transforms
        transform.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32, ctypes.c_uint32,
                              ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_int32),
                              ctypes.POINTER(SceneTransform), ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)]
        data_bytes = dm_bin.read_bytes()
        data_buffer = ctypes.create_string_buffer(data_bytes)
        memory = ctypes.create_string_buffer(ram)
        matrix = ctypes.c_int32 * 12
        parent = matrix(*scene_pairs[0][1])
        count = ctypes.c_size_t()
        args = (memory, len(ram), 0x06000000, root, data_buffer, len(data_bytes), parent)
        if not transform(*args, None, 0, ctypes.byref(count)) or count.value != len(nodes):
            raise ValueError("Native scene hierarchy count differs")
        results = (SceneTransform * count.value)()
        if not transform(*args, results, count.value, ctypes.byref(count)):
            raise ValueError("Native scene hierarchy transform failed")
        if check_camera:
            camera_words = verify_camera(library, ram, data_bytes, pairs, writes)
        for result, (address, _), (_, _, after) in zip(results, nodes, scene_pairs):
            if result.address != address or [word & 0xffffffff for word in result.matrix] != after:
                raise ValueError("Native scene transform differs from DSP DMA output")
            native_matches += 1
    if check_camera and not native_library:
        raise ValueError("Camera verification requires a native library")
    return {"frame": frame, "camera_matrix_words": camera_words, "scene_nodes": len(scene_pairs), "dma_pairs": len(pairs),
            "scene_matrix_words": len(scene_pairs) * 24, "parent_matches": parent_matches,
            "native_matrix_matches": native_matches,
            "limits": "Captured nonzero rotations cover operation 5. Visibility remains unverified."}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dump", type=Path)
    parser.add_argument("dm_bin", type=Path)
    parser.add_argument("--frame", required=True, type=int)
    parser.add_argument("--root", required=True, type=lambda s: int(s, 0))
    parser.add_argument("--native-library", type=Path)
    parser.add_argument("--verify-camera", action="store_true")
    args = parser.parse_args()
    print(json.dumps(analyze(args.dump, args.dm_bin, args.frame, args.root, args.native_library,
                          args.verify_camera), indent=2))


if __name__ == "__main__":
    main()
