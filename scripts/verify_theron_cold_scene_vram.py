#!/usr/bin/env python3
"""Verify the private cold JP VDC capture and replay its ordered VWR writes."""
import hashlib
import os
from pathlib import Path
import struct
import sys

HASHES = {
    "before.palette": "58c6fca4ca50d2433955453be234a40687de494d8ac8ac0b346e76e919c06e99",
    "after.palette": "58c6fca4ca50d2433955453be234a40687de494d8ac8ac0b346e76e919c06e99",
    "before.ram": "372709ce1342a0c1c2687c59458c34a078ab4576577da96d72e506a2a1de7b20",
    "after.ram": "b7c6788f625e4ab901d24b3e9382d863ebc6b472288e279d1112b0a6da3ef86a",
    "before.regs": "4c5ffbabaeb4b08e92b030ac3156227bf95ee0de5a670f9a8fb4e9322e45ccfc",
    "after.regs": "81e9bb84299d4ab045b15983c2c21eb68200f9bba076ce41d5e3b3859a13ca89",
    "before.sat": "a23bbdb92c13455e1c7a40ad08b8afae2f59480eb5e33136b880bc8bdf769369",
    "after.sat": "e020ac233d6cfea5473495307d3a7b6e051b112b0bb8ee9753787d3e1fb665b1",
    "before.vram": "477e185bbb73344786bb09fa5e36eec7da41f75fab3719dc99df2b30ad21a4b2",
    "after.vram": "4e7af894b8605f674e9ad7174289193cf8228f1640ac6c2d4c9b2a7986fdf34d",
    "vwr": "e8e8e1ba88369cebea352cfe85623c045340524a5f5662e474c326857293d8c3",
}


def verify(prefix):
    files = {}
    for suffix, digest in HASHES.items():
        data = Path(f"{prefix}.{suffix}").read_bytes()
        if hashlib.sha256(data).hexdigest() != digest:
            raise ValueError(f"unexpected capture identity for {suffix}")
        files[suffix] = data
    vram = bytearray(files["before.vram"])
    if len(vram) != 65536 or len(files["after.vram"]) != 65536:
        raise ValueError("invalid VRAM length")
    writes = list(struct.iter_unpack("<HH", files["vwr"]))
    if len(writes) != 3664:
        raise ValueError("unexpected VWR count")
    for address, word in writes:
        if address >= 32768:
            raise ValueError("VWR address outside VRAM")
        struct.pack_into("<H", vram, 2 * address, word)
    if vram != files["after.vram"]:
        raise ValueError("ordered VWR replay does not reproduce final VRAM")


if __name__ == "__main__":
    prefix = sys.argv[1] if len(sys.argv) == 2 else os.environ.get(
        "FIRESTAFF_THERON_V1_COLD_SCENE_VDC")
    if len(sys.argv) > 2:
        raise SystemExit("usage: verify_theron_cold_scene_vram.py [PRIVATE_PREFIX]")
    if not prefix:
        raise SystemExit(77)
    try:
        verify(prefix)
    except (OSError, ValueError, struct.error) as exc:
        raise SystemExit(str(exc)) from exc
    print("PASS: cold JP VDC capture and 3664 ordered VWR commits")
