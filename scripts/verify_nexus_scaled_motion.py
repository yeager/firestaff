#!/usr/bin/env python3
"""Verify the native placement vector against paired retail SH-2 traces."""
import argparse
import csv
import ctypes
import struct
from collections import Counter
from pathlib import Path

from analyze_nexus_ymir_player_state import receipt


def check(condition, message):
    if not condition:
        raise ValueError(message)


def signed(value):
    return ctypes.c_int32(value).value


class TravelStep(ctypes.Structure):
    _fields_ = [("remaining", ctypes.c_int32), ("scale", ctypes.c_int32),
                ("complete", ctypes.c_int)]


def rows(directory, kind):
    stem = "sh2-memory-" + kind + "-trace"
    version = "v2" if kind == "write" else "v3"
    fields = receipt(directory / (stem + "-bundle.txt"),
                     "ymir-sh2-memory-" + kind + "-trace-bundle-" + version)
    check(fields["trace_file_complete"] == "1" and fields["master_dropped"] == "0"
          and fields["slave_dropped"] == "0", "incomplete trace")
    with (directory / (stem + ".csv")).open(newline="") as stream:
        count = 0
        for row in csv.DictReader(stream):
            count += 1
            yield row
        check(count == int(fields["trace_rows"]), "trace row count differs")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--vector", type=Path, required=True)
    parser.add_argument("--placement", type=Path, required=True)
    parser.add_argument("--dm", type=Path, required=True)
    parser.add_argument("--library", type=Path, required=True)
    args = parser.parse_args()
    lib = ctypes.CDLL(str(args.library.resolve()))
    vector = lib.nexus_v1_sh2_move_scaled_horizontal
    vector.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_uint16,
                       ctypes.c_int32, ctypes.POINTER(ctypes.c_int32)]
    vector.restype = ctypes.c_int
    trig = lib.nexus_v1_sh2_trig
    trig.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_uint16,
                     ctypes.POINTER(ctypes.c_int32), ctypes.POINTER(ctypes.c_int32)]
    trig.restype = ctypes.c_int
    move = lib.nexus_v1_saturn_move_scaled_placement
    move.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_uint8, ctypes.c_uint8,
                     ctypes.c_char_p, ctypes.c_size_t, ctypes.c_uint16, ctypes.c_int32,
                     ctypes.c_void_p, ctypes.c_size_t]
    move.restype = ctypes.c_int
    dm = args.dm.read_bytes()
    pcs = (0x601978c, 0x6019794, 0x60197aa, 0x60197b0)
    groups = []
    for row in rows(args.vector / "writes", "write"):
        pc = int(row["instruction_pc"], 0)
        if pc == 0x601975a:
            check(row["sh2"] == "master" and row["origin"] == "cpu" and row["width"] == "4",
                  "unexpected scale writer")
            groups.append({"frame": int(row["vdp1_frame"]), "scale": signed(int(row["value"], 0)),
                           "caller": int(row["caller_return_address"], 0),
                           "stack": int(row["address"], 0)})
        elif groups and pc in pcs:
            check(row["sh2"] == "master" and row["origin"] == "cpu" and row["width"] == "4"
                  and int(row["vdp1_frame"]) == groups[-1]["frame"] and pc not in groups[-1],
                  "unexpected vector store")
            groups[-1][pc] = (int(row["address"], 0), signed(int(row["value"], 0)))

    read_dir = args.vector / "reads"
    fields = receipt(read_dir / "sh2-memory-read-trace-bundle.txt",
                     "ymir-sh2-memory-read-trace-bundle-v3")
    check(fields["trace_file_complete"] == fields["register_snapshot_file_complete"] == "1"
          and fields["master_dropped"] == fields["slave_dropped"] == "0"
          and int(fields["instruction_pc"], 0) == 0x601977c, "incomplete register trace")
    with (read_dir / "sh2-memory-read-register-snapshots.csv").open(newline="") as stream:
        snapshots = list(csv.DictReader(stream))
    check(len(groups) == len(snapshots) == int(fields["register_snapshot_rows"]) > 0,
          "vector and register counts differ")
    player = {}
    scales = Counter()
    for group, row in zip(groups, snapshots):
        check(row["sh2"] == "master" and row["origin"] == "cpu" and row["registers_available"] == "1"
              and int(row["instruction_pc"], 0) == 0x601977c and row["width"] == "4"
              and int(row["vdp1_frame"]) == group["frame"] and all(pc in group for pc in pcs),
              "unexpected vector snapshot")
        stack, record = int(row["r15"], 0), int(row["r14"], 0)
        check(group["stack"] == stack and int(row["address"], 0) == stack
              and [group[pc][0] for pc in pcs] == [stack, stack + 12, record + 8, record + 12],
              "vector pointer differs")
        angle = int(row["r6"], 0) & 65535
        cosine, sine = ctypes.c_int32(), ctypes.c_int32()
        check(trig(dm, len(dm), angle, ctypes.byref(cosine), ctypes.byref(sine)) == 1
              and cosine.value == signed(int(row["r0"], 0))
              and sine.value == signed(int(row["r5"], 0)), "trigonometry differs")
        position = (ctypes.c_int32 * 3)(group[pcs[0]][1], 123, group[pcs[1]][1])
        check(vector(dm, len(dm), angle, group["scale"], position) == 1
              and (position[0], position[1], position[2]) ==
              (group[pcs[2]][1], 123, group[pcs[3]][1]), "native vector differs")
        scales[group["scale"]] += 1
        if group["caller"] == 0x6019190:
            check(group["frame"] not in player, "duplicate player vector")
            player[group["frame"]] = (angle, group)

    stores = {}
    placement_pcs = (0x601942c, 0x6019430, 0x6019434, 0x6019438)
    for row in rows(args.placement, "write"):
        pc = int(row["instruction_pc"], 0)
        if pc not in placement_pcs:
            continue
        frame = int(row["vdp1_frame"])
        check(row["sh2"] == "master" and row["origin"] == "cpu" and row["width"] == "4"
              and pc not in stores.setdefault(frame, {}), "unexpected placement store")
        stores[frame][pc] = int(row["value"], 0)
    check(set(stores) == set(player) and all(len(v) == 4 for v in stores.values()),
          "player placement frames differ")
    step = lib.nexus_v1_saturn_travel_step
    step.argtypes = [ctypes.c_int32, ctypes.c_int32, ctypes.c_int32,
                     ctypes.POINTER(TravelStep)]
    step.restype = ctypes.c_int
    travel_move = lib.nexus_v1_saturn_travel_placement
    travel_move.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_uint8, ctypes.c_uint8,
                            ctypes.c_char_p, ctypes.c_size_t, ctypes.c_uint16,
                            ctypes.c_int32, ctypes.c_int32, ctypes.c_int32,
                            ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(TravelStep)]
    travel_move.restype = ctypes.c_int
    travel = {}
    travel_inputs = {}
    travel_pcs = {0x601903c: 28, 0x6019048: 24, 0x6018c64: 24, 0x6018c5e: 3}
    for row in rows(args.vector / "travel", "write"):
        pc = int(row["instruction_pc"], 0)
        if pc not in travel_pcs:
            continue
        frame = int(row["vdp1_frame"])
        check(row["sh2"] == "master" and row["origin"] == "cpu"
              and int(row["address"], 0) == 0x60746c0 + travel_pcs[pc]
              and row["width"] == ("1" if pc == 0x6018c5e else "4")
              and pc not in travel.setdefault(frame, {}), "unexpected travel store")
        travel[frame][pc] = signed(int(row["value"], 0))
    state_fields = receipt(args.vector / "travel/sh2-memory-read-trace-bundle.txt",
                           "ymir-sh2-memory-read-trace-bundle-v3")
    check(state_fields["trace_file_complete"] == state_fields["register_snapshot_file_complete"] == "1"
          and state_fields["master_dropped"] == state_fields["slave_dropped"] == "0"
          and int(state_fields["instruction_pc"], 0) == 0x6018c50, "incomplete travel reads")
    with (args.vector / "travel/sh2-memory-read-register-snapshots.csv").open(newline="") as stream:
        state_reads = list(csv.DictReader(stream))
    check(len(state_reads) == int(state_fields["register_snapshot_rows"]) == len(player)
          and set(travel) == set(player), "travel frame count differs")
    seen = set()
    for row in state_reads:
        frame = int(row["vdp1_frame"])
        check(frame in travel and frame not in seen, "duplicate or unknown travel frame")
        seen.add(frame)
        values = travel[frame]
        check(row["sh2"] == "master" and row["origin"] == "cpu"
              and row["registers_available"] == "1" and row["width"] == "4"
              and int(row["instruction_pc"], 0) == 0x6018c50
              and int(row["address"], 0) == int(row["r14"], 0) + 24
              and set(values) == set(travel_pcs), "unexpected travel snapshot")
        rate, ticks = signed(int(row["r5"], 0)), signed(int(row["r10"], 0))
        travel_inputs[frame] = (values[0x6019048], rate, ticks)
        check(rate == values[0x601903c] and signed(rate * ticks) == signed(int(row["macl"], 0)),
              "travel rate or product differs")
        result = TravelStep()
        check(step(values[0x6019048], rate, ticks, ctypes.byref(result)) == 1
              and result.remaining == values[0x6018c64]
              and result.scale == player[frame][1]["scale"]
              and (not result.complete or not (values[0x6018c5e] & 1)), "travel scale differs")
    records = {frame: struct.pack(">4I", *(values[pc] for pc in placement_pcs))
               for frame, values in stores.items()}
    transitions = 0
    for frame in sorted(records):
        if frame - 1 not in records:
            continue
        angle, group = player[frame]
        previous = records[frame - 1]
        old = struct.unpack(">4I", previous)
        check((signed(old[2]), signed(old[3])) == (group[pcs[0]][1], group[pcs[1]][1]),
              "player input offsets differ")
        output = ctypes.create_string_buffer(16)
        result = TravelStep()
        check(travel_move(previous, 16, 64, 64, dm, len(dm), angle, *travel_inputs[frame],
                          output, 16, ctypes.byref(result)) >= 0
              and result.scale == group["scale"], "native travel placement rejected")
        separate = ctypes.create_string_buffer(16)
        check(move(previous, 16, 64, 64, dm, len(dm), angle, group["scale"], separate, 16) >= 0
              and separate.raw == output.raw, "composed travel differs")
        actual, expected = struct.unpack(">4I", output.raw), struct.unpack(">4I", records[frame])
        check((actual[0], actual[2], actual[3]) == (expected[0], expected[2], expected[3]),
              "native placement differs")
        transitions += 1
    check(transitions > 0, "no consecutive player placements")
    print(f"Native vectors: {len(groups)}; player transitions: {transitions}; scales: {dict(scales)}")


if __name__ == "__main__":
    main()
