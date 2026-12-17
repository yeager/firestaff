#!/usr/bin/env python3
"""Check native placement rebasing against consecutive Ymir placement writes."""

import argparse
import collections
import ctypes
import struct
from pathlib import Path

from analyze_nexus_ymir_placement_writes import read_rows


def signed_word(value):
    value &= 0xffff
    return value - 0x10000 if value & 0x8000 else value


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("placement_dump", type=Path)
    parser.add_argument("--position-library", type=Path, required=True)
    args = parser.parse_args()
    receipt, rows = read_rows(args.placement_dump)
    if (receipt.get("trace_file_complete") != "1" or
            receipt.get("master_dropped") != "0" or receipt.get("slave_dropped") != "0"):
        parser.error("placement trace is incomplete")
    frames = collections.defaultdict(dict)
    pcs = {0: 0x601942c, 4: 0x6019430, 8: 0x6019434, 12: 0x6019438}
    for row in rows:
        offset = int(row["address"], 0) - 0x60746e8
        if offset not in pcs or row["width"] != "4":
            continue
        if (row["origin"] != "cpu" or row["sh2"] != "master" or
                int(row["instruction_pc"], 0) != pcs[offset]):
            parser.error("unexpected placement writer")
        frame = int(row["vdp1_frame"])
        if offset in frames[frame]:
            parser.error("duplicate placement write")
        frames[frame][offset] = int(row["value"], 0)
    if not frames or any(set(words) != set(pcs) for words in frames.values()):
        parser.error("incomplete placement record")
    lib = ctypes.CDLL(str(args.position_library.resolve()))
    rebase = lib.nexus_v1_saturn_rebase_offset_high
    rebase.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_char_p,
                       ctypes.c_size_t, ctypes.POINTER(ctypes.c_int16)]
    rebase.restype = ctypes.c_int
    position = lib.nexus_v1_saturn_placement_position
    position.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_int32,
                         ctypes.POINTER(ctypes.c_int32)]
    position.restype = ctypes.c_int
    records = {frame: struct.pack(">4I", *(words[i] for i in pcs))
               for frame, words in frames.items()}
    deltas = collections.Counter()
    crossings = []
    for frame in sorted(records):
        if frame - 1 not in records:
            continue
        previous, current = records[frame - 1], records[frame]
        old = struct.unpack(">4I", previous)
        new = struct.unpack(">4I", current)
        old_grid = (signed_word(old[0] >> 16), signed_word(old[0]))
        new_grid = (signed_word(new[0] >> 16), signed_word(new[0]))
        old_high = (signed_word(old[2] >> 16), signed_word(old[3] >> 16))
        new_high = (signed_word(new[2] >> 16), signed_word(new[3] >> 16))
        result = (ctypes.c_int16 * 2)(123, -456)
        if (rebase(previous, 15, current, len(current), result) or
                rebase(previous, len(previous), current, 3, result) or
                tuple(result) != (123, -456)):
            parser.error("native rebase changed output for a truncated record")
        if not rebase(previous, len(previous), current, len(current), result):
            parser.error("native rebase rejected a complete record")
        expected = tuple(signed_word(old_high[i] + (old_grid[i] - new_grid[i]) * 80)
                         for i in range(2))
        if tuple(result) != expected:
            parser.error("native rebase differs from SH-2 word arithmetic")
        # Preserve the old low words while moving the reference grid.
        rebased = struct.pack(">4I", new[0], old[1],
                              ((result[0] & 0xffff) << 16) | (old[2] & 0xffff),
                              ((result[1] & 0xffff) << 16) | (old[3] & 0xffff))
        before, after = (ctypes.c_int32 * 3)(), (ctypes.c_int32 * 3)()
        if (not position(previous, 16, 0, before) or not position(rebased, 16, 0, after)
                or tuple(before) != tuple(after)):
            parser.error("rebasing changed the world position")
        delta = tuple(signed_word(new_high[i] - result[i]) for i in range(2))
        deltas[delta] += 1
        if old_grid != new_grid:
            crossings.append((frame, old_grid, new_grid, tuple(result), delta))
    if not deltas:
        parser.error("no consecutive placement records")
    print(f"consecutive native rebase checks: {sum(deltas.values())}")
    print(f"movement high-word deltas: {dict(deltas)}")
    for crossing in crossings:
        print(f"grid crossing: {crossing}")


if __name__ == "__main__":
    main()
