#!/usr/bin/env python3
"""Compare normalized native collision probes with live Ymir stores."""

import argparse
import csv
import ctypes
import hashlib
import struct
from pathlib import Path


def require(condition, message):
    if not condition:
        raise ValueError(message)


def verify(directory, dm_path, library):
    bundle = dict(
        line.split("=", 1)
        for line in (directory / "sh2-memory-write-trace-bundle.txt").read_text().splitlines()
        if "=" in line
    )
    require(
        bundle.get("bundle_complete") == bundle.get("trace_file_complete") == "1"
        and bundle.get("master_dropped") == bundle.get("slave_dropped") == "0",
        "Incomplete write trace",
    )
    dm = dm_path.read_bytes()
    require(
        hashlib.sha256(dm).hexdigest()
        == "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124",
        "Unexpected retail DM.BIN",
    )
    pcs = (0x601975A, 0x601975C, 0x601978C, 0x6019794,
           0x6019798, 0x601979C, 0x60197AA, 0x60197B0)
    normalizers = (0x60197EC, 0x6019816, 0x601981C,
                   0x6019836, 0x6019862, 0x6019868)
    groups = []
    with (directory / "sh2-memory-write-trace.csv").open(newline="") as source:
        count = 0
        for row in csv.DictReader(source):
            count += 1
            pc = int(row["instruction_pc"], 0)
            if pc == pcs[0]:
                groups.append({
                    "caller": int(row["caller_return_address"], 0),
                    "frame": row["vdp1_frame"], "stores": {}, "normal": [],
                })
            if not groups or pc not in pcs + normalizers:
                continue
            group = groups[-1]
            require(row["sh2"] == "master" and row["origin"] == "cpu"
                    and row["vdp1_frame"] == group["frame"], "Unexpected writer")
            address, value, width = (int(row[key], 0) for key in ("address", "value", "width"))
            if pc in pcs:
                require(pc not in group["stores"], "Duplicate vector store")
                group["stores"][pc] = (address, value)
            else:
                group["normal"].append((address, value, width))
        require(count == int(bundle["trace_rows"]), "Truncated trace")
    groups = [group for group in groups if group["caller"] == 0x60191EE]
    require(groups and len(groups) % 5 == 0, "Incomplete probe groups")
    lib = ctypes.CDLL(str(library.resolve()))
    place = lib.nexus_v1_saturn_collision_probe_placement
    place.argtypes = [
        ctypes.c_char_p, ctypes.c_size_t, ctypes.c_uint8, ctypes.c_uint8,
        ctypes.c_char_p, ctypes.c_size_t, ctypes.c_uint16, ctypes.c_int32,
        ctypes.c_uint, ctypes.c_void_p, ctypes.c_size_t,
    ]
    place.restype = ctypes.c_int
    for start in range(0, len(groups), 5):
        batch = groups[start:start + 5]
        require(len({group["frame"] for group in batch}) == 1, "Unpaired probes")
        for group in batch:
            require(set(group["stores"]) == set(pcs), "Missing vector stores")
        center = batch[2]["stores"]
        angle, scale = center[pcs[1]][1], ctypes.c_int32(center[pcs[0]][1]).value
        for index, group in enumerate(batch):
            stores = group["stores"]
            x, z = stores[pcs[4]][1] & 0xFFFF, stores[pcs[5]][1] & 0xFFFF
            ox, oz = stores[pcs[2]][1], stores[pcs[3]][1]
            require((x, z, ox, oz) == (
                center[pcs[4]][1] & 0xFFFF, center[pcs[5]][1] & 0xFFFF,
                center[pcs[2]][1], center[pcs[3]][1],
            ), "Probe origins differ")
            record = struct.pack(">HH4xII", x, z, ox, oz)
            dest = stores[pcs[6]][0] - 8
            require(stores[pcs[7]][0] == dest + 12, "Vector destination differs")
            expected = bytearray(struct.pack(
                ">HH4xII", x, z, stores[pcs[6]][1], stores[pcs[7]][1],
            ))
            for address, value, width in group["normal"]:
                require(dest <= address and address + width <= dest + 16,
                        "Unexpected normalization store")
                expected[address - dest:address - dest + width] = value.to_bytes(width, "big")
            output = ctypes.create_string_buffer(16)
            status = place(record, 16, 64, 64, dm, len(dm), angle, scale,
                           index, output, 16)
            require(status >= 0 and output.raw[:4] == expected[:4]
                    and output.raw[8:] == expected[8:],
                    f"Placement mismatch in frame {group['frame']}, probe {index}")
    return len(groups)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("trace", "dm", "library"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    print(f"Verified {verify(args.trace, args.dm, args.library)} live probe placements")


if __name__ == "__main__":
    main()
