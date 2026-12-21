#!/usr/bin/env python3
"""Check platform sequencing with the retail program's source tables."""
import argparse
import os
from pathlib import Path
import subprocess
import sys

from verify_nexus_title_vdp2_init_sh2 import DM_HASH, digest


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", nargs="?", type=Path, default=os.environ.get("FIRESTAFF_NEXUS_JAPANESE_DM_BIN"))
    parser.add_argument("--native-probe", type=Path, required=True)
    args = parser.parse_args()
    if not args.dm:
        return 77
    dm = args.dm.read_bytes()
    if digest(dm) != DM_HASH:
        raise ValueError("Retail source identity differs")
    ram = bytearray(0x100000)
    ram[0x10000:0x10000 + len(dm)] = dm
    subprocess.run([str(args.native_probe.resolve()), "--platform-advance-test"],
                   input=ram, check=True, timeout=15)
    print("PASS: platform sequencing matches the individual projections")
    return 0


if __name__ == "__main__":
    sys.exit(main())
