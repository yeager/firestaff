#!/usr/bin/env python3
"""Join observed Nexus scene nodes to retail Structure3 meshes by geometry."""
import argparse
import csv
import ctypes
import hashlib
import json
import struct
from collections import defaultdict
from pathlib import Path

from analyze_nexus_ymir_face_to_command import be16, be32, load_hashes

WRAM_BASE = 0x06000000


def signature(vertices, faces):
    # The loader changes the final four bytes of each face record.
    if len(vertices) % 12 or len(faces) % 12:
        raise ValueError("Invalid mesh span")
    return (len(vertices) // 12, len(faces) // 12, hashlib.sha256(vertices).digest(),
            hashlib.sha256(b"".join(faces[i:i + 8] for i in range(0, len(faces), 12))).digest())


def retail_index(data_dir, repo):
    expected = load_hashes(repo)
    index = defaultdict(list)
    for level in range(16):
        name = f"LEV{level:02d}.DGN"
        raw = (data_dir / name).read_bytes()
        if hashlib.sha256(raw).hexdigest() != expected.get(name):
            raise ValueError(f"{name} hash mismatch")
        base, size = be16(raw, 0x1C) * 2048, be16(raw, 0x1E) * 2048
        if not base or base + size > len(raw):
            raise ValueError(f"{name} invalid Structure3")
        count = be32(raw, base)
        if 4 + count * 4 > size:
            raise ValueError(f"{name} invalid directory")
        for entry in range(count):
            header = be32(raw, base + 4 + entry * 4)
            if header + 40 > size:
                raise ValueError(f"{name} invalid entry")
            h = base + header
            nv, nf = be16(raw, h + 4), be16(raw, h + 6)
            v, f = be32(raw, h + 8), be32(raw, h + 16)
            if v + nv * 12 > size or f + nf * 12 > size:
                raise ValueError(f"{name} invalid mesh")
            key = signature(raw[base + v:base + v + nv * 12],
                            raw[base + f:base + f + nf * 12])
            index[key].append((name, entry))
    return index


def native_matcher(library, data_dir):
    """Compare native results against the independently hashed Python index."""
    class Match(ctypes.Structure):
        _fields_ = [("count", ctypes.c_size_t), ("entry", ctypes.c_uint32)]

    lib = ctypes.CDLL(str(library.resolve()))
    match = lib.nexus_v1_scene_mesh_match
    match.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32,
                      ctypes.c_uint32, ctypes.c_void_p, ctypes.c_size_t,
                      ctypes.POINTER(Match)]
    match.restype = ctypes.c_int
    payloads = []
    for level in range(16):
        raw = (data_dir / f"LEV{level:02d}.DGN").read_bytes()
        offset, size = be16(raw, 0x1C) * 2048, be16(raw, 0x1E) * 2048
        payloads.append(raw[offset:offset + size])

    def compare(ram, mesh, expected):
        actual = []
        for level, payload in enumerate(payloads):
            result = Match()
            if not match(ram, len(ram), WRAM_BASE, mesh, payload, len(payload),
                         ctypes.byref(result)):
                raise ValueError(f"Native mesh framing rejected {mesh:#x} in level {level}")
            if result.count > 1:
                raise ValueError(f"Ambiguous native mesh in level {level}")
            if result.count:
                actual.append({"file": f"LEV{level:02d}.DGN", "entry": result.entry})
        if actual != expected:
            raise ValueError(f"Native mesh mismatch at {mesh:#x}: {actual} != {expected}")
    return compare


