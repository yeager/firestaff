#!/usr/bin/env python3
"""Check native placement rebasing against consecutive Ymir placement writes."""

import argparse
import collections
import ctypes
import csv
import struct
from pathlib import Path

from analyze_nexus_ymir_placement_writes import read_rows
from analyze_nexus_ymir_player_state import receipt as read_receipt_file


def signed_word(value):
    value &= 0xffff
    return value - 0x10000 if value & 0x8000 else value


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("placement_dump", type=Path)
    parser.add_argument("--position-library", type=Path, required=True)
    parser.add_argument("--dm-bin", type=Path,
                        help="also check cardinal movement with the retail trigonometry table")
    parser.add_argument("--stack-dump", type=Path,
                        help="paired Ymir stack-write capture for normalization")
    parser.add_argument("--stack-read-dump", type=Path,
                        help="paired 0x0601942a read-register capture")
    parser.add_argument("--composed-move", action="store_true",
                        help="also check the native placement movement entry point")
    args = parser.parse_args()
    if args.composed_move and not args.dm_bin:
        parser.error("--composed-move requires --dm-bin")
    if bool(args.stack_dump) != bool(args.stack_read_dump):
        parser.error("provide both stack and stack-read dumps")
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
    normalize = lib.nexus_v1_saturn_normalize_placement
    normalize.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_uint8,
                          ctypes.c_uint8, ctypes.c_void_p, ctypes.c_size_t]
    normalize.restype = ctypes.c_int
    stack = {}
    if args.stack_dump:
        stack_receipt, stack_rows = read_rows(args.stack_dump)
        if (stack_receipt.get("trace_file_complete") != "1" or
                stack_receipt.get("master_dropped") != "0" or
                stack_receipt.get("slave_dropped") != "0"):
            parser.error("stack trace is incomplete")
        read_receipt = read_receipt_file(args.stack_read_dump / "sh2-memory-read-trace-bundle.txt",
                               "ymir-sh2-memory-read-trace-bundle-v3")
        if (read_receipt.get("trace_file_complete") != "1" or
                read_receipt.get("register_snapshot_file_complete") != "1" or
                read_receipt.get("master_dropped") != "0" or
                read_receipt.get("slave_dropped") != "0" or
                int(read_receipt.get("instruction_pc", "0"), 0) != 0x601942a):
            parser.error("stack read trace is incomplete or has the wrong PC")
        with (args.stack_read_dump / "sh2-memory-read-register-snapshots.csv").open(newline="") as stream:
            snapshots = list(csv.DictReader(stream))
        if len(snapshots) != int(read_receipt["register_snapshot_rows"]):
            parser.error("stack register snapshot count differs from receipt")
        pointers = {}
        for row in snapshots:
            frame = int(row["vdp1_frame"])
            pointer = int(row["r2"], 0)
            if (row["sh2"] != "master" or row["origin"] != "cpu" or
                    row["registers_available"] != "1" or
                    int(row["instruction_pc"], 0) != 0x601942a or
                    int(row["address"], 0) != pointer or row["width"] != "4" or
                    frame in pointers):
                parser.error("unexpected placement temporary read")
            pointers[frame] = pointer
        writers = {0x60197aa: 8, 0x60197b0: 12}
        for row in stack_rows:
            pc = int(row["instruction_pc"], 0)
            if pc not in writers:
                continue
            frame = int(row["vdp1_frame"])
            if (row["origin"] != "cpu" or row["sh2"] != "master" or
                    row["width"] != "4" or frame not in pointers or
                    int(row["address"], 0) != pointers[frame] + writers[pc]):
                parser.error("unexpected placement temporary writer")
            frame = int(row["vdp1_frame"])
            if pc in stack.setdefault(frame, {}):
                parser.error("duplicate placement temporary")
            stack[frame][pc] = int(row["value"], 0)
    movement = trig = dm = heading = None
    if args.dm_bin:
        dm = args.dm_bin.read_bytes()
        memory = (args.placement_dump / "wram-hi.bin").read_bytes()
        if len(memory) != 0x100000:
            parser.error("unexpected high WRAM size")
        heading = int.from_bytes(memory[0x64546:0x64548], "big")
        trig = lib.nexus_v1_sh2_trig
        trig.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_uint16,
                         ctypes.POINTER(ctypes.c_int32), ctypes.POINTER(ctypes.c_int32)]
        trig.restype = ctypes.c_int
        movement = lib.nexus_v1_sh2_move_horizontal
        movement.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_uint16,
                             ctypes.c_int32, ctypes.POINTER(ctypes.c_int32)]
        movement.restype = ctypes.c_int
        cosine, sine = ctypes.c_int32(), ctypes.c_int32()
        if not trig(dm, len(dm), heading, ctypes.byref(cosine), ctypes.byref(sine)):
            parser.error("retail trigonometry table is unavailable")
        if sorted((abs(sine.value), abs(cosine.value))) != [0, 65536]:
            parser.error("captured heading is not cardinal")
    move_placement = None
    if args.composed_move:
        move_placement = lib.nexus_v1_saturn_move_placement
        move_placement.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_uint8,
                                   ctypes.c_uint8, ctypes.c_char_p, ctypes.c_size_t,
                                   ctypes.c_uint16, ctypes.c_int32, ctypes.c_void_p,
                                   ctypes.c_size_t]
        move_placement.restype = ctypes.c_int
    deltas = collections.Counter()
    scales = collections.Counter()
    normalized = collections.Counter()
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
        if args.stack_dump and frame in stack:
            raw = stack[frame]
            if set(raw) != {0x60197aa, 0x60197b0}:
                parser.error("incomplete placement temporary")
            # The temporary holds the pre-normalization offsets. The
            # preceding placement supplies its reference grid.
            candidate = struct.pack(">4I", old[0], old[1],
                                    raw[0x60197aa], raw[0x60197b0])
            result_bytes = ctypes.create_string_buffer(16)
            status = normalize(candidate, 16, 64, 64, result_bytes, 16)
            if status < 0:
                parser.error("native normalization rejected the captured placement")
            out = struct.unpack(">4I", result_bytes.raw)
            if (out[0], out[2], out[3]) != (new[0], new[2], new[3]):
                parser.error("native normalization differs from the placement trace")
            normalized[status] += 1
        if movement:
            rebased_words = struct.unpack(">4I", rebased)
            signed32 = lambda value: ctypes.c_int32(value).value
            offsets = (ctypes.c_int32 * 3)(signed32(rebased_words[2]), 0,
                                          signed32(rebased_words[3]))
            target = (signed32(new[2]), signed32(new[3]))
            dx = signed32(target[0] - offsets[0])
            dz = signed32(target[1] - offsets[2])
            # Infer the signed scale from the recorded displacement. This
            # checks the vector arithmetic without assuming input timing.
            scale = dx * 65536 // sine.value if sine.value else dz * 65536 // cosine.value
            if not -(1 << 31) <= scale < (1 << 31):
                parser.error("movement scale exceeds a signed long")
            if (not movement(dm, len(dm), heading, scale, offsets) or
                    (offsets[0], offsets[2]) != target):
                parser.error("native movement vector differs from the trace")
            # Exercise the native vector producer and normalizer together.
            # The middle word is owned by a separate source path.
            candidate_offsets = (ctypes.c_int32 * 3)(signed32(old[2]), 0,
                                                       signed32(old[3]))
            if not movement(dm, len(dm), heading, scale, candidate_offsets):
                parser.error("native movement rejected the source data")
            candidate = struct.pack(">4I", old[0], old[1],
                                    candidate_offsets[0] & 0xffffffff,
                                    candidate_offsets[2] & 0xffffffff)
            normalized_bytes = ctypes.create_string_buffer(16)
            if normalize(candidate, 16, 64, 64, normalized_bytes, 16) < 0:
                parser.error("native normalization rejected moved placement")
            normalized_words = struct.unpack(">4I", normalized_bytes.raw)
            if (normalized_words[0], normalized_words[2], normalized_words[3]) != (
                    new[0], new[2], new[3]):
                parser.error("composed movement differs from the placement trace")
            if move_placement:
                moved = ctypes.create_string_buffer(16)
                if move_placement(previous, 16, 64, 64, dm, len(dm), heading,
                                  scale, moved, 16) < 0:
                    parser.error("native placement movement rejected the source data")
                moved_words = struct.unpack(">4I", moved.raw)
                if (moved_words[0], moved_words[2], moved_words[3]) != (
                        new[0], new[2], new[3]):
                    parser.error("native placement movement differs from the trace")
                if moved_words[1] != old[1]:
                    parser.error("native placement movement changed the middle long")
                if not scales:
                    alias = ctypes.create_string_buffer(previous, 16)
                    for record_size, dm_size, capacity in ((15, len(dm), 16),
                                                          (16, 0, 16), (16, len(dm), 15)):
                        if (move_placement(alias, record_size, 64, 64, dm, dm_size, heading,
                                           scale, alias, capacity) != -1 or alias.raw != previous):
                            parser.error("invalid placement movement changed the output")
                    if (move_placement(alias, 16, 64, 64, dm, len(dm), heading,
                                       scale, alias, 16) < 0 or alias.raw != moved.raw):
                        parser.error("in-place placement movement differs")
            scales[scale] += 1
        delta = tuple(signed_word(new_high[i] - result[i]) for i in range(2))
        deltas[delta] += 1
        if old_grid != new_grid:
            crossings.append((frame, old_grid, new_grid, tuple(result), delta))
    if not deltas:
        parser.error("no consecutive placement records")
    print(f"consecutive native rebase checks: {sum(deltas.values())}")
    print(f"movement high-word deltas: {dict(deltas)}")
    if args.stack_dump:
        if sum(normalized.values()) != len(stack) or not normalized:
            parser.error("stack and placement frame ranges do not fully overlap")
        print(f"native normalization checks by changed flag: {dict(normalized)}")
    if movement:
        print(f"native cardinal vector checks by observed scale: {dict(scales)}")
    for crossing in crossings:
        print(f"grid crossing: {crossing}")


if __name__ == "__main__":
    main()
