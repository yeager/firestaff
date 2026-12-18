#!/usr/bin/env python3
"""Compare live Ymir collision retry arguments with the native helper."""

import argparse
import collections
import csv
import ctypes
import hashlib
from pathlib import Path


class RetryCall(ctypes.Structure):
    _fields_ = [("angle", ctypes.c_uint16), ("scale", ctypes.c_int32),
                ("probe_scale", ctypes.c_int32)]


def require(condition, message):
    if not condition:
        raise ValueError(message)


def number(row, field):
    return int(row[field], 0)


def read_trace(directory, pc):
    bundle = dict(
        line.split("=", 1)
        for line in (directory / "sh2-memory-read-trace-bundle.txt")
        .read_text()
        .splitlines()
        if "=" in line
    )
    require(
        bundle.get("bundle_complete") == "1"
        and bundle.get("register_snapshot_file_complete") == "1"
        and bundle.get("master_dropped") == "0"
        and number(bundle, "instruction_pc") == pc,
        "Incomplete trace",
    )
    with (directory / "sh2-memory-read-register-snapshots.csv").open(newline="") as f:
        rows = list(csv.DictReader(f))
    require(
        rows
        and all(
            r["sh2"] == "master"
            and r["origin"] == "cpu"
            and number(r, "instruction_pc") == pc
            for r in rows
        ),
        "Unexpected source read",
    )
    return rows


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("response", "input", "output", "library"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    response_rows = read_trace(args.response, 0x6019442)
    inputs = read_trace(args.input, 0x6018D94)
    outputs = read_trace(args.output, 0x6018DD8)
    ram = (args.response / "wram-hi.bin").read_bytes()
    require(
        hashlib.sha256(ram).hexdigest()
        == "f8fc6f8b3cd4de2026401158a6fd43ab1106ffbbc1f98d7f1253017276484bd9",
        "Unexpected source WRAM",
    )
    expected = collections.defaultdict(list)
    for row in response_rows:
        response = number(row, "r0")
        if response <= 255 and response & 0x12 == 0x12:
            # The caller retries at most once. Later collision returns in the
            # same frame belong to the retry itself.
            if row["vdp1_frame"] not in expected:
                expected[row["vdp1_frame"]].append(response)
    in_frames = collections.defaultdict(list)
    out_frames = collections.defaultdict(list)
    for row in inputs:
        in_frames[row["vdp1_frame"]].append(row)
    for row in outputs:
        out_frames[row["vdp1_frame"]].append(row)
    require(set(expected) == set(in_frames) == set(out_frames), "Unpaired frames")
    lib = ctypes.CDLL(str(args.library.resolve()))
    retry = lib.nexus_v1_saturn_collision_retry_parameters
    retry.argtypes = [
        ctypes.c_uint32,
        ctypes.c_uint8,
        ctypes.c_uint16,
        ctypes.c_uint16,
        ctypes.c_int32,
        ctypes.POINTER(ctypes.c_uint16),
        ctypes.POINTER(ctypes.c_int32),
    ]
    retry.restype = ctypes.c_int
    call = lib.nexus_v1_saturn_collision_retry_call
    call.argtypes = [ctypes.c_uint32, ctypes.POINTER(ctypes.c_uint8), ctypes.c_size_t,
                     ctypes.c_int32, ctypes.POINTER(RetryCall)]
    call.restype = ctypes.c_int
    count = 0
    for frame in sorted(expected, key=int):
        require(
            len(expected[frame]) == len(in_frames[frame]) == len(out_frames[frame]),
            f"Unpaired calls at frame {frame}",
        )
        for response, before, after in zip(
            expected[frame], in_frames[frame], out_frames[frame]
        ):
            require(number(before, "r13") == response, "Response differs from caller")
            actor = number(before, "r14") - 0x6000000
            require(
                0 <= actor <= len(ram) - 20
                and number(after, "r14") == number(before, "r14"),
                "Invalid actor",
            )
            mode = ram[actor + 1]
            heading = int.from_bytes(ram[actor + 16 : actor + 18], "big")
            offset = int.from_bytes(ram[actor + 18 : actor + 20], "big")
            scale = number(before, "r10")
            if scale >= 0x80000000:
                scale -= 0x100000000
            angle_out, scale_out = ctypes.c_uint16(), ctypes.c_int32()
            require(
                retry(
                    response,
                    mode,
                    heading,
                    offset,
                    scale,
                    ctypes.byref(angle_out),
                    ctypes.byref(scale_out),
                )
                == 1
                and angle_out.value == (number(after, "r6") & 0xFFFF)
                and scale_out.value == ctypes.c_int32(number(after, "r5")).value,
                f"Retry parameters differ at frame {frame}",
            )
            actor_bytes = (ctypes.c_uint8 * 20).from_buffer_copy(ram[actor:actor + 20])
            result = RetryCall()
            require(
                call(response, actor_bytes, len(actor_bytes), scale, ctypes.byref(result)) == 1
                and result.angle == angle_out.value and result.scale == scale_out.value
                and number(after, "r4") == number(before, "r14") + 40
                and result.probe_scale == ctypes.c_int32(number(after, "r7")).value,
                f"Retry call differs at frame {frame}",
            )
            count += 1
    require(count, "No live retry calls")
    print(f"Verified {count} live collision retries")


if __name__ == "__main__":
    main()
