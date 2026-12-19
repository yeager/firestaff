#!/usr/bin/env python3
"""Replay geometry state from the authenticated Ymir title command prefix."""
import csv
import hashlib
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile


def read_prefix(bundle, trace):
    bundle, trace = Path(bundle), Path(trace)
    expected = {
        trace: "f43664064a4f7aeea7aee9f1d1b3752e1636760f1d92a1b8f12107c995742362",
        bundle / "vdp1-registers.bin": "c4cb0af46028e96e1d50be5daea2be2bf5a9c3b648f5340c2c3a4f1d529d496b",
        bundle / "vdp2-registers.bin": "e69d03094ef856922413e073cb9078015e52849786268d6421c7df00a655965e",
    }
    for path, digest in expected.items():
        if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            raise ValueError(f"Unexpected evidence SHA-256: {path}")
    receipt = (bundle / "vdp1-capture-bundle.txt").read_text()
    if "trace_dropped_total=0\n" not in receipt or "trace_file_complete=1\n" not in receipt:
        raise ValueError("Incomplete command trace")
    records, offsets, system = [], [], None
    with trace.open(newline="") as stream:
        for row in csv.DictReader(stream):
            frame = int(row["frame"])
            if frame > 8043:
                break
            words = [int(row[f"word{i}"], 0) for i in range(16)]
            packed = struct.pack("<16H", *words)
            if frame < 8043 and not words[0] & 0xc000 and words[0] & 15 == 9:
                system = packed
            if frame == 8043:
                if int(row["index"]) != len(records):
                    raise ValueError("Noncontiguous trace prefix")
                records.append(packed)
                offsets.append(int(row["address"], 0))
    if len(records) != 168 or system is None:
        raise ValueError("Missing title prefix or previous system clip")
    return (b"".join(records) + struct.pack("<168I", *offsets) + system +
            (bundle / "vdp1-registers.bin").read_bytes() +
            (bundle / "vdp2-registers.bin").read_bytes())


def main():
    bundle = os.environ.get("FIRESTAFF_NEXUS_TITLE_CAMERA_BUNDLE")
    trace = os.environ.get("FIRESTAFF_NEXUS_TITLE_CAMERA_COMMAND_TRACE")
    if not bundle or not trace:
        return 77
    bundle = Path(bundle)
    prefix = read_prefix(bundle, trace)
    with tempfile.TemporaryDirectory(dir=Path.cwd()) as directory:
        root = Path(directory)
        (root / "commands").write_bytes(prefix[:5376])
        (root / "offsets").write_bytes(prefix[5376:6048])
        (root / "clip").write_bytes(prefix[6048:6080])
        return subprocess.run([sys.argv[1], str(root / "commands"), str(root / "offsets"),
                               str(root / "clip"), str(bundle / "vdp1-registers.bin"),
                               str(bundle / "vdp2-registers.bin")], check=False).returncode


if __name__ == "__main__":
    sys.exit(main())
