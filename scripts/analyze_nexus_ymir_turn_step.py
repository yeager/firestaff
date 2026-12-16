#!/usr/bin/env python3
"""Compare the native angular step with complete SH-2 source-state writes."""
import argparse
import csv
import ctypes
import json
from pathlib import Path

from analyze_nexus_ymir_player_state import receipt, require


class TurnState(ctypes.Structure):
    _fields_ = [("heading", ctypes.c_uint16), ("remaining", ctypes.c_uint16)]


def analyze(dump, library, heading, ticks):
    bundle = receipt(dump / "sh2-memory-write-trace-bundle.txt",
                     "ymir-sh2-memory-write-trace-bundle-v2")
    require(bundle.get("bundle_complete") == "1" and bundle.get("trace_file_complete") == "1"
            and bundle.get("master_dropped") == "0" and bundle.get("slave_dropped") == "0"
            and int(bundle["address_begin"], 16) == 0x60746c0
            and int(bundle["address_end_exclusive"], 16) == 0x6074700,
            "Incomplete or incompatible source-state trace")
    lib = ctypes.CDLL(str(library.resolve()))
    lib.nexus_v1_fixed_turn_step.argtypes = [
        ctypes.POINTER(TurnState), ctypes.c_uint16, ctypes.c_uint16]
    frames = {}
    count = 0
    with (dump / "sh2-memory-write-trace.csv").open(newline="") as stream:
        for row in csv.DictReader(stream):
            count += 1
            require(row["sh2"] == "master" and row["origin"] == "cpu", "Unexpected writer")
            pc = int(row["instruction_pc"], 16)
            if pc not in (0x601907e, 0x60190c0, 0x6018c30, 0x6018c36):
                continue
            frame = int(row["vdp1_frame"])
            fields = frames.setdefault(frame, {})
            require(pc not in fields, "Duplicate angular store")
            fields[pc] = int(row["value"], 16)
    require(count == int(bundle["trace_rows"]) and frames, "Trace count mismatch")
    state = TurnState(heading, 0)
    for frame, fields in sorted(frames.items()):
        require(len(fields) == 4, "Incomplete angular step")
        state.remaining = fields[0x601907e]
        require(lib.nexus_v1_fixed_turn_step(ctypes.byref(state), fields[0x60190c0], ticks) == 1,
                "Native turn step failed")
        require(state.heading == fields[0x6018c30] and state.remaining == fields[0x6018c36],
                f"Angular step differs at frame {frame}")
    return {"matched_steps": len(frames), "final_heading": hex(state.heading),
            "limits": "Rate and remaining are captured inputs. Input decoding and acceleration are unverified."}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dump", type=Path, required=True)
    parser.add_argument("--library", type=Path, required=True)
    parser.add_argument("--initial-heading", type=lambda s: int(s, 0), required=True)
    parser.add_argument("--ticks", type=lambda s: int(s, 0), required=True)
    args = parser.parse_args()
    if not 0 <= args.initial_heading <= 65535 or not 0 <= args.ticks <= 65535:
        parser.error("Heading and ticks must fit unsigned 16-bit words")
    try:
        print(json.dumps(analyze(args.dump, args.library, args.initial_heading, args.ticks), indent=2))
    except (ValueError, KeyError, OSError) as error:
        parser.exit(1, str(error) + "\n")


if __name__ == "__main__":
    main()
