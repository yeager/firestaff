#!/usr/bin/env python3
"""Project uniquely bound retail scene nodes from an authenticated Ymir scene capture."""
import argparse
import collections
import ctypes
import csv
from pathlib import Path
import hashlib
import subprocess

from analyze_nexus_ymir_scene_dma import analyze as analyze_dma, SceneCamera, SceneTransform
from analyze_nexus_ymir_face_to_command import load_hashes

BASE = 0x06000000


def rows(path):
    with path.open(newline="") as stream:
        return list(csv.DictReader(stream))


def signed(value):
    return value - (1 << 32) if value >= (1 << 31) else value


def load_scene_nodes(scene, dm_bin, library, frame, root):
    analyze_dma(scene, dm_bin, frame, root, library, True)
    ram = (scene / "wram-hi.bin").read_bytes()
    dm = dm_bin.read_bytes()
    writes = rows(scene / "sh2-memory-write-trace.csv")
    starts = rows(scene / "scu-dsp-dma-trace.csv")
    data = rows(scene / "scu-dsp-dma-data.csv")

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

    lib = ctypes.CDLL(str(library.resolve()))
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
              BASE, root, dm, len(dm), matrix(*initial_matrix(0x6089b32)))
    count = ctypes.c_size_t()
    if not transform(*inputs, None, 0, ctypes.byref(count)):
        raise ValueError("Cannot count scene nodes")
    nodes = (SceneTransform * count.value)()
    if not transform(*inputs, nodes, count.value, ctypes.byref(count)):
        raise ValueError("Cannot transform scene nodes")

    return nodes


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("scene", "dm-bin", "dgn", "repo", "library", "probe"):
        parser.add_argument("--" + name, type=Path, required=True)
    parser.add_argument("--frame", type=int, required=True)
    parser.add_argument("--root", type=lambda x: int(x, 0), required=True)
    parser.add_argument("--level", type=int, required=True)
    parser.add_argument("--require-matches", type=int, default=1)
    args = parser.parse_args()
    nodes = load_scene_nodes(args.scene, args.dm_bin, args.library, args.frame, args.root)

    if not 0 <= args.level <= 15:
        raise ValueError("Invalid level index")
    name = f"LEV{args.level:02d}.DGN"
    expected = load_hashes(args.repo).get(name)
    if not expected or hashlib.sha256(args.dgn.read_bytes()).hexdigest() != expected:
        raise ValueError("DGN hash does not match the retail manifest")
    lines = "".join(" ".join(str(x) for x in (node.address, node.mesh, *node.matrix)) + "\n"
                    for node in nodes)
    result = subprocess.run([str(args.probe.resolve()), str((args.scene / "wram-hi.bin").resolve()),
                             str(args.dgn.resolve()), str(args.level)],
                            input=lines, text=True, capture_output=True, check=True)
    print(result.stdout, end="")
    import re
    match = re.fullmatch(r"Nodes (\d+), uniquely bound and projected (\d+), faces (\d+)\s*", result.stdout)
    if not match or int(match[2]) < args.require_matches:
        raise ValueError("Insufficient bound scene nodes")


if __name__ == "__main__":
    main()
