#!/usr/bin/env python3
"""Verify the retail SH-2 player-position copy in a Ymir debug capture."""
import argparse
import csv
import ctypes
import json
from pathlib import Path
import struct


def require(condition, message):
    if not condition:
        raise ValueError(message)


def receipt(path, version):
    fields = dict(line.split("=", 1) for line in path.read_text().splitlines() if "=" in line)
    require(fields.get("format") == version and fields.get("bundle_complete") == "1"
            and fields.get("master_dropped") == "0" and fields.get("slave_dropped") == "0"
            and fields.get("trace_file_complete") == "1", "Incomplete trace: " + str(path))
    return fields


def motion_steps(directory, entity, final_position):
    fields = receipt(directory / "sh2-memory-write-trace-bundle.txt",
                     "ymir-sh2-memory-write-trace-bundle-v2")
    require(int(fields["address_begin"], 0) <= entity and
            int(fields["address_end_exclusive"], 0) >= entity + 12,
            "Motion trace does not cover entity")
    with (directory / "sh2-memory-write-trace.csv").open(newline="") as stream:
        rows = list(csv.DictReader(stream))
    require(len(rows) == int(fields["trace_rows"]), "Motion row count mismatch")
    frames = {}
    for row in rows:
        address = int(row["address"], 0)
        if address not in (entity, entity + 8):
            continue
        pc = int(row["instruction_pc"], 0)
        require(row["width"] == "4" and row["origin"] == "cpu" and
                pc == (0x0601abfc if address == entity else 0x0601ac02),
                "Unexpected entity position store")
        values = frames.setdefault(int(row["vdp1_frame"]), {})
        require(address not in values, "Ambiguous entity position store")
        values[address] = int(row["value"], 0)
    require(frames and all(len(values) == 2 for values in frames.values()),
            "Incomplete entity position frames")
    ordered = sorted(frames.items())
    require([ordered[-1][1][entity], ordered[-1][1][entity + 8]] ==
            [final_position[0], final_position[2]], "Final motion position differs")
    changes = []
    previous = None
    for frame, values in ordered:
        current = (values[entity], values[entity + 8])
        if previous is not None and current != previous:
            delta = [((a - b + 0x80000000) & 0xffffffff) - 0x80000000
                     for a, b in zip(current, previous)]
            changes.append({"frame": frame, "delta_xz": delta})
        previous = current
    return {"frames": len(ordered), "changes": changes}


