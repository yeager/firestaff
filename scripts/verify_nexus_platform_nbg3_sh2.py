#!/usr/bin/env python3
"""Compare the post-platform NBG3 selection with retail SH execution."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from verify_nexus_title_vdp2_init_sh2 import DM_HASH, LINKER, digest
from verify_nexus_vdp2_color_ram_control_sh2 import DUMP


def harness(seed, enable=False):
    source = """.section .text
.global _start
_start:
    mov.l stack,r15
    mov.l wait_fn,r1
    mov.l ret_pair,r0
    mov.l r0,@r1
    mov.l shadow,r1
    mov #40,r2
    mov.w seed,r0
shadow_loop:
    mov.w r0,@r1
    add #2,r1
    dt r2
    bf shadow_loop
    mov.l config,r1
    mov #14,r2
    mov.w seed,r0
config_loop:
    mov.w r0,@r1
    add #2,r1
    dt r2
    bf config_loop
    mov.l config,r1
    mov #0,r0
    mov #14,r2
clear_config:
    mov.w r0,@r1
    add #2,r1
    dt r2
    bf clear_config
    mov.l config,r1
    mov #1,r0
    mov.b r0,@(2,r1)
    mov.b r0,@(8,r1)
    mov #0x2c,r0
    mov.w r0,@(10,r1)
    mov.l pattern,r0
    mov.l r0,@(12,r1)
    mov.l r0,@(16,r1)
    mov.l r0,@(20,r1)
    mov.l r0,@(24,r1)
""" + DUMP + """    mov.l entry,r1
    jsr @r1
    mov #3,r4
""" + DUMP + """    mov #1,r3
    mov #0,r4
    trapa #0x11
    .align 2
stack: .long 0x060ff000
wait_fn: .long 0x06086f52
ret_pair: .long 0x000b0009
shadow: .long 0x06095278
config: .long 0x06080bdc
pattern: .long 0x25e7c000
""" + f"seed: .word {seed}\n" + """    .align 2
entry: .long 0x060388a0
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
    if enable:
        source = source.replace("entry: .long 0x060388a0", "entry: .long 0x06038848")
        source = source.replace("    mov.l stack,r15", f"    mov.l priority,r1\n    mov #{seed % 8},r0\n    mov.l r0,@r1\n    mov.l stack,r15")
        source = source.replace("pattern: .long", "priority: .long 0x0604b958\npattern: .long")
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
    with tempfile.TemporaryDirectory(prefix="nexus-nbg3-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        for seed, enable in ((s, e) for s in (0, 0x5aa5, 0xffff, 0x1234) for e in (False, True)):
            (work / "h.s").write_text(harness(seed, enable))
            subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True, capture_output=True)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"],
                           cwd=work, check=True, capture_output=True)
            raw = subprocess.check_output([tools[0], "./h"], cwd=work, timeout=15)
            if len(raw) != 0x200000:
                raise ValueError("Unexpected SH output")
            before, after = raw[:0x100000], raw[0x100000:]
            native = subprocess.check_output([str(args.native_probe.resolve()), "--platform-nbg3-enable-probe" if enable else "--platform-nbg3-probe"],
                                             input=before, timeout=15)
            if native[:0xfe000] != after[:0xfe000]:
                diff = [hex(i) for i in range(0xfe000) if native[i] != after[i]]
                raise ValueError(f"NBG3 differs for seed {seed:x} at {[(x, native[int(x,16)], after[int(x,16)]) for x in diff[:20]]}")
    print("PASS: eight retail NBG3 enable and disable cases match")
    return 0


if __name__ == "__main__":
    sys.exit(main())
