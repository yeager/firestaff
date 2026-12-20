#!/usr/bin/env python3
"""Verify the bounded title fade advance with the retail SH instructions."""
import argparse
from pathlib import Path
import shutil
import subprocess
import tempfile

from verify_nexus_title_vdp2_init_sh2 import ASSEMBLY, LINKER, DM_HASH, digest


def fade_goal(mode):
    return 0 if mode in (1, 3) else 0xff01 if mode == 2 else 255


def harness(mode, current, seed, step):
    goal = fade_goal(mode)
    setup = """    mov.l patch_addr,r1
    mov.l return_pair,r0
    mov.l r0,@r1
    mov.l zero_addr,r1
    mov #0,r0
    mov.l r0,@r1
    mov.l zero2_addr,r1
    mov.l r0,@r1
    mov.l shadow_addr,r1
    mov.l seed_value,r0
    mov.l r0,@r1
    add #4,r1
    mov.l r0,@r1
    mov.l desc_addr,r1
    mov.l desc_a,r0
    mov.l r0,@r1
    mov.l desc_b,r0
    mov.l r0,@(4,r1)
    mov #4,r3
    mov #1,r4
    mov.l ram_base,r5
    mov.l ram_size,r6
    trapa #0x13
    mov.l tick_addr,r1
    jsr @r1
    nop
"""
    constants = f"""
    .align 2
patch_addr: .long 0x0603ebf0
zero_addr: .long 0x06080c6c
zero2_addr: .long 0x06080c5c
shadow_addr: .long 0x06096192
seed_value: .long {seed:#x}
desc_addr: .long 0x06080af0
desc_a: .long {((current << 16) | goal):#x}
desc_b: .long {(((step & 0xffff) << 16) | mode):#x}
tick_addr: .long 0x06038e30
"""
    return ASSEMBLY.replace("    mov #4,r3", setup + "    mov #4,r3", 1).replace(
        "@ZOOM_QUOTIENT@", "0x10000").replace(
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
    for mode, current, step in ((1, 0xff02, 2), (1, 0xfffe, 2),
                                (1, 0xff04, 4), (1, 0xfffc, 4),
                                (2, 0xfff9, -8), (2, 0xff09, -8),
                                (3, 224, -32), (3, 32, -32), (3, 252, -4),
                                (3, 4, -4), (4, 7, 8), (4, 247, 8)):
        for seed in (0, 0xabcdef12):
            with tempfile.TemporaryDirectory(prefix="nexus-fade-tick-", dir=args.scratch) as tmp:
                work = Path(tmp)
                (work / "dm.bin").symlink_to(dm)
                (work / "harness.s").write_text(harness(mode, current, seed, step))
                (work / "link.ld").write_text(LINKER)
                subprocess.run([commands[1], "-big", "-o", "harness.o", "harness.s"],
                               cwd=work, check=True, timeout=30, stderr=subprocess.DEVNULL)
                subprocess.run([commands[2], "-EB", "-T", "link.ld", "-o", "harness",
                                "harness.o"], cwd=work, check=True, timeout=30,
                               stderr=subprocess.DEVNULL)
                run = subprocess.run([commands[0], "./harness"], cwd=work,
                                     capture_output=True, check=True, timeout=15)
            if len(run.stdout) != 0x200000:
                raise ValueError("Expected before and after work RAM images")
            before, after = run.stdout[:0x100000], run.stdout[0x100000:]
            expected = bytearray(before)
            goal = fade_goal(mode)
            value = (current + step) & 0xffff
            expected[0x80af0:0x80af2] = value.to_bytes(2, "big")
            if value == goal:
                expected[0x80af6:0x80af8] = bytes(2)
            expected[0x96193] |= 0x47
            expected[0x96195] &= 0xf8
            expected[0x96196:0x9619c] = value.to_bytes(2, "big") * 3
            expected[0x961a4] |= 4
            if after[:0xfe000] != expected[:0xfe000]:
                diff = [hex(i) for i in range(0xfe000) if expected[i] != after[i]]
                raise ValueError(f"Unexpected stores for mode {mode}: {diff[:20]}")
            print(f"PASS: mode {mode} current {current} seed {seed:08x}")


if __name__ == "__main__":
    main()
