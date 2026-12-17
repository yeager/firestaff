#!/usr/bin/env python3
"""Compare directory-bound native projections to retained SH2 table stores."""

import argparse
import csv
import ctypes
import hashlib
import struct
import sys
from collections import defaultdict
from pathlib import Path

BASE = 0x06000000
ROOT = 0x06049B10
DIRECTORY = 0x060D2288
FRAME = 1605
STORE_PCS = (
    0x06088C94, 0x06088CA8, 0x06088CBC, 0x06088CDE,
    0x06088CF2, 0x06088D06, 0x06088D28, 0x06088D3C,
    0x06088D50, 0x06088D7A, 0x06088D8E, 0x06088DAA,
)
STORE_OFFSETS = (0, 16, 32, 4, 20, 36, 8, 24, 40, 12, 28, 44)
HASHES = {
    "wram-hi.bin": "58fe3672bf632710c980f17615672ef265ebd67f388c89769e377e2100d87fda",
    "sh2-memory-read-register-snapshots.csv":
        "17e9be40d97124d25ab74a8e7b2740b8d76f31bda0ac11650e8f71fde5a38b4f",
    "sh2-memory-write-trace.csv":
        "996f58420bb64511788c793e331cece50519be00f34f9443e46feda3b4e51912",
    "sh2-memory-read-trace.csv":
        "f21136dbe00ffde2598901183fb1dc99debd0d8fd94fcf91593328ea53228a05",
}
DGN_HASH = "b359a89ffa344439b6d0d15de223f3211caa7725b13dfdb4461b579c48f06723"


def require(condition, message):
    if not condition:
        raise ValueError(message)


def checked_bytes(path, expected):
    data = path.read_bytes()
    require(hashlib.sha256(data).hexdigest() == expected, f"Unexpected SHA-256: {path}")
    return data


def receipt(path):
    return dict(line.split("=", 1) for line in path.read_text().splitlines() if "=" in line)


def read_rows(path):
    with path.open(newline="") as stream:
        return list(csv.DictReader(stream))


def u32(data, offset):
    return struct.unpack_from(">I", data, offset)[0]


def signed32(value):
    return value if value < 0x80000000 else value - 0x100000000


def load_streams(ram, payload, library):
    """Index source-verified vertex streams by their captured runtime address."""
    bind = library.nexus_v1_relocated_scene_directory_bind
    bind.argtypes = [
        ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32, ctypes.c_uint32,
        ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32, ctypes.POINTER(ctypes.c_uint32),
    ]
    bind.restype = ctypes.c_int
    streams = {}
    pending = [ROOT]
    visited = set()
    while pending:
        address = pending.pop()
        if not address:
            continue
        require(address not in visited and address % 4 == 0
                and BASE <= address <= BASE + len(ram) - 36, "Invalid scene node")
        visited.add(address)
        offset = address - BASE
        mesh = u32(ram, offset + 24)
        pending.extend((u32(ram, offset + 28), u32(ram, offset + 32)))
        if not mesh:
            continue
        index = ctypes.c_uint32()
        status = bind(ram, len(ram), BASE, DIRECTORY, payload, len(payload),
                      mesh, ctypes.byref(index))
        require(status in (1, 2), "Invalid relocated directory or geometry")
        if status == 1:
            continue
        header = mesh - BASE
        count = struct.unpack_from(">H", ram, header + 4)[0]
        start = u32(ram, header + 8)
        entry = (count, index.value)
        require(start not in streams or streams[start] == entry, "Conflicting vertex stream")
        streams[start] = entry
    return streams


def load_groups(rows, streams):
    """Group observed vertex indices by source stream, matrix and output table."""
    groups = defaultdict(set)
    for row in rows:
        if int(row["vdp1_frame"]) != FRAME:
            continue
        pointer = int(row["address"], 16)
        for start, (count, _) in streams.items():
            if start <= pointer < start + count * 12 and (pointer - start) % 12 == 0:
                require(row["registers_available"] == "1"
                        and int(row["pc"], 16) == 0x0608ED2C
                        and int(row["r1"], 16) == pointer
                        and int(row["r5"], 16) == pointer, "Invalid vertex read snapshot")
                index = (pointer - start) // 12
                matrix = int(row["r4"], 16) - 32
                table = int(row["r7"], 16) - 4 * index
                groups[start, matrix, table].add(index)
                break
    return groups


