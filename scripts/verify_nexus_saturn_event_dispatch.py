#!/usr/bin/env python3
"""Compare native event case targets with a retail image and Ymir reads."""

import argparse
import csv
import ctypes
import hashlib
import os
from pathlib import Path
import subprocess
import tempfile

DM_SHA256 = "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124"


def require(condition, message):
    if not condition:
        raise ValueError(message)


def verify(image_path, trace_dir, library, runtime_wram=None, expected_events=(18, 19, 32)):
    image = image_path.read_bytes()
    require(hashlib.sha256(image).hexdigest() == DM_SHA256, "unrecognized DM.BIN")
    data = (ctypes.c_uint8 * len(image)).from_buffer_copy(image)
    lib = ctypes.CDLL(str(library))
    route = lib.nexus_v1_saturn_event_route
    route.argtypes = [ctypes.POINTER(ctypes.c_uint8), ctypes.c_size_t,
                      ctypes.c_int32, ctypes.POINTER(ctypes.c_uint32)]
    targets = []
    for event_id in range(2, 61):
        entry = 0x2b4 + 2 * (event_id - 2)
        expected = 0x29e + int.from_bytes(image[entry:entry + 2], "big", signed=True)
        target = ctypes.c_uint32()
        require(route(data, len(image), event_id, ctypes.byref(target)) == 1 and
                target.value == expected, f"case {event_id} differs")
        targets.append(expected)
    if runtime_wram is not None:
        memory = runtime_wram.read_bytes()
        require(len(memory) == 0x100000, "unexpected high WRAM dump size")
        require(memory[0x102b4:0x1032a] == image[0x2b4:0x32a],
                "runtime dispatch table differs from retail image")
        for target in targets:
            require(0 <= target <= len(image) - 8 and
                    memory[0x10000 + target:0x10008 + target] == image[target:target + 8],
                    f"runtime target prefix differs at {target:#x}")
        print("Verified runtime table and 59 target prefixes in the captured high WRAM")
    bundle = dict(line.split("=", 1) for line in
                  (trace_dir / "sh2-memory-read-trace-bundle.txt").read_text().splitlines()
                  if "=" in line)
    require(bundle.get("bundle_complete") == "1" and bundle.get("master_dropped") == "0",
            "incomplete read trace")
    with (trace_dir / "sh2-memory-read-trace.csv").open(newline="") as stream:
        reads = list(csv.DictReader(stream))
    with (trace_dir / "sh2-memory-read-register-snapshots.csv").open(newline="") as stream:
        snapshots = list(csv.DictReader(stream))
    require(len(reads) == len(snapshots) == int(bundle["trace_rows"]),
            "read trace row count mismatch")
    observed = []
    for read, registers in zip(reads, snapshots):
        require(read["sh2"] == registers["sh2"] == "master" and
                int(read["instruction_pc"], 0) == 0x6010298 and
                int(registers["pc"], 0) == 0x6010298 and
                int(registers["pr"], 0) == 0x6010bf2 and
                registers["registers_available"] == "1" and
                int(registers["r0"], 0) == 0x60102b4,
                "unexpected dispatcher read context")
        index = int(registers["r1"], 0)
        require(index % 2 == 0 and int(read["address"], 0) == 0x60102b4 + index,
                "relative table index mismatch")
        event_id = 2 + index // 2
        target = ctypes.c_uint32()
        require(route(data, len(image), event_id, ctypes.byref(target)) == 1,
                "native route rejected observed event")
        observed.append((event_id, target.value))
    require(observed == [(event, targets[event - 2]) for event in expected_events],
            "unexpected retail case sequence")
    print(f"Verified 59 retail case targets and {len(observed)} observed dispatcher table reads")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm_bin", type=Path)
    parser.add_argument("trace_directory", type=Path)
    parser.add_argument("--runtime-wram", type=Path,
                        help="Ymir high WRAM dump from the same capture")
    parser.add_argument("--expected-events", default="18,19,32",
                        help="Expected event IDs in capture order, comma-separated")
    args = parser.parse_args()
    try:
        expected = tuple(int(value) for value in args.expected_events.split(","))
        require(all(2 <= event <= 60 for event in expected), "event ID outside 2–60")
    except ValueError as error:
        parser.error(str(error))
    root = Path(__file__).resolve().parents[1]
    with tempfile.TemporaryDirectory() as temp:
        library = Path(temp) / "routes.so"
        flags = ["-dynamiclib"] if os.uname().sysname == "Darwin" else ["-shared", "-fPIC"]
        subprocess.run([os.environ.get("CC", "cc"), *flags, "-I", str(root / "include"),
                        str(root / "src/nexus/nexus_v1_saturn_event.c"),
                        "-o", str(library)], check=True)
        verify(args.dm_bin, args.trace_directory, library, args.runtime_wram, expected)


if __name__ == "__main__":
    main()
