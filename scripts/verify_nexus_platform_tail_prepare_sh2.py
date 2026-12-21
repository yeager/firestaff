#!/usr/bin/env python3
"""Compare the platform tail preparation with retail SH-2 execution."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from verify_nexus_title_vdp2_init_sh2 import DM_HASH, LINKER, digest
from verify_nexus_vdp2_color_ram_control_sh2 import DUMP


def harness(seed):
    return """ .section .text
.global _start
_start:
    mov.l stack,r15
    mov.l color,r1
    mov #34,r2
    mov.w seed,r0
seed_loop:
    mov.w r0,@r1
    add #2,r1
    dt r2
    bf seed_loop
    mov.l area,r1
    mov #12,r2
    mov.w seed,r0
area_loop:
    mov.w r0,@r1
    add #2,r1
    dt r2
    bf area_loop
    mov.l wait_fn,r1
    mov.l ret_pair,r0
    mov.l r0,@r1
    mov.l patch,r1
    mov.w jump,r0
    mov.w r0,@r1
    mov #9,r0
    mov.w r0,@(2,r1)
""" + DUMP + """    mov.l continuation,r8
    mov.l entry,r1
    jmp @r1
    nop
after_block:
""" + DUMP + """    mov #1,r3
    mov #0,r4
    trapa #0x11
    .align 2
stack: .long 0x060ff000
color: .long 0x06096164
area: .long 0x06080c5c
wait_fn: .long 0x06086f52
ret_pair: .long 0x000b0009
patch: .long 0x06037f94
jump: .word 0x482b
""" + f"seed: .word {seed}\n" + """    .align 2
continuation: .long after_block
entry: .long 0x06037f60
ram_base: .long 0x06000000
ram_size: .long 0x100000
.section .ram,"awx"
.space 0x10000
.incbin "dm.bin"
.space 0x100000-0x10000-555144
.section .hardware,"aw",@nobits
.space 0x400000
.section .work,"aw",@nobits
.space 0x100000
"""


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
        raise ValueError("Retail source identity differs")
    with tempfile.TemporaryDirectory(prefix="nexus-platform-tail-prepare-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        for seed in (0, 0x5aa5, 0xffff, 0x1234):
            (work / "h.s").write_text(harness(seed))
            subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True, capture_output=True, timeout=30)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"], cwd=work, check=True, capture_output=True, timeout=30)
            raw = subprocess.check_output([tools[0], "./h"], cwd=work, timeout=15)
            if len(raw) != 0x200000:
                raise ValueError("Unexpected SH output")
            before, after = raw[:0x100000], raw[0x100000:]
            native = subprocess.check_output([str(args.native_probe.resolve()), "--platform-tail-prepare-probe"],
                                             input=before, timeout=15)
            if native[:0xfe000] != after[:0xfe000]:
                diff = [hex(i) for i in range(0xfe000) if native[i] != after[i]]
                raise ValueError(f"Tail preparation differs for seed={seed:x}: {diff[:20]} native={native[0x96192:0x961a6].hex()} retail={after[0x96192:0x961a6].hex()}")
    print("PASS: four retail platform tail preparation cases match")
    return 0


if __name__ == "__main__":
    sys.exit(main())
