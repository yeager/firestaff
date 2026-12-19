#!/usr/bin/env python3
"""Compare native Nexus placements with a pinned Ymir capture-end scene tree."""
import argparse
import ctypes
import hashlib
import json
import struct
from collections import defaultdict
from pathlib import Path

from analyze_nexus_ymir_face_to_command import be16, be32, load_hashes
from analyze_nexus_ymir_scene_nodes import signature

WRAM_BASE = 0x06000000
ROOT = 0x06049B10
WRAM_SHA256 = "a7a2de3b5eb22fae665faba46190ad5932fa4678a2956e7a3424042352632cc3"


class Placement(ctypes.Structure):
    _fields_ = [
        ("family", ctypes.c_uint32), ("source_index", ctypes.c_uint32),
        ("mesh_index", ctypes.c_uint32), ("next", ctypes.c_uint32),
        ("grid_x", ctypes.c_uint32), ("grid_z", ctypes.c_uint32),
        ("grid_rotation", ctypes.c_uint32), ("position", ctypes.c_int32 * 3),
        ("angles", ctypes.c_uint16 * 3), ("resource_key", ctypes.c_uint16),
    ]


def authenticated(path, expected):
    raw = path.read_bytes()
    if not expected or hashlib.sha256(raw).hexdigest() != expected:
        raise ValueError(f"{path.name} hash mismatch")
    return raw


def mesh_signatures(dgn):
    base, size = be16(dgn, 0x1C) * 2048, be16(dgn, 0x1E) * 2048
    if not base or base + size > len(dgn):
        raise ValueError("Invalid Structure3 span")
    count = be32(dgn, base)
    if 4 + count * 4 > size:
        raise ValueError("Invalid Structure3 directory")
    result = {}
    for entry in range(count):
        offset = be32(dgn, base + 4 + 4 * entry)
        if offset + 40 > size:
            raise ValueError("Invalid Structure3 header")
        h = base + offset
        nv, nf = be16(dgn, h + 4), be16(dgn, h + 6)
        v, f = be32(dgn, h + 8), be32(dgn, h + 16)
        if v + nv * 12 > size or f + nf * 12 > size:
            raise ValueError("Invalid Structure3 mesh")
        result[entry] = signature(dgn[base + v:base + v + nv * 12],
                                  dgn[base + f:base + f + nf * 12])
    return result


def native_placements(library, dgn):
    lib = ctypes.CDLL(str(library.resolve()))
    fn = lib.nexus_v1_scene_placement_list
    fn.argtypes = [ctypes.c_void_p, ctypes.c_size_t, *([ctypes.c_uint] * 4),
                   ctypes.POINTER(Placement), ctypes.c_size_t,
                   ctypes.POINTER(ctypes.c_size_t)]
    fn.restype = ctypes.c_int
    count = ctypes.c_size_t()
    if not fn(dgn, len(dgn), 0, 0, 63, 63, None, 0, ctypes.byref(count)):
        raise ValueError("Native placement count failed")
    placements = (Placement * count.value)()
    if not fn(dgn, len(dgn), 0, 0, 63, 63, placements, count.value, ctypes.byref(count)):
        raise ValueError("Native placement enumeration failed")
    return placements


def compare(ram, dgn, placements):
    signatures = mesh_signatures(dgn)
    by_transform = defaultdict(list)
    for ordinal, p in enumerate(placements):
        by_transform[(tuple(p.position), tuple(p.angles))].append((ordinal, p))

    def span(address, size):
        offset = address - WRAM_BASE
        if offset < 0 or offset + size > len(ram):
            raise ValueError(f"Outside WRAM: {address:#x}")
        return ram[offset:offset + size]

    pending, visited, records = [ROOT], set(), []
    while pending:
        address = pending.pop()
        if address in visited or address & 3:
            raise ValueError("Repeated or unaligned scene node")
        visited.add(address)
        raw = span(address, 36)
        kind = be16(raw, 2)
        if kind == 0 and be32(raw, 24):
            position = struct.unpack_from(">3i", raw, 12)
            angles = struct.unpack_from(">3H", raw, 4)
            header = span(be32(raw, 24), 24)
            nv, nf = be16(header, 4), be16(header, 6)
            sig = signature(span(be32(header, 8), nv * 12),
                            span(be32(header, 16), nf * 12))
            candidates = [
                {"ordinal": ordinal, "family": p.family, "source_index": p.source_index,
                 "mesh_index": p.mesh_index, "grid": [p.grid_x, p.grid_z]}
                for ordinal, p in by_transform.get((position, angles), [])
                if signatures.get(p.mesh_index) == sig
            ]
            records.append({"node": hex(address), "candidates": candidates})
        sibling, child = struct.unpack_from(">II", raw, 28)
        if sibling:
            pending.append(sibling)
        if child:
            pending.append(child)
    return records


