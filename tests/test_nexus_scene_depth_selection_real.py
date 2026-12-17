#!/usr/bin/env python3
"""Compare SH-2 depth selection and bucket addresses across matching captures."""
import csv
import ctypes
import hashlib
import os
from pathlib import Path
import struct
import sys


def checked(path, expected):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != expected:
        raise ValueError(f"Unexpected SHA-256: {path}")
    return data


def rows(data):
    return list(csv.DictReader(data.decode().splitlines()))


def signed(word):
    return word - (1 << 32) if word >= 1 << 31 else word


def main():
    names = ("FIRESTAFF_NEXUS_DEPTH_SELECTED_BUNDLE",
             "FIRESTAFF_NEXUS_DEPTH_BOUNDS_BUNDLE",
             "FIRESTAFF_NEXUS_FACE_SELECTION_BUNDLE")
    if len(sys.argv) != 2 or not all(os.environ.get(n) for n in names):
        print("Nexus depth selection evidence not configured")
        return 77
    selected, bounds, linked = (Path(os.environ[n]) for n in names)
    filename = "sh2-memory-read-register-snapshots.csv"
    a = rows(checked(selected / filename,
        "e19c3ded2a1ed3c50baf3cea45eeac5be895ae59d7f81123dea46edcb81685b4"))
    b = rows(checked(bounds / filename,
        "ab2727c498fb2d9e00ebe75e9995e3a53e7b1122004fbbd60ac1c19b1f933209"))
    c = [r for r in rows(checked(linked / filename,
        "122a7f860cfea8eed9559cd18af09fd2d28358faad918bf1186b582e770c75d2"))
         if r["vdp1_frame"] == "1605"]
    ram = checked(selected / "wram-hi.bin",
        "2496f2354acb823198d311a8e80a9b848eb7069bfdf1ca9596b75b0e80706d79")
    assert len(a) == len(b) == len(c) == 138
    def word(address):
        return struct.unpack_from(">H", ram, address - 0x06000000)[0]
    def longword(address):
        return struct.unpack_from(">I", ram, address - 0x06000000)[0]
    lib = ctypes.CDLL(sys.argv[1])
    select = lib.nexus_v1_scene_depth_bucket
    select.argtypes = [ctypes.POINTER(ctypes.c_int32), ctypes.c_uint32, ctypes.c_int,
        ctypes.c_uint16, ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32,
        ctypes.c_uint32, ctypes.POINTER(ctypes.c_uint32)]
    select.restype = ctypes.c_int
    for x, y, z in zip(a, b, c):
        assert x["r9"] == y["r9"] == z["r9"]
        assert x["r4"] == y["r4"] == z["r4"]
        lo, hi = signed(int(y["r2"], 0)), signed(int(y["r3"], 0))
        total = signed(int(y["r1"], 0))
        # The trace gives the sum and extrema. Split the remaining sum into
        # two bounded values, preserving exactly the SH-2 reduction.
        remaining = total - lo - hi
        depths = (lo, hi, remaining // 2, remaining - remaining // 2)
        assert lo <= min(depths) and max(depths) <= hi and hi < 0
        face_flags = word(int(x["r9"], 0) + 8)
        state, sort = int(x["r4"], 0), int(x["r5"], 0)
        mode = longword(state + 40)
        choice = face_flags & 0x3000
        expected = (lo if mode == 1 or (not mode and choice == 0) else
                    hi if mode == 0x1001 or (not mode and choice == 0x1000)
                    else total >> 2)
        assert signed(int(x["r0"], 0)) == expected
        bucket = ctypes.c_uint32()
        assert select((ctypes.c_int32 * 4)(*depths), 0, 1, face_flags, mode,
            signed(longword(sort)), signed(longword(sort + 4)),
            longword(sort + 8), ctypes.byref(bucket))
        packet_base = int(z["r12"], 0) - int(z["r1"], 0) * 32
        table_delta = longword(state + 20) - longword(state + 24)
        assert packet_base + table_delta + bucket.value * 4 == int(z["r3"], 0)
    print("PASS: 138 captured depth selections and bucket addresses match")
    return 0


if __name__ == "__main__":
    sys.exit(main())
