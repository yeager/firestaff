#!/usr/bin/env python3
"""Exercise the platform bootstrap with authenticated Japanese retail files."""
import argparse
import hashlib
import os
from pathlib import Path
import subprocess
import sys

from verify_nexus_platform_fixed_resources import RHI_HASH, RLOW_HASH
from verify_nexus_title_vdp2_init_sh2 import DM_HASH


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dm", type=Path, default=os.environ.get("FIRESTAFF_NEXUS_JAPANESE_DM_BIN"))
    for name in ("rhi", "rlow"):
        parser.add_argument("--" + name, type=Path,
                            default=os.environ.get("FIRESTAFF_NEXUS_FIXED_" + name.upper()))
    parser.add_argument("--native-probe", type=Path, required=True)
    args = parser.parse_args()
    if not all((args.dm, args.rhi, args.rlow)):
        return 77
    dm, rhi, rlow = [p.read_bytes() for p in (args.dm, args.rhi, args.rlow)]
    for data, expected in zip((dm, rhi, rlow), (DM_HASH, RHI_HASH, RLOW_HASH)):
        if hashlib.sha256(data).hexdigest() != expected:
            raise ValueError("Unexpected retail source")
    command = [str(args.native_probe.resolve()), "--bootstrap-probe"]
    result = subprocess.check_output(command, input=dm + rhi + rlow, timeout=30)
    if len(result) != 0x200000:
        raise ValueError("Unexpected bootstrap output")
    high, low = result[:0x100000], result[0x100000:]
    if high[0x798c4:0x798cc] != bytes.fromhex("060c6ab800242570"):
        raise ValueError("Fixed resource allocation addresses differ")
    if high[0x80c78:0x80c80] != bytes.fromhex("0025111c060c7e00"):
        raise ValueError("Platform palette records differ")
    if high[0xc6ab8:0xc6ab8 + len(rhi)] != rhi[:11] + b"\x01" + rhi[12:]:
        raise ValueError("RHIFIX allocation differs")
    if low[0x42570:0x42570 + len(rlow)] != rlow:
        raise ValueError("RLOWFIX allocation differs")
    import struct
    directory = {}
    for offset in range(12, len(rlow) - 11, 12):
        tag, index, relative = struct.unpack_from(">4sII", rlow, offset)
        if tag == b"LAST":
            break
        directory[tag, index] = 0x00242570 + relative + 8
    for i in range(5):
        actual = int.from_bytes(high[0x80c98 + i * 4:0x80c9c + i * 4], "big")
        if actual != directory[b"TEXT", i]:
            raise ValueError(f"TEXT {i} binding differs")
    if int.from_bytes(high[0x80cc0:0x80cc4], "big") != directory[b"TABL", 0]:
        raise ValueError("TABL binding differs")
    if [high[0x80af8 + i * 0x4c] for i in range(4)] != [0, 0, 0, 0]:
        raise ValueError("Background selection differs")
    if high[0x7921c:0x79220] != bytes(4):
        raise ValueError("CD status classification differs")
    if high[0x95200:0x95204] != bytes.fromhex("25c00000"):
        raise ValueError("Title VDP1 base differs")
    header = dm[0x394e8:0x394e8 + 36]
    a = int.from_bytes(header[0:2], "big") + 4
    b = (int.from_bytes(header[2:4], "big") + 3) & ~3
    c = int.from_bytes(header[4:6], "big")
    expected = (a, a, b, b // 4, c, c)
    actual = tuple(int.from_bytes(high[0x9520c + i:0x9520e + i], "big")
                   for i in (0, 2, 4, 6, 8, 10))
    if actual != expected:
        raise ValueError("Title pool dimensions differ")
    records = int.from_bytes(high[0x951b8:0x951bc], "big")
    record_base = int.from_bytes(high[0x951b4:0x951b8], "big") - 0x06000000
    if not 0 <= record_base <= len(high) - records * 10 or any(
            high[record_base + i * 10:record_base + i * 10 + 2] != bytes(2)
            for i in range(records)):
        raise ValueError("Title work records differ")
    count = int.from_bytes(high[0x951bc:0x951c0], "big")
    for pointer, size in ((0x951d4, count * 4), (0x951e0, count * 16)):
        offset = int.from_bytes(high[pointer:pointer + 4], "big") - 0x06000000
        if not 0 <= offset <= len(high) - size or high[offset:offset + size] != b"\xff" * size:
            raise ValueError("Title work table fill differs")
    if high[0x4b984:0x4b988] != bytes.fromhex("00000001"):
        raise ValueError("Title VBlank counter differs")
    damaged = bytearray(dm)
    damaged[-1] ^= 1
    rejected = subprocess.run(command, input=damaged + rhi + rlow, capture_output=True, timeout=30)
    if rejected.returncode == 0 or rejected.stdout:
        raise ValueError("Modified program was accepted")
    print("PASS: retail bootstrap, ten framebuffer waits, resource binding and supplied CD status")
    return 0


if __name__ == "__main__":
    sys.exit(main())
