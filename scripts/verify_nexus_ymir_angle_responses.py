#!/usr/bin/env python3
"""Compare native angle responses with paired live Ymir dispatch traces."""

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


def verify(dispatch, responses, angles, library):
    written = receipt(dispatch, "write")
    response_bundle = receipt(responses, "read")
    angle_bundle = receipt(angles, "read")
    require(
        response_bundle.get("register_snapshot_file_complete") == "1"
        and int(response_bundle["instruction_pc"], 0) == 0x6019442
        and angle_bundle.get("register_snapshot_file_complete") == "1"
        and int(angle_bundle["instruction_pc"], 0) == 0x60192D4,
        "Unexpected response or angle trace",
    )
    lib = ctypes.CDLL(str(library.resolve()))
    response = lib.nexus_v1_saturn_collision_angle_response
    word = ctypes.c_uint16
    response.argtypes = [
        ctypes.c_uint,
        word,
        ctypes.POINTER(word),
        ctypes.POINTER(word),
        ctypes.c_size_t,
        word,
        ctypes.POINTER(ctypes.c_uint32),
    ]
    response.restype = ctypes.c_int
    groups, current, requested = [], None, None
    with (dispatch / "sh2-memory-write-trace.csv").open(newline="") as source:
        count = 0
        for row in csv.DictReader(source):
            count += 1
            pc, address, value = (
                int(row[key], 0) for key in ("instruction_pc", "address", "value")
            )
            if pc == 0x601911C:
                require(address == 0x60FFE84, "Unexpected request store")
                requested = value
            elif pc == 0x6019190:
                require(
                    requested is not None and address == 0x60FFE80, "Missing request"
                )
                current = {
                    "frame": row["vdp1_frame"],
                    "requested": requested,
                    "hits": {},
                    "secondary": {},
                }
                groups.append(current)
                requested = None
            elif pc in (0x6019242, 0x6019248):
                require(
                    current is not None and current["frame"] == row["vdp1_frame"],
                    "Unpaired probe store",
                )
                base = 0x60FFE94 if pc == 0x6019242 else 0x60FFE88
                index, remainder = divmod(address - base, 2)
                target = current["hits"] if pc == 0x6019242 else current["secondary"]
                require(
                    not remainder and 0 <= index < 5 and index not in target,
                    "Unexpected probe store",
                )
                target[index] = value
    require(count == int(written["trace_rows"]), "Truncated dispatch")
    returns, scratch_rows = read_rows(responses), iter(read_rows(angles))
    require(
        len(groups) == len(returns) == int(response_bundle["register_snapshot_rows"]),
        "Unpaired responses",
    )
    verified = 0
    for group, row in zip(groups, returns):
        require(
            row["sh2"] == "master"
            and row["origin"] == "cpu"
            and int(row["instruction_pc"], 0) == 0x6019442
            and row["vdp1_frame"] == group["frame"],
            "Unexpected response",
        )
        require(set(group["hits"]) == set(group["secondary"]), "Incomplete hit stores")
        mask = sum(1 << i for i in group["hits"])
        require(mask == int(row["r12"], 0), "Hit mask differs")
        if not mask:
            continue
        require(mask in (8, 16), "Unexpected angle branch in capture")
        scratch = next(scratch_rows)
        require(
            scratch["sh2"] == "master"
            and scratch["origin"] == "cpu"
            and int(scratch["instruction_pc"], 0) == 0x60192D4
            and int(scratch["r12"], 0) == mask
            and scratch["vdp1_frame"] == group["frame"],
            "Unpaired scratch word",
        )
        hits = (word * 5)(*(group["hits"].get(i, 0xFFFF) for i in range(5)))
        secondary = (word * 5)(*(group["secondary"].get(i, 0xFFFF) for i in range(5)))
        result = ctypes.c_uint32()
        require(
            response(
                mask,
                group["requested"],
                hits,
                secondary,
                5,
                int(scratch["r0"], 0) & 0xFFFF,
                ctypes.byref(result),
            )
            == 1
            and result.value == int(row["r0"], 0),
            f"Angle response differs in frame {group['frame']}",
        )
        verified += 1
    require(
        next(scratch_rows, None) is None
        and verified == int(angle_bundle["register_snapshot_rows"]) > 0,
        "Unexpected scratch count",
    )
    return verified


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dispatch", "responses", "angles", "library"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    print(
        f"Verified {verify(args.dispatch, args.responses, args.angles, args.library)} live angle responses"
    )


if __name__ == "__main__":
    main()
