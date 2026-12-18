#!/usr/bin/env python3
"""Compare native scaled travel with a Ymir trace containing live turn angles."""

import argparse
import ctypes
import hashlib
import struct
from pathlib import Path

from analyze_nexus_ymir_placement_writes import read_rows
from analyze_nexus_ymir_player_state import require


def verify(capture, dm_path, library):
    dm = dm_path.read_bytes()
    require(hashlib.md5(dm).hexdigest() == "e88d60859f65f08fa622e1992b02280f",
            "Expected the authenticated Japanese DM.BIN")
    fields, rows = read_rows(capture)
    memory = (capture / "wram-hi.bin").read_bytes()
    require(len(memory) == 0x100000, "Invalid high WRAM snapshot")
    placement = struct.unpack_from(">I", memory, 0x64564)[0]
    require(0x6000018 <= placement <= 0x60ffff0, "Invalid placement pointer")
    angle_address = placement - 0x18
    require(fields.get("trace_file_complete") == "1" and
            fields.get("master_dropped") == "0" and fields.get("slave_dropped") == "0" and
            int(fields["address_begin"], 0) <= angle_address and
            int(fields["address_end_exclusive"], 0) >= placement + 16,
            "Trace does not completely cover the angle and placement")
    lib = ctypes.CDLL(str(library.resolve()))
    move = lib.nexus_v1_saturn_move_scaled_placement
    move.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_uint8, ctypes.c_uint8,
                     ctypes.c_char_p, ctypes.c_size_t, ctypes.c_uint16, ctypes.c_int32,
                     ctypes.c_void_p, ctypes.c_size_t]
    move.restype = ctypes.c_int
    writers = {placement + i: pc for i, pc in
               zip((0, 4, 8, 12), (0x601942c, 0x6019430, 0x6019434, 0x6019438))}
    frames, angle = {}, None
    for row in rows:
        address = int(row["address"], 0)
        if address != angle_address and address not in writers:
            continue
        require(row["sh2"] == "master" and row["origin"] == "cpu",
                "Unexpected writer")
        frame, pc, value = (int(row[key], 0) for key in
                            ("vdp1_frame", "instruction_pc", "value"))
        if address == angle_address:
            require(row["width"] == "2" and pc == 0x6018c30 and value <= 0xffff,
                    "Unexpected angle writer")
            angle = value
        else:
            require(row["width"] == "4" and pc == writers[address] and angle is not None,
                    "Placement lacks a preceding live angle")
            entry = frames.setdefault(frame, {"angle": angle, "words": {}})
            require(entry["angle"] == angle and address not in entry["words"],
                    "Ambiguous placement frame")
            entry["words"][address] = value
    records = {}
    for frame, entry in frames.items():
        require(set(entry["words"]) == set(writers), "Incomplete placement record")
        records[frame] = (entry["angle"], struct.pack(">4I",
            *(entry["words"][placement + i] for i in (0, 4, 8, 12))))
    matched, noncardinal, scales = 0, 0, set()
    pose = None
    for frame in sorted(records):
        if frame - 1 not in records:
            continue
        angle, current = records[frame]
        previous = records[frame - 1][1]
        # The captured input uses the source's normal and doubled travel steps.
        candidates = []
        for scale in (0x400, 0x800):
            output = ctypes.create_string_buffer(16)
            status = move(previous, 16, 64, 64, dm, len(dm), angle, scale, output, 16)
            # The middle word belongs to a separate source path.
            if status >= 0 and output.raw[:2] == current[:2] and output.raw[2:4] == current[2:4] and output.raw[8:] == current[8:]:
                candidates.append(scale)
        require(len(candidates) == 1, f"Native travel differs at frame {frame}")
        matched += 1
        noncardinal += bool(angle & 0x3fff)
        scales.add(candidates[0])
        if angle & 0x3fff:
            pose = (frame, current + struct.pack(">H", angle))
    require(matched and noncardinal, "No verified noncardinal travel steps")
    return matched, noncardinal, sorted(scales), pose


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path)
    parser.add_argument("--dm-bin", type=Path, required=True)
    parser.add_argument("--position-library", type=Path, required=True)
    parser.add_argument("--export-pose", type=Path,
                        help="Write the last verified noncardinal pose to a new file")
    args = parser.parse_args()
    try:
        matched, angled, scales, pose = verify(args.capture, args.dm_bin, args.position_library)
        if args.export_pose:
            with args.export_pose.open("xb") as output:
                output.write(pose[1])
    except (ValueError, KeyError, OSError, struct.error) as error:
        parser.exit(1, str(error) + "\n")
    print(f"Verified {matched} travel steps, {angled} noncardinal, scales {scales}")
    if args.export_pose:
        print(f"Exported verified pose from frame {pose[0]}")


if __name__ == "__main__":
    main()
