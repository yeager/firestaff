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
TITLE_HASH = "51f1f18b68acf5993b00ffcb458ef2a7372b21595656f3ed5b95520c9a305fc3"
CG_HASH = "fda4da4ca1f344c93a4ae8455dcd7d92bcae0510784e5e4fa40e2ffc9e4fb580"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    env = {"dm": "FIRESTAFF_NEXUS_JAPANESE_DM_BIN",
           "rhi": "FIRESTAFF_NEXUS_FIXED_RHI", "rlow": "FIRESTAFF_NEXUS_FIXED_RLOW",
           "dgn": "FIRESTAFF_NEXUS_TITLE_CAMERA_LEV00",
           "title": "FIRESTAFF_NEXUS_JAPANESE_TITLE_BIN",
           "cg": "FIRESTAFF_NEXUS_JAPANESE_TITLE_CG"}
    for name, variable in env.items():
        parser.add_argument("--" + name, type=Path, default=os.environ.get(variable))
    parser.add_argument("--native-probe", type=Path, required=True)
    parser.add_argument("--session-probe", type=Path)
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
    if args.session_probe:
        owned = subprocess.check_output([str(args.session_probe.resolve()), "--bootstrap-ram"],
            input=dm + rhi + rlow, timeout=60)
        if owned != boot:
            raise ValueError("Owned bootstrap RAM differs from the platform sequence")
        if not args.title or not args.cg:
            return 77
        title, cg = args.title.read_bytes(), args.cg.read_bytes()
        for data, expected in ((title, TITLE_HASH), (cg, CG_HASH)):
            if hashlib.sha256(data).hexdigest() != expected:
                raise ValueError("Unexpected retail title source")
        subprocess.run([str(args.session_probe.resolve())],
            input=high + dm + dgn + title + cg, check=True, timeout=60)
        subprocess.run([str(args.session_probe.resolve()), "--bootstrapped"],
            input=dm + rhi + rlow + dgn + title + cg, check=True, timeout=60)

    return 0


if __name__ == "__main__":
    sys.exit(main())
