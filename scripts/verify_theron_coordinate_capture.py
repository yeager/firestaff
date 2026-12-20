#!/usr/bin/env python3
"""Validate selected PCE Fast TII coordinate receipts against the JP source."""
import argparse
import hashlib
from pathlib import Path
import re

SOURCE_SHA256 = "9af44aa835cc34c06904a7fa09aa21e38df2d92e2577fa112e66b6f1daeab4d5"
SOURCE_OFFSET = 0x1D9FC
TII = bytes.fromhex("73 b4 20 40 20 02 00")
HEADER = "source=mednafen-1.32.1-pce-fast-motion-receipt-v1"
EVENTS = {"tii_before", "tii_after", "command_read", "command_write",
          "bram_begin", "bram_return"}


def verify_track(path):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != SOURCE_SHA256:
        raise ValueError("unrecognized JP Track 02 payload")
    if data[SOURCE_OFFSET:SOURCE_OFFSET + len(TII)] != TII:
        raise ValueError("source TII signature mismatch")


def parse_rows(lines):
    it = iter(lines)
    if next(it, "").strip() != HEADER:
        raise ValueError("unrecognized motion receipt header")
    rows = []
    for seq, line in enumerate(it):
        fields = {}
        for part in line.split():
            key, sep, value = part.partition("=")
            if not sep or key in fields:
                raise ValueError(f"invalid field at row {seq}")
            fields[key] = value
        if fields.get("event") not in EVENTS or fields.get("seq") != str(seq):
            raise ValueError(f"invalid event or sequence at row {seq}")
        if not re.fullmatch(r"[0-9a-f]{16}", fields.get("mpr", "")):
            raise ValueError(f"invalid MPR at row {seq}")
        mpr = bytes.fromhex(fields["mpr"])
        if mpr[1] != 0xF8:
            raise ValueError(f"unexpected RAM mapping at row {seq}")
        rows.append((fields, mpr))
    return rows


def validate(lines):
    rows = parse_rows(lines)
    pending = None
    changed = []
    pairs = 0
    for fields, mpr in rows:
        event = fields["event"]
        if event not in {"tii_before", "tii_after"}:
            continue
        if mpr[6] != 0x6E:
            raise ValueError("unexpected TII bank")
        expected_pc = "c1fc" if event == "tii_before" else "c203"
        if fields.get("pc") != expected_pc:
            raise ValueError("unexpected TII PC")
        for key in ("x", "y", "staged_x", "staged_y", "direction", "sp"):
            if not re.fullmatch(r"[0-9a-f]{2}", fields.get(key, "")):
                raise ValueError(f"invalid {key}")
        if event == "tii_before":
            if pending is not None:
                raise ValueError("overlapping TII")
            pending = (fields, mpr)
        else:
            if pending is None:
                raise ValueError("unpaired TII completion")
            before, before_mpr = pending
            if mpr != before_mpr or fields["sp"] != before["sp"]:
                raise ValueError("TII mapping or stack changed")
            old = (before["x"], before["y"])
            new = (fields["x"], fields["y"])
            staged = (before["staged_x"], before["staged_y"])
            if new != staged:
                raise ValueError("TII destination differs from staged bytes")
            if fields["direction"] != before["direction"]:
                raise ValueError("TII direction changed")
            pairs += 1
            if old != new:
                changed.append((old, new, fields["direction"]))
            pending = None
    if pending is not None:
        raise ValueError("incomplete TII")
    if not changed:
        raise ValueError("no changed coordinate")
    return pairs, changed


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("trace", type=Path)
    parser.add_argument("--jp-track02", type=Path, required=True,
                        help="original JP Rev. 1 MODE1/2048 payload")
    args = parser.parse_args()
    verify_track(args.jp_track02)
    with args.trace.open(encoding="ascii") as f:
        pairs, changed = validate(f)
    print(f"TII pairs={pairs} changed_coordinates={len(changed)}")
    for old, new, direction in changed[:16]:
        print(f"position {old} -> {new} direction={direction}")


if __name__ == "__main__":
    try:
        main()
    except (OSError, UnicodeError, KeyError, ValueError) as exc:
        raise SystemExit(f"FAIL: {exc}")
