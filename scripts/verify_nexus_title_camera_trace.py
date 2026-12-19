#!/usr/bin/env python3
"""Verify the bounded Ymir title-camera write witness and optional work RAM."""

import argparse
import csv
import hashlib
import io
from pathlib import Path

TRACE_HASH = "4e7071f0a0ea715fd5d6b8b1e160fb7d2cff00525f68166f308b347b9a22f94b"
RAM_HASH = "a4babded82f6118458c7c6bfb66e8f8c2c9fbfe3572aba4106f557923e46c4e9"
WRITES = (
    (0x060892e2, 0x0609709c, 4), (0x06089324, 0x06097088, 4),
    (0x06089328, 0x0609708c, 4), (0x0608932e, 0x06097090, 4),
    (0x0608938a, 0x06097094, 2), (0x0608938e, 0x06097096, 2),
    (0x06089392, 0x06097098, 2), (0x06089398, 0x0609709a, 2),
)


def require(condition, message):
    if not condition:
        raise ValueError(message)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--evidence", type=Path, default=Path(__file__).resolve().parents[1] /
                        "parity-evidence/verification/nexus_title_camera_pose_ymir_20261219")
    parser.add_argument("--work-ram", type=Path)
    args = parser.parse_args()
    receipt = dict(line.split("=", 1) for line in
                   (args.evidence / "sh2-memory-write-trace-bundle.txt").read_text().splitlines())
    require(receipt["format"] == "ymir-sh2-memory-write-trace-bundle-v2" and
            receipt["trace_file_complete"] == receipt["bundle_complete"] == "1" and
            receipt["master_dropped"] == receipt["slave_dropped"] == "0" and
            receipt["address_begin"] == "0x609707c" and
            receipt["address_end_exclusive"] == "0x60970a0" and
            receipt["sh2_ram_write_frame_begin"] == "8030" and
            receipt["sh2_ram_write_frame_end_exclusive"] == "8045", "Invalid receipt")
    data = (args.evidence / "sh2-memory-write-trace.csv").read_bytes()
    require(hashlib.sha256(data).hexdigest() == TRACE_HASH, "Trace identity mismatch")
    rows = list(csv.DictReader(io.StringIO(data.decode("ascii"))))
    require(len(rows) == int(receipt["trace_rows"]) == int(receipt["cpu_rows"]) == 64,
            "Unexpected row count")
    ram = None
    if args.work_ram:
        ram = args.work_ram.read_bytes()
        require(len(ram) == 0x100000 and hashlib.sha256(ram).hexdigest() == RAM_HASH,
                "Work RAM identity mismatch")
    for frame in range(8030, 8038):
        for row, (pc, address, width) in zip(rows[(frame-8030)*8:(frame-8029)*8], WRITES):
            require(row["sh2"] == "master" and row["origin"] == "cpu" and
                    int(row["vdp1_frame"]) == frame and
                    int(row["instruction_pc"], 0) == pc and
                    int(row["caller_target"], 0) == 0x060892ce and
                    int(row["caller_return_address"], 0) == 0x06010d48 and
                    int(row["address"], 0) == address and int(row["width"]) == width,
                    "Unexpected camera write")
            value = int(row["value"], 0)
            if ram is not None:
                offset = address - 0x06000000
                require(value == int.from_bytes(ram[offset:offset+width], "big"),
                        "Camera write differs from captured RAM")
    print("PASS: 64 title camera writes, eight frames, no dropped rows")


if __name__ == "__main__":
    main()
