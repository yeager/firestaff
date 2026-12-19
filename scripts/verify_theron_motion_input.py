#!/usr/bin/env python3
"""Check temporal compatibility of host pad reads and a changed TII destination."""
import argparse
from pathlib import Path


def nibble_matches(host, nibble, select):
    # Basic two-button gamepad: guest sees active-low buttons or directions.
    return not (host & 0x1000) and nibble == (15 ^ ((host >> (4 * select)) & 15))


def check(lines):
    if next(lines, "").strip() != "source=mednafen-1.32.1-pce-fast-motion-receipt-v1":
        raise ValueError("unrecognized trace source")
    last_frame = -1
    before = None
    compatible = 0
    for seq, line in enumerate(lines):
        fields = dict(part.split("=", 1) for part in line.split())
        if fields.get("truncated") == "1":
            raise ValueError("trace truncated")
        if int(fields["seq"]) != seq:
            raise ValueError("invalid sequence")
        frame = int(fields["frame"])
        if frame < last_frame:
            raise ValueError("frame went backwards")
        last_frame = frame
        reads = []
        host = int(fields["host"], 16)
        for select in range(2):
            prefix = f"read{select}_"
            rf = int(fields[prefix + "frame"])
            rh = int(fields[prefix + "host"], 16)
            rn = int(fields[prefix + "nibble"], 16)
            if rf > frame or (rf and not nibble_matches(rh, rn, select)):
                raise ValueError("invalid basic-pad read")
            reads.append((rf, rh))
        event = fields["event"]
        if event == "tii_before":
            if before is not None or int(fields["pc"], 16) != 0xc1fc:
                raise ValueError("invalid TII begin")
            before = fields, frame, host, reads
        elif event == "tii_after":
            if before is None or int(fields["pc"], 16) != 0xc203:
                raise ValueError("unpaired TII completion")
            old, bf, bh, br = before
            changed = (old["x"], old["y"]) != (fields["x"], fields["y"])
            staged = (old["staged_x"], old["staged_y"]) == (fields["x"], fields["y"])
            if changed and staged and bf > 0 and bh and br == [(bf, bh), (bf, bh)]:
                compatible += 1
            before = None
    if before is not None:
        raise ValueError("incomplete TII receipt")
    return compatible


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("trace", type=Path)
    parser.add_argument("--require-same-frame", action="store_true")
    args = parser.parse_args()
    with args.trace.open(encoding="ascii") as f:
        count = check(iter(f))
    print("changed TII destinations with same-frame host and both port reads", count)
    if args.require_same_frame and not count:
        raise ValueError("no compatible same-frame movement receipt")


if __name__ == "__main__":
    try:
        main()
    except (OSError, KeyError, ValueError) as exc:
        raise SystemExit(f"FAIL: {exc}")
