#!/usr/bin/env python3
"""Compare the native face flag calculation with a bounded Ymir SH-2 capture."""
import argparse
import csv
import ctypes
from pathlib import Path


def receipt(path):
    return dict(line.split("=", 1) for line in path.read_text().splitlines() if "=" in line)


def signed(value):
    return value - (1 << 32) if value >= (1 << 31) else value


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dumps", type=Path, required=True)
    parser.add_argument("--library", type=Path, required=True)
    parser.add_argument("--require-matches", type=int, default=1)
    args = parser.parse_args()
    for name in ("sh2-memory-read-trace-bundle.txt", "sh2-memory-write-trace-bundle.txt"):
        meta = receipt(args.dumps / name)
        if any(int(meta.get(key, "-1"), 0) != 0 for key in ("master_dropped", "slave_dropped")):
            parser.error(f"incomplete trace: {name}")
    lib = ctypes.CDLL(str(args.library.resolve()))
    vector = ctypes.c_int32 * 3
    function = lib.nexus_v1_face_visibility_flags
    function.argtypes = [ctypes.POINTER(ctypes.c_int32)] * 4 + [ctypes.POINTER(ctypes.c_uint32)]
    function.restype = ctypes.c_int
    with (args.dumps / "sh2-memory-read-register-snapshots.csv").open() as stream:
        reads = [r for r in csv.DictReader(stream)
                 if r["sh2"] == "master" and r["instruction_pc"] == "0x608ef82"]
    # Each MAC reads two operands and produces two register snapshots.
    if len(reads) % 2:
        parser.error("unpaired MAC read snapshots")
    reads = reads[::2]
    memory = {}
    normal_writes = []
    matched = skipped = failures = 0

    def vector_at(address):
        return [signed(memory[address + 4 * i]) for i in range(3)]

    with (args.dumps / "sh2-memory-write-trace.csv").open() as stream:
        for row in csv.DictReader(stream):
            if row["sh2"] != "master":
                continue
            address, value = int(row["address"], 0), int(row["value"], 0)
            if int(row["width"]) == 4:
                memory[address] = value
            pc = row["instruction_pc"]
            if pc == "0x608ef2c":
                normal_writes = [address]
            elif pc in ("0x608ef40", "0x608ef54"):
                normal_writes.append(address)
            elif pc == "0x608ef92":
                if len(normal_writes) == 3:
                    index = matched + skipped
                    if index >= len(reads):
                        parser.error("more flag writes than MAC snapshots")
                    read = reads[index]
                    if int(read["r7"], 0) != address:
                        parser.error("flag and MAC sequences differ")
                    try:
                        normal = vector_at(int(read["r11"], 0))
                        vertex = vector_at(int(read["r10"], 0))
                        direction = vector_at(int(read["r8"], 0))
                    except KeyError:
                        skipped += 1
                        normal_writes = []
                        continue
                    accumulator = (int(read["mach"], 0) << 32) | int(read["macl"], 0)
                    expected = sum(normal[i] * vertex[i] for i in range(2)) & ((1 << 64) - 1)
                    if accumulator != expected:
                        # Both SH-2s can write the shared vertex workspace.
                        skipped += 1
                    else:
                        flags = ctypes.c_uint32()
                        ok = function(vector(*normal), vector(*direction), vector(*vertex),
                                      vector(0, 0, 0), ctypes.byref(flags))
                        matched += 1
                        if not ok or flags.value != value:
                            failures += 1
                normal_writes = []
    print(f"Compared {matched} flags, skipped {skipped} shared or unavailable inputs, "
          f"{failures} mismatches")
    return int(matched < args.require_matches or failures != 0 or matched + skipped != len(reads))


if __name__ == "__main__":
    raise SystemExit(main())
