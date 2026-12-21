#!/usr/bin/env python3
"""Compare the startup VDP2 VDP1 VRAM initialization with retail SH-2 execution."""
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
    code += """    mov.l vram_addr,r1
    mov.l seed_word,r0
    mov.l vram_words,r2
seed_loop:
    mov.l r0,@r1
    add #4,r1
    dt r2
    bf seed_loop
""" + DUMP + vram_dump + """    mov.l init_fn,r1
    jsr @r1
    nop
""" + vram_dump + """    mov #1,r3
    mov #0,r4
    trapa #0x11
    .align 2
vram_addr: .long 0x25e00000
vram_size: .long 0x80000
vram_words: .long 0x20000
init_fn: .long 0x06038108
"""
    code += f"seed_word: .long {seed}\n"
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
    with tempfile.TemporaryDirectory(prefix="nexus-vdp1-vram-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        for seed in (0, 0x5aa55aa5, 0xffffffff, 0x12345678):
            (work / "h.s").write_text(harness(seed))
            subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True, capture_output=True, timeout=30)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"], cwd=work, check=True, capture_output=True, timeout=30)
            raw = subprocess.check_output([tools[0], "./h"], cwd=work, timeout=15)
            if len(raw) != 0x200000:
                raise ValueError("Unexpected SH output")
            before, initial, after = raw[:0x100000], raw[0x100000:0x180000], raw[0x180000:]
            native = subprocess.check_output([str(args.native_probe.resolve()), "--platform-vdp1-vram-probe"],
                                             input=before + initial, timeout=15)
            if native != after:
                diff = [hex(i) for i in range(len(after)) if native[i] != after[i]]
                raise ValueError(f"VDP1 differs for {seed:x}: {diff[:20]}, retail 7c={after[0x7c000:0x7c010].hex()} 7e={after[0x7e000:0x7e010].hex()}")
    print("PASS: four native VDP1 VRAM setups match retail SH execution")
    return 0


if __name__ == "__main__":
    sys.exit(main())
