"""Verify the first native forward tick against a pinned Ymir input capture."""
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

FILES = {
    "wram-hi.bin": "e1dd86594e0e9db7358a6a38cce86aa69d1d67a5207bc976a6aab1cd85986940",
    "smpc-input-trace.csv": "80999531bd22dd928d772ed99e8f687821b91e97c2e28cd3944d30577496876b",
}


def main():
    long_run = len(sys.argv) == 3 and sys.argv[2] == "--long"
    variable = ("FIRESTAFF_NEXUS_COLD_GAME_UP_LONG_DUMP_DIR" if long_run else
                "FIRESTAFF_NEXUS_COLD_GAME_UP_DUMP_DIR")
    directory = os.environ.get(variable)
    if (len(sys.argv) not in (2, 3) or (len(sys.argv) == 3 and not long_run) or not directory
            or not os.environ.get("FIRESTAFF_NEXUS_COLD_GAME_DUMP_DIR")
            or not os.environ.get("FIRESTAFF_NEXUS_COLD_GAME_RETAIL_DIR")):
        print("SKIP: authenticated cold movement inputs unavailable")
        return 77
    root = Path(directory)
    files = ({
        "wram-hi.bin": "d7529f2e82451f1086a0ffbf601783cc589ce7154a3e6e01b96894ef5c3adceb",
        "smpc-input-trace.csv": "5bcb30bf01ce96916874bc01ee967e70c47f3e4983020acbd7cb6bd7a188a63c",
    } if long_run else FILES)
    for name, digest in files.items():
        path = root / name
        if not path.is_file():
            print(f"SKIP: missing {name}")
            return 77
        if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            print(f"FAIL: Ymir movement evidence hash mismatch for {name}")
            return 1
    ram = (root / "wram-hi.bin").read_bytes()
    if len(ram) != 0x100000:
        return 1
    with tempfile.TemporaryDirectory(prefix="nexus-cold-movement-") as directory:
        output = Path(directory) / "pose.json"
        env = os.environ.copy()
        env["FIRESTAFF_NEXUS_COLD_LAUNCH_POSE_OUT"] = str(output)
        env["FIRESTAFF_NEXUS_COLD_LAUNCH_STEPS"] = "29" if long_run else "1"
        env["FIRESTAFF_NEXUS_GAMEPLAY_CAPTURE_DIR"] = env["FIRESTAFF_NEXUS_COLD_GAME_DUMP_DIR"]
        process = subprocess.run([sys.argv[1]], env=env, capture_output=True)
        if process.returncode:
            sys.stderr.buffer.write(process.stderr)
            return 1
        pose = json.loads(output.read_text())
    camera = ram[0x9707c:0x970a0]
    origin = list(struct.unpack_from(">III", camera, 12))
    angles = list(struct.unpack_from(">HHH", camera, 24))
    placement = ram[0x746e8:0x746f8].hex()
    if (pose["placement"] != placement or pose["origin"] != origin
            or pose["angles"] != angles or pose["heading"] != angles[1]):
        print(f"FAIL: native pose {pose} differs from Ymir {placement}, {origin}, {angles}")
        return 1
    print("PASS: native forward placement and camera match the Ymir input capture")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
