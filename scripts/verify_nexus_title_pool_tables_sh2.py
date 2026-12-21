#!/usr/bin/env python3
"""Compare title pool work-table and free-head initialization with retail SH-2."""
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
    mov.l init,r1
    jsr @r1
    nop
    mov.l first,r1
    mov.l @r1,r4
    mov #255,r5
    mov.l count,r1
    mov.l @r1,r6
    shll2 r6
    mov.l fill,r1
    jsr @r1
    nop
    mov.l second,r1
    mov.l @r1,r4
    mov #255,r5
    mov.l count,r1
    mov.l @r1,r6
    shll2 r6
    shll2 r6
    mov.l fill,r1
    jsr @r1
    nop
    mov.l pool,r1
    mov.w @(16,r1),r0
    mov.l word_addr,r2
    mov.w r0,@r2
    mov #0,r0
    mov.l zero_addr,r2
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
    mov #1,r3
    mov #0,r4
    trapa #0x11
    .align 2
stack: .long 0x060ff000
ram: .long 0x06000000
ram_size: .long 0x100000
vram: .long 0x25c00000
vram_size: .long 0x80000
init: .long 0x0608345a
first: .long 0x060951d4
second: .long 0x060951e0
count: .long 0x060951bc
fill: .long 0x06041fb0
pool: .long 0x0609520c
word_addr: .long 0x060951ec
zero_addr: .long 0x06095204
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
    initial = bytearray(subprocess.check_output([probe, "--pool-layout-probe"], input=dm))
    def word(offset):
        return int.from_bytes(initial[offset:offset + 2], "big")
    def long(offset):
        return int.from_bytes(initial[offset:offset + 4], "big")
    # Poison the retail destinations so that every clear is observable.
    for i in range(long(0x951b8)):
        offset = long(0x951b4) - 0x06000000 + i * 10
        initial[offset:offset + 2] = b"\x5a\xa5"
    count = long(0x951bc)
    for pointer, size in ((0x951d4, count * 4), (0x951e0, count * 16)):
        offset = long(pointer) - 0x06000000
        initial[offset:offset + size] = bytes(size)
    with tempfile.TemporaryDirectory(prefix="nexus-pool-tables-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "initial.bin").write_bytes(initial)
        (work / "h.s").write_text(HARNESS)
        (work / "link.ld").write_text(LINKER)
        subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True, capture_output=True)
        subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"],
                       cwd=work, check=True, capture_output=True)
        retail = subprocess.check_output([tools[0], "./h"], cwd=work, timeout=15)
        native = subprocess.check_output([probe, "--pool-tables-probe"], input=initial + bytes(0x80000), timeout=15)
        if len(retail) != 0x180000 or len(native) != len(retail):
            raise ValueError(f"Unexpected output sizes {len(retail)} {len(native)}")
        indices = list(range(0xfe000)) + list(range(0x100000, 0x180000))
        diff = [(hex(i), native[i], retail[i]) for i in indices if native[i] != retail[i]]
        if diff:
            raise ValueError(f"Pool table initialization differs at {diff[:20]}")
    print("PASS: retail title pool tables and VDP1 free head match")
    return 0


if __name__ == "__main__":
    sys.exit(main())
