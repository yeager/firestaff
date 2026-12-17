#!/usr/bin/env python3
"""Compare the native active-turn step with paired retail SH-2 writes."""

import argparse
import ctypes
import csv
from pathlib import Path

from analyze_nexus_ymir_placement_writes import read_rows
from analyze_nexus_ymir_player_state import receipt as read_receipt_file


class TurnState(ctypes.Structure):
    _fields_ = [("angle", ctypes.c_uint16), ("remaining", ctypes.c_int16)]


class TurnMotion(ctypes.Structure):
    _fields_ = [("turn", TurnState), ("speed_accumulator", ctypes.c_int32)]


def signed_word(value):
    return value - 65536 if value & 0x8000 else value


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path)
    parser.add_argument("--position-library", type=Path, required=True)
    parser.add_argument("--read-dump", type=Path,
                        help="paired active-turn register capture for tick counts")
    parser.add_argument("--init-dump", type=Path,
                        help="paired turn initialization register capture")
    parser.add_argument("--motion-input-dump", type=Path,
                        help="paired source increment stores for the combined turn path")
    args = parser.parse_args()
    receipt, rows = read_rows(args.capture)
    if (receipt.get("trace_file_complete") != "1" or receipt.get("master_dropped") != "0"
            or receipt.get("slave_dropped") != "0"):
        parser.error("turn trace is incomplete")
    memory = (args.capture / "wram-hi.bin").read_bytes()
    if len(memory) != 0x100000:
        parser.error("unexpected high WRAM size")
    # The loader heading is unchanged by the two turn inputs.
    initial_angle = int.from_bytes(memory[0x64546:0x64548], "big")
    writers = {0x60746c8: (0x601907e, "initial_remaining"),
               0x60746ca: (0x60190c0, "rate"),
               0x60746d0: (0x6018c30, "angle")}
    events = []
    for row in rows:
        address = int(row["address"], 0)
        if address not in writers:
            continue
        pc, field = writers[address]
        actual_pc = int(row["instruction_pc"], 0)
        if address == 0x60746c8 and actual_pc == 0x6018c36:
            field = "remaining"
        elif actual_pc != pc:
            parser.error("unexpected turn writer")
        if row["sh2"] != "master" or row["origin"] != "cpu" or row["width"] != "2":
            parser.error("unexpected turn write")
        frame = int(row["vdp1_frame"])
        if not events or events[-1][0] != frame:
            events.append((frame, {}))
        fields = events[-1][1]
        if field in fields:
            parser.error("duplicate turn write")
        fields[field] = int(row["value"], 0)
    if not events or any(set(fields) != {"initial_remaining", "rate", "angle", "remaining"}
                         for _, fields in events):
        parser.error("incomplete turn events")
    ticks_by_frame = {}
    if args.read_dump:
        receipt = read_receipt_file(args.read_dump / "sh2-memory-read-trace-bundle.txt",
                                    "ymir-sh2-memory-read-trace-bundle-v3")
        if (receipt.get("trace_file_complete") != "1" or
                receipt.get("register_snapshot_file_complete") != "1" or
                receipt.get("master_dropped") != "0" or
                receipt.get("slave_dropped") != "0" or
                int(receipt.get("instruction_pc", "0"), 0) != 0x6018c08):
            parser.error("turn register capture is incomplete")
        with (args.read_dump / "sh2-memory-read-register-snapshots.csv").open(newline="") as stream:
            snapshots = list(csv.DictReader(stream))
        if len(snapshots) != int(receipt["register_snapshot_rows"]):
            parser.error("turn register count differs from receipt")
        rates = {frame: fields["rate"] for frame, fields in events}
        for row in snapshots:
            frame = int(row["vdp1_frame"])
            if (row["sh2"] != "master" or row["origin"] != "cpu" or
                    row["registers_available"] != "1" or row["width"] != "2" or
                    int(row["instruction_pc"], 0) != 0x6018c08 or
                    int(row["address"], 0) != 0x60746c8 or
                    int(row["r14"], 0) != 0x60746c0 or
                    frame not in rates or frame in ticks_by_frame):
                parser.error("unexpected turn register snapshot")
            rate = signed_word(int(row["r0"], 0) & 0xffff)
            ticks = signed_word(int(row["r10"], 0) & 0xffff)
            if (rate & 0xffff) != rates[frame] or (
                    int(row["macl"], 0) != (rate * ticks) & 0xffffffff):
                parser.error("turn rate or multiplication differs from registers")
            ticks_by_frame[frame] = ticks
        if set(ticks_by_frame) != set(rates):
            parser.error("turn register and write frames differ")
    lib = ctypes.CDLL(str(args.position_library.resolve()))
    directions = {}
    if args.motion_input_dump and not args.init_dump:
        parser.error("combined motion requires initialization registers")
    if args.init_dump:
        receipt = read_receipt_file(args.init_dump / "sh2-memory-read-trace-bundle.txt",
                                    "ymir-sh2-memory-read-trace-bundle-v3")
        if (receipt.get("trace_file_complete") != "1" or
                receipt.get("register_snapshot_file_complete") != "1" or
                receipt.get("master_dropped") != "0" or
                receipt.get("slave_dropped") != "0" or
                int(receipt.get("instruction_pc", "0"), 0) != 0x601905e):
            parser.error("turn initialization capture is incomplete")
        with (args.init_dump / "sh2-memory-read-register-snapshots.csv").open(newline="") as stream:
            snapshots = list(csv.DictReader(stream))
        if len(snapshots) != int(receipt["register_snapshot_rows"]):
            parser.error("turn initialization register count differs from receipt")
        fields_by_frame = dict(events)
        seen = set()
        begin = lib.nexus_v1_saturn_turn_begin
        begin.argtypes = [ctypes.POINTER(TurnState), ctypes.c_int16, ctypes.c_int16,
                          ctypes.c_uint, ctypes.POINTER(ctypes.c_int16)]
        begin.restype = ctypes.c_int
        for row in snapshots:
            frame = int(row["vdp1_frame"])
            if (row["sh2"] != "master" or row["origin"] != "cpu" or
                    row["registers_available"] != "1" or row["width"] != "1" or
                    int(row["instruction_pc"], 0) != 0x601905e or
                    int(row["address"], 0) != 0x60746c3 or
                    int(row["r14"], 0) != 0x60746c0 or
                    int(row["r4"], 0) != 2 or frame not in fields_by_frame or frame in seen):
                parser.error("unexpected turn initialization snapshot")
            selector = int(row["r5"], 0)
            if selector not in (0x200, 0x201):
                parser.error("unverified turn selector")
            speed = signed_word(int(row["r12"], 0) & 0xffff)
            scale = signed_word(int(row["r11"], 0) & 0xffff)
            state, rate = TurnState(0x8000, 0), ctypes.c_int16()
            if (not begin(ctypes.byref(state), speed, scale, selector & 1, ctypes.byref(rate)) or
                    state.angle != 0x8000 or
                    (state.remaining & 0xffff) != fields_by_frame[frame]["initial_remaining"] or
                    (rate.value & 0xffff) != fields_by_frame[frame]["rate"]):
                parser.error(f"native turn initialization differs at frame {frame}")
            directions[frame] = (selector & 1, scale)
            seen.add(frame)
        if seen != set(fields_by_frame):
            parser.error("turn initialization and write frames differ")
    step = lib.nexus_v1_saturn_turn_step
    step.argtypes = [ctypes.POINTER(TurnState), ctypes.c_int16, ctypes.c_int16]
    step.restype = ctypes.c_int
    motion = None
    increments = {}
    if args.motion_input_dump:
        fields, rows = read_rows(args.motion_input_dump)
        if (fields.get("trace_file_complete") != "1" or fields.get("master_dropped") != "0" or
                fields.get("slave_dropped") != "0"):
            parser.error("turn increment capture is incomplete")
        for row in rows:
            if int(row["instruction_pc"], 0) != 0x601007c:
                continue
            frame = int(row["vdp1_frame"])
            if (row["sh2"] != "master" or row["origin"] != "cpu" or row["width"] != "4" or
                    int(row["address"], 0) != 0x60fff58 or frame in increments):
                parser.error("unexpected turn increment store")
            increments[frame] = ctypes.c_int32(int(row["value"], 0)).value
        if set(increments) != set(directions):
            parser.error("turn increment and initialization frames differ")
        update = lib.nexus_v1_saturn_turn_input
        update.argtypes = [ctypes.POINTER(TurnMotion), ctypes.c_int, ctypes.c_int32,
                           ctypes.c_int16, ctypes.c_int16]
        update.restype = ctypes.c_int
        motion = TurnMotion(TurnState(initial_angle, 0), 0x0a0000)
    angle = initial_angle
    previous_frame = None
    for frame, fields in events:
        state = TurnState(angle, signed_word(fields["initial_remaining"]))
        # Without a paired register trace, infer one active tick.
        ticks = ticks_by_frame.get(frame, 1)
        if (not step(ctypes.byref(state), signed_word(fields["rate"]), ticks) or
                state.angle != fields["angle"] or
                (state.remaining & 0xffff) != fields["remaining"]):
            parser.error(f"native turn differs at frame {frame}")
        if motion is not None:
            if previous_frame is not None and frame != previous_frame + 1:
                if update(ctypes.byref(motion), -1, 0, 0, 0) != 0:
                    parser.error("native turn idle failed")
            direction, scale = directions[frame]
            if (update(ctypes.byref(motion), direction, increments[frame], scale, ticks) != 1 or
                    motion.turn.angle != state.angle or motion.turn.remaining != state.remaining):
                parser.error(f"combined native turn differs at {frame}")
        angle = state.angle
        previous_frame = frame
    print(f"native turn events matched: {len(events)}")


if __name__ == "__main__":
    main()
