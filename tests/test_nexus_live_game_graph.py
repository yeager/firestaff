#!/usr/bin/env python3
"""Verify live gameplay graph binding and the retail level directory corpus."""
import hashlib
import os
from pathlib import Path
import re
import subprocess
import sys


def main():
    data = os.environ.get("FIRESTAFF_NEXUS_DATA_DIR")
    cold = os.environ.get("FIRESTAFF_NEXUS_COLD_GAME_DUMP_DIR")
    if not data or not cold or len(sys.argv) != 2:
        return 77
    data, cold = Path(data), Path(cold)
    source = (Path(__file__).resolve().parents[1] /
              "src/engine/firestaff_known_hashes.c").read_text()
    levels = re.findall(r'\{"nexus/(LEV\d\d\.DGN)", "([0-9a-f]{64})", (\d+)\}', source)
    if len(levels) != 16:
        raise ValueError("Incomplete Nexus level hash catalog")
    ram = cold / "wram-hi.bin"
    dm = data / "DM.BIN"
    files = [(data / name, digest) for name, digest, _ in levels]
    files += [(ram, "7ee271fd866611263f92e972d0e7e37ff08aebbf0f5e1b4eda451d48d3c89114"),
              (dm, "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124")]
    for path, digest in files:
        if not path.is_file():
            return 77
        if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            raise ValueError(f"Unexpected SHA-256: {path}")
    for name, _, _ in levels:
        subprocess.run([sys.argv[1], "--directory", str(data / name)], check=True)
    subprocess.run([sys.argv[1], str(ram), str(dm), str(data / "LEV01.DGN")], check=True)
    moved = os.environ.get("FIRESTAFF_NEXUS_MOVED_GAME_RAM")
    if moved:
        moved = Path(moved)
        if not moved.is_file():
            return 77
        if hashlib.sha256(moved.read_bytes()).hexdigest() != (
                "13af92b1433b8755a2a571fe15d5b4a4f3e0aa94262696faf100655a114db9e0"):
            raise ValueError(f"Unexpected SHA-256: {moved}")
        subprocess.run([sys.argv[1], "--moved", str(moved), str(dm),
                        str(data / "LEV01.DGN")], check=True)
    texture = os.environ.get("FIRESTAFF_NEXUS_MOVED_TEXTURE_RAM")
    if texture:
        texture = Path(texture)
        if not texture.is_file():
            return 77
        if hashlib.sha256(texture.read_bytes()).hexdigest() != (
                "81d7aa474e614f01951f4b2acc73d266d152a1777e3c1ad96319166746b989e5"):
            raise ValueError(f"Unexpected SHA-256: {texture}")
        subprocess.run([sys.argv[1], "--position12", str(texture), str(dm),
                        str(data / "LEV01.DGN")], check=True)
    print("All 16 retail level directories verified")
    return 0


if __name__ == "__main__":
    sys.exit(main())
