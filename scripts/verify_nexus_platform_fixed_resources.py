#!/usr/bin/env python3
"""Check fixed resource loading against authentic Japanese Ymir work RAM."""
import argparse
import hashlib
import os
from pathlib import Path
import subprocess
import sys

from verify_nexus_scene_resource_lookup_sh2 import HIGH_HASH, LOW_HASH

RHI_HASH = "472cfeb21b9023dde9d4857c6faad90b4794ee2a3195b2e100f4aedd007235e3"
RLOW_HASH = "f2686bf3d6b971c5eaa613b2619b7e1bb7958a8045876296a83509f137be18b0"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("high", "low", "rhi", "rlow"):
        parser.add_argument("--" + name, type=Path,
                            default=os.environ.get("FIRESTAFF_NEXUS_FIXED_" + name.upper()))
    parser.add_argument("--native-probe", type=Path, required=True)
    args = parser.parse_args()
    paths = (args.high, args.low, args.rhi, args.rlow)
    if not all(paths):
        return 77
    data = [p.read_bytes() for p in paths]
    for b, expected in zip(data, (HIGH_HASH, LOW_HASH, RHI_HASH, RLOW_HASH)):
        if hashlib.sha256(b).hexdigest() != expected:
            raise ValueError("Unexpected retail file or captured work RAM")
    high, low, rhi, rlow = data
    hi, lo = 0xc6ab8, 0x42570
    if high[hi:hi + len(rhi)] != rhi[:11] + b"\x01" + rhi[12:]:
        raise ValueError("RHIFIX differs from captured allocation")
    if low[lo:lo + len(rlow)] != rlow:
        raise ValueError("RLOWFIX differs from captured allocation")
    initial_high, initial_low = bytearray(high), bytearray(low)
    initial_high[hi:hi + len(rhi)] = bytes(len(rhi))
    initial_low[lo:lo + len(rlow)] = bytes(len(rlow))
    initial_high[0x798c4:0x798cc] = bytes(8)
    command = [str(args.native_probe.resolve()), "--fixed-resources-probe"]
    result = subprocess.check_output(command, input=initial_high + initial_low + rhi + rlow, timeout=15)
    expected_high = bytearray(initial_high)
    expected_low = bytearray(initial_low)
    expected_high[hi:hi + len(rhi)] = high[hi:hi + len(rhi)]
    expected_low[lo:lo + len(rlow)] = low[lo:lo + len(rlow)]
    expected_high[0x798c4:0x798cc] = bytes.fromhex("060c6ab800242570")
    if result != expected_high + expected_low:
        raise ValueError("Native fixed resource allocations differ")
    allocated = subprocess.check_output([str(args.native_probe.resolve()), "--fixed-allocated-probe"],
        input=initial_high + initial_low + rhi + rlow, timeout=15)
    ah, al = allocated[:0x100000], allocated[0x100000:]
    if (ah[0x798c4:0x798cc] != bytes.fromhex("060c6ab800242570") or
            ah[hi:hi + len(rhi)] != high[hi:hi + len(rhi)] or
            al[lo:lo + len(rlow)] != low[lo:lo + len(rlow)] or
            ah[0x80c78:0x80c80] != bytes.fromhex("0025111c060c7e00")):
        raise ValueError("Arena allocations differ from captured fixed resources")
    changed = bytearray(rlow)
    changed[-1] ^= 1
    for mode in ("--fixed-resources-probe", "--fixed-allocated-probe"):
        rejected = subprocess.run([command[0], mode], input=initial_high + initial_low + rhi + changed,
                                  capture_output=True, timeout=15)
        if rejected.returncode == 0 or rejected.stdout:
            raise ValueError("Modified resource was accepted")
    print("PASS: fixed resource allocations match captured retail bytes")
    return 0


if __name__ == "__main__":
    sys.exit(main())
