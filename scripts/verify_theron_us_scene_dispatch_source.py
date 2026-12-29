#!/usr/bin/env python3
"""Verify the bounded US scene dispatch against private original media and trace."""
import argparse
import hashlib
import os
import subprocess
from pathlib import Path
import re

TRACK_MD5 = "f23601102138f87c33025877767ebf76"
TRACE_SHA256 = "971adf4d31d5cea2d4a1edeb2d72a77f4c0fa6af3a573eca0d2784fd0725fef7"


def verify(track, trace):
    if hashlib.md5(track).hexdigest() != TRACK_MD5:
        raise ValueError("US Track 02 identity mismatch")
    if hashlib.sha256(trace).hexdigest() != TRACE_SHA256:
        raise ValueError("US dispatch trace identity mismatch")
    rows = []
    for line in trace.decode("ascii").splitlines():
        if line.startswith("theron_c852_instruction "):
            rows.append(dict(re.findall(r"(\w+)=([0-9a-f]+)", line)))
    if len(rows) != 129 or [int(r["step"]) for r in rows] != list(range(129)):
        raise ValueError("Incomplete dispatch window")
    if not trace.rstrip().endswith(b"rows=129 status=complete"):
        raise ValueError("Incomplete dispatch receipt")
    if [int(r["logical_pc"], 16) for r in rows[6:9]] != [0xc85e, 0x5039, 0x5040]:
        raise ValueError("Unexpected caller and target order")
    matches = 0
    for row in rows:
        pc = int(row["logical_pc"], 16)
        if not (0x4000 <= pc < 0x6000 and row["mpr2"] == "68"):
            continue
        if int(row["physical_pc"], 16) != 0x68 * 8192 + (pc & 8191):
            raise ValueError("Physical address mismatch")
        user = 0x82000 + (pc & 8191)
        def byte_at(u):
            return track[(u // 2048) * 2352 + 16 + u % 2048]
        original = bytes(byte_at(user + i) for i in range(3))
        observed = bytes(int(row[k], 16) for k in ("opcode", "operand1", "operand2"))
        if original != observed:
            raise ValueError(f"Source mismatch at logical PC {pc:04x}")
        matches += 1
    if matches != 122:
        raise ValueError("Unexpected source-mapped dispatch count")
    return matches


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("track", type=Path, nargs="?")
    parser.add_argument("trace", type=Path, nargs="?")
    parser.add_argument("--probe", type=Path)
    args = parser.parse_args()
    track = args.track or os.environ.get("FIRESTAFF_THERON_TRACK02_RAW")
    trace = args.trace or os.environ.get("FIRESTAFF_THERON_US_SCENE_DISPATCH_TRACE")
    if not trace:
        return 77
    if not track or not trace:
        parser.error("both the original US track and dispatch trace are required")
    track, trace = Path(track), Path(trace)
    count = verify(track.read_bytes(), trace.read_bytes())
    print(f"PASS: {count} source-mapped dispatches, 3 sampled bytes each")
    if args.probe:
        env = os.environ.copy()
        env.pop("FIRESTAFF_THERON_TRACK02_JP_RAW", None)
        env["FIRESTAFF_THERON_TRACK02_RAW"] = str(track)
        env["FIRESTAFF_THERON_US_SCENE_DISPATCH_TRACE"] = str(trace)
        return subprocess.run([str(args.probe)], env=env).returncode
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
