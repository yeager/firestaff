#!/usr/bin/env python3
"""Verify the cold JP SAT schedule, then replay its authenticated SAT copy."""
import argparse
import hashlib
import os
from pathlib import Path
import subprocess
import sys

HASHES = {
    "vdc.sat-schedule": "f2d6703cc49181fd6f642f208733b0691f139333c3f9f2121556434df21527cf",
    "vdc.before.sat": "a23bbdb92c13455e1c7a40ad08b8afae2f59480eb5e33136b880bc8bdf769369",
    "vdc.before.vram": "477e185bbb73344786bb09fa5e36eec7da41f75fab3719dc99df2b30ad21a4b2",
    "vdc.after.sat": "e020ac233d6cfea5473495307d3a7b6e051b112b0bb8ee9753787d3e1fb665b1",
}

def sat_hash(data):
    h = 2166136261
    for i in range(0, len(data), 2):
        h = ((h ^ int.from_bytes(data[i:i+2], "little")) * 16777619) & 0xffffffff
    return f"{h:08x}"

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--native-test", required=True)
    args = parser.parse_args()
    directory = os.environ.get("FIRESTAFF_THERON_SAT_CAPTURE")
    if not directory:
        print("SKIP: FIRESTAFF_THERON_SAT_CAPTURE not set")
        return 77
    try:
        path = Path(directory)
        data = {name: (path / name).read_bytes() for name in HASHES}
        for name, digest in HASHES.items():
            if hashlib.sha256(data[name]).hexdigest() != digest:
                raise ValueError(f"Unexpected SHA256 for {name}")
        rows = [dict(item.split("=", 1) for item in line.split())
                for line in data["vdc.sat-schedule"].decode("ascii").splitlines()]
        if len(rows) != 207:
            raise ValueError("Unexpected event count")
        for frame in range(4232, 4301):
            triplet = rows[(frame-4232)*3:(frame-4231)*3]
            for row, event, line, counter in zip(triplet,
                    ("vblank", "sat_dma", "sat_complete"),
                    ("237", "237", "239"), ("0", "2", "0")):
                if (row["frame"], row["event"], row["line"], row["counter"],
                    row["satb"], row["pending"], row["dcr"]) != (
                    str(frame), event, line, counter, "7f00", "0", "0010"):
                    raise ValueError(f"Unexpected schedule at frame {frame}")
            if triplet[1]["sat_hash"] != triplet[1]["vram_hash"]:
                raise ValueError(f"SAT copy mismatch at frame {frame}")
            if triplet[2]["sat_hash"] != triplet[1]["sat_hash"]:
                raise ValueError(f"SAT completion mismatch at frame {frame}")
        before = data["vdc.before.sat"]
        staging = data["vdc.before.vram"][0xfe00:0x10000]
        after = data["vdc.after.sat"]
        if len(before) != 512 or len(after) != 512 or staging != after or before == after:
            raise ValueError("Unexpected SAT snapshot contents")
        if (sat_hash(before), sat_hash(after)) != (
                rows[3]["sat_hash"], rows[7]["sat_hash"]):
            raise ValueError("Snapshot and schedule disagree across frames 4233–4234")
        if rows[4]["sat_hash"] != sat_hash(before) or rows[5]["vram_hash"] != sat_hash(after):
            raise ValueError("Unexpected intervening staging update")
        subprocess.run([args.native_test, directory], check=True)
    except (OSError, ValueError, KeyError, subprocess.CalledProcessError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        return 1
    print("PASS: authenticated JP SAT schedule and native copy")
    return 0

if __name__ == "__main__":
    sys.exit(main())