def analyze(directory, frame=None, position_library=None, motion_dump=None):
    memory = (directory / "wram-hi.bin").read_bytes()
    require(len(memory) == 0x100000, "Unexpected high WRAM size")

    def raw(address, size):
        offset = address - 0x06000000
        require(0 <= offset <= len(memory) - size, "Address outside high WRAM")
        return memory[offset:offset + size]

    # Verify the caller loads R5 from the literal and calls the copy routine.
    require(raw(0x06010d40, 8).hex() == "d551d254420be401", "Unexpected caller instructions")
    require(struct.unpack(">I", raw(0x06010e88, 4))[0] == 0x0604be38,
            "Unexpected player-position literal")
    require(raw(0x06089322, 14).hex() == "63522432525114215352a00c1432",
            "Unexpected copy instructions")
    require(raw(0x0608a0f4, 6).hex() == "63e250422302", "Unexpected camera matrix load")

    wr = receipt(directory / "sh2-memory-write-trace-bundle.txt",
                 "ymir-sh2-memory-write-trace-bundle-v2")
    rd = receipt(directory / "sh2-memory-read-trace-bundle.txt",
                 "ymir-sh2-memory-read-trace-bundle-v3")
    require(wr.get("address_begin") == "0x609707c" and
            wr.get("address_end_exclusive") == "0x60970a4", "Unexpected write range")
    require(rd.get("instruction_pc") == "0x608a0f6" and
            rd.get("register_snapshot_file_complete") == "1", "Unexpected read trace")
    with (directory / "sh2-memory-write-trace.csv").open(newline="") as stream:
        writes = list(csv.DictReader(stream))
    with (directory / "sh2-memory-read-register-snapshots.csv").open(newline="") as stream:
        reads = list(csv.DictReader(stream))
    require(len(writes) == int(wr["trace_rows"]) and
            len(reads) == int(rd["register_snapshot_rows"]), "Trace row count mismatch")
    last_frame = max(int(row["vdp1_frame"]) for row in writes)
    if frame is None:
        frame = last_frame
    require(frame == last_frame, "Only the final traced frame can be compared with the dump")
    selected = [row for row in writes if int(row["vdp1_frame"]) == frame]
    expected = [(0x06089324, 0x06097088), (0x06089328, 0x0609708c),
                (0x0608932e, 0x06097090)]
    position = []
    for pc, address in expected:
        matches = [row for row in selected if int(row["instruction_pc"], 0) == pc
                   and int(row["address"], 0) == address and row["width"] == "4"]
        require(len(matches) == 1, "Missing or ambiguous position write")
        position.append(int(matches[0]["value"], 0))
    source = list(struct.unpack(">3I", raw(0x0604be38, 12)))
    copied = list(struct.unpack(">3I", raw(0x06097088, 12)))
    require(position == source == copied, "Final source and copied position differ")
    matrix_reads = [row for row in reads if int(row["vdp1_frame"]) == frame]
    require(matrix_reads and all(int(row["r4"], 0) == 0x0609707c and
                                int(row["address"], 0) == 0x06097084
                                for row in matrix_reads), "Unexpected matrix input")
    require(raw(0x0601abfc, 8).hex() == "22e23c0c62f212c2",
            "Unexpected position stores")
    placement = struct.unpack(">I", raw(0x06064564, 4))[0]
    grid_x, grid_z = struct.unpack(">2h", raw(placement, 4))
    offset_x, offset_z = struct.unpack(">2i", raw(placement + 8, 8))
    # The SH-2 fixed multiply by 0x400 is an arithmetic shift by six.
    def axis(grid, offset):
        value = (grid * 0x14000 + offset // 64 + 0xa000) & 0xffffffff
        return value if value < 0x80000000 else value - 0x100000000
    projected = [axis(grid_x, offset_x), axis(grid_z, offset_z)]
    if position_library:
        lib = ctypes.CDLL(str(position_library.resolve()))
        function = lib.nexus_v1_saturn_position
        function.argtypes = [ctypes.c_int16, ctypes.c_int16, ctypes.c_int32,
                             ctypes.c_int32, ctypes.POINTER(ctypes.c_int32)]
        function.restype = ctypes.c_int
        result = (ctypes.c_int32 * 2)()
        require(function(grid_x, grid_z, offset_x, offset_z, result) == 1
                and list(result) == projected, "Native position mismatch")
    entity = struct.unpack(">I", raw(0x0606455c, 4))[0]
    entity_position = list(struct.unpack(">3I", raw(entity, 12)))
    require([entity_position[0], entity_position[2]] == projected and
            entity_position[0] == source[0] and entity_position[2] == source[2],
            "Placement, entity and player-state X/Z differ")
    result = {"frame": frame, "entity_address": hex(entity), "entity_position": entity_position,
            "placement_address": hex(placement), "grid_xz": [grid_x, grid_z],
            "offset_xz": [offset_x, offset_z], "source_address": "0x0604be38",
            "state_address": "0x06097088", "position": position,
            "camera_position": list(struct.unpack(">3I", raw(0x0609707c, 12))),
            "matrix_translation": [struct.unpack(">I", raw(a, 4))[0] for a in
                                   (0x060969e0, 0x060969f0, 0x06096a00)],
            "matrix_read_count": len(matrix_reads)}
    if motion_dump:
        result["motion"] = motion_steps(motion_dump, entity, entity_position)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path)
    parser.add_argument("--frame", type=int)
    parser.add_argument("--position-library", type=Path)
    parser.add_argument("--motion-dump", type=Path)
    args = parser.parse_args()
    try:
        print(json.dumps(analyze(args.capture, args.frame, args.position_library, args.motion_dump), indent=2))
    except (ValueError, KeyError, OSError, struct.error) as error:
        parser.exit(1, str(error) + "\n")


if __name__ == "__main__":
    main()
