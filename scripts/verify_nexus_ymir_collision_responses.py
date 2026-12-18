#!/usr/bin/env python3
"""Compare the composed collision response with paired Ymir source traces."""

import argparse
import csv
import ctypes
from pathlib import Path

from verify_nexus_ymir_last_probe_response import receipt, require


def read_rows(directory):
    with (directory / "sh2-memory-read-register-snapshots.csv").open(
        newline=""
    ) as source:
        return list(csv.DictReader(source))


def verify(dispatch, responses, library, angles=None):
    written, read = receipt(dispatch, "write"), receipt(responses, "read")
    require(
        read.get("register_snapshot_file_complete") == "1"
        and int(read["instruction_pc"], 0) == 0x6019442,
        "Unexpected response trace",
    )
    angle_rows = iter(())
    if angles:
        bundle = receipt(angles, "read")
        require(
            bundle.get("register_snapshot_file_complete") == "1"
            and int(bundle["instruction_pc"], 0) == 0x60192D4,
            "Unexpected angle trace",
        )
        angle_rows = iter(read_rows(angles))

    lib = ctypes.CDLL(str(library.resolve()))
    response = lib.nexus_v1_saturn_collision_response
    word = ctypes.c_uint16
    response.argtypes = [
        ctypes.POINTER(ctypes.c_int32),
        ctypes.c_size_t,
        ctypes.POINTER(word),
        word,
        word,
        ctypes.c_int,
        ctypes.POINTER(ctypes.c_uint32),
    ]
    response.restype = ctypes.c_int

    base = 0x60FFE70
    # Retained source words must have been observed before they are used.
    stack = [None] * 48
    groups, current, requested = [], None, None
    with (dispatch / "sh2-memory-write-trace.csv").open(newline="") as source:
        count = 0
        for row in csv.DictReader(source):
            count += 1
            pc, address, width, value = (
                int(row[key], 0)
                for key in ("instruction_pc", "address", "width", "value")
            )
            if pc == 0x601911C:
                require(address == base + 20, "Unexpected request store")
                requested = value
            elif pc == 0x6019190:
                require(
                    requested is not None and address == base + 16, "Missing request"
                )
                current = {
                    "frame": row["vdp1_frame"],
                    "requested": requested,
                    "status": ctypes.c_int32(value).value,
                    "hits": {},
                }
                groups.append(current)
                requested = None
            elif pc == 0x6019242:
                index, remainder = divmod(address - base - 36, 2)
                require(
                    current is not None
                    and not remainder
                    and 0 <= index < 5
                    and row["vdp1_frame"] == current["frame"]
                    and index not in current["hits"],
                    "Unexpected hit store",
                )
                current["hits"][index] = value
            elif pc == 0x6019278:
                require(
                    current is not None
                    and current["hits"]
                    and row["vdp1_frame"] == current["frame"],
                    "Unexpected dispatch",
                )
                current["secondary"] = [
                    None
                    if None in stack[i : i + 2]
                    else int.from_bytes(bytes(stack[i : i + 2]), "big")
                    for i in (24, 26, 28, 30, 32)
                ]
            if base <= address and address + width <= base + len(stack):
                stack[address - base : address - base + width] = value.to_bytes(
                    width, "big"
                )
    require(count == int(written["trace_rows"]), "Truncated dispatch")

    rows = read_rows(responses)
    require(
        len(groups) == len(rows) == int(read["register_snapshot_rows"]),
        "Unpaired response calls",
    )
    for group, row in zip(groups, rows):
        require(
            row["sh2"] == "master"
            and row["origin"] == "cpu"
            and int(row["instruction_pc"], 0) == 0x6019442
            and row["vdp1_frame"] == group["frame"],
            "Unexpected response",
        )
        mask = sum(1 << i for i in group["hits"])
        require(mask == int(row["r12"], 0), "Hit mask differs")
        scratch = 0
        if mask in (8, 16) and angles:
            angle = next(angle_rows, None)
            require(
                angle is not None
                and angle["sh2"] == "master"
                and angle["origin"] == "cpu"
                and int(angle["instruction_pc"], 0) == 0x60192D4
                and int(angle["r12"], 0) == mask
                and angle["vdp1_frame"] == group["frame"],
                "Unpaired angle word",
            )
            scratch = int(angle["r0"], 0) & 0xFFFF
        require(mask != 8 or angles is not None, "Missing mask-8 scratch capture")
        used = (
            [1, 2, 3]
            if mask not in (0, 1, 2, 3, 8, 16, 24)
            else [0, 1]
            if mask == 3
            else [3, 4]
            if mask == 24
            else [4]
            if mask == 16
            else [0]
            if mask == 1
            else [1]
            if mask == 2
            else []
        )
        secondary = group.get("secondary", [None] * 5)
        require(all(secondary[i] is not None for i in used), "Unobserved source word")
        words = (word * 5)(*(v if v is not None else 0xFFFF for v in secondary))
        hits = (ctypes.c_int32 * 5)(*(group["hits"].get(i, -1) for i in range(5)))
        result = ctypes.c_uint32()
        require(
            response(
                hits,
                5,
                words,
                group["requested"],
                scratch,
                group["status"],
                ctypes.byref(result),
            )
            == 1
            and result.value == int(row["r0"], 0),
            f"Response differs in frame {group['frame']}",
        )
    require(next(angle_rows, None) is None, "Extra angle words")
    return len(groups)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dispatch", "responses", "library"):
        parser.add_argument(name, type=Path)
    parser.add_argument("--angles", type=Path)
    args = parser.parse_args()
    print(
        f"Verified {verify(args.dispatch, args.responses, args.library, args.angles)} live responses"
    )


if __name__ == "__main__":
    main()
