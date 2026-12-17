#!/usr/bin/env python3
"""Verify the optional private US frame-owner capture used by the native test."""
import hashlib
import os
from pathlib import Path
import re
import sys

HASHES = {
    "frame-5135.vram": "0c979e0a5f2262f0d015241775adfcca43a46a6349a8f31451535756433f5c7e",
    "frame-5135.vce": "ba02dbd8f03665cce75dae462f53c0120757adc5864d751693d0744e2d0b2875",
    "frame-5135.sat": "6b4de261bda7304f4f8e4669931412561a8be0d8bec9385199062bcdc83f2e36",
    "frame-5135.vdc-state": "2390ae5ddbd036b47bfbb5b64d497327169ab9528e2f9207232b68aaaf69e1f8",
    "frame-5135.receipt": "cbf19e54909df36f078d83e1a23af6e40ef2c0b7bcfdd5daf52b591fdf949833",
    "word-owners.tsv": "40d1956ffb39eb193e060d4bf589aeca2a9e34ca6b4dd5a3d2be069dadc2608e",
    "vce-owners.tsv": "b1ebb5da28693e0a2d750d8f7e7a53c2c5a56182616fdefe28446b0f3cc8d9dc",
    "ground.tsv": "20ac5d83a2332f63ade55d3cbff3c5a775d2609d7cc5f1574b544eca3565d3dc",
}
OWNER = re.compile(
    r"word=([0-9a-f]+) frame=(\d+) pc=([0-9a-f]+) bank=([0-9a-f]+) "
    r"kind=(\d+) source=([0-9a-f]+)"
)


def main():
    directory = os.environ.get("FIRESTAFF_THERON_US_COLD_FRAME_OWNER_DIR")
    if not directory:
        return 77
    root = Path(directory)
    for name, digest in HASHES.items():
        if hashlib.sha256((root / name).read_bytes()).hexdigest() != digest:
            raise SystemExit(f"Unexpected reference identity: {name}")
    vram = (root / "frame-5135.vram").read_bytes()
    lines = (root / "word-owners.tsv").read_text().splitlines()
    if len(vram) != 65536 or len(lines) != 32768:
        raise SystemExit("Unexpected reference dimensions")
    digest = 14695981039346656037
    count = 0
    for address, line in enumerate(lines):
        match = OWNER.fullmatch(line)
        if not match or int(match[1], 16) != address:
            raise SystemExit("Invalid word-owner sequence")
        frame = int(match[2])
        if not 2953 <= frame <= 2955:
            continue
        if int(match[5]) != 1 or not 0x4800 <= address < 0x6000:
            raise SystemExit("Unexpected cold draw owner")
        count += 1
        for byte in (address & 255, address >> 8, *vram[2 * address:2 * address + 2]):
            digest = ((digest ^ byte) * 1099511628211) & 0xFFFFFFFFFFFFFFFF
    if count != 960 or digest != 0x1C63F14C168C2570:
        raise SystemExit("Unexpected cold draw word digest")
    print("US cold draw reference: 960 source-owned words verified")
    return 0


if __name__ == "__main__":
    sys.exit(main())
