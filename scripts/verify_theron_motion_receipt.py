#!/usr/bin/env python3
"""Check bounded PCE Fast receipts. A paired event does not establish input causality."""
import argparse
from pathlib import Path


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("trace", type=Path)
    parser.add_argument("--require-move", action="store_true")
    parser.add_argument("--require-bram-change", action="store_true")
    parser.add_argument("--require-bram-change-after-move", action="store_true",
                        help="require a changed BRAM return begun after a changed TII destination")
    args = parser.parse_args()
    counts = dict(command_read=0, command_write=0, tii_before=0, tii_after=0,
                  bram_begin=0, bram_return=0)
    movement = []
    bram_changes = 0
    post_move_bram_changes = 0
    bram_started_after_move = False
    move = save = None
    with args.trace.open(encoding="ascii") as f:
        if f.readline().strip() != "source=mednafen-1.32.1-pce-fast-motion-receipt-v1":
            raise ValueError("unrecognized trace source")
        for seq, line in enumerate(f):
            fields = dict(part.split("=", 1) for part in line.split())
            if fields.get("truncated") == "1":
                raise ValueError("trace truncated")
            event = fields["event"]
            if event not in counts or int(fields["seq"]) != seq:
                raise ValueError(f"invalid event or sequence at row {seq}")
            counts[event] += 1
            mpr = bytes.fromhex(fields["mpr"])
            if len(mpr) != 8 or mpr[1] != 0xf8:
                raise ValueError(f"invalid RAM mapping at row {seq}")
            pc = int(fields["pc"], 16)
            expected = {"tii_before": 0xc1fc, "tii_after": 0xc203,
                        "command_read": 0xd334, "command_write": 0xd349,
                        "bram_begin": 0xe051}
            if event in expected and pc != expected[event]:
                raise ValueError(f"unexpected PC at row {seq}")
            if event.startswith("tii_") and mpr[6] != 0x6e:
                raise ValueError(f"unexpected TII bank at row {seq}")
            if event.startswith("command_") and mpr[6] != 0x6d:
                raise ValueError(f"unexpected command bank at row {seq}")
            if event == "tii_before":
                if move is not None:
                    raise ValueError("overlapping TII receipts")
                move = fields
            elif event == "tii_after":
                if move is None:
                    raise ValueError("unpaired TII completion")
                old = (move["x"], move["y"])
                new = (fields["x"], fields["y"])
                staged = (move["staged_x"], move["staged_y"])
                if new == staged and old != new:
                    movement.append((old, new, fields["direction"]))
                move = None
            elif event == "bram_begin":
                if save is not None:
                    raise ValueError("overlapping BRAM receipts")
                save = fields.get("bram_fnv")
                if save is None:
                    raise ValueError("missing initial BRAM hash")
                bram_started_after_move = bool(movement)
            elif event == "bram_return":
                if save is None or fields.get("before_fnv") != save or "bram_fnv" not in fields:
                    raise ValueError("unpaired BRAM return")
                changed = fields["bram_fnv"] != save
                bram_changes += changed
                post_move_bram_changes += changed and bram_started_after_move
                save = None
    if move is not None or save is not None:
        raise ValueError("incomplete final receipt")
    print("events", counts)
    print("changed TII destinations", len(movement), "BRAM hash changes", bram_changes)
    print("BRAM hash changes begun after movement", post_move_bram_changes)
    for old, new, direction in movement[:16]:
        print("position", old, "->", new, "direction", direction)
    if args.require_move and not movement:
        raise ValueError("no changed TII destination matched the staged bytes")
    if args.require_bram_change and not bram_changes:
        raise ValueError("no BRAM hash change observed")
    if args.require_bram_change_after_move and not post_move_bram_changes:
        raise ValueError("no BRAM hash change begun after a changed TII destination")


if __name__ == "__main__":
    try:
        main()
    except (OSError, KeyError, ValueError) as exc:
        raise SystemExit(f"FAIL: {exc}")
