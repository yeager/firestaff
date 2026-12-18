#!/usr/bin/env python3
"""Replay an authenticated Ymir SH2 queue trace through the native queue."""

import argparse
import csv
import ctypes
import os
from pathlib import Path
import subprocess
import tempfile


class Event(ctypes.Structure):
    _fields_ = [(name, ctypes.c_int32) for name in ("id", "argument1", "argument2")]


class Queue(ctypes.Structure):
    _fields_ = [("records", Event * 8), ("read_cursor", ctypes.c_uint32),
                ("count", ctypes.c_uint32)]


def require(condition, message):
    if not condition:
        raise ValueError(message)


def verify(directory, library):
    lib = ctypes.CDLL(str(library))
    lib.nexus_v1_saturn_event_push.argtypes = [ctypes.POINTER(Queue), Event]
    lib.nexus_v1_saturn_event_pop.argtypes = [ctypes.POINTER(Queue), ctypes.POINTER(Event)]
    bundle = dict(line.split("=", 1) for line in
                  (directory / "sh2-memory-write-trace-bundle.txt").read_text().splitlines()
                  if "=" in line)
    require(bundle.get("bundle_complete") == "1" and bundle.get("master_dropped") == "0",
            "incomplete SH2 trace")
    with (directory / "sh2-memory-write-trace.csv").open(newline="") as stream:
        rows = list(csv.DictReader(stream))
    require(len(rows) == int(bundle["trace_rows"]), "trace row count mismatch")
    with (directory / "smpc-input-trace.csv").open(newline="") as stream:
        inputs = list(csv.DictReader(stream))
    pressed = [(int(r["emulation_frame"]), int(r["value0"])) for r in inputs
               if r["port"] == "1" and r["value0"] != "65528"]
    require(pressed == [(6, 64504), (7, 64504), (26, 65272), (27, 65272),
                        (46, 65016), (47, 65016)], "unexpected pad input trace")
    queue = Queue()
    ptr = ctypes.byref(queue)
    events = []
    pending_count = None
    pending_words = []
    pending_reset = False
    for row in rows:
        pc, address, value = (int(row[key], 0) for key in
                              ("instruction_pc", "address", "value"))
        if row["sh2"] != "master":
            continue
        if pc == 0x6024282:
            require(address == 0x6079810 and value == 0, "unexpected cursor reset")
            pending_reset = True
        elif pc == 0x6024286:
            require(pending_reset and address == 0x6079814 and value == 0,
                    "unexpected count reset")
            queue = Queue()
            ptr = ctypes.byref(queue)
            pending_reset = False
        elif pc == 0x60242b8:
            require(address == 0x6079814 and value == queue.count + 1,
                    "enqueue count mismatch")
            require(pending_count is None and not pending_words, "nested enqueue")
            pending_count = value
        elif pc in (0x60242c8, 0x60242ca, 0x60242cc):
            index = (pc - 0x60242c8) // 2
            slot = (queue.read_cursor + queue.count) % 8
            require(pending_count is not None and index == len(pending_words) and
                    address == 0x60797b0 + slot * 12 + index * 4,
                    "enqueue address or word order mismatch")
            pending_words.append(value)
            if len(pending_words) == 3:
                event = Event(*pending_words)
                require(lib.nexus_v1_saturn_event_push(ptr, event) == 1 and
                        queue.count == pending_count, "native enqueue mismatch")
                events.append(tuple(pending_words))
                pending_words = []
                pending_count = None
        elif pc == 0x6024308:
            out = Event()
            require(address == 0x6079814 and lib.nexus_v1_saturn_event_pop(
                ptr, ctypes.byref(out)) == 1 and queue.count == value,
                "native dequeue count mismatch")
        elif pc == 0x6024310:
            require(address == 0x6079810 and queue.read_cursor == value,
                    "native dequeue cursor mismatch")
    require(not pending_words and pending_count is None and not pending_reset,
            "unfinished queue operation")
    require(events == [(46, 0, 0), (18, 0, 0), (19, 0, 0), (32, 0, 0)],
            "unexpected retail event sequence")
    print("Verified 4 retail records, queue addresses, counts and cursor transitions")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace_directory", type=Path)
    parser.add_argument("--library", type=Path)
    args = parser.parse_args()
    if args.library:
        verify(args.trace_directory, args.library.resolve())
        return
    root = Path(__file__).resolve().parents[1]
    with tempfile.TemporaryDirectory() as temp:
        library = Path(temp) / "queue.so"
        flags = ["-dynamiclib"] if os.uname().sysname == "Darwin" else ["-shared", "-fPIC"]
        subprocess.run([os.environ.get("CC", "cc"), *flags, "-I", str(root / "include"),
                        str(root / "src/nexus/nexus_v1_saturn_event.c"),
                        "-o", str(library)], check=True)
        verify(args.trace_directory, library)


if __name__ == "__main__":
    main()
