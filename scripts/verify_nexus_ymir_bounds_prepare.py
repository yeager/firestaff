#!/usr/bin/env python3
"""Replay local bounds preparation with the 61 live Ymir source addresses."""
import argparse
import csv
import ctypes
import hashlib
from pathlib import Path

from verify_nexus_scene_bounds_prepare_sh2 import BoundsMachine
from verify_nexus_title_camera_sh2 import BASE, CODE, DM_HASH

HASHES = {
    "wram-hi.bin": "68a7162dc7befd35f67d9f9d7e8e929dadcd961a7e9c52fa4a9e618bbdeca702",
    "sh2-memory-read-register-snapshots.csv": "8716afaa1cd2ae7e9aab7b3dd90db5d8e34b123864c2d73bbf5cbdd2bcf7e7a4",
    "sh2-memory-read-trace.csv": "bceefa904ceeffe366223e889216eabfaa8e78060e88d73bbb3e2f461a2f75e6",
    "sh2-memory-read-trace-bundle.txt": "88dbf2fc0bc4e2c1d6438033daf6f3bb7cb203e13aa7ff022b019f9a078d6191",
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("dumps", type=Path)
    parser.add_argument("native_library", type=Path)
    args = parser.parse_args()
    dm = args.dm.read_bytes()
    if hashlib.sha256(dm).hexdigest() != DM_HASH:
        raise ValueError("Retail program identity differs")
    for name, digest in HASHES.items():
        if hashlib.sha256((args.dumps / name).read_bytes()).hexdigest() != digest:
            raise ValueError(f"Capture identity differs: {name}")
    ram = (args.dumps / "wram-hi.bin").read_bytes()
    start, stop = 0x06089eac, 0x06089fe4
    if ram[start-BASE:stop-BASE] != dm[start-CODE:stop-CODE]:
        raise ValueError("Retail instructions differ")
    with (args.dumps / "sh2-memory-read-register-snapshots.csv").open() as stream:
        rows = list(csv.DictReader(stream))
    if len(rows) != 61:
        raise ValueError("Unexpected capture length")
    native = ctypes.CDLL(str(args.native_library.resolve())).nexus_v1_scene_bounds_prepare
    native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int] + [ctypes.c_uint32]*4
    native.restype = ctypes.c_int
    for row in rows:
        node, arg5, arg6, context = (int(row[f"r{i}"], 0) for i in range(4, 8))
        if row["sh2"] != "master" or int(row["instruction_pc"], 0) != 0x06089ec4 or \
                int(row["address"], 0) != node + 2:
            raise ValueError("Unexpected source read")
        machine = BoundsMachine(ram)
        machine.r[4:8] = [node, arg5, arg6, context]
        machine.r[15] = 0x060ff800
        machine.run(start, {stop})
        expected = bytearray(ram)
        for _, address, width, value in machine.stores:
            if not 0x060ff700 <= address < 0x060ff800:
                expected[address-BASE:address-BASE+width] = value.to_bytes(width, "big")
        dest = ctypes.create_string_buffer(ram, len(ram))
        if not native(dest, len(ram), 1, node, context, arg5, arg6) or dest.raw != expected:
            raise ValueError(f"Native bounds preparation differs for {node:08x}")
    print("PASS: 61 captured source nodes match retail bounds preparation")


if __name__ == "__main__":
    main()
