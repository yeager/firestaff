#!/usr/bin/env python3
"""Verify the Nexus SCU DSP rotation inputs against a Ymir trace."""
import argparse
import csv
import ctypes
import json
from pathlib import Path
import struct


def number(value):
    return int(value, 0)


def receipt(path):
    return dict(line.split("=", 1) for line in path.read_text().splitlines() if "=" in line)


def rows(path):
    with path.open(newline="") as stream:
        return list(csv.DictReader(stream))


def signed32(value):
    return (value + 2**31) % 2**32 - 2**31


def reference(data, angle):
    def interpolate(magnitude):
        index, fraction = divmod(magnitude, 128)
        delta, base = struct.unpack_from(">HH", data, 0x3273c + 4 * index)
        return base + ((fraction * delta) >> 7)

    signed_angle = (angle + 32768) % 65536 - 32768
    magnitude = abs(signed_angle)
    negative_cosine = magnitude > 16384
    if negative_cosine:
        magnitude = 32768 - magnitude
    cosine = interpolate(16384 - magnitude)
    sine = interpolate(magnitude)
    return (-cosine if negative_cosine else cosine,
            -sine if signed_angle < 0 else sine)


def analyze(dump, dm_bin, frame, native_library=None):
    data = dm_bin.read_bytes()
    if len(data) < 0x3273c + 129 * 4:
        raise ValueError("DM.BIN is too short for the DSP table")
    read_receipt = receipt(dump / "sh2-memory-read-trace-bundle.txt")
    write_receipt = receipt(dump / "sh2-memory-write-trace-bundle.txt")
    for record in (read_receipt, write_receipt):
        if any(record.get(key) != value for key, value in (
                ("bundle_complete", "1"), ("trace_file_complete", "1"),
                ("master_dropped", "0"), ("slave_dropped", "0"))):
            raise ValueError("Incomplete trace")
    if (read_receipt.get("register_snapshot_file_complete") != "1" or
            read_receipt.get("instruction_pc") != "0x60426d2" or
            write_receipt.get("address_begin") != "0x5fe008c" or
            write_receipt.get("address_end_exclusive") != "0x5fe0090"):
        raise ValueError("Unexpected trace filters")
    reads = rows(dump / "sh2-memory-read-register-snapshots.csv")
    raw_reads = rows(dump / "sh2-memory-read-trace.csv")
    writes = rows(dump / "sh2-memory-write-trace.csv")
    if (len(reads) != int(read_receipt["register_snapshot_rows"]) or
            len(raw_reads) != int(read_receipt["trace_rows"]) or len(reads) != len(raw_reads) or
            len(writes) != int(write_receipt["trace_rows"])):
        raise ValueError("Trace row count mismatch")
    writes = [w for w in writes if number(w["caller_target"]) == 0x60426a4]
    if not reads or len(writes) != 3 * len(reads):
        raise ValueError("Unexpected number of DSP rotation calls")

    native = None
    if native_library:
        native = ctypes.CDLL(str(native_library.resolve())).nexus_v1_sh2_dsp_trig
        native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint16,
                           ctypes.POINTER(ctypes.c_int32), ctypes.POINTER(ctypes.c_int32)]
        buffer = ctypes.create_string_buffer(data)

    matches = 0
    for i, (read, raw) in enumerate(zip(reads, raw_reads)):
        magnitude, negative_sine, negative_cosine = (number(read[k]) for k in ("r4", "r6", "r7"))
        if not (0 <= magnitude <= 16384 and negative_sine in (0, 1) and negative_cosine in (0, 1)):
            raise ValueError("Invalid folded angle")
        if (read["sh2"] != "master" or read["origin"] != "cpu" or
                int(read["vdp1_frame"]) != frame or number(read["instruction_pc"]) != 0x60426d2 or
                number(read["address"]) != 0x604273c + 4 * (magnitude >> 7) or
                read["width"] != "2" or number(raw["address"]) != number(read["address"])):
            raise ValueError("Unexpected table read")
        angle = 32768 - magnitude if negative_cosine else magnitude
        if negative_sine:
            angle = -angle
        cosine, sine = reference(data, angle)
        if native:
            c, s = ctypes.c_int32(), ctypes.c_int32()
            if not native(buffer, len(data), angle & 65535, ctypes.byref(c), ctypes.byref(s)):
                raise ValueError("Native lookup rejected input")
            if (c.value, s.value) != (cosine, sine):
                raise ValueError("Native lookup differs from reference")
        actual = writes[3 * i:3 * i + 3]
        for write, pc in zip(actual, (0x6042722, 0x6042724, 0x6042726)):
            if (write["sh2"] != "master" or write["origin"] != "cpu" or
                    int(write["vdp1_frame"]) != frame or number(write["instruction_pc"]) != pc or
                    number(write["address"]) != 0x5fe008c or write["width"] != "4"):
                raise ValueError("Unexpected DSP port write")
        matches += [signed32(number(w["value"])) for w in actual] == [cosine, sine, sine]
    return {"frame": frame, "calls": len(reads), "matches": matches, "mismatches": len(reads) - matches}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dump", type=Path)
    parser.add_argument("dm_bin", type=Path)
    parser.add_argument("--frame", type=int, required=True)
    parser.add_argument("--native-library", type=Path)
    args = parser.parse_args()
    result = analyze(args.dump, args.dm_bin, args.frame, args.native_library)
    print(json.dumps(result, indent=2))
    if result["mismatches"]:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
