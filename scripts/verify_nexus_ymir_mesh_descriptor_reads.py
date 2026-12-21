#!/usr/bin/env python3
"""Verify the retained SH-2 mesh descriptor reads against retail LEV00 and WRAM."""

import argparse
import ctypes
import csv
import hashlib
from pathlib import Path

HASHES = {
    "wram-hi.bin": "68a7162dc7befd35f67d9f9d7e8e929dadcd961a7e9c52fa4a9e618bbdeca702",
    "sh2-memory-read-register-snapshots.csv": "8716afaa1cd2ae7e9aab7b3dd90db5d8e34b123864c2d73bbf5cbdd2bcf7e7a4",
    "sh2-memory-read-trace.csv": "bceefa904ceeffe366223e889216eabfaa8e78060e88d73bbb3e2f461a2f75e6",
    "sh2-memory-read-trace-bundle.txt": "88dbf2fc0bc4e2c1d6438033daf6f3bb7cb203e13aa7ff022b019f9a078d6191",
}
LEVEL_HASH = "24e3b3cdf2496b53f489df456d822ba85593a67325f90dd414c6af26bf683d9a"
RAM_BASE = 0x06000000
DIRECTORY = 0x060D0564


def checked(path, expected):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != expected:
        raise ValueError(f"Unexpected SHA-256: {path}")
    return data


def word(data, offset, size):
    if offset < 0 or offset + size > len(data):
        raise ValueError("Out-of-range data")
    return int.from_bytes(data[offset:offset + size], "big")


def verify(dump, level, native_library=None):
    files = {name: checked(dump / name, digest) for name, digest in HASHES.items()}
    retail = checked(level, LEVEL_HASH)
    ram = files["wram-hi.bin"]
    block = word(retail, 0x1C, 2) * 2048
    size = word(retail, 0x1E, 2) * 2048
    payload = retail[block:block + size]
    count = word(payload, 0, 4)
    if count != 19 or word(ram, DIRECTORY - RAM_BASE, 4) != count:
        raise ValueError("Unexpected directory")
    entries = {}
    spans = []
    material_bases = set()
    for index in range(count):
        offset = word(payload, 4 + 4 * index, 4)
        address = DIRECTORY + offset
        if word(ram, DIRECTORY - RAM_BASE + 4 + 4 * index, 4) != address:
            raise ValueError("Directory relocation mismatch")
        src = payload[offset:offset + 24]
        dst = ram[address - RAM_BASE:address - RAM_BASE + 24]
        if len(src) != 24 or len(dst) != 24:
            raise ValueError("Incomplete header")
        if (word(dst, 0, 2) != (word(src, 0, 2) + 0x2000) & 0xFFFF
                or dst[2:8] != src[2:8]):
            raise ValueError("Header words differ")
        for field in (8, 12, 16, 20):
            pointer = word(src, field, 4)
            if word(dst, field, 4) != (DIRECTORY + pointer if pointer else 0):
                raise ValueError("Header pointer differs")
        vertices = word(src, 4, 2)
        vertex_offset = word(src, 8, 4)
        length = vertices * 12
        if vertex_offset + length > size or (
                ram[DIRECTORY - RAM_BASE + vertex_offset:
                    DIRECTORY - RAM_BASE + vertex_offset + length]
                != payload[vertex_offset:vertex_offset + length]):
            raise ValueError("Retail vertex stream differs")
        spans.extend(((offset, 24), (vertex_offset, length)))
        face_offset, faces = word(src, 16, 4), word(src, 6, 2)
        if face_offset + faces * 12 > size:
            raise ValueError("Invalid face span")
        spans.append((face_offset, faces * 12))
        for face in range(faces):
            pos = face_offset + face * 12
            source = payload[pos:pos + 12]
            actual = ram[DIRECTORY - RAM_BASE + pos:DIRECTORY - RAM_BASE + pos + 12]
            if len(actual) != 12 or source[:10] != actual[:10]:
                raise ValueError("Retail face geometry differs")
            flags, material = word(source, 8, 2), word(source, 10, 2)
            delta = (word(actual, 10, 2) - material) & 0xFFFF
            if flags & 0xC000 == 0x4000 and not material & 0x0800:
                material_bases.add(delta)
            elif delta:
                raise ValueError("Unexpected unrelocated material")
        entries[address] = index

    if len(material_bases) != 1:
        raise ValueError("Ambiguous material base")
    if native_library:
        library = ctypes.CDLL(str(native_library.resolve()))
        relocate = library.nexus_v1_scene_directory_relocate_materials
        relocate.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32,
                             ctypes.c_uint16, ctypes.c_uint16, ctypes.c_void_p, ctypes.c_size_t]
        relocate.restype = ctypes.c_int
        output = ctypes.create_string_buffer(size)
        if not relocate(payload, size, DIRECTORY, 0x2000, material_bases.pop(), output, size):
            raise ValueError("Native relocation failed")
        for offset, length in spans:
            start = DIRECTORY - RAM_BASE + offset
            if output.raw[offset:offset + length] != ram[start:start + length]:
                raise ValueError(f"Native relocation differs at payload offset {offset:#x}")

    rows = list(csv.DictReader(files["sh2-memory-read-register-snapshots.csv"].decode().splitlines()))
    reads = list(csv.DictReader(files["sh2-memory-read-trace.csv"].decode().splitlines()))
    receipt = dict(line.split("=", 1) for line in
                   files["sh2-memory-read-trace-bundle.txt"].decode().splitlines() if "=" in line)
    if (len(rows) != 61 or len(reads) != len(rows)
            or receipt.get("bundle_complete") != "1"
            or receipt.get("master_dropped") != "0" or receipt.get("slave_dropped") != "0"
            or receipt.get("register_snapshot_file_complete") != "1"
            or int(receipt["trace_rows"]) != len(rows)):
        raise ValueError("Unexpected read count")
    observed = set()
    other = set()
    for row, read in zip(rows, reads):
        number = lambda key: int(row[key], 0)
        if (any(row[key] != read[key] for key in
                ("sh2", "origin", "vdp1_frame", "instruction_pc", "address", "width"))
                or int(read["caller_target"], 0) != 0x06089EAC
                or int(read["caller_return_address"], 0) != 0x06089D7C
                or row["sh2"] != "master" or row["origin"] != "cpu" or row["width"] != "2"
                or row["registers_available"] != "1" or number("instruction_pc") != 0x06089EC4
                or number("address") != number("r4") + 2
                or number("r10") != number("r4")
                or number("r3") != 0x06096880 or number("r7") != 0x060969AC):
            raise ValueError("Unexpected descriptor read")
        if number("r4") in entries:
            observed.add(entries[number("r4")])
        else:
            other.add(number("r4"))
    if observed != set(range(19)) - {4}:
        raise ValueError("Unexpected observed retail entries")
    if other != {0x0606A514, 0x0606A53C}:
        raise ValueError("Unexpected non-directory descriptors")
    native = ", native relocation matches" if native_library else ""
    print(f"PASS: {len(rows)} descriptor reads, {len(observed)} retail entries, "
          f"{count} relocated headers and vertex streams{native}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dump", type=Path)
    parser.add_argument("level", type=Path)
    parser.add_argument("--native-library", type=Path)
    args = parser.parse_args()
    try:
        verify(args.dump, args.level, args.native_library)
    except (OSError, ValueError, KeyError) as error:
        parser.exit(1, f"Verification failed: {error}\n")
