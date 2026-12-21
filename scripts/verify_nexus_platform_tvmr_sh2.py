#!/usr/bin/env python3
"""Compare the VDP1 TVMR setup and its work RAM stores with retail SH-2."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from verify_nexus_platform_nbg3_sh2 import harness
from verify_nexus_title_vdp2_init_sh2 import DM_HASH, LINKER, digest
from verify_nexus_vdp2_color_ram_control_sh2 import DUMP


def tvmr_harness(seed, mode, index, double):
    source = harness(seed).replace("entry: .long 0x060388a0", "entry: .long 0x0608d41c")
    setup = """    mov.l clock_table,r1
    mov #16,r2
    mov.w seed,r0
fill_clock:
    mov.w r0,@r1
    add #2,r1
    add #17,r0
    dt r2
    bf fill_clock
"""
    source = source.replace(DUMP, setup + DUMP, 1)
    source = source.replace("    mov.l entry,r1\n    jsr @r1\n    mov #3,r4",
        f"    mov.l entry,r1\n    mov #{mode},r4\n    mov #{index},r5\n    jsr @r1\n    mov #{double},r6")
    source = source.replace("pattern: .long 0x25e7c000",
                            "clock_table: .long 0x06097490\npattern: .long 0x25e7c000")
    return source


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", nargs="?", type=Path, default=os.environ.get("FIRESTAFF_NEXUS_JAPANESE_DM_BIN"))
    parser.add_argument("--scratch", type=Path, required=True)
    parser.add_argument("--native-probe", type=Path, required=True)
    parser.add_argument("--qemu", default=os.environ.get("FIRESTAFF_NEXUS_SH_QEMU", "qemu-sh4eb"))
    args = parser.parse_args()
    tools = [shutil.which(x) for x in (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld")]
    if not args.dm or not all(tools):
        return 77
    dm = args.dm.resolve(strict=True)
    if digest(dm.read_bytes()) != DM_HASH:
        raise ValueError("Unexpected retail program")
    with tempfile.TemporaryDirectory(prefix="nexus-tvmr-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        for seed, mode, index, double in ((0, 0, 0, 0), (0x1234, 1, 7, 1),
                (0x5aa5, 3, 8, 2), (0xffff, 7, 3, 0), (0x8000, 2, 1, 1)):
            (work / "h.s").write_text(tvmr_harness(seed, mode, index, double))
            subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True, capture_output=True)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"],
                           cwd=work, check=True, capture_output=True)
            raw = subprocess.check_output([tools[0], "./h"], cwd=work, timeout=15)
            if len(raw) != 0x200000:
                raise ValueError("Unexpected SH output")
            before, after = raw[:0x100000], raw[0x100000:]
            native = subprocess.check_output([str(args.native_probe.resolve()), "--platform-tvmr-probe",
                str(mode), str(index), str(double)], input=before, timeout=15)
            if native[:0xfe000] != after[:0xfe000]:
                diff = [(hex(i), native[i], after[i]) for i in range(0xfe000) if native[i] != after[i]]
                raise ValueError(f"TVMR {seed:x}/{mode}/{index}/{double} differs at {diff[:20]}")
    print("PASS: five retail TVMR cases match")
    return 0


if __name__ == "__main__":
    sys.exit(main())
