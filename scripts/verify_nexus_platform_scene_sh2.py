#!/usr/bin/env python3
"""Compare the startup VDP2 platform initialization with retail SH-2 execution."""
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
    vram_dump = """    mov #4,r3
    mov #1,r4
    mov.l vram_addr,r5
    mov.l vram_size,r6
    trapa #0x13
"""
    vram_dump = """    mov #4,r3
    mov #1,r4
    mov.l vram_addr,r5
    mov.l vram_size,r6
    trapa #0x13
"""
    control_dump = """    mov #4,r3
    mov #1,r4
    mov.l hardware_addr,r5
    mov #2,r6
    trapa #0x13
"""
    code += """    mov.l vram_addr,r1
    mov.l seed_word,r0
    mov.l vram_words,r2
seed_loop:
    mov.l r0,@r1
    add #4,r1
    dt r2
    bf seed_loop
    mov.l mode_addr,r1
    mov.w seed_half,r0
    mov.w r0,@r1
    mov.l patch_addr,r1
    mov.l patch_word,r0
    mov.l r0,@r1
""" + DUMP + vram_dump + """    mov.l initial_store,r3
    mov #0,r14
    mov.l continuation,r8
    mov.l init_fn,r1
    jsr @r1
    nop
after_block:
""" + DUMP + vram_dump + control_dump + """    mov #1,r3
    mov #0,r4
    trapa #0x11
    .align 2
vram_addr: .long 0x25e00000
vram_size: .long 0x80000
vram_words: .long 0x20000
hardware_addr: .long 0x25d00002
initial_store: .long 0x06080c6c
init_fn: .long 0x06037bee
patch_addr: .long 0x06037c76
patch_word: .long 0x482b0009
continuation: .long after_block
mode_addr: .long 0x06095286
"""
    code += f"seed_word: .long {seed}\nseed_half: .word {seed & 0x7fff}\n"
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
    with tempfile.TemporaryDirectory(prefix="nexus-platform-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        for seed in (0, 0x5aa55aa5, 0xffffffff, 0x12345678):
            (work / "h.s").write_text(harness(seed))
            subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True, capture_output=True, timeout=30)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"], cwd=work, check=True, capture_output=True, timeout=30)
            raw = subprocess.check_output([tools[0], "./h"], cwd=work, timeout=15)
            if len(raw) != 0x300002:
                raise ValueError(f"Unexpected SH output size {len(raw):x}")
            before, initial = raw[:0x100000], raw[0x100000:0x180000]
            after, final = raw[0x180000:0x280000], raw[0x280000:]
            native = subprocess.check_output([str(args.native_probe.resolve()), "--platform-scene-probe"],
                                             input=before + initial, timeout=15)
            if (native[:0xfe000] != after[:0xfe000] or
                native[0x100000:0x180000] != final[:0x80000] or native[-2:] != final[-2:]):
                diff = [hex(i) for i in range(0xfe000) if native[i] != after[i]]
                raise ValueError(f"Platform scene differs for {seed:x}: {diff[:20]}")
    print("PASS: four native platform startup sequences match retail SH execution")
    return 0


if __name__ == "__main__":
    sys.exit(main())
