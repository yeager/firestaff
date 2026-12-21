#!/usr/bin/env python3
"""Compare the startup VDP2 fourth background and cycle setup with retail SH-2 execution."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from verify_nexus_title_vdp2_init_sh2 import ASSEMBLY, DM_HASH, LINKER, digest
from verify_nexus_vdp2_color_ram_control_sh2 import DUMP


def harness(seed):
    code = ASSEMBLY.split("    mov.l vblank_wait,r1", 1)[0]
    code += """    mov.l vram_addr,r1
    mov.l vram_words,r2
    mov.w seed_word,r0
    extu.w r0,r0
vram_loop:
    mov.l r0,@r1
    add #4,r1
    dt r2
    bf vram_loop
    mov.l shadow_addr,r1
    mov.w seed_word,r0
    mov #114,r2
shadow_loop:
    mov.w r0,@r1
    add #2,r1
    dt r2
    bf shadow_loop
    mov.l config_addr,r1
    mov.w seed_word,r0
    mov.l config_words,r2
seed_loop:
    mov.w r0,@r1
    add #2,r1
    dt r2
    bf seed_loop
    mov.l patch_addr,r1
    mov.l patch_word,r0
    mov.l r0,@r1
""" + DUMP + """    mov #0,r14
    mov #1,r12
    mov.l continuation,r10
    mov.l init_fn,r1
    jsr @r1
    nop
after_block:
    mov.l patch_addr,r1
    mov.l restore_word0,r0
    mov.l r0,@r1
    add #4,r1
    mov.l restore_word1,r0
    mov.l r0,@r1
    mov.l patch2_addr,r1
    mov.l patch2_word,r0
    mov.l r0,@r1
    add #4,r1
    mov.l patch2_nops,r0
    mov.l r0,@r1
    add #4,r1
    mov.l continuation2,r0
    mov.l r0,@r1
    mov.l system_flag,r1
    mov #0,r0
    mov.l r0,@r1
""" + DUMP + """    mov #4,r3
    mov #1,r4
    mov.l vram_addr,r5
    mov.l vram_size,r6
    trapa #0x13
    mov.l config_ptr,r8
    mov.l priority_fn,r10
    mov #4,r13
    mov #1,r12
    mov #0,r14
    mov.l color_ptr,r11
    mov.l init2_fn,r1
    jsr @r1
    nop
after_block2:
""" + DUMP + """    mov #4,r3
    mov #1,r4
    mov.l vram_addr,r5
    mov.l vram_size,r6
    trapa #0x13
    mov #1,r3
    mov #0,r4
    trapa #0x11
    .align 2
vram_addr: .long 0x25e00000
vram_size: .long 0x80000
vram_words: .long 0x20000
restore_word0: .long 0xd21c6583
restore_word1: .long 0x420be404
system_flag: .long 0x0609742c
priority_fn: .long 0x06085b04
color_ptr: .long 0x06096164
patch2_nops: .long 0x00090009
continuation2: .long after_block2
patch2_addr: .long 0x06037f2c
patch2_word: .long 0xd001402b
init2_fn: .long 0x06037d98
shadow_addr: .long 0x06095274
config_ptr: .long 0x06080af8
format_fn: .long 0x060846f2
config_addr: .long 0x06080af8
config_words: .long 152
patch_addr: .long 0x06037d08
patch_word: .long 0x4a2b0009
continuation: .long after_block
init_fn: .long 0x06037c76
"""
    code += f"seed_word: .word {seed}\n"
    return code + ASSEMBLY[ASSEMBLY.index(".align 2\nstack_top:"):].replace("@ZOOM_QUOTIENT@", "0")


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
    with tempfile.TemporaryDirectory(prefix="nexus-fourth-background-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        for seed in (0, 0x5aa5, 0xffff, 0x1234):
            (work / "h.s").write_text(harness(seed))
            subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True, capture_output=True, timeout=30)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"], cwd=work, check=True, capture_output=True, timeout=30)
            raw = subprocess.check_output([tools[0], "./h"], cwd=work, timeout=15)
            if len(raw) != 0x400000:
                raise ValueError("Unexpected SH work RAM output")
            before, initial = raw[0x100000:0x200000], raw[0x200000:0x280000]
            after, final = raw[0x280000:0x380000], raw[0x380000:]
            native = subprocess.check_output([str(args.native_probe.resolve()), "--platform-fourth-background-probe"],
                                             input=before + initial, timeout=15)
            if native[:0xfe000] != after[:0xfe000] or native[0x100000:] != final:
                diff = [hex(i) for i in range(0xfe000) if native[i] != after[i]]
                raise ValueError(f"Platform format differs for seed={seed:x}: {diff[:20]}, native={native[0x952a0:0x952d0].hex()}, retail={after[0x952a0:0x952d0].hex()}")
    print("PASS: four native fourth-background setups match retail SH execution")
    return 0


if __name__ == "__main__":
    sys.exit(main())