def analyze(dump, data_dir, repo, frame, bind_calls=False, native_library=None):
    index = retail_index(data_dir, repo)
    compare = native_matcher(native_library, data_dir) if native_library else None
    ram = (dump / "wram-hi.bin").read_bytes()
    receipt = dict(line.split("=", 1) for line in
                   (dump / "sh2-memory-read-trace-bundle.txt").read_text().splitlines() if "=" in line)
    if (receipt.get("bundle_complete") != "1" or receipt.get("master_dropped") != "0"
            or receipt.get("slave_dropped") != "0"):
        raise ValueError("Incomplete read trace")
    records, seen = [], set()
    calls = {}
    if bind_calls:
        write_receipt = dict(line.split("=", 1) for line in
                             (dump / "sh2-memory-write-trace-bundle.txt").read_text().splitlines()
                             if "=" in line)
        if (write_receipt.get("bundle_complete") != "1"
                or write_receipt.get("master_dropped") != "0"
                or write_receipt.get("slave_dropped") != "0"):
            raise ValueError("Incomplete write trace")
        with (dump / "sh2-memory-read-register-snapshots.csv").open() as stream:
            reads = [r for r in csv.DictReader(stream) if int(r["vdp1_frame"]) == frame
                     and r["sh2"] == "master"]
        with (dump / "sh2-memory-write-trace.csv").open() as stream:
            updates, copies = [], []
            for row in csv.DictReader(stream):
                if int(row["vdp1_frame"]) != frame or row["sh2"] != "master":
                    continue
                pc = int(row["instruction_pc"], 16)
                if (pc == 0x608D60E and int(row["caller_return_address"], 16) == 0x6089CC4
                        and row["width"] == "4"):
                    copies.append(int(row["address"], 16))
                if pc == 0x6089CD8 and int(row["address"], 16) == 0x6097110 and row["width"] == "4":
                    updates.append((row, copies))
                    copies = []
        previous = None
        cursor = 0
        for update, copies in updates:
            if cursor >= len(reads) or int(reads[cursor]["r13"], 16) != int(update["value"], 16):
                previous = int(update["value"], 16)
                continue
            read = reads[cursor]
            cursor += 1
            if (int(read["pc"], 16) != 0x6089C64 or read["registers_available"] != "1"
                    or int(read["address"], 16) != 0x6097110
                    or int(read["pr"], 16) != 0x6089C66
                    or int(read["r13"], 16) != int(update["value"], 16)):
                raise ValueError("Call and node update order differs")
            destination = int(read["r6"], 16)
            if destination not in range(0x6097114, 0x60971D4, 48):
                raise ValueError("Unexpected matrix destination")
            # The traversal and display copies use opposite slots in each pair.
            slot = (destination - 0x6097114) // 48
            display = 0x6097114 + (slot ^ 1) * 48
            if copies != list(range(display, display + 48, 4)):
                raise ValueError("Matrix copy does not match call destination")
            if previous is not None:
                calls.setdefault(previous, []).append(hex(display))
            previous = int(update["value"], 16)
        if cursor != len(reads):
            raise ValueError("Unmatched matrix calls")

    with (dump / "sh2-memory-read-register-snapshots.csv").open() as stream:
        for row in csv.DictReader(stream):
            if int(row["vdp1_frame"]) != frame:
                continue
            if bind_calls:
                continue
            node = int(row["r13"], 16)
            if (int(row["pc"], 16) != 0x6089B3A or row["registers_available"] != "1"
                    or int(row["address"], 16) != node + 12):
                raise ValueError("Unexpected node read")
            key = row["sh2"], node
            if key in seen:
                continue
            seen.add(key)
            records.append(node_record(node, row["sh2"], ram, index, calls.get(node, []), compare))
    if bind_calls:
        for node, destinations in calls.items():
            records.append(node_record(node, "master", ram, index, destinations, compare))
    return {"frame": frame, "nodes": records,
            "limits": "Node and mesh values are from capture-end WRAM. Face material bytes are excluded."}


def node_record(node, cpu, ram, index, destinations, compare=None):
    def span(address, length):
        offset = address - WRAM_BASE
        if offset < 0 or offset + length > len(ram):
            raise ValueError("Address outside WRAM")
        return ram[offset:offset + length]

    raw = span(node, 52)
    mesh = be32(raw, 24)
    record = {"cpu": cpu, "node": hex(node), "word_0": be16(raw, 0),
              "kind": be16(raw, 2), "mesh": hex(mesh),
              "translation": list(struct.unpack_from(">3i", raw, 12)),
              "child": hex(be32(raw, 32)), "matrix_destinations": destinations, "matches": []}
    try:
        header = span(mesh, 24)
        nv, nf = be16(header, 4), be16(header, 6)
        vertices = span(be32(header, 8), nv * 12)
        faces = span(be32(header, 16), nf * 12)
        record["matches"] = [{"file": name, "entry": entry}
                             for name, entry in index.get(signature(vertices, faces), [])]
    except ValueError:
        record["mesh_unavailable"] = True
        return record
    if compare:
        compare(ram, mesh, record["matches"])
    return record


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dump", type=Path)
    parser.add_argument("retail", type=Path)
    parser.add_argument("--repo", type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument("--frame", type=int, required=True)
    parser.add_argument("--bind-calls", action="store_true",
                        help="Join matrix calls at 0x06089c64 to preceding node updates at 0x06089cd8")
    parser.add_argument("--native-library", type=Path,
                        help="Verify native geometry matches against the retail index")
    args = parser.parse_args()
    print(json.dumps(analyze(args.dump, args.retail, args.repo, args.frame, args.bind_calls,
                             args.native_library), indent=2))


if __name__ == "__main__":
    main()
