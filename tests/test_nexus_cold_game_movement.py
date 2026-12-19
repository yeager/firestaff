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
    directory = os.environ.get("FIRESTAFF_NEXUS_COLD_GAME_UP_DUMP_DIR")
    if (len(sys.argv) != 2 or not directory
            or not os.environ.get("FIRESTAFF_NEXUS_COLD_GAME_DUMP_DIR")
            or not os.environ.get("FIRESTAFF_NEXUS_COLD_GAME_RETAIL_DIR")):
        print("SKIP: authenticated cold movement inputs unavailable")
        return 77
    root = Path(directory)
    for name, digest in FILES.items():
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
