#!/usr/bin/env python3
"""Check RAM batch wiring against the vertex helper using captured scene inputs."""
import argparse
import csv
import ctypes
import hashlib
from pathlib import Path
import struct

BASE = 0x06000000
HASHES = {
    "wram-hi.bin": "58fe3672bf632710c980f17615672ef265ebd67f388c89769e377e2100d87fda",
    "sh2-memory-read-register-snapshots.csv": "17e9be40d97124d25ab74a8e7b2740b8d76f31bda0ac11650e8f71fde5a38b4f",
    "sh2-memory-read-trace-bundle.txt": "c4dde96e034fdef37286f2d2dbf8afe67296d0c72606936ac2a95365be146509",
}


class Workspace(ctypes.Structure):
    _fields_ = [("xyz", ctypes.c_int32 * 3), ("written", ctypes.c_uint)]


class Screen(ctypes.Structure):
    _fields_ = [("workspace", Workspace), ("screen", ctypes.c_uint16 * 2),
                ("screen_written", ctypes.c_uint)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path)
    parser.add_argument("library", type=Path)
    args = parser.parse_args()
    for name, digest in HASHES.items():
        if hashlib.sha256((args.capture / name).read_bytes()).hexdigest() != digest:
            raise ValueError(f"Capture identity differs: {name}")
    source = (args.capture / "wram-hi.bin").read_bytes()
    with (args.capture / "sh2-memory-read-register-snapshots.csv").open() as stream:
        reads = list(csv.DictReader(stream))
    lib = ctypes.CDLL(str(args.library.resolve()))
    single = lib.nexus_v1_scene_screen_vertex
    single.argtypes = [ctypes.POINTER(ctypes.c_int32)] * 2 + [ctypes.c_int32] * 6 + [ctypes.POINTER(Screen)]
    batch = lib.nexus_v1_scene_bounds_project_vertices
    batch.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int, ctypes.c_uint32, ctypes.c_uint32]
    groups = []
    for row in reads:
        if row["sh2"] != "master" or int(row["instruction_pc"], 0) != 0x608ed2c:
            continue
        matrix = int(row["r4"], 0) - 32 - BASE
        vertex = int(row["r5"], 0) - BASE
        bounds = tuple(ctypes.c_int32(int(row[f"r{i}"], 0)).value for i in (13, 14, 11, 12, 9, 10))
        if not (0 <= matrix <= len(source)-48 and 0 <= vertex <= len(source)-12):
            raise ValueError("Unmapped captured input")
        key = (matrix, bounds)
        if not groups or groups[-1][0] != key or len(groups[-1][1]) >= 32:
            groups.append((key, []))
        groups[-1][1].append(vertex)
    ram = ctypes.create_string_buffer(0x100000)
    def put(offset, data):
        ctypes.memmove(ctypes.addressof(ram) + offset, data, len(data))
    def word(offset, value):
        put(offset, struct.pack(">I", value & 0xffffffff))
    node, context, mat, params = 0xff000, 0xff080, 0xff100, 0xff140
    points, screen, camera = 0xff400, 0xffa00, 0xffc00
    tested = rejected = 0
    for (matrix, bounds), vertices in groups:
        # Keep each buffer disjoint even for the longest captured group.
        if len(vertices) > 32:
            raise ValueError("Batch exceeds verification workspace")
        for off, value in ((0, len(vertices)), (12, BASE+points), (24, BASE+camera), (28, BASE+screen)):
            word(node+off, value)
        for off, value in ((20, BASE+params+16), (24, BASE+params+8),
                           (28, BASE+params), (68, BASE+mat)):
            word(context+off, value)
        put(mat, source[matrix:matrix+48])
        for off, value in enumerate(bounds):
            word(params+4*off, value)
        expected_screen = bytearray(b"\xa5" * (4*len(vertices)))
        expected_camera = bytearray(b"\xa5" * (12*len(vertices)))
        put(screen, bytes(expected_screen))
        put(camera, bytes(expected_camera))
        supported = True
        for i, vertex in enumerate(vertices):
            put(points+12*i, source[vertex:vertex+12])
            m = (ctypes.c_int32*12)(*struct.unpack_from(">12i", source, matrix))
            v = (ctypes.c_int32*3)(*struct.unpack_from(">3i", source, vertex))
            out = Screen()
            if not single(m, v, *bounds, ctypes.byref(out)):
                supported = False
                continue
            for j in range(3):
                if out.workspace.written & (1 << j):
                    struct.pack_into(">I", expected_camera, 12*i+4*j, out.workspace.xyz[j] & 0xffffffff)
            for j in range(2):
                if out.screen_written & (1 << j):
                    struct.pack_into(">H", expected_screen, 4*i+2*j, out.screen[j])
        before_screen = ram.raw[screen:screen+len(expected_screen)]
        before_camera = ram.raw[camera:camera+len(expected_camera)]
        ok = batch(ram, len(ram), 1, BASE+node, BASE+context)
        if bool(ok) != supported:
            raise ValueError("Batch acceptance differs")
        if supported:
            if (ram.raw[screen:screen+len(expected_screen)] != expected_screen or
                    ram.raw[camera:camera+len(expected_camera)] != expected_camera):
                raise ValueError("Batch writes differ")
            tested += len(vertices)
        else:
            if (ram.raw[screen:screen+len(expected_screen)] != before_screen or
                    ram.raw[camera:camera+len(expected_camera)] != before_camera):
                raise ValueError("Rejected batch changed outputs")
            rejected += len(vertices)
    # Invalid ownership and overlapping outputs must be rejected atomically.
    for verified, screen_pointer in ((0, BASE+screen), (1, BASE+points), (1, BASE+camera)):
        word(node+28, screen_pointer)
        before = ram.raw
        if batch(ram, len(ram), verified, BASE+node, BASE+context) or ram.raw != before:
            raise ValueError("Invalid batch changed RAM")
    if tested == 0:
        raise ValueError("No vertices verified")
    print(f"PASS: {tested} captured vertices, {rejected} unsupported batch vertices")
    print("Inputs use the final captured RAM image and live register arguments.")


if __name__ == "__main__":
    main()
