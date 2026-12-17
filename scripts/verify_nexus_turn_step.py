#!/usr/bin/env python3
"""Compare the native active-turn step with paired retail SH-2 writes."""

import argparse
import ctypes
from pathlib import Path

from analyze_nexus_ymir_placement_writes import read_rows


class TurnState(ctypes.Structure):
    _fields_ = [("angle", ctypes.c_uint16), ("remaining", ctypes.c_int16)]


def signed_word(value):
    return value - 65536 if value & 0x8000 else value


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path)
    parser.add_argument("--position-library", type=Path, required=True)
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
    lib = ctypes.CDLL(str(args.position_library.resolve()))
    step = lib.nexus_v1_saturn_turn_step
    step.argtypes = [ctypes.POINTER(TurnState), ctypes.c_int16, ctypes.c_int16]
    step.restype = ctypes.c_int
    angle = initial_angle
    for frame, fields in events:
        state = TurnState(angle, signed_word(fields["initial_remaining"]))
        # A single active tick is inferred for these captured turn events.
        if (not step(ctypes.byref(state), signed_word(fields["rate"]), 1) or
                state.angle != fields["angle"] or
                (state.remaining & 0xffff) != fields["remaining"]):
            parser.error(f"native turn differs at frame {frame}")
        angle = state.angle
    print(f"native turn events matched: {len(events)}")


if __name__ == "__main__":
    main()
