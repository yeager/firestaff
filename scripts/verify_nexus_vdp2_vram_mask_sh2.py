#!/usr/bin/env python3
"""Compare the VDP2 allocation mask clearing with retail SH-2 execution."""
import argparse
import os
from pathlib import Path
import random
import shutil
import subprocess
import sys
import tempfile

from verify_nexus_title_vdp2_init_sh2 import ASSEMBLY, DM_HASH, LINKER, digest
from verify_nexus_vdp2_color_ram_control_sh2 import DUMP


def harness(mask, words):
    code = ASSEMBLY.split("    mov.l vblank_wait,r1", 1)[0]
    code += """    mov.l seed_addr,r1
    mov.l allocation_addr,r2
    mov #9,r3
seed_loop:
    mov.l @r1+,r0
    mov.l r0,@r2
    add #4,r2
    dt r3
    bf seed_loop
""" + DUMP
    code += """    mov.l mask_arg,r4
    mov.l clear_addr,r1
    jsr @r1
    nop
""" + DUMP + """    mov #1,r3
    mov #0,r4
    trapa #0x11
    .align 2
seed_addr: .long seed_data
allocation_addr: .long 0x060961ac
clear_addr: .long 0x060859cc
mask_arg: .long """ + hex(mask) + "\nseed_data:\n"
    code += "".join(f"    .long {word:#x}\n" for word in words)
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
    rng = random.Random(0x60859cc)
    masks = [0, 0x100, 0x80000000, 0xffffffff, 0x55aa55aa]
    masks += [1 << bit for bit in range(32)]
    with tempfile.TemporaryDirectory(prefix="nexus-vram-mask-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        for mask in masks:
            words = [rng.getrandbits(32) for _ in range(9)]
            (work / "h.s").write_text(harness(mask, words))
            subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True, capture_output=True, timeout=30)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"], cwd=work, check=True, capture_output=True, timeout=30)
            raw = subprocess.check_output([tools[0], "./h"], cwd=work, timeout=15)
            if len(raw) != 0x200000:
                raise ValueError("Unexpected SH work RAM output")
            before, after = raw[:0x100000], raw[0x100000:]
            native = subprocess.check_output([str(args.native_probe.resolve()), "--vram-mask-probe", hex(mask)],
                                             input=before, timeout=15)
            if native[:0xfe000] != after[:0xfe000]:
                raise ValueError(f"VRAM allocation mask differs for {mask:08x}")
    print(f"PASS: {len(masks)} native VRAM mask cases match retail SH execution")
    return 0


if __name__ == "__main__":
    sys.exit(main())
