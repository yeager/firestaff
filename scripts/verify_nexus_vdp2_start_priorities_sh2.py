#!/usr/bin/env python3
"""Compare the startup sprite priorities with the retail instruction block."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from verify_nexus_title_vdp2_init_sh2 import DM_HASH, LINKER, digest
from verify_nexus_vdp2_color_ram_control_sh2 import DUMP
from verify_nexus_vdp2_priority_sh2 import harness as priority_harness


def harness(seed, dirty):
    code = priority_harness(0, 0, seed, dirty)
    code = code.replace("control_addr: .long 0x06085b04", "control_addr: .long 0x06037c3a")
    patch = """    mov.l patch_addr,r1
    mov.l patch_word,r0
    mov.l r0,@r1
"""
    code = code.replace(DUMP, patch + DUMP, 1)
    code = code.replace("""    mov.l mode_arg,r4
    mov.l offset_arg,r5
    mov.l entry_arg,r6
""", "")
    code = code.replace("    mov.l control_addr,r1\n    jsr @r1\n    nop\n",
        "    mov #1,r12\n    mov #0,r14\n    mov.l continuation,r8\n"
        "    mov.l control_addr,r1\n    jsr @r1\n    nop\nafter_block:\n")
    return code.replace('.section .ram,"awx"', """    .align 2
patch_addr: .long 0x06037c6c
patch_word: .long 0x482b0009
continuation: .long after_block
.section .ram,"awx" """)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", nargs="?", type=Path, default=os.environ.get("FIRESTAFF_NEXUS_JAPANESE_DM_BIN"))
    parser.add_argument("--scratch", type=Path, required=True)
    parser.add_argument("--native-probe", type=Path, required=True)
    parser.add_argument("--qemu", default=os.environ.get("FIRESTAFF_NEXUS_SH_QEMU", "qemu-sh4eb"))
    args = parser.parse_args()
    tools = [shutil.which(x) for x in (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld")]
    if not args.dm or not all(tools):
        print("Retail DM.BIN, QEMU and SH binutils are required")
        return 77
    dm = args.dm.resolve(strict=True)
    if digest(dm.read_bytes()) != DM_HASH:
        raise ValueError("Retail source identity differs")
    with tempfile.TemporaryDirectory(prefix="nexus-start-priorities-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        for seed, dirty in ((0, 0), (0x5aa5, 0x0040), (0xffff, 0x1234)):
            (work / "h.s").write_text(harness(seed, dirty))
            subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True, capture_output=True, timeout=30)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"], cwd=work, check=True, capture_output=True, timeout=30)
            raw = subprocess.check_output([tools[0], "./h"], cwd=work, timeout=15)
            if len(raw) != 0x200000:
                raise ValueError("Unexpected SH work RAM output")
            before, after = raw[:0x100000], raw[0x100000:]
            native = subprocess.check_output([str(args.native_probe.resolve()), "--sprite-priorities-probe"],
                                             input=before, timeout=15)
            if native[:0xfe000] != after[:0xfe000]:
                diff = [hex(i) for i in range(0xfe000) if native[i] != after[i]]
                raise ValueError(f"Startup priorities differ for {seed:x}/{dirty:x}: {diff[:20]}")
    print("PASS: three native startup priority sequences match retail SH execution")
    return 0


if __name__ == "__main__":
    sys.exit(main())
