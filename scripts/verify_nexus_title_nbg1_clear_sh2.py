#!/usr/bin/env python3
"""Verify the retail state-three NBG1 VRAM initialization."""
import argparse
from pathlib import Path
import shutil
import subprocess
import tempfile

from verify_nexus_title_normal_display_sh2 import harness
from verify_nexus_title_vdp2_init_sh2 import DM_HASH, LINKER, digest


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
    asm = harness(0x060380bc, 1, 90)
    seed = """    mov.l clear_start,r1
    mov.l clear_size,r2
    mov #90,r0
clear_seed_loop:
    mov.b r0,@r1
    add #1,r1
    dt r2
    bf clear_seed_loop
"""
    asm = asm.replace("    mov #4,r3", seed + "    mov #4,r3", 1)
    asm = asm.replace("    mov.l target,r1\n    jsr @r1\n    mov #1,r4",
                      "    mov #0,r5\n    mov #0,r6\n    mov.l target,r1\n    jsr @r1\n    mov #1,r4")
    asm = asm.replace("    mov #1,r3\n    mov #0,r4\n    trapa #0x11",
                      """    mov #4,r3
    mov #1,r4
    mov.l clear_start,r5
    mov.l clear_size,r6
    trapa #0x13
    mov #1,r3
    mov #0,r4
    trapa #0x11""")
    asm = asm.replace('.section .ram,"awx"', """    .align 2
clear_start: .long 0x25e1ffff
clear_size: .long 0x40002
.section .ram,"awx" """)
    with tempfile.TemporaryDirectory(prefix="nexus-nbg1-clear-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "harness.s").write_text(asm)
        (work / "link.ld").write_text(LINKER)
        subprocess.run([tools[1], "-big", "-o", "h.o", "harness.s"], cwd=work, check=True, timeout=30)
        subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"], cwd=work, check=True, timeout=30)
        data = subprocess.run([tools[0], "./h"], cwd=work, capture_output=True,
                              check=True, timeout=15).stdout
    if len(data) != 0x200000 + 0x40002:
        raise ValueError("Unexpected capture size")
    expected = bytearray(b"Z" * 0x40002)
    expected[1:65] = bytes(64)
    expected[0x3c001:0x40001] = bytes.fromhex("00001000") * 4096
    if data[0x200000:] != expected:
        raise ValueError("Original NBG1 map initialization differs")
    print("PASS: original NBG1 writes 4096 pattern names within its 16 KiB map")


if __name__ == "__main__":
    main()
