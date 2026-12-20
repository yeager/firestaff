#!/usr/bin/env python3
"""Verify the retail VDP2 initializer's NBG1 map and character clear."""
import argparse
from pathlib import Path
import shutil
import subprocess
import tempfile

from verify_nexus_title_vdp2_init_sh2 import ASSEMBLY, LINKER, DM_HASH, digest


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("--scratch", type=Path, required=True)
    parser.add_argument("--qemu", default="qemu-sh4eb")
    args = parser.parse_args()
    dm = args.dm.resolve(strict=True)
    if digest(dm.read_bytes()) != DM_HASH:
        raise ValueError("Retail source identity differs")
    tools = [shutil.which(x) for x in
             (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld")]
    if not all(tools):
        raise FileNotFoundError("QEMU and SH binutils are required")
    seed = """    mov.l char_start,r1
    mov #16,r2
    mov.l dirty_word,r0
seed_char:
    mov.l r0,@r1
    add #4,r1
    dt r2
    bf seed_char
    mov.l map_start,r1
    mov.l map_words,r2
seed_map:
    mov.l r0,@r1
    add #4,r1
    dt r2
    bf seed_map
"""
    dump = """    mov #4,r3
    mov #1,r4
    mov.l vram_start,r5
    mov.l vram_size,r6
    trapa #0x13
"""
    constants = """.align 2
char_start: .long 0x25e20000
map_start: .long 0x25e5c000
map_words: .long 4096
dirty_word: .long 0x5a5a5a5a
vram_start: .long 0x25e00000
vram_size: .long 0x80000
"""
    asm = ASSEMBLY.replace("@ZOOM_QUOTIENT@", "0x10000").replace(
        "    mov.l init_vdp2,r1", seed + "    mov.l init_vdp2,r1", 1).replace(
        "    mov.l enable_vdp2,r1", dump + "    mov.l enable_vdp2,r1", 1).replace(
        '.section .ram,"awx"', constants + '.section .ram,"awx"')
    with tempfile.TemporaryDirectory(prefix="nexus-initial-nbg1-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "h.s").write_text(asm)
        (work / "l.ld").write_text(LINKER)
        subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True, timeout=30)
        subprocess.run([tools[2], "-EB", "-T", "l.ld", "-o", "h", "h.o"],
                       cwd=work, check=True, timeout=30, stderr=subprocess.DEVNULL)
        data = subprocess.run([tools[0], "./h"], cwd=work, capture_output=True,
                              check=True, timeout=20).stdout
    if len(data) != 0x180000:
        raise ValueError("Unexpected VRAM and work RAM capture size")
    if data[0x20000:0x20040] != bytes(64):
        raise ValueError("Initial NBG1 character clear differs")
    if data[0x5c000:0x60000] != bytes.fromhex("00001000") * 4096:
        raise ValueError("Initial NBG1 map differs")
    print("PASS: original VDP2 initializer clears the character and fills the NBG1 map")


if __name__ == "__main__":
    main()
