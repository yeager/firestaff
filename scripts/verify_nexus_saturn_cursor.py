#!/usr/bin/env python3
"""Replay Ymir's retail pad-controlled cursor writes with the native cursor."""

import argparse
import csv
import ctypes
import hashlib
import os
from pathlib import Path
import subprocess
import tempfile

DM_SHA256 = "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124"


class Table(ctypes.Structure):
    _fields_ = [("direction", (ctypes.c_int32 * 2) * 16), ("bound", ctypes.c_int)]


class Cursor(ctypes.Structure):
    _fields_ = [("x", ctypes.c_int32), ("y", ctypes.c_int32)]


class Bounds(ctypes.Structure):
    _fields_ = [(name, ctypes.c_int32) for name in ("min_x", "min_y", "max_x", "max_y")]


def require(condition, message):
    if not condition:
        raise ValueError(message)


def csv_rows(path):
    with path.open(newline="") as stream:
        return list(csv.DictReader(stream))


def receipt(path):
    data = dict(line.split("=", 1) for line in path.read_text().splitlines() if "=" in line)
    require(data.get("bundle_complete") == "1" and data.get("master_dropped") == "0",
            "incomplete trace bundle")
    return data


def verify(image_path, directory, library):
    image = image_path.read_bytes()
    require(hashlib.sha256(image).hexdigest() == DM_SHA256, "unrecognized DM.BIN")
    ram = (directory / "wram-hi.bin").read_bytes()
    require(len(ram) == 0x100000, "unexpected WRAM size")
    require(ram[0x4877c:0x487fc] == image[0x3877c:0x387fc],
            "runtime direction table differs from retail source")
    require(ram[0x873b4:0x873c2] == bytes.fromhex("354d030a001a410a421a000b203d"),
            "runtime fixed-point multiply helper differs")
    values = [int.from_bytes(ram[o:o + 4], "big", signed=True)
              for o in (0x645e8, 0x645ec, 0x645f0, 0x645f4)]
    bounds = Bounds(*values)
    require(values == [0, 0, 313 << 16, 219 << 16],
            "captured gameplay cursor bounds differ")
    lib = ctypes.CDLL(str(library))
    screen_bounds = lib.nexus_v1_saturn_cursor_screen_bounds
    screen_bounds.argtypes = [ctypes.c_int, ctypes.POINTER(Bounds)]
    position = lib.nexus_v1_saturn_cursor_host_position
    position.argtypes = [ctypes.c_int, ctypes.c_int, ctypes.c_int,
                         ctypes.POINTER(ctypes.c_int), ctypes.POINTER(ctypes.c_int)]
    native = Bounds()
    require(screen_bounds(224, ctypes.byref(native)) == 1 and
            [native.min_x, native.min_y, native.max_x, native.max_y] == values,
            "native host bounds differ from captured bounds")
    indexed = Bounds()
    require(screen_bounds(200, ctypes.byref(indexed)) == 1 and
            indexed.max_y == 199 << 16 and
            screen_bounds(201, ctypes.byref(indexed)) == 0,
            "indexed bounds or invalid height mismatch")
    x, y = ctypes.c_int(-1), ctypes.c_int(-1)
    require(position(224, 10, 6, ctypes.byref(x), ctypes.byref(y)) == 1 and
            (x.value, y.value) == (10, 6) and
            position(224, 319, 223, ctypes.byref(x), ctypes.byref(y)) == 1 and
            (x.value, y.value) == (313, 219) and
            position(200, 319, 199, ctypes.byref(x), ctypes.byref(y)) == 1 and
            (x.value, y.value) == (313, 199) and
            position(224, 320, 0, ctypes.byref(x), ctypes.byref(y)) == 0 and
            (x.value, y.value) == (313, 199), "host cursor mapping mismatch")
    read_receipt = receipt(directory / "sh2-memory-read-trace-bundle.txt")
    write_receipt = receipt(directory / "sh2-memory-write-trace-bundle.txt")
    reads = csv_rows(directory / "sh2-memory-read-register-snapshots.csv")
    writes = csv_rows(directory / "sh2-memory-write-trace.csv")
    require(len(reads) == int(read_receipt["trace_rows"]) and
            len(writes) == int(write_receipt["trace_rows"]), "trace row count mismatch")
    require(len(reads) % 2 == 0, "unpaired table reads")
    samples = []
    for first, second in zip(reads[::2], reads[1::2]):
        direction, scalar = int(first["r9"], 0), int(first["r5"], 0)
        require(first["instruction_pc"] == "0x6034faa" and
                second["instruction_pc"] == "0x6034fb8" and
                first["registers_available"] == second["registers_available"] == "1" and
                int(second["r5"], 0) == scalar and
                int(first["address"], 0) == 0x604877c + direction * 8 and
                int(second["address"], 0) == 0x6048780 + direction * 8,
                "unexpected table read context")
        samples.append((direction, scalar))
    groups, group = [], {}
    for row in writes:
        pc, value = int(row["instruction_pc"], 0), int(row["value"], 0)
        if pc == 0x6010cde:
            group["before_x"] = value
        elif pc == 0x6010ce6:
            group["before_y"] = value
        elif pc == 0x6034fb0:
            group["after_x"] = value
        elif pc == 0x6034fbe:
            group["after_y"] = value
            groups.append(group)
            group = {}
    require(set(group) == {"before_x", "before_y"} and
            len(groups) == len(samples) and groups, "unpaired cursor writes")
    bind = lib.nexus_v1_saturn_cursor_bind
    bind.argtypes = [ctypes.POINTER(Table), ctypes.POINTER(ctypes.c_uint8), ctypes.c_size_t]
    step = lib.nexus_v1_saturn_cursor_step
    step.argtypes = [ctypes.POINTER(Table), ctypes.c_uint, ctypes.c_int32,
                     ctypes.POINTER(Bounds), ctypes.POINTER(Cursor), ctypes.POINTER(ctypes.c_int)]
    table = Table()
    data = (ctypes.c_uint8 * len(image)).from_buffer_copy(image)
    require(bind(ctypes.byref(table), data, len(image)) == 1, "native table binding failed")
    previous = None
    for i, ((direction, scalar), group) in enumerate(zip(samples, groups)):
        if i == 0:
            require(direction == 0, "initial sample has no recorded starting cursor")
            previous = (group["after_x"], group["after_y"])
        else:
            require((group.get("before_x"), group.get("before_y")) == previous,
                    f"cursor restoration mismatch at sample {i}")
        cursor = Cursor(*previous)
        clipped = ctypes.c_int()
        require(step(ctypes.byref(table), direction, scalar, ctypes.byref(bounds),
                     ctypes.byref(cursor), ctypes.byref(clipped)) == 1,
                f"native step rejected sample {i}")
        actual = (group["after_x"], group["after_y"])
        require((cursor.x, cursor.y) == actual, f"cursor differs at sample {i}")
        previous = actual
    require((group["before_x"], group["before_y"]) == previous,
            "final cursor restoration mismatch")
    print(f"Verified {len(samples)} retail cursor steps against Ymir")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm_bin", type=Path)
    parser.add_argument("trace_directory", type=Path)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    with tempfile.TemporaryDirectory() as temp:
        library = Path(temp) / "cursor.so"
        flags = ["-dynamiclib"] if os.uname().sysname == "Darwin" else ["-shared", "-fPIC"]
        subprocess.run([os.environ.get("CC", "cc"), *flags, "-I", str(root / "include"),
                        str(root / "src/nexus/nexus_v1_saturn_cursor.c"),
                        "-o", str(library)], check=True)
        verify(args.dm_bin, args.trace_directory, library)


if __name__ == "__main__":
    main()