def compare_transforms(library, ram, dm, placements, records):
    """Compare source placement transforms with the captured hierarchy."""
    matrix = ctypes.c_int32 * 12

    class Transform(ctypes.Structure):
        _fields_ = [("address", ctypes.c_uint32), ("mesh", ctypes.c_uint32),
                    ("parent", ctypes.c_uint32), ("matrix", matrix)]

    lib = ctypes.CDLL(str(library.resolve()))
    walk = lib.nexus_v1_scene_node_transforms
    walk.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32, ctypes.c_uint32,
                     ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_int32),
                     ctypes.POINTER(Transform), ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)]
    walk.restype = ctypes.c_int
    compose = lib.nexus_v1_scene_placement_transform
    compose.argtypes = [ctypes.POINTER(Placement), ctypes.c_void_p, ctypes.c_size_t,
                        ctypes.POINTER(ctypes.c_int32), ctypes.POINTER(ctypes.c_int32)]
    compose.restype = ctypes.c_int
    identity = matrix(65536, 0, 0, 0, 0, 65536, 0, 0, 0, 0, 65536, 0)
    count = ctypes.c_size_t()
    args = (ram, len(ram), WRAM_BASE, ROOT, dm, len(dm), identity)
    if not walk(*args, None, 0, ctypes.byref(count)):
        raise ValueError("Cannot count captured scene transforms")
    nodes = (Transform * count.value)()
    if not walk(*args, nodes, count.value, ctypes.byref(count)):
        raise ValueError("Cannot transform captured scene hierarchy")
    by_address = {n.address: n for n in nodes}
    matched = 0
    for record in records:
        if len(record["candidates"]) != 1:
            continue
        node = by_address[int(record["node"], 16)]
        parent = by_address[node.parent].matrix if node.parent else identity
        placement = placements[record["candidates"][0]["ordinal"]]
        result = matrix()
        if not compose(ctypes.byref(placement), dm, len(dm), parent, result):
            raise ValueError("Cannot transform source placement")
        if tuple(result) != tuple(node.matrix):
            raise ValueError(f"Placement transform differs at {record['node']}")
        matched += 1
    return matched


def matching_windows(placements, records, radius):
    """Find windows whose entire ordered retail list matches the snapshot."""
    if not 0 <= radius < 64:
        raise ValueError("Radius outside the level grid")
    if any(len(r["candidates"]) > 1 for r in records):
        return []
    observed = [r["candidates"][0]["ordinal"] for r in records if r["candidates"]]
    windows = []
    for z in range(64):
        for x in range(64):
            selected = [i for i, p in enumerate(placements)
                        if abs(p.grid_x - x) <= radius and abs(p.grid_z - z) <= radius]
            if selected == observed:
                windows.append([x, z])
    return windows


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--wram", type=Path, required=True)
    parser.add_argument("--retail", type=Path, required=True)
    parser.add_argument("--library", type=Path, required=True)
    parser.add_argument("--repo", type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument("--require-matches", type=int, default=0)
    parser.add_argument("--window-radius", type=int, help="Find matching source windows for this radius")
    args = parser.parse_args()
    ram = authenticated(args.wram, WRAM_SHA256)
    dgn = authenticated(args.retail / "LEV01.DGN", load_hashes(args.repo)["LEV01.DGN"])
    placements = native_placements(args.library, dgn)
    records = compare(ram, dgn, placements)
    dm = authenticated(args.retail / "DM.BIN", load_hashes(args.repo)["DM.BIN"])
    transforms = compare_transforms(args.library, ram, dm, placements, records)
    matched = sum(len(r["candidates"]) == 1 for r in records)
    ambiguous = sum(len(r["candidates"]) > 1 for r in records)
    windows = (matching_windows(placements, records, args.window_radius)
               if args.window_radius is not None else None)
    print(json.dumps({"placements": len(placements), "nodes": len(records),
                      "matching_window_centers": windows,
                      "unique_matches": matched, "ambiguous": ambiguous,
                      "matching_transforms": transforms,
                      "records": records,
                      "limits": "Capture-end WRAM only. Geometry excludes mutable face material bytes. "
                                "This does not establish traversal timing or draw admission."}, indent=2))
    if matched < args.require_matches:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
