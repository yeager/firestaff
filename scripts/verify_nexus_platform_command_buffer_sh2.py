#!/usr/bin/env python3
"""Compare the platform command buffer upload with retail SH-2 execution."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from verify_nexus_title_vdp2_init_sh2 import DM_HASH, LINKER, digest
from verify_nexus_vdp2_color_ram_control_sh2 import DUMP

VRAM = """    mov #4,r3
    mov #1,r4
    mov.l vram_addr,r5
    mov.l vram_size,r6
    trapa #0x13
"""


def harness(width, dirty, seed):
    return """.section .text
.global _start
_start:
    mov.l stack,r15
    mov.l width_addr,r1
    mov.w width_word,r0
    mov.w r0,@r1
    mov.l dirty_addr,r1
    mov.w dirty_word,r0
    mov.w r0,@r1
    mov.l shadow_addr,r1
    mov.l seed_word,r0
    mov.l r0,@r1
    mov.l vram_addr,r1
    mov.l vram_words,r2
seed_loop:
    mov.l r0,@r1
    add #4,r1
    dt r2
    bf seed_loop
""" + DUMP + VRAM + """    mov.l init_fn,r1
    jsr @r1
    nop
""" + DUMP + VRAM + """    mov #1,r3
    mov #0,r4
    trapa #0x11
    .align 2
stack: .long 0x060ff000
width_addr: .long 0x06097408
dirty_addr: .long 0x06097404
shadow_addr: .long 0x06095324
vram_addr: .long 0x25e00000
vram_size: .long 0x80000
vram_words: .long 0x20000
init_fn: .long 0x06038c02
ram_base: .long 0x06000000
ram_size: .long 0x100000
""" + f"""width_word: .word {width}
dirty_word: .word {dirty}
    .align 2
seed_word: .long {seed}
""" + """.section .ram,"awx"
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
    with tempfile.TemporaryDirectory(prefix="nexus-command-buffer-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        for width, dirty, seed in ((0xe0, 0, 0x12345678), (0xe0, 5, 0xffffffff), (0xdf, 0, 0x5aa55aa5)):
            (work / "h.s").write_text(harness(width, dirty, seed))
            subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True, capture_output=True, timeout=30)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"], cwd=work, check=True, capture_output=True, timeout=30)
            raw = subprocess.check_output([tools[0], "./h"], cwd=work, timeout=15)
            size = 0x180000
            if len(raw) != 2 * size:
                raise ValueError("Unexpected SH output")
            before, after = raw[:size], raw[size:]
            native = subprocess.check_output([str(args.native_probe.resolve()), "--platform-command-buffer-probe"],
                                             input=before, timeout=15)
            # Ignore the live SH stack.
            if native[:0xfe000] != after[:0xfe000] or native[0x100000:] != after[0x100000:]:
                diff = [hex(i) for i in range(0xfe000) if native[i] != after[i]]
                raise ValueError(f"Command buffer differs for width={width:x}: {diff[:20]} shadow={native[0x95324:0x95328].hex()}/{after[0x95324:0x95328].hex()}")
    print("PASS: three retail command buffer cases match")
    return 0


if __name__ == "__main__":
    sys.exit(main())