def load_matrices(rows):
    """Recover complete matrices from the observed SH2 store sequence."""
    offsets = dict(zip(STORE_PCS, STORE_OFFSETS))
    candidates = defaultdict(list)
    pending = {}
    for row in rows:
        if int(row["vdp1_frame"]) != FRAME or int(row["caller_target"], 16) != 0x06088C72:
            continue
        pc = int(row["instruction_pc"], 16)
        if pc not in offsets:
            continue
        address = int(row["address"], 16)
        base = address - offsets[pc]
        if base not in range(0x06097114, 0x060971D4, 48):
            continue
        key = (row["sh2"], base)
        if pc == STORE_PCS[0]:
            require(key not in pending, "Overlapping matrix stores")
            pending[key] = []
        require(key in pending and pc == STORE_PCS[len(pending[key])],
                "Unexpected matrix store order")
        pending[key].append(signed32(int(row["value"], 16)))
        if len(pending[key]) == 12:
            words = [0] * 12
            for offset, value in zip(STORE_OFFSETS, pending.pop(key)):
                words[offset // 4] = value
            if words not in candidates[base]:
                candidates[base].append(words)
    require(not pending, "Incomplete matrix stores")
    return candidates


def load_table(rows):
    """Collect complete projected XY stores by destination address."""
    writes = defaultdict(set)
    pending = {}
    for row in rows:
        pc = int(row["instruction_pc"], 16)
        if int(row["vdp1_frame"]) != FRAME or pc not in (0x0608EDD2, 0x0608EE3E):
            continue
        cpu = row["sh2"]
        address = int(row["address"], 16)
        value = int(row["value"], 16)
        require(0 <= value <= 0xFFFF, "Invalid projected halfword")
        if pc == 0x0608EDD2:
            require(cpu not in pending, "Overlapping projected stores")
            pending[cpu] = (address, value)
        else:
            require(cpu in pending and pending[cpu][0] + 2 == address,
                    "Unexpected projected store order")
            start, high = pending.pop(cpu)
            writes[start].add((high << 16) | value)
    require(not pending, "Incomplete projected stores")
    return writes


def compare(ram, streams, groups, matrices, writes, library):
    project = library.nexus_v1_fixed_project
    project.argtypes = [ctypes.POINTER(ctypes.c_int32)] * 3
    project.restype = ctypes.c_int
    vector = ctypes.c_int32 * 3
    matrix = ctypes.c_int32 * 12
    xy = ctypes.c_int32 * 2
    results = []
    for (start, slot, table), indices in sorted(groups.items()):
        count, entry = streams[start]
        vertices = [
            struct.unpack_from(">3i", ram, start - BASE + 12 * i)
            for i in range(count)
        ]
        scores = []
        for words in matrices.get(slot, []):
            matches = 0
            for index in indices:
                output = xy()
                if project(vector(*vertices[index]), matrix(*words), output):
                    packed = ((output[0] & 0xFFFF) << 16) | (output[1] & 0xFFFF)
                    matches += packed in writes.get(table + 4 * index, ())
            scores.append(matches)
        best = max(scores, default=0)
        results.append((entry, len(indices), best, scores.count(best)))
    return results


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("capture", "lev01", "binder", "projector"):
        parser.add_argument("--" + name, type=Path, required=True)
    args = parser.parse_args()
    for name, digest in HASHES.items():
        checked_bytes(args.capture / name, digest)
    dgn = checked_bytes(args.lev01, DGN_HASH)
    ram = (args.capture / "wram-hi.bin").read_bytes()
    for kind in ("read", "write"):
        info = receipt(args.capture / f"sh2-memory-{kind}-trace-bundle.txt")
        require(info.get("bundle_complete") == "1" and info.get("trace_file_complete") == "1"
                and info.get("master_dropped") == "0" and info.get("slave_dropped") == "0",
                f"Incomplete {kind} trace")
    read_info = receipt(args.capture / "sh2-memory-read-trace-bundle.txt")
    require(read_info.get("register_snapshot_file_complete") == "1",
            "Incomplete register snapshots")
    write_info = receipt(args.capture / "sh2-memory-write-trace-bundle.txt")
    snapshots = read_rows(args.capture / "sh2-memory-read-register-snapshots.csv")
    reads = read_rows(args.capture / "sh2-memory-read-trace.csv")
    writes = read_rows(args.capture / "sh2-memory-write-trace.csv")
    require(len(snapshots) == int(read_info["register_snapshot_rows"])
            and len(reads) == int(read_info["trace_rows"])
            and len(writes) == int(write_info["trace_rows"]), "Trace row count mismatch")
    offset = struct.unpack_from(">H", dgn, 28)[0] * 2048
    size = struct.unpack_from(">H", dgn, 30)[0] * 2048
    payload = dgn[offset:offset + size]
    binder = ctypes.CDLL(str(args.binder.resolve()))
    projector = ctypes.CDLL(str(args.projector.resolve()))
    streams = load_streams(ram, payload, binder)
    groups = load_groups(snapshots, streams)
    results = compare(ram, streams, groups, load_matrices(writes), load_table(writes), projector)
    for entry, observed, best, ties in results:
        print(f"LEV01 entry {entry}: {best}/{observed} vertices, {ties} best candidates")
    for entry, expected in ((9, 117), (11, 39), (12, 24)):
        full = [row for row in results if row[0] == entry and row[1] == row[2]]
        require(full == [(entry, expected, expected, 1)],
                f"Entry {entry} did not match all {expected} vertices uniquely")
    print("Required full matches verified")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, KeyError, struct.error, csv.Error, AttributeError) as error:
        print(f"Verification failed: {error}", file=sys.stderr)
        sys.exit(1)
