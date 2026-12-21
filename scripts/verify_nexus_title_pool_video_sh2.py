#!/usr/bin/env python3
"""Compare the title pool VDP1 reset with retail SH-2 execution."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from verify_nexus_title_vdp2_init_sh2 import DM_HASH, LINKER, digest


HARNESS = """.section .text
.global _start
_start:
    mov.l stack,r15
    mov.l reset,r1
    mov.l base_ptr,r4
    jsr @r1
    nop
    mov.l pool_video,r1
    mov.l arg,r4
    jsr @r1
    nop
    mov.l ptr,r1
    mov.l dst,r2
    mov.l @r1,r0
    mov.l r0,@r2
    mov #4,r3
    mov #1,r4
    mov.l ram,r5
    mov.l ram_size,r6
    trapa #0x13
    mov #4,r3
    mov #1,r4
    mov.l vram,r5
    mov.l vram_size,r6
    trapa #0x13
    mov #4,r3
    mov #1,r4
    mov.l regs,r5
    mov #12,r6
    trapa #0x13
    mov #1,r3
    mov #0,r4
    trapa #0x11
    .align 2
stack: .long 0x060ff000
base_ptr: .long 0x06095200
reset: .long 0x0608d388
pool_video: .long 0x0608329c
arg: .long 0x8000
ptr: .long 0x060951d4
dst: .long 0x060951c0
ram: .long 0x06000000
ram_size: .long 0x100000
vram: .long 0x25c00000
vram_size: .long 0x80000
regs: .long 0x25d00000
.section .ram,"awx"
.incbin "initial.bin"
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
    dm = args.dm.read_bytes()
    if digest(dm) != DM_HASH:
        raise ValueError("Unexpected retail program")
    probe = str(args.native_probe.resolve())
    base = bytearray(subprocess.check_output([probe, "--pool-layout-probe"], input=dm))
    # Replace privileged interrupt-mask instructions in this user-mode harness.
    for address in (0x608d38a, 0x608d39e, 0x608d3a4, 0x608d3fe, 0x608d40a):
        offset = address - 0x06000000
        base[offset:offset + 2] = b"\x00\x09"
    with tempfile.TemporaryDirectory(prefix="nexus-pool-video-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "h.s").write_text(HARNESS)
        (work / "link.ld").write_text(LINKER)
        for first, second in ((None, None), (0, 0), (0x1234, 0x5678),
                              (0xffff, 0x8000), (0x8000, 0xffff)):
            initial = base.copy()
            if first is not None:
                initial[0x97490:0x97494] = first.to_bytes(2, "big") + second.to_bytes(2, "big")
            (work / "initial.bin").write_bytes(initial)
            subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True, capture_output=True)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"],
                           cwd=work, check=True, capture_output=True)
            retail = subprocess.check_output([tools[0], "./h"], cwd=work, timeout=15)
            native = subprocess.check_output([probe, "--pool-video-probe"],
                input=initial + bytes(0x80000 + 12), timeout=15)
            if len(retail) != 0x180000 + 12 or len(native) != len(retail):
                raise ValueError("Unexpected output size")
            indices = list(range(0xfe000)) + list(range(0x100000, len(retail)))
            diff = [(hex(i), native[i], retail[i]) for i in indices if native[i] != retail[i]]
            if diff:
                raise ValueError(f"Pool video {first}/{second} differs at {diff[:20]}")
    print("PASS: five retail pool VDP1 reset cases match")
    return 0


if __name__ == "__main__":
    sys.exit(main())
