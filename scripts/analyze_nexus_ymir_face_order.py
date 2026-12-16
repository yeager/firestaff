#!/usr/bin/env python3
"""Compare native face ordering with complete Ymir primitive-builder writes."""
import argparse
import csv
import ctypes
import json
from pathlib import Path
import struct

INITIAL = (0x608f366, 0x608f36a, 0x608f36e, 0x608f372)
REORDER = {0x608f3ae, 0x608f3b0, 0x608f3b6, 0x608f3b8,
           0x608f3da, 0x608f3dc, 0x608f3e2, 0x608f3e4,
           0x608f404, 0x608f406, 0x608f40c, 0x608f40e,
           0x608f43e, 0x608f440, 0x608f442, 0x608f444}


def require(condition, message):
    if not condition:
        raise ValueError(message)


def analyze(dump, library):
    fields = {}
    for line in (dump / "sh2-memory-write-trace-bundle.txt").read_text().splitlines():
        key, value = line.split("=", 1)
        require(key not in fields, "Duplicate receipt field")
        fields[key] = value
    require(fields.get("format") in ("ymir-sh2-memory-write-trace-bundle-v1",
                                      "ymir-sh2-memory-write-trace-bundle-v2")
            and fields.get("trace_file_complete") == "1"
            and fields.get("bundle_complete") == "1"
            and fields.get("master_dropped") == "0" and fields.get("slave_dropped") == "0",
            "Incomplete write trace")
    memory = (dump / "wram-hi.bin").read_bytes()
    require(len(memory) == 0x100000, "Unexpected high WRAM size")
    bounds = struct.unpack_from(">4i", memory, 0x97450)
    lib = ctypes.CDLL(str(library.resolve()))
    lib.nexus_v1_fixed_face_order.argtypes = [
        ctypes.POINTER(ctypes.c_uint32), ctypes.POINTER(ctypes.c_int32),
        ctypes.POINTER(ctypes.c_uint32)]
    lib.nexus_v1_fixed_face_order.restype = ctypes.c_int
    bounds_arg = (ctypes.c_int32 * 4)(*bounds)
    active, groups = {}, []
    rows = 0
    with (dump / "sh2-memory-write-trace.csv").open(newline="") as stream:
        for row in csv.DictReader(stream):
            rows += 1
            if row["caller_target"] != "0x608f040":
                continue
            pc = int(row.get("pc") or row["instruction_pc"], 0)
            cpu = row["sh2"]
            address, value = int(row["address"], 0), int(row["value"], 0)
            if pc == INITIAL[0]:
                group = {"base": address, "frame": int(row["vdp1_frame"]),
                         "initial": [], "actual": {}, "updates": []}
                active[cpu] = group
                groups.append(group)
            if cpu not in active or pc not in INITIAL and pc not in REORDER:
                continue
            group = active[cpu]
            require(int(row["vdp1_frame"]) == group["frame"] and row["width"] == "4",
                    "Unexpected face write")
            if pc in INITIAL:
                i = len(group["initial"])
                require(i < 4 and pc == INITIAL[i] and address == group["base"] + 4 * i,
                        "Unexpected initial corner order")
                group["initial"].append(value)
            else:
                require(len(group["initial"]) == 4 and address in
                        range(group["base"], group["base"] + 16, 4), "Unexpected reorder")
                group["updates"].append(pc)
            group["actual"][address] = value
    require(rows == int(fields["trace_rows"]) and groups, "Incomplete trace rows")
    changed = horizontal = 0
    for group in groups:
        require(len(group["initial"]) == 4 and len(group["updates"]) in (0, 4),
                "Incomplete face writes")
        out = (ctypes.c_uint32 * 4)()
        status = lib.nexus_v1_fixed_face_order(
            (ctypes.c_uint32 * 4)(*group["initial"]), bounds_arg, out)
        actual = [group["actual"].get(group["base"] + 4 * i) for i in range(4)]
        require(status in (0, 1) and list(out) == actual,
                "Native ordering mismatch at frame " + str(group["frame"]))
        changed += actual != group["initial"]
        horizontal += status == 0
    return {"bounds": bounds, "faces": len(groups), "changed": changed,
            "horizontal": horizontal,
            "limits": "Bounds are taken from the final WRAM dump. This verifies the "
                      "captured builder writes, not rasterization or scene ownership."}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dump", type=Path, required=True)
    parser.add_argument("--library", type=Path, required=True)
    args = parser.parse_args()
    try:
        print(json.dumps(analyze(args.dump, args.library), indent=2))
    except (ValueError, KeyError, OSError, struct.error) as error:
        parser.exit(1, str(error) + "\n")


if __name__ == "__main__":
    main()
