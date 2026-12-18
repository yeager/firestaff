#!/usr/bin/env python3
"""Compare the source's fixed collision response with Ymir dispatch writes."""

import argparse
import csv
import ctypes
from pathlib import Path


def require(condition, message):
    if not condition:
        raise ValueError(message)


def receipt(directory, kind):
    data = dict(line.split("=", 1) for line in
                (directory / f"sh2-memory-{kind}-trace-bundle.txt").read_text().splitlines()
                if "=" in line)
    require(data.get("bundle_complete") == data.get("trace_file_complete") == "1"
            and data.get("master_dropped") == data.get("slave_dropped") == "0",
            "Incomplete trace")
    return data


def verify(dispatch, responses, library):
    written, read = receipt(dispatch, "write"), receipt(responses, "read")
    require(read.get("register_snapshot_file_complete") == "1"
            and int(read["instruction_pc"], 0) == 0x6019442, "Unexpected response trace")
    lib = ctypes.CDLL(str(library.resolve()))
    fixed = lib.nexus_v1_saturn_collision_fixed_response
    fixed.argtypes = [ctypes.c_uint, ctypes.POINTER(ctypes.c_uint16),
                      ctypes.c_size_t, ctypes.POINTER(ctypes.c_uint32)]
    fixed.restype = ctypes.c_int
    base = 0x60FFE70
    # Some words are retained from earlier calls. Require observed writes
    # before using them instead of inventing values for missing slots.
    stack = [None] * 48
    groups, current = [], None
    with (dispatch / "sh2-memory-write-trace.csv").open(newline="") as source:
        count = 0
        for row in csv.DictReader(source):
            count += 1
            pc, address, width, value = (int(row[key], 0) for key in
                                        ("instruction_pc", "address", "width", "value"))
            if pc == 0x6019190:
                require(row["sh2"] == "master" and row["origin"] == "cpu"
                        and address == base + 16, "Unexpected call")
                current = {"frame": row["vdp1_frame"], "mask": 0}
                groups.append(current)
            elif pc == 0x6019242:
                index, remainder = divmod(address - base - 36, 2)
                require(current is not None and not remainder and 0 <= index < 5
                        and row["vdp1_frame"] == current["frame"], "Unexpected hit")
                current["mask"] |= 1 << index
            elif pc == 0x6019278:
                require(current is not None and current["mask"]
                        and row["vdp1_frame"] == current["frame"], "Unexpected dispatch")
                words = [stack[i:i + 2] for i in (26, 28, 30)]
                require(all(None not in word for word in words), "Unobserved source word")
                current["words"] = [int.from_bytes(bytes(word), "big") for word in words]
            if base <= address and address + width <= base + len(stack):
                stack[address - base:address - base + width] = value.to_bytes(width, "big")
    require(count == int(written["trace_rows"]), "Truncated write trace")
    with (responses / "sh2-memory-read-register-snapshots.csv").open(newline="") as source:
        rows = list(csv.DictReader(source))
    require(len(groups) == len(rows) == int(read["register_snapshot_rows"]),
            "Unpaired response calls")
    verified = 0
    for group, row in zip(groups, rows):
        require(row["sh2"] == "master" and row["origin"] == "cpu"
                and int(row["instruction_pc"], 0) == 0x6019442
                and row["vdp1_frame"] == group["frame"]
                and int(row["r12"], 0) == group["mask"], "Unexpected response")
        mask = group["mask"]
        if not mask or mask in (1, 2, 3, 8, 16, 24):
            continue
        words = (ctypes.c_uint16 * 3)(*group["words"])
        result = ctypes.c_uint32()
        require(fixed(mask, words, 3, ctypes.byref(result)) == 1
                and result.value == int(row["r0"], 0),
                f"Response differs in frame {group['frame']}")
        verified += 1
    require(verified, "No fixed responses")
    return verified


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dispatch", "responses", "library"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    print(f"Verified {verify(args.dispatch, args.responses, args.library)} live fixed responses")


if __name__ == "__main__":
    main()
