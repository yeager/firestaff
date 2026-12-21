#!/usr/bin/env python3
"""Exercise the platform-to-title handoff with authenticated retail assets."""
import argparse
import hashlib
import os
from pathlib import Path
import subprocess
import sys

from verify_nexus_platform_fixed_resources import RHI_HASH, RLOW_HASH
from verify_nexus_title_vdp2_init_sh2 import DM_HASH

DGN_HASH = "24e3b3cdf2496b53f489df456d822ba85593a67325f90dd414c6af26bf683d9a"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dm", "rhi", "rlow", "dgn"):
        parser.add_argument("--" + name, type=Path)
    parser.add_argument("--native-probe", type=Path, required=True)
    args = parser.parse_args()
    if not all((args.dm, args.rhi, args.rlow, args.dgn)):
        return 77
    dm, rhi, rlow, dgn = [p.read_bytes() for p in (args.dm, args.rhi, args.rlow, args.dgn)]
    for data, expected in zip((dm, rhi, rlow, dgn), (DM_HASH, RHI_HASH, RLOW_HASH, DGN_HASH)):
        if hashlib.sha256(data).hexdigest() != expected:
            raise ValueError("Unexpected retail source")
    probe = str(args.native_probe.resolve())
    boot = subprocess.check_output([probe, "--bootstrap-probe"], input=dm + rhi + rlow, timeout=30)
    if len(boot) != 0x200000:
        raise ValueError("Unexpected platform output")
    high = boot[:0x100000]
    if high[0x95274:0x95278] != bytes.fromhex("25f80000"):
        raise ValueError("Missing VDP2 shadow hardware address at platform handoff")
    if high[0x9740c:0x97410] != bytes.fromhex("25f800e0") or \
            high[0x97418:0x9741c] != bytes.fromhex("25f80100"):
        raise ValueError("Missing VDP2 secondary shadow addresses")
    result = subprocess.check_output([probe, "--title-platform-loaded-probe"],
        input=high + dm + dgn, timeout=30)
    if len(result) != 0x180000:
        raise ValueError("Unexpected scene output")
    for offset, size in ((0x95274, 4), (0x95278, 4), (0x95286, 0xd2),
                         (0x96164, 0x1e), (0x96182, 0x20), (0x9740c, 4),
                         (0x97418, 4), (0x798c4, 48), (0xc6ab8, len(rhi))):
        if result[offset:offset + size] != high[offset:offset + size]:
            raise ValueError(f"Platform state changed at {offset:x}")
    if result[0x49b10:0x49b14] != bytes.fromhex("40000000") or not any(result[0x100020:]):
        raise ValueError("Missing title graph or VDP1 texture data")
    print("PASS: retail platform handoff preserves video and resources and loads the title graph")
    return 0


if __name__ == "__main__":
    sys.exit(main())
