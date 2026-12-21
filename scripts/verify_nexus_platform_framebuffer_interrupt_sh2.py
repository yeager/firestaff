#!/usr/bin/env python3
"""Compare the mode-zero framebuffer interrupt with retail SH-2 execution."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from verify_nexus_title_vdp2_init_sh2 import DM_HASH, LINKER, digest
from verify_nexus_vdp2_color_ram_control_sh2 import DUMP


def harness(active, edsr):
    code = """.section .text
.global _start
_start:
    mov.l stack,r15
    mov.l pending,r1
    mov #1,r0
    mov.l r0,@r1
    mov.l mode,r1
    mov #0,r0
    mov.w r0,@r1
    mov.l waiting,r1
    mov.l seed,r0
    mov.l r0,@r1
    mov.l operation,r1
    mov.l seed,r0
    mov.l r0,@r1
    mov.l shadow,r1
    mov.w shadow_word,r0
    mov.w r0,@r1
    mov.l active_addr,r1
    mov #ACTIVE,r0
    mov.w r0,@r1
    mov.l edsr_addr,r1
    mov #EDSR,r0
    mov.w r0,@r1
    mov.l control_addr,r1
    mov.w shadow_word,r0
    mov.w r0,@r1
    mov.l scratch,r1
    mov #EDSR,r0
    mov.w r0,@r1
""" + DUMP + """    mov.l interrupt_fn,r1
    jsr @r1
    nop
    mov.l scratch,r1
    mov.l control_addr,r2
    mov.w @r2,r0
    mov.w r0,@(2,r1)
""" + DUMP + """    mov #1,r3
    mov #0,r4
    trapa #0x11
    .align 2
stack: .long 0x060ff000
pending: .long 0x06097434
mode: .long 0x06097424
waiting: .long 0x06097438
operation: .long 0x060967fc
shadow: .long 0x060972be
active_addr: .long 0x060972c0
edsr_addr: .long 0x25f80004
control_addr: .long 0x25d00002
scratch: .long 0x060fe000
seed: .long 0x12345678
shadow_word: .word 0x0030
    .align 2
interrupt_fn: .long 0x06086ffc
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
    return code.replace("ACTIVE", str(active)).replace("EDSR", str(edsr))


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
    with tempfile.TemporaryDirectory(prefix="nexus-platform-interrupt-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        for active, edsr in ((0, 0), (1, 0), (1, 2)):
            (work / "h.s").write_text(harness(active, edsr))
            subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True, capture_output=True, timeout=30)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"], cwd=work, check=True, capture_output=True, timeout=30)
            raw = subprocess.check_output([tools[0], "./h"], cwd=work, timeout=15)
            if len(raw) != 0x200000:
                raise ValueError("Unexpected SH output")
            before, after = raw[:0x100000], raw[0x100000:]
            native = subprocess.check_output([str(args.native_probe.resolve()),
                "--platform-framebuffer-interrupt-probe"], input=before, timeout=15)
            expected_control = after[0xfe002:0xfe004] if active else bytes(2)
            if (native[:0xfe000] != after[:0xfe000] or
                native[0x100000:] != bytes([active]) + expected_control):
                diff = [hex(i) for i in range(0xfe000) if native[i] != after[i]]
                raise ValueError(f"Interrupt differs for active={active} edsr={edsr}: {diff[:20]}")
    print("PASS: three retail framebuffer interrupt cases match")
    return 0


if __name__ == "__main__":
    sys.exit(main())
