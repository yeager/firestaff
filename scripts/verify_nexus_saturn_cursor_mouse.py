#!/usr/bin/env python3
"""Check the retail mouse cursor arithmetic using captured Ymir report deltas."""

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


def verify(image_path, capture_dir, library):
    image = image_path.read_bytes()
    if hashlib.sha256(image).hexdigest() != DM_SHA256:
        raise ValueError("unrecognized DM.BIN")
    lib = ctypes.CDLL(str(library))
    bind = lib.nexus_v1_saturn_cursor_bind
    bind.argtypes = [ctypes.POINTER(Table), ctypes.POINTER(ctypes.c_uint8), ctypes.c_size_t]
    step = lib.nexus_v1_saturn_cursor_mouse_step
    step.argtypes = [ctypes.POINTER(Table), ctypes.c_int8, ctypes.c_int8,
                     ctypes.POINTER(Bounds), ctypes.POINTER(Cursor), ctypes.POINTER(ctypes.c_int)]
    table = Table()
    data = (ctypes.c_uint8 * len(image)).from_buffer_copy(image)
    if bind(ctypes.byref(table), data, len(image)) != 1:
        raise ValueError("retail cursor instructions differ")
    paths = (capture_dir / "port1/smpc-input-trace.csv",
             capture_dir / "port2/negative-smpc-input-trace.csv")
    samples = []
    for path in paths:
        with path.open(newline="") as stream:
            for row in csv.DictReader(stream):
                if row["peripheral_type"] == "shuttle_mouse":
                    dx, dy = int(row["value4"]), int(row["value5"])
                    if dx or dy:
                        if not (-128 <= dx <= 127 and -128 <= dy <= 127):
                            raise ValueError("report exceeds signed retail byte range")
                        samples.append((dx, dy))
    if samples != [(40, 0), (-15, 7)]:
        raise ValueError(f"unexpected captured movement: {samples}")
    bounds = Bounds(0, 0, 313 << 16, 219 << 16)
    cursor = Cursor(160 << 16, 112 << 16)
    x, y = cursor.x, cursor.y
    for dx, dy in samples:
        x = max(bounds.min_x, min(bounds.max_x, x + dx * 65536))
        y = max(bounds.min_y, min(bounds.max_y, y + dy * 65536))
        clipped = ctypes.c_int(-1)
        if not step(ctypes.byref(table), dx, dy, ctypes.byref(bounds),
                    ctypes.byref(cursor), ctypes.byref(clipped)):
            raise ValueError("native mouse step rejected")
        if (cursor.x, cursor.y, clipped.value) != (x, y, 0):
            raise ValueError("native mouse arithmetic differs")
    print("Verified retail mouse instructions and two report-delta arithmetic cases")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm_bin", type=Path)
    parser.add_argument("capture_directory", type=Path)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    with tempfile.TemporaryDirectory() as temp:
        library = Path(temp) / "cursor.so"
        flags = ["-dynamiclib"] if os.uname().sysname == "Darwin" else ["-shared", "-fPIC"]
        subprocess.run([os.environ.get("CC", "cc"), *flags, "-I", str(root / "include"),
                        str(root / "src/nexus/nexus_v1_saturn_cursor.c"), "-o", str(library)], check=True)
        verify(args.dm_bin, args.capture_directory, library)


if __name__ == "__main__":
    main()
