#!/usr/bin/env python3
"""Compare the source's last-probe-only response with live Ymir calls."""

import argparse
import csv
import ctypes
from pathlib import Path


def require(condition, message):
    if not condition:
        raise ValueError(message)


def receipt(directory, kind):
    path = directory / f"sh2-memory-{kind}-trace-bundle.txt"
    data = dict(line.split("=", 1) for line in path.read_text().splitlines() if "=" in line)
    require(data.get("bundle_complete") == data.get("trace_file_complete") == "1"
            and data.get("master_dropped") == data.get("slave_dropped") == "0",
            "Incomplete trace")
    return data


def verify(dispatch, responses, library):
    written = receipt(dispatch, "write")
    read = receipt(responses, "read")
    require(read.get("register_snapshot_file_complete") == "1"
            and int(read["instruction_pc"], 0) == 0x6019442, "Unexpected response trace")
    lib = ctypes.CDLL(str(library.resolve()))
    response = lib.nexus_v1_saturn_collision_last_probe_response
    response.argtypes = [ctypes.c_uint, ctypes.c_uint16, ctypes.c_uint16,
                         ctypes.c_uint16, ctypes.POINTER(ctypes.c_uint32)]
    response.restype = ctypes.c_int
    groups, current, angle = [], None, None
    with (dispatch / "sh2-memory-write-trace.csv").open(newline="") as source:
        count = 0
        for row in csv.DictReader(source):
            count += 1
            pc, address, value = (int(row[key], 0) for key in
                                  ("instruction_pc", "address", "value"))
            if pc == 0x601911C:
                require(row["sh2"] == "master" and row["origin"] == "cpu"
                        and address == 0x60FFE84, "Unexpected angle writer")
                angle = value
            elif pc == 0x6019190:
                require(angle is not None and address == 0x60FFE80, "Missing input angle")
                current = {"frame": row["vdp1_frame"], "angle": angle, "hits": {}, "secondary": {}}
                groups.append(current)
                angle = None
            elif pc in (0x6019242, 0x6019248):
                require(current is not None and current["frame"] == row["vdp1_frame"],
                        "Unpaired probe store")
                base = 0x60FFE94 if pc == 0x6019242 else 0x60FFE88
                index, remainder = divmod(address - base, 2)
                target = current["hits" if pc == 0x6019242 else "secondary"]
                require(not remainder and 0 <= index < 5 and index not in target,
                        "Unexpected probe store")
                target[index] = value
    require(count == int(written["trace_rows"]), "Truncated write trace")
    with (responses / "sh2-memory-read-register-snapshots.csv").open(newline="") as source:
        rows = list(csv.DictReader(source))
    require(len(groups) == len(rows) == int(read["register_snapshot_rows"]),
            "Unpaired response calls")
    verified = 0
    for group, row in zip(groups, rows):
        require(row["sh2"] == "master" and row["origin"] == "cpu"
                and int(row["instruction_pc"], 0) == 0x6019442
                and row["vdp1_frame"] == group["frame"], "Unexpected response")
        require(set(group["hits"]) == set(group["secondary"]), "Incomplete hit stores")
        mask = sum(1 << index for index in group["hits"])
        require(mask == int(row["r12"], 0), "Hit mask differs")
        if mask != 0x10:
            continue
        result = ctypes.c_uint32()
        require(response(mask, group["angle"], group["hits"][4], group["secondary"][4],
                         ctypes.byref(result)) == 1
                and result.value == int(row["r0"], 0),
                f"Response differs in frame {group['frame']}")
        verified += 1
    require(verified, "No last-probe-only responses")
    return verified


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dispatch", "responses", "library"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    print(f"Verified {verify(args.dispatch, args.responses, args.library)} live last-probe responses")


if __name__ == "__main__":
    main()
