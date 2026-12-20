#!/usr/bin/env python3
"""Verify the retail sprite-priority reset and clear routines under QEMU."""
import argparse
from pathlib import Path
import shutil
import subprocess
import tempfile

from verify_nexus_title_vdp2_init_sh2 import ASSEMBLY, LINKER, DM_HASH, digest


def harness(target):
    setup = """    mov.l priority_addr,r1
    mov.l seed_a,r0
    mov.l r0,@r1
    add #4,r1
    mov.l seed_b,r0
    mov.l r0,@r1
    mov.l dirty_addr,r1
    mov #1,r0
    mov.b r0,@r1
    mov #4,r3
    mov #1,r4
    mov.l ram_base,r5
    mov.l ram_size,r6
    trapa #0x13
    mov.l target,r1
    jsr @r1
    nop
"""
    constants = f"""
    .align 2
priority_addr: .long 0x06096174
dirty_addr: .long 0x060961a4
seed_a: .long 0xabcdef12
seed_b: .long 0x3456789a
target: .long {target:#x}
"""
    asm = ASSEMBLY.replace("    mov #4,r3", setup + "    mov #4,r3", 1)
    return asm.replace("@ZOOM_QUOTIENT@", "0x10000").replace(
        '.section .ram,"awx"', constants + '.section .ram,"awx"')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("--scratch", type=Path, required=True)
    parser.add_argument("--qemu", default="qemu-sh4eb")
    args = parser.parse_args()
    dm = args.dm.resolve(strict=True)
    if digest(dm.read_bytes()) != DM_HASH:
        raise ValueError("Retail source identity differs")
    commands = [shutil.which(x) for x in
                (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld")]
    if not all(commands):
        raise FileNotFoundError("QEMU and SH-4 binutils are required")
    commands = [str(Path(x).resolve()) for x in commands]
    for target in (0x060388cc, 0x06038908):
        with tempfile.TemporaryDirectory(prefix="nexus-priorities-", dir=args.scratch) as tmp:
            work = Path(tmp)
            (work / "dm.bin").symlink_to(dm)
            (work / "harness.s").write_text(harness(target))
            (work / "link.ld").write_text(LINKER)
            subprocess.run([commands[1], "-big", "-o", "harness.o", "harness.s"],
                           cwd=work, check=True, timeout=30)
            subprocess.run([commands[2], "-EB", "-T", "link.ld", "-o", "harness",
                            "harness.o"], cwd=work, check=True, timeout=30)
            run = subprocess.run([commands[0], "./harness"], cwd=work,
                                 capture_output=True, check=True, timeout=15)
        if len(run.stdout) != 0x200000:
            raise ValueError("Expected before and after work RAM images")
        before, after = run.stdout[:0x100000], run.stdout[0x100000:]
        expected = bytearray(before)
        for i in range(8):
            index = 0x96174 + i
            priority = (1, 2, 3, 0, 5, 4, 7, 6)[i] if target == 0x060388cc else 0
            expected[index] = (expected[index] & 0xf0) | priority
        expected[0x961a4] |= 0x40
        if after[:0xfe000] != expected[:0xfe000]:
            diff = [hex(i) for i in range(0xfe000) if expected[i] != after[i]]
            raise ValueError(f"Unexpected stores for {target:x}: {diff[:20]} expected={expected[0x96174:0x9617c].hex()} actual={after[0x96174:0x9617c].hex()}")
        print(f"PASS: {target:08x} priorities={after[0x96174:0x9617c].hex()}")


if __name__ == "__main__":
    main()
