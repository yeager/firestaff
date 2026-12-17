#!/usr/bin/env python3
"""Compare the native turn speed producer with paired retail SH-2 traces."""

import argparse
from bisect import bisect_left
import csv
import ctypes
from pathlib import Path

from analyze_nexus_ymir_placement_writes import read_rows
from analyze_nexus_ymir_player_state import receipt


def read_registers(path, pc, address, width):
    fields = receipt(path / "sh2-memory-read-trace-bundle.txt",
                     "ymir-sh2-memory-read-trace-bundle-v3")
    if (fields.get("trace_file_complete") != "1" or
            fields.get("register_snapshot_file_complete") != "1" or
            fields.get("master_dropped") != "0" or fields.get("slave_dropped") != "0" or
            int(fields.get("instruction_pc", "0"), 0) != pc):
        raise ValueError("incomplete or unexpected read capture")
    with (path / "sh2-memory-read-register-snapshots.csv").open(newline="") as stream:
        rows = list(csv.DictReader(stream))
    if len(rows) != int(fields["register_snapshot_rows"]):
        raise ValueError("register count differs from receipt")
    result = {}
    for row in rows:
        frame = int(row["vdp1_frame"])
        if (row["sh2"] != "master" or row["origin"] != "cpu" or
                row["registers_available"] != "1" or row["width"] != str(width) or
                int(row["instruction_pc"], 0) != pc or int(row["address"], 0) != address or
                frame in result):
            raise ValueError("unexpected register snapshot")
        result[frame] = row
    if not result:
        raise ValueError("empty register capture")
    return result


def read_writes(path):
    fields, rows = read_rows(path)
    if (fields.get("trace_file_complete") != "1" or fields.get("master_dropped") != "0" or
            fields.get("slave_dropped") != "0"):
        raise ValueError("incomplete write capture")
    return rows


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--speed-dump", type=Path, required=True)
    parser.add_argument("--input-dump", type=Path, required=True)
    parser.add_argument("--init-dump", type=Path, required=True)
    parser.add_argument("--position-library", type=Path, required=True)
    args = parser.parse_args()
    try:
        registers = read_registers(args.speed_dump, 0x6010080, 0x60644ec, 4)
        init = read_registers(args.init_dump, 0x601905e, 0x60746c3, 1)
        if set(registers) != set(init):
            raise ValueError("speed and initialization frames differ")
        writes = {}
        for row in read_writes(args.speed_dump):
            if (row["sh2"] != "master" or row["origin"] != "cpu" or
                    int(row["address"], 0) != 0x60644ec or row["width"] != "4"):
                continue
            frame = int(row["vdp1_frame"])
            if frame in writes:
                raise ValueError("multiple accumulator stores in a frame")
            writes[frame] = (int(row["instruction_pc"], 0), int(row["value"], 0))
        inputs = {}
        for row in read_writes(args.input_dump):
            if int(row["instruction_pc"], 0) != 0x601007c:
                continue
            frame = int(row["vdp1_frame"])
            if (row["sh2"] != "master" or row["origin"] != "cpu" or row["width"] != "4" or
                    int(row["address"], 0) != 0x60fff58 or frame in inputs):
                raise ValueError("unexpected speed increment store")
            inputs[frame] = int(row["value"], 0)
        if set(inputs) != set(registers):
            raise ValueError("speed increment and register frames differ")
        lib = ctypes.CDLL(str(args.position_library.resolve()))
        speed = lib.nexus_v1_saturn_turn_speed
        speed.argtypes = [ctypes.POINTER(ctypes.c_int32), ctypes.c_int32,
                          ctypes.POINTER(ctypes.c_int16)]
        speed.restype = ctypes.c_int
        write_frames = sorted(writes)
        stores = capped = 0
        for frame, row in registers.items():
            index = bisect_left(write_frames, frame)
            current = writes.get(frame)
            if not index or int(row["r5"], 0) != 0x60644ec:
                raise ValueError(f"missing accumulator join at {frame}")
            previous = writes[write_frames[index - 1]][1]
            accumulator = ctypes.c_int32(previous)
            increment = ctypes.c_int32(inputs[frame]).value
            result = ctypes.c_int16()
            status = speed(ctypes.byref(accumulator), increment, ctypes.byref(result))
            if status == 1:
                if current is None or current != (0x60100a2, accumulator.value & 0xffffffff):
                    raise ValueError(f"native accumulator store differs at {frame}")
                stores += 1
            elif status == 0:
                if current is not None or accumulator.value & 0xffffffff != previous:
                    raise ValueError(f"native speed limit differs at {frame}")
                capped += 1
            else:
                raise ValueError(f"native speed rejected frame {frame}")
            if result.value != int(init[frame]["r12"], 0):
                raise ValueError(f"native speed differs at {frame}")
        print(f"native turn speed events matched: {len(registers)} ({stores} stores, {capped} capped)")
    except (ValueError, KeyError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
