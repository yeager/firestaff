#!/usr/bin/env python3
"""Verify the pinned private JP cold scheduler captures, when staged."""
import hashlib
import os
from pathlib import Path
import re

STATUS_SHA256 = "44c313ea899ac2422529e2e841b3d4a8ff4fde0422a0ff91d73fe688adcf2078"
ORIGIN_SHA256 = "e481c567f9432f44eb2f69c85af590f98ea543e89b8a4706a07bb5b8bc17ac28"


def pinned(path, digest):
    data = Path(path).read_bytes()
    if hashlib.sha256(data).hexdigest() != digest:
        raise ValueError(f"Unexpected capture identity: {path}")
    return data.decode("ascii").splitlines()


def verify_origin(path):
    lines = pinned(path, ORIGIN_SHA256)
    pattern = re.compile(r"(\d+) vector=([0-9a-f]{4}) irq=([0-9a-f]{4}) "
                         r"pc=([0-9a-f]{4}) mpr2=([0-9a-f]{2})")
    records = [pattern.fullmatch(line) for line in lines]
    if len(records) != 13 or not all(records):
        raise ValueError("Malformed IRQ origin capture")
    for frame, record in zip(range(4230, 4243), records):
        if (int(record[1]), record[2], record[3], record[5]) != (
                frame, "fff8", "0002", "68"):
            raise ValueError(f"Unexpected IRQ origin at frame {frame}")


def verify_status(path):
    lines = pinned(path, STATUS_SHA256)
    pattern = re.compile(
        r"(\d+) pc=([0-9a-f]{4}) a=([0-9a-f]{2}) x=[0-9a-f]{2} y=[0-9a-f]{2} "
        r"zp05=[0-9a-f]{2} zp06=[0-9a-f]{2} zp08=[0-9a-f]{2} "
        r"timer=([0-9a-f]{2}) busy=[0-9a-f]{2} pending=[0-9a-f]{2}")
    records = [pattern.fullmatch(line) for line in lines]
    if not records or not all(records):
        raise ValueError("Malformed IRQ instruction capture")
    by_frame = {}
    for record in records:
        frame, pc, a, timer = record.groups()
        by_frame.setdefault(int(frame), []).append((pc, int(a, 16), int(timer, 16)))
    if list(by_frame) != list(range(4230, 4243)):
        raise ValueError("Unexpected capture frame range")
    previous = None
    for frame, rows in by_frame.items():
        irq = [row for row in rows if row[0] in ("42c2", "42c4", "42e0", "4349")]
        if [row[0] for row in irq] != ["42c2", "42c4", "42e0", "4349"]:
            raise ValueError(f"Unexpected IRQ boundaries at {frame}")
        if irq[0][1] != 0x20 or irq[1][1] != (irq[0][1] & 4):
            raise ValueError(f"Unexpected VDC status or raster test at {frame}")
        timer = irq[0][2]
        if any(row[2] != timer for row in irq):
            raise ValueError(f"Timer changed inside IRQ before increment at {frame}")
        expected = 0 if frame == 4240 else ((previous + 1) & 255 if previous is not None else timer)
        if timer != expected:
            raise ValueError(f"Unexpected timer progression at {frame}")
        previous = timer
    main = [row for row in by_frame[4239] if row[0] in ("4053", "4222")]
    if [(pc, timer) for pc, _, timer in main] != [("4053", 14), ("4222", 0)]:
        raise ValueError("Unexpected main wait clear and display handoff")


def main():
    checked = 0
    for name, verify, label in (
        ("THERON_SCHEDULER_ORIGIN_TRACE", verify_origin, "IRQ1 origins"),
        ("THERON_SCHEDULER_RAW_STATUS_TRACE", verify_status, "IRQ status and timer"),
    ):
        path = os.environ.get(name)
        if path:
            verify(path)
            print(f"PASS: pinned JP cold {label}")
            checked += 1
    if not checked:
        print("SKIP: private Theron scheduler captures are not staged")
        return 77
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
