#!/usr/bin/env python3
"""Authenticate the private frame-4300 capture before comparing native pixels."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys

HASHES = {
    "surface": "6a53a6a787782385d177c63048c6ad74877116ff79947d9d2ce10572245c9dd2",
    "vram": "6d640c063dfb0cdf0c767d650fb80b87d358fc43ef42064218eb5d33b6768f69",
    "sat": "c546ac140d8bd70165a4fa6dc45d8fa511b4238911976a7553e9e213fab2439d",
    "vce": "ba02dbd8f03665cce75dae462f53c0120757adc5864d751693d0744e2d0b2875",
    "vdc-state": "2390ae5ddbd036b47bfbb5b64d497327169ab9528e2f9207232b68aaaf69e1f8",
    "receipt": "c4e43f5e988ed787dbdb83c6f969bf62b15541b3c57d3d91169f48866b9be9da",
}


def main():
    if len(sys.argv) != 2:
        return 2
    prefix = os.environ.get("FIRESTAFF_THERON_FRAME4300_PREFIX")
    if not prefix:
        return 77
    for suffix, expected in HASHES.items():
        path = Path(prefix + "." + suffix)
        if hashlib.sha256(path.read_bytes()).hexdigest() != expected:
            raise SystemExit(f"Unexpected private capture identity: {suffix}")
    return subprocess.run([sys.argv[1], prefix], check=False).returncode


if __name__ == "__main__":
    sys.exit(main())
