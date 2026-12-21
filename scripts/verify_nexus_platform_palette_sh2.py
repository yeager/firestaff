#!/usr/bin/env python3
"""Compare platform palette setup and upload requests with retail SH-2 code."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from verify_nexus_title_vdp2_init_sh2 import DM_HASH, LINKER, digest
from verify_nexus_vdp2_color_ram_control_sh2 import DUMP


def harness(pattern):
    seed = ""
    if pattern is not None:
        seed = """    mov.l table,r1
    mov #16,r2
seed_loop:
    mov r2,r0
    and #1,r0
    tst r0,r0
    bt seed_zero
    mov #1,r0
seed_zero:
    mov.w r0,@r1
    add #2,r1
    dt r2
    bf seed_loop
""" if pattern == "alternating" else """    mov.l table,r1
    mov #16,r2
    mov #-1,r0
seed_loop:
    mov.w r0,@r1
    add #2,r1
    dt r2
    bf seed_loop
"""
    return """.section .text
.global _start
_start:
    mov.l stack,r15
    mov.l wait_fn,r1
    mov.l return_pair,r0
    mov.l r0,@r1
    mov.l upload_fn,r1
    mov.l trampoline,r0
    mov.l r0,@r1
    mov.l nops,r0
    mov.l r0,@(4,r1)
    mov.l stub_addr,r0
    mov.l r0,@(8,r1)
    mov.l end_patch,r1
    mov.w jump_r8,r0
    mov.w r0,@r1
    mov #9,r0
    mov.w r0,@(2,r1)
    mov.l shadow,r1
    mov.w seed_word,r0
    mov.w r0,@r1
    mov.l dirty,r1
    mov.w seed_word,r0
    mov.w r0,@r1
""" + seed + DUMP + """    mov.l continuation,r8
    mov.l trace_start,r9
    mov.l begin_fn,r1
    jsr @r1
    nop
after_block:
    mov.l trace_end,r1
    mov.l r9,@r1
""" + DUMP + """    mov #1,r3
    mov #0,r4
    trapa #0x11
upload_stub:
    mov.l r7,@r9
    add #4,r9
    mov.l r5,@r9
    add #4,r9
    rts
    nop
    .align 2
stack: .long 0x060ff000
wait_fn: .long 0x06086f52
return_pair: .long 0x000b0009
upload_fn: .long 0x06085928
trampoline: .long 0xd001402b
nops: .long 0x00090009
stub_addr: .long upload_stub
end_patch: .long 0x060385ae
jump_r8: .word 0x482b
seed_word: .word 0xdead
    .align 2
shadow: .long 0x06095278
dirty: .long 0x06097404
table: .long 0x060488d2
continuation: .long after_block
trace_start: .long 0x060fe008
trace_end: .long 0x060fe000
begin_fn: .long 0x0603851c
ram_base: .long 0x06000000
ram_size: .long 0x00100000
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
    with tempfile.TemporaryDirectory(prefix="nexus-platform-palette-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        for pattern in (None, "alternating", "all"):
            (work / "h.s").write_text(harness(pattern))
            subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True, capture_output=True, timeout=30)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"], cwd=work, check=True, capture_output=True, timeout=30)
            raw = subprocess.check_output([tools[0], "./h"], cwd=work, timeout=15)
            if len(raw) != 0x200000:
                raise ValueError("Unexpected SH output")
            before, after = raw[:0x100000], raw[0x100000:]
            native = subprocess.check_output([str(args.native_probe.resolve()), "--platform-palette-probe"],
                                             input=before, timeout=15)
            # Ignore the live stack and the trace buffer. Both contain harness data.
            if native[:0xfe000] != after[:0xfe000]:
                raise ValueError("Platform palette shadow differs")
            end = int.from_bytes(after[0xfe000:0xfe004], "big") - 0x06000000
            if not 0xfe008 <= end <= 0xfe088 or (end - 0xfe008) % 8:
                raise ValueError("Invalid SH upload trace")
            trace = bytearray()
            for off in range(0xfe008, end, 8):
                trace += after[off:off+4] + after[off+6:off+8]
            if native[0x100000:] != trace:
                raise ValueError("Platform palette upload requests differ")
    print("PASS: retail palette shadow and upload requests match three cases")
    return 0


if __name__ == "__main__":
    sys.exit(main())
