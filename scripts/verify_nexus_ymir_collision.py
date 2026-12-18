#!/usr/bin/env python3
"""Compare bounded-cell collision with paired Ymir SH-2 captures."""
import argparse
import collections
import csv
import ctypes
import hashlib
from pathlib import Path
import struct


def require(condition, message):
    if not condition:
        raise ValueError(message)


def receipt(path):
    return dict(line.split("=", 1) for line in path.read_text().splitlines() if "=" in line)


def rows(path):
    with path.open(newline="", encoding="utf-8") as source:
        return list(csv.DictReader(source))


def number(row, field):
    return int(row[field], 0)


class Bounds(ctypes.Structure):
    _fields_ = [(name, ctypes.c_int16) for name in ("x1", "z1", "x2", "z2")]


def verify(capture, cells, level_path, library, player_writes=None, masks=None,
           responses=None):
    for directory, name in ((capture, "write"), (capture, "read"), (cells, "read")):
        bundle = receipt(directory / f"sh2-memory-{name}-trace-bundle.txt")
        require(bundle.get("bundle_complete") == "1" and
                bundle.get("trace_file_complete") == "1" and
                bundle.get("master_dropped") == "0" and
                bundle.get("slave_dropped") == "0", "Incomplete trace")
        if name == "read":
            require(bundle.get("register_snapshot_file_complete") == "1" and
                    number(bundle, "instruction_pc") ==
                    (0x6019740 if directory == capture else 0x601947c),
                    "Unexpected read trace")
    write_bundle = receipt(capture / "sh2-memory-write-trace-bundle.txt")
    require(number(write_bundle, "address_begin") == 0x60ffea0 and
            number(write_bundle, "address_end_exclusive") == 0x60ffef0,
            "Unexpected write range")
    level = level_path.read_bytes()
    require(hashlib.sha256(level).hexdigest() ==
            "b359a89ffa344439b6d0d15de223f3211caa7725b13dfdb4461b579c48f06723",
            "Unexpected LEV01 identity")
    ram = (capture / "wram-hi.bin").read_bytes()
    require(len(ram) == 0x100000, "Invalid high WRAM")
    def ram_long(address):
        offset = address - 0x6000000
        require(0 <= offset <= len(ram) - 4, "WRAM pointer outside capture")
        return int.from_bytes(ram[offset:offset + 4], "big")
    header = ram_long(0x606457c)
    grid_base = ram_long(header + 20)
    width = ram[header - 0x6000000 + 2]
    require(width == 64, "Unexpected source grid width")
    block = int.from_bytes(level[12:14], "big") * 2048
    grid = block + int.from_bytes(level[block + 20:block + 24], "big")
    table = block + int.from_bytes(level[block + 24:block + 28], "big")

    lib = ctypes.CDLL(str(library.resolve()))
    normalize = lib.nexus_v1_saturn_normalize_placement
    normalize.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint8,
                          ctypes.c_uint8, ctypes.c_void_p, ctypes.c_size_t]
    normalize.restype = ctypes.c_int
    bounds = lib.nexus_v1_saturn_cell_bounds
    bounds.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
                       ctypes.c_size_t, ctypes.POINTER(Bounds)]
    bounds.restype = ctypes.c_int
    collide = lib.nexus_v1_saturn_cell_motion_collision
    collide.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
                        ctypes.c_size_t, ctypes.POINTER(Bounds)]
    collide.restype = ctypes.c_int32
    rejected = lib.nexus_v1_saturn_collision_cell_rejected
    rejected.argtypes = [ctypes.c_void_p, ctypes.c_size_t] * 3
    rejected.restype = ctypes.c_int
    mask_function = lib.nexus_v1_saturn_collision_probe_mask
    mask_function.argtypes = [ctypes.POINTER(ctypes.c_int32), ctypes.c_size_t]
    mask_function.restype = ctypes.c_int
    retry = lib.nexus_v1_saturn_collision_retry_required
    retry.argtypes = [ctypes.c_uint32, ctypes.c_uint8]
    retry.restype = ctypes.c_int

    memory = bytearray(0x50)
    samples = []
    initialized = set()
    for row in rows(capture / "sh2-memory-write-trace.csv"):
        require(row["sh2"] == "master" and row["origin"] == "cpu", "Unexpected writer")
        pc, address, width_bytes, value = (number(row, key) for key in
                                         ("instruction_pc", "address", "width", "value"))
        if pc == 0x6019122:
            initialized.clear()
        if 0x60ffea0 <= address and address + width_bytes <= 0x60ffef0:
            offset = address - 0x60ffea0
            memory[offset:offset + width_bytes] = value.to_bytes(width_bytes, "big")
        if pc in (0x6019122, 0x6019126, 0x601912a, 0x601912e):
            initialized.add(pc)
        if pc == 0x60197b0 and address == 0x60ffed4:
            require(len(initialized) == 4, "Incomplete original placement")
            samples.append((row["vdp1_frame"], bytes(memory[:16]), bytes(memory[40:56])))

    returns = rows(capture / "sh2-memory-read-register-snapshots.csv")
    lookups = rows(cells / "sh2-memory-read-register-snapshots.csv")
    require(samples and len(samples) == len(returns) == len(lookups), "Unpaired traces")
    counts = collections.Counter()
    frame_hits = collections.defaultdict(bool)
    frame_results = collections.defaultdict(list)
    origins = {}
    for (frame, original, raw), result, lookup in zip(samples, returns, lookups):
        require(result["sh2"] == lookup["sh2"] == "master" and
                result["origin"] == lookup["origin"] == "cpu" and
                number(result, "instruction_pc") == 0x6019740 and
                number(lookup, "instruction_pc") == 0x601947c and
                frame == result["vdp1_frame"] == lookup["vdp1_frame"] and
                result["r8"] == lookup["r8"] and
                number(result, "r13") == 0x60ffec8 and
                number(result, "r14") == 0x60ffea0, "Ambiguous call pairing")
        output = ctypes.create_string_buffer(16)
        require(normalize(raw, 16, 64, 64, output, 16) >= 0, "Invalid candidate")
        candidate = output.raw
        x, z = struct.unpack_from(">hh", candidate)
        require(0 <= x < width and 0 <= z < 64, "Candidate outside level")
        cell_offset = grid + (z * width + x) * 8
        cell = level[cell_offset:cell_offset + 8]
        pointer = grid_base + (z * width + x) * 8
        require(number(lookup, "r0") == pointer and
                ram[pointer - 0x6000000:pointer - 0x6000000 + 8] == cell,
                "Source lookup differs from authenticated level")
        selected = Bounds()
        status = bounds(cell, len(cell), level[table:], len(level) - table,
                        ctypes.byref(selected))
        require(status in (0, 1), "Invalid bounds")
        actual = -1 if status == 1 else collide(candidate, 16, original, 16,
                                                ctypes.byref(selected))
        observed = number(result, "r0")
        if observed >= 0x80000000:
            observed -= 0x100000000
        require(actual == observed, f"Collision mismatch at frame {frame}")
        early = rejected(cell, len(cell), candidate, 16, original, 16)
        require(early in (0, 1) and (not early or observed == -1),
                f"Early cell rejection mismatch at frame {frame}")
        counts[observed] += 1
        frame_hits[frame] |= observed != -1
        frame_results[frame].append(actual)
        if frame in origins:
            require(origins[frame] == original, "Origin changed during a collision pass")
        origins[frame] = original
    if masks:
        bundle = receipt(masks / "sh2-memory-read-trace-bundle.txt")
        require(bundle.get("bundle_complete") == "1" and
                bundle.get("register_snapshot_file_complete") == "1" and
                bundle.get("master_dropped") == "0" and
                number(bundle, "instruction_pc") == 0x6019400,
                "Incomplete collision mask trace")
        seen = set()
        for row in rows(masks / "sh2-memory-read-register-snapshots.csv"):
            frame = row["vdp1_frame"]
            require(frame in frame_results and frame not in seen and
                    row["sh2"] == "master" and row["origin"] == "cpu" and
                    number(row, "instruction_pc") == 0x6019400 and
                    len(frame_results[frame]) == 5, "Ambiguous mask trace")
            values = (ctypes.c_int32 * 5)(*frame_results[frame])
            require(mask_function(values, 5) == number(row, "r12"),
                    f"Collision mask mismatch at frame {frame}")
            seen.add(frame)
        require(seen == {frame for frame, hit in frame_hits.items() if hit},
                "Missing collision masks")
    if responses:
        bundle = receipt(responses / "sh2-memory-read-trace-bundle.txt")
        require(bundle.get("bundle_complete") == "1" and
                bundle.get("register_snapshot_file_complete") == "1" and
                bundle.get("master_dropped") == "0" and
                number(bundle, "instruction_pc") == 0x6019442,
                "Incomplete collision response trace")
        actor = ram_long(0x6064568) - 0x6000000
        require(0 <= actor < len(ram) - 1, "Invalid actor pointer")
        actor_mode = ram[actor + 1]
        seen = set()
        for row in rows(responses / "sh2-memory-read-register-snapshots.csv"):
            frame = row["vdp1_frame"]
            require(frame in frame_results and frame not in seen and
                    row["sh2"] == "master" and row["origin"] == "cpu" and
                    number(row, "instruction_pc") == 0x6019442 and
                    len(frame_results[frame]) == 5, "Ambiguous response trace")
            values = (ctypes.c_int32 * 5)(*frame_results[frame])
            mask = mask_function(values, 5)
            response = number(row, "r0")
            require(mask == number(row, "r12") and
                    (mask, response) in ((0, 0), (12, 0x22)) and
                    not retry(response, actor_mode),
                    f"Unexpected response at frame {frame}")
            seen.add(frame)
        require(seen == set(frame_results), "Missing collision responses")
    if player_writes:
        bundle = receipt(player_writes / "sh2-memory-write-trace-bundle.txt")
        player = ram_long(0x6064564)
        require(bundle.get("bundle_complete") == "1" and
                bundle.get("trace_file_complete") == "1" and
                bundle.get("master_dropped") == "0" and
                bundle.get("slave_dropped") == "0" and
                number(bundle, "address_begin") == player and
                number(bundle, "address_end_exclusive") == player + 16,
                "Incomplete player placement trace")
        writes = collections.defaultdict(dict)
        for row in rows(player_writes / "sh2-memory-write-trace.csv"):
            frame = row["vdp1_frame"]
            address = number(row, "address")
            offset = address - player
            require(frame in frame_hits and row["sh2"] == "master" and
                    row["origin"] == "cpu" and number(row, "width") == 4 and
                    offset in (0, 4, 8, 12) and
                    number(row, "instruction_pc") == 0x601942c + offset // 4 * 4 and
                    offset not in writes[frame], "Unexpected player placement writer")
            writes[frame][offset] = number(row, "value").to_bytes(4, "big")
        require(any(frame_hits.values()) and not all(frame_hits.values()) and writes,
                "Capture lacks both hit and movement evidence")
        for frame, hit in frame_hits.items():
            words = writes.get(frame, {})
            require(not words if hit else len(words) == 4,
                    f"Unexpected placement commit at frame {frame}")
            following = str(int(frame) + 1)
            if words and following in origins:
                record = b"".join(words[i] for i in (0, 4, 8, 12))
                require(record[:4] == origins[following][:4] and
                        record[8:] == origins[following][8:],
                        "Committed placement differs from next origin")
    return counts


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path, help="Paired write and return capture with high WRAM")
    parser.add_argument("cells", type=Path, help="Matching source cell lookup capture")
    parser.add_argument("--level", required=True, type=Path)
    parser.add_argument("--library", required=True, type=Path)
    parser.add_argument("--player-writes", type=Path,
                        help="Paired player placement write capture")
    parser.add_argument("--masks", type=Path, help="Paired collision mask capture")
    parser.add_argument("--responses", type=Path, help="Paired collision response capture")
    args = parser.parse_args()
    print("Verified collision returns:", dict(verify(args.capture, args.cells, args.level,
                                                    args.library, args.player_writes,
                                                    args.masks, args.responses)))


if __name__ == "__main__":
    main()
