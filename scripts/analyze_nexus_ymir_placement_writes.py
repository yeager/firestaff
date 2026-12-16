#!/usr/bin/env python3
"""Compare retail placement stores with independently captured entity positions."""
import argparse
import csv
import ctypes
import json
from pathlib import Path
import struct

from analyze_nexus_ymir_player_state import receipt, require


def read_rows(directory):
    fields = receipt(directory / "sh2-memory-write-trace-bundle.txt",
                     "ymir-sh2-memory-write-trace-bundle-v2")
    with (directory / "sh2-memory-write-trace.csv").open(newline="") as stream:
        rows = list(csv.DictReader(stream))
    require(len(rows) == int(fields["trace_rows"]), "Trace row count mismatch")
    return fields, rows


def signed(word, bits):
    return word if word < 1 << (bits - 1) else word - (1 << bits)


def axis(grid, offset):
    return (grid * 0x14000 + offset // 64 + 0xa000) & 0xffffffff


def analyze(placement_dump, entity_dump, library=None):
    memory = (placement_dump / "wram-hi.bin").read_bytes()
    require(len(memory) == 0x100000, "Unexpected high WRAM size")

    def word(address):
        offset = address - 0x06000000
        require(0 <= offset <= len(memory) - 4, "Invalid WRAM pointer")
        return struct.unpack_from(">I", memory, offset)[0]

    placement, entity = word(0x06064564), word(0x0606455c)
    pf, pr = read_rows(placement_dump)
    ef, er = read_rows(entity_dump)
    require(int(pf["address_begin"], 0) <= placement and
            int(pf["address_end_exclusive"], 0) >= placement + 16 and
            int(ef["address_begin"], 0) <= entity and
            int(ef["address_end_exclusive"], 0) >= entity + 12, "Invalid trace ranges")
    placement_frames, entity_frames = {}, {}
    placement_pcs = {0: 0x0601942c, 4: 0x06019430, 8: 0x06019434, 12: 0x06019438}
    for row in pr:
        offset = int(row["address"], 0) - placement
        if offset not in placement_pcs or row["width"] != "4":
            continue
        require(int(row["instruction_pc"], 0) == placement_pcs[offset] and row["origin"] == "cpu",
                "Unexpected placement store")
        values = placement_frames.setdefault(int(row["vdp1_frame"]), {})
        require(offset not in values, "Ambiguous placement store")
        values[offset] = int(row["value"], 0)
    for row in er:
        offset = int(row["address"], 0) - entity
        if offset not in (0, 8):
            continue
        require(row["width"] == "4" and row["origin"] == "cpu" and
                int(row["instruction_pc"], 0) == (0x0601abfc if offset == 0 else 0x0601ac02),
                "Unexpected entity store")
        values = entity_frames.setdefault(int(row["vdp1_frame"]), {})
        require(offset not in values, "Ambiguous entity store")
        values[offset] = int(row["value"], 0)
    function = None
    if library:
        lib = ctypes.CDLL(str(library.resolve()))
        function = lib.nexus_v1_saturn_position
        function.argtypes = [ctypes.c_int16, ctypes.c_int16, ctypes.c_int32,
                             ctypes.c_int32, ctypes.POINTER(ctypes.c_int32)]
        function.restype = ctypes.c_int
    require(placement_frames, "No placement writes")
    matched = []
    for frame, values in sorted(placement_frames.items()):
        require(len(values) == 4 and len(entity_frames.get(frame, {})) == 2,
                "Incomplete frame join")
        grid = (signed(values[0] >> 16, 16), signed(values[0] & 65535, 16))
        offsets = (signed(values[8], 32), signed(values[12], 32))
        expected = [axis(g, o) for g, o in zip(grid, offsets)]
        actual = [entity_frames[frame][0], entity_frames[frame][8]]
        require(expected == actual, "Placement mismatch at frame " + str(frame))
        if function:
            result = (ctypes.c_int32 * 2)()
            require(function(*grid, *offsets, result) == 1 and
                    [v & 0xffffffff for v in result] == actual, "Native placement mismatch")
        matched.append(frame)
    return {"placement": hex(placement), "entity": hex(entity), "matched_frames": len(matched),
            "first_frame": matched[0], "last_frame": matched[-1],
            "limits": "Placement and entity stores come from separate deterministic runs."}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--placement-dump", type=Path, required=True)
    parser.add_argument("--entity-dump", type=Path, required=True)
    parser.add_argument("--position-library", type=Path)
    args = parser.parse_args()
    try:
        print(json.dumps(analyze(args.placement_dump, args.entity_dump, args.position_library), indent=2))
    except (ValueError, KeyError, OSError, struct.error) as error:
        parser.exit(1, str(error) + "\n")


if __name__ == "__main__":
    main()
