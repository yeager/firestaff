#!/usr/bin/env python3
"""Read the original US .sub from its ZIP in memory for focused tests."""
import argparse
import hashlib
import os
import subprocess
import zipfile

parser = argparse.ArgumentParser()
parser.add_argument("--mode", choices=("device", "pause"), required=True)
parser.add_argument("--test", required=True)
args = parser.parse_args()
path = os.environ.get("FIRESTAFF_THERON_US_SUB_ZIP")
raw_path = os.environ.get("FIRESTAFF_THERON_US_SUB_RAW")
if not path and not raw_path:
    print("SKIP: original US CloneCD subchannel not supplied")
    raise SystemExit(77)
member = "Dungeon Master - Theron's Quest (USA).sub"
size = 177709 * 96
if raw_path:
    with open(raw_path, "rb") as stream:
        raw = stream.read(size + 1)
else:
    with zipfile.ZipFile(path) as archive:
        info = archive.getinfo(member)
        if info.file_size != size:
            raise SystemExit("Unexpected US subchannel size")
        with archive.open(info) as stream:
            raw = stream.read(size + 1)
if len(raw) != size or hashlib.sha256(raw).hexdigest() != (
    "7b5718d5137aed2abc0f328ca46c174076fb8a9a7bb8809f0fb58513f2d864ae"
):
    raise SystemExit("Unexpected US subchannel identity")
env = os.environ.copy()
if args.mode == "pause":
    # The CloneCD record stores 12 bytes per channel, P then Q.
    # LBA 48056 starts US Track 13. PC Engine $DD returns paused status,
    # zero, Q[1:6], Q[7:10].
    q = raw[101454 * 96 + 12:101454 * 96 + 24]
    crc = 0
    for byte in q[:10]:
        crc ^= byte << 8
        for _ in range(8):
            crc = ((crc << 1) ^ (0x1021 if crc & 0x8000 else 0)) & 0xffff
    if q[0] & 15 != 1 or (crc ^ 0xffff) != int.from_bytes(q[10:], "big"):
        raise SystemExit("Invalid authentic time Q record")
    raw = bytes((2, 0)) + q[1:6] + q[7:10]
    env["FIRESTAFF_THERON_SUB_STDIN"] = "1"
raise SystemExit(subprocess.run([args.test], input=raw, env=env, check=False).returncode)
