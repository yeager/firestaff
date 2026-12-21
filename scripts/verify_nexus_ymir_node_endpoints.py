#!/usr/bin/env python3
"""Verify live endpoint selections across three pinned Ymir runs."""
import argparse
import csv
import ctypes
import hashlib
from pathlib import Path

READ_HASHES = {
    "sh2-memory-read-register-snapshots.csv": "5541b206a749d5a75abe06b4bc9a503358b8ea2a57f472c9a4c1396caa4814f3",
    "sh2-memory-read-trace-bundle.txt": "12d5824cdf3dfbf359d1e96126776f42f6ad4adccdc11f1d70e8f0b986bf8533",
}
WRITE_HASHES = {
    "sh2-memory-read-register-snapshots.csv": "092a3abd2cf9381199470cb308daddc3992d147a0d39b89ca8dc914567c03503",
    "sh2-memory-write-trace.csv": "23658f0d1184667ec183c921be9aea182401b662a7dc9b0c44f3d0a5af84f1a1",
    "sh2-memory-write-trace-bundle.txt": "874177ebda66c744021d105735332a460440cfa480f9461896c2ab16f474d465",
}

UPPER_HASHES = {
    "sh2-memory-read-register-snapshots.csv": "d7da6b601cef471e71c144d8965ceda64609c0f5f045ec9b660eafdecba4456f",
    "sh2-memory-read-trace-bundle.txt": "7693760fec35e5e23def77fcc58e81e10b2aba0a830a7bc6f7674c8128089f65",
}


def rows(directory, hashes, name):
    for filename, digest in hashes.items():
        if hashlib.sha256((directory / filename).read_bytes()).hexdigest() != digest:
            raise ValueError(f"Capture identity differs: {filename}")
    with (directory / name).open() as stream:
        return list(csv.DictReader(stream))


def signed(word):
    return ctypes.c_int32(int(word, 0)).value


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reads", type=Path)
    parser.add_argument("writes", type=Path)
    parser.add_argument("upper", type=Path)
    parser.add_argument("native_library", type=Path)
    args = parser.parse_args()
    reads = rows(args.reads, READ_HASHES, "sh2-memory-read-register-snapshots.csv")
    reads = [r for r in reads if int(r["instruction_pc"], 0) in (0x6089e40, 0x6089e42)]
    writes = rows(args.writes, WRITE_HASHES, "sh2-memory-write-trace.csv")
    lows = [r for r in writes if int(r["instruction_pc"], 0) == 0x6089e3e]
    highs = [r for r in writes if int(r["instruction_pc"], 0) == 0x6089e8c]
    narrow = rows(args.writes, WRITE_HASHES, "sh2-memory-read-register-snapshots.csv")
    upper = rows(args.upper, UPPER_HASHES, "sh2-memory-read-register-snapshots.csv")
    if len(reads) != 122 or any(len(r) != 61 for r in (lows, highs, narrow, upper)):
        raise ValueError("Unexpected capture length")
    lib = ctypes.CDLL(str(args.native_library.resolve()))
    native = lib.nexus_v1_scene_depth_store_endpoints
    native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int] + [ctypes.c_int32] * 4
    native.restype = ctypes.c_int
    node = lib.nexus_v1_scene_depth_store_node_endpoints
    node.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int]
    node.restype = ctypes.c_int
    ram = ctypes.create_string_buffer(0x100000)
    for i, (first, second, check, upper_read, low, high) in enumerate(
            zip(reads[::2], reads[1::2], narrow, upper, lows, highs)):
        if any(r["sh2"] != "master" for r in (first, second, check, upper_read, low, high)):
            raise ValueError("Unexpected CPU owner")
        if (int(first["instruction_pc"], 0), int(second["instruction_pc"], 0),
                int(low["address"], 0), int(high["address"], 0)) != (
                0x6089e40, 0x6089e42, 0x60970c0, 0x60970c4):
            raise ValueError("Unexpected endpoint sequence")
        if any(first[k] != check[k] for k in ("r2", "r4", "r5")):
            raise ValueError(f"Runs diverge at node {i}")
        a, b = signed(first["r4"]), signed(first["r5"])
        upper_a, upper_b = signed(upper_read["r5"]), signed(upper_read["r4"])
        upper_result = signed(high["value"])
        if int(upper_read["instruction_pc"], 0) != 0x6089e8e or signed(second["r5"]) != upper_a:
            raise ValueError(f"Upper runs diverge at node {i}")
        if min(a, b) != signed(low["value"]) or signed(first["r2"]) != min(a, b):
            raise ValueError(f"Lower selection differs at node {i}")
        if max(upper_a, upper_b) != upper_result or signed(upper_read["r1"]) != upper_result:
            raise ValueError(f"Upper selection differs at node {i}")
        if not native(ram, len(ram), 1, a, b, upper_a, upper_b):
            raise ValueError("Native selection failed")
        if (int.from_bytes(ram.raw[0x970c0:0x970c4], "big", signed=True),
                int.from_bytes(ram.raw[0x970c4:0x970c8], "big", signed=True)) != (
                signed(low["value"]), upper_result):
            raise ValueError(f"Native selection differs at node {i}")
        for offset, value in ((0x96930, b), (0x96960, a), (0x96934, upper_a), (0x96964, upper_b)):
            ctypes.memmove(ctypes.addressof(ram) + offset, (value & 0xffffffff).to_bytes(4, "big"), 4)
        if not node(ram, len(ram), 1) or (
                int.from_bytes(ram.raw[0x970c0:0x970c4], "big", signed=True),
                int.from_bytes(ram.raw[0x970c4:0x970c8], "big", signed=True)) != (
                signed(low["value"]), upper_result):
            raise ValueError(f"Native node selection differs at node {i}")
    print("PASS: 61 live lower and upper selections match native endpoint helpers")


if __name__ == "__main__":
    main()
