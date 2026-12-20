#!/usr/bin/env python3
"""Verify the bounded retail SH-2 clock capture used by party updates."""
import argparse
import csv
import hashlib
from pathlib import Path

DM_HASH = "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124"
FILES = {
    "sh2-memory-read-register-snapshots.csv": "14ad763a2fff2e0dab6ee224cd27f19f20f9b5680a2cc2661eae9bef4d5e0715",
    "sh2-memory-read-trace.csv": "0a085028b7a5cabbb7ee467eac57d37f32523266ea93bae95f164cfb3edc617b",
    "sh2-memory-read-trace-bundle.txt": "5622af65767a1909066fa523a2ebc22f3501615f667b80109be9e6ca46b7d0cc",
    "sh2-memory-write-trace.csv": "d201b1dd27521373b719122091f48d294a423f8e3c2a80de4f5ee2dd41f8cf37",
    "sh2-memory-write-trace-bundle.txt": "8a155a72b646b9dec43cab57bc59ca6916c24bf6ab8f595521f48310c16a0e50",
}
TIMER_FILES = {
    "sh2-memory-write-trace.csv": "b9569942297f620306c2495fd3c28a262e8bc8157575a1d8b22c12332009e27c",
    "sh2-memory-write-trace-bundle.txt": "11a4b4e3f7baa01f83a93d442b69e0a6f97006d191e5111ee7702fadbff57e13",
}
ACCUM_FILES = {
    "sh2-memory-write-trace.csv": "d11cb88b6c3bb52263781168fb7f1253e0db46d2578ea39b4b1fd375d55340d6",
    "sh2-memory-write-trace-bundle.txt": "44689d21145c42b601c45ee45f151bfd734026a1ef61917d37982c7a235c0cea",
}


def checked(path, digest):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != digest:
        raise ValueError(f"Unrecognized file {path}")
    return data


def verify_clock_writes(root, hashes, expected):
    files = {name: checked(root / name, digest).decode()
             for name, digest in hashes.items()}
    receipt = dict(line.split("=", 1) for line in
                   files["sh2-memory-write-trace-bundle.txt"].splitlines()
                   if "=" in line)
    rows = list(csv.DictReader(files["sh2-memory-write-trace.csv"].splitlines()))
    if (receipt.get("bundle_complete") != "1" or
        receipt.get("trace_file_complete") != "1" or
        receipt.get("master_dropped") != "0" or receipt.get("slave_dropped") != "0" or
        int(receipt["trace_rows"]) != len(rows)):
        raise ValueError("Incomplete clock write trace")
    actual = []
    for row in rows:
        if row["sh2"] != "master" or row["origin"] != "cpu" or row["width"] != "4":
            raise ValueError("Unexpected clock writer")
        actual.append(tuple(int(row[key], 0) for key in
                            ("vdp1_frame", "instruction_pc", "address", "value")))
    if actual != expected:
        raise ValueError("Clock writes disagree with the source model")


def verify_timers(root, accum_root):
    accumulator, countdown, phase = 84, 8, 2
    timer_writes, accum_writes = [], []
    for frame in range(2200):
        accumulator += 1
        if frame < 1200:
            accum_writes.append((frame, 0x603687e, 0x6080994, accumulator))
        if accumulator < 128:
            continue
        accumulator -= 128
        if frame < 1200:
            accum_writes.append((frame, 0x60368c6, 0x6080994, accumulator))
        countdown -= 1
        timer_writes.append((frame, 0x6036918, 0x604b8f0, countdown & 0xffffffff))
        if countdown <= 0:
            countdown += 8
            phase += 1
            timer_writes.extend(((frame, 0x6036928, 0x604b8f0, countdown),
                                 (frame, 0x6036932, 0x604b8ec, phase)))
    verify_clock_writes(root, TIMER_FILES, timer_writes)
    verify_clock_writes(accum_root, ACCUM_FILES, accum_writes)


def verify(dm_path, root, timers=None, accum=None):
    dm = checked(dm_path, DM_HASH)
    for address, code in {
        0x60366be: "6d43", 0x60366d0: "d43e634233dc2432",
        0x60367cc: "06080958",
        0x6035166: "2fe62fd6ed00",
        # Conditional reset and BKR champion import call the same initializer.
        0x602e5aa: "d240420be400",
        0x602e5d0: "d236420be400",
        0x602e6ac: "06035166",
        0x602eb58: "d35a",
        0x602eb72: "430be400",
        0x602ecc4: "06035166",
        0x603517c: "d22d7ffcd12d2f4223d122d221d2d32cd22c23d222d2",
        0x60351d6: "d122410b0009d321430b0009d121d32121d2d221420b23d2",
        0x6035230: "0608098e060809580608095c0608099406080998",
        0x6035268: "0604b8ec0604b8f0",
        0x6036874: "d40fe031d50f624232dc242200ec20088d1a6623",
        0x60368bc: "977036738b64624232782422",
        0x6036912: "d425634233d8243262334215892a6142ea047108e2022412",
        0x60369a0: "008008640866013c0604b8f00604b8ec06080960",
    }.items():
        expected = bytes.fromhex(code)
        offset = address - 0x6010000
        if dm[offset:offset + len(expected)] != expected:
            raise ValueError(f"Unexpected SH-2 code at {address:#x}")
    files = {name: checked(root / name, digest).decode()
             for name, digest in FILES.items()}
    for kind in ("read", "write"):
        receipt = dict(line.split("=", 1) for line in
                       files[f"sh2-memory-{kind}-trace-bundle.txt"].splitlines()
                       if "=" in line)
        for key, value in {"bundle_complete": "1", "trace_file_complete": "1",
                           "master_dropped": "0", "slave_dropped": "0",
                           "trace_rows": "3000"}.items():
            if receipt.get(key) != value:
                raise ValueError(f"Incomplete {kind} trace: {key}")
    reads = list(csv.DictReader(files["sh2-memory-read-trace.csv"].splitlines()))
    regs = list(csv.DictReader(files["sh2-memory-read-register-snapshots.csv"].splitlines()))
    writes = list(csv.DictReader(files["sh2-memory-write-trace.csv"].splitlines()))
    if not len(reads) == len(regs) == len(writes) == 3000:
        raise ValueError("Unexpected capture length")
    previous = None
    for frame, (read, reg, write) in enumerate(zip(reads, regs, writes)):
        delta = int(reg["r13"], 0)
        value = int(write["value"], 0)
        if (read["sh2"] != "master" or write["sh2"] != "master" or
            reg["registers_available"] != "1" or delta != 1 or
            int(read["vdp1_frame"]) != frame or int(write["vdp1_frame"]) != frame or
            int(read["instruction_pc"], 0) != 0x60366d2 or
            int(write["instruction_pc"], 0) != 0x60366d6 or
            int(read["address"], 0) != 0x6080958 or
            int(write["address"], 0) != 0x6080958 or
            (previous is not None and value != previous + delta)):
            raise ValueError(f"Unexpected clock transition at frame {frame}")
        previous = value
    print("PASS: 3000 retail clock increments with input delta 1")
    if timers is not None and accum is not None:
        verify_timers(timers, accum)
        print("PASS: retail accumulator, countdown and phase writes")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("capture", type=Path)
    parser.add_argument("--timers", type=Path)
    parser.add_argument("--accum", type=Path)
    args = parser.parse_args()
    if (args.timers is None) != (args.accum is None):
        parser.error("--timers and --accum must be supplied together")
    verify(args.dm, args.capture, args.timers, args.accum)
