#!/usr/bin/env python3
"""Check a private, read-only JP PCE Fast motion receipt against original data."""
import argparse
import hashlib
import os
from pathlib import Path
import sys

PINS = {
    "track": "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb",
    "cue": "0ef0f3e21612315d4a669c0a950515fb92445c7d4e1a70a2c3b15e1f7c983e77",
    "binary": "7f253e92a8deda35d4b8f00cde7fca3673ab29d09a56f004efb489255ba3b178",
    "bios": "df4f75feebb95e53dfef72dea0787df743e3474ba046ff5a4cb88e34dda93ff1",
}
REFERENCE_TRACE = "90abd3859b631a209fc01c294f895daadfd2aa1bdb3711cf5823f49f8f4f87b0"

def require(condition, message):
    if not condition:
        raise ValueError(message)

def digest(path):
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()

def validate_trace(text):
    lines = text.splitlines()
    require(lines and lines[0] == "source=mednafen-1.32.1-pce-fast-motion-receipt-v1",
            "missing receipt header")
    pending = None
    moves = []
    for seq, line in enumerate(lines[1:]):
        fields = line.split()
        require(fields and all("=" in field for field in fields), "invalid receipt line")
        row = dict(field.split("=", 1) for field in fields)
        require(len(row) == len(fields) and row.get("seq") == str(seq), "invalid event order")
        event = row.get("event")
        if event in ("bram_begin", "bram_return"):
            require(pending is None, "interrupted TII pair")
            continue
        require(event in ("tii_before", "tii_after"), "unknown event")
        for key in ("pc", "sp", "level", "direction", "x", "y", "staged_x",
                    "staged_y", "pad", "pending", "mpr"):
            require(key in row, "missing " + key)
        require(len(row["mpr"]) == 16 and row["mpr"][12:14] == "6e", "unexpected MPR6")
        if event == "tii_before":
            require(pending is None and row["pc"] == "c1fc", "invalid TII begin")
            pending = row
        else:
            require(pending is not None and row["pc"] == "c203", "unpaired TII end")
            require(row["sp"] == pending["sp"] and row["mpr"] == pending["mpr"],
                    "TII context changed")
            require((row["x"], row["y"]) == (pending["staged_x"], pending["staged_y"]),
                    "TII did not copy staged coordinates")
            if (pending["x"], pending["y"]) != (row["x"], row["y"]):
                if pending["pad"] == "01":
                    moves.append((pending["x"], pending["y"], row["x"], row["y"]))
            pending = None
    require(pending is None, "truncated TII pair")
    require(("02", "03", "03", "03") in moves and ("03", "03", "03", "04") in moves,
            "observed coordinate transitions missing")
    return len(moves)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    names = ("trace", "track", "cue", "binary", "bios")
    for name in names:
        value = os.environ.get("FIRESTAFF_THERON_OBSERVED_MOTION_" + name.upper())
        parser.add_argument("--" + name, type=Path, default=Path(value) if value else None)
    parser.add_argument("--reference", action="store_true", help="also pin the exact recorded trace")
    args = parser.parse_args()
    if not any(getattr(args, name) for name in names):
        print("SKIP: private observed motion artifacts not configured")
        return 77
    if not all(getattr(args, name) for name in names):
        parser.error("configure all five paths or none")
    try:
        for name, pin in PINS.items():
            require(digest(getattr(args, name)) == pin, name + " identity mismatch")
        if args.reference:
            require(digest(args.trace) == REFERENCE_TRACE, "reference trace identity mismatch")
        with args.track.open("rb") as f:
            f.seek(0xa2a1c)
            require(f.read(7) == bytes.fromhex("73b42040200200"), "source TII mismatch")
            require(f.read(4) == bytes.fromhex("a90285b3"), "source continuation mismatch")
        count = validate_trace(args.trace.read_text())
    except (OSError, ValueError) as exc:
        print("FAIL:", exc, file=sys.stderr)
        return 1
    print(f"PASS: source-bound TII receipt, {count} changed coordinate pairs")
    return 0

if __name__ == "__main__":
    sys.exit(main())
