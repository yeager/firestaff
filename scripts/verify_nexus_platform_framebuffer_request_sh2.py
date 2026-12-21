#!/usr/bin/env python3
"""Compare the startup VDP2 framebuffer request with retail SH-2 execution."""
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
    code += """    mov.l state_addr,r1
    mov.l seed_word,r0
    mov.l r0,@r1
    add #8,r1
    mov.l r0,@r1
    add #8,r1
    mov.l r0,@r1
    add #4,r1
    mov.l r0,@r1
    mov.l patch_addr,r1
    mov.l patch_word,r0
    mov.l r0,@r1
""" + DUMP + """    mov.l init_fn,r1
    jsr @r1
    nop
""" + DUMP + """    mov #1,r3
    mov #0,r4
    trapa #0x11
    .align 2
state_addr: .long 0x06097424
patch_addr: .long 0x06086f60
patch_word: .long 0x000b0009
init_fn: .long 0x06086f52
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
    with tempfile.TemporaryDirectory(prefix="nexus-fb-request-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        for seed in (0, 0x5aa5, 0xffff, 0x1234):
            (work / "h.s").write_text(harness(seed))
            subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True, capture_output=True, timeout=30)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"], cwd=work, check=True, capture_output=True, timeout=30)
            raw = subprocess.check_output([tools[0], "./h"], cwd=work, timeout=15)
            if len(raw) != 0x200000:
                raise ValueError("Unexpected SH work RAM output")
            before, after = raw[:0x100000], raw[0x100000:]
            native = subprocess.check_output([str(args.native_probe.resolve()), "--platform-framebuffer-request-probe"],
                                             input=before, timeout=15)
            if native[:0xfe000] != after[:0xfe000] or native[-1] != (2 if int.from_bytes(before[0x9742c:0x97430], "big") else 1):
                diff = [hex(i) for i in range(0xfe000) if native[i] != after[i]]
                raise ValueError(f"Framebuffer request differs for seed={seed:x}: {diff[:20]}")
    print("PASS: four native framebuffer requests match retail SH execution")
    return 0


if __name__ == "__main__":
    sys.exit(main())
