#!/usr/bin/env python3
"""Inspect work-RAM effects of the retail normal-background calls."""
import argparse
import hashlib
from pathlib import Path
import shutil
import subprocess
import tempfile

from verify_nexus_title_vdp2_init_sh2 import ASSEMBLY, LINKER, DM_HASH, RAM_HASH, digest


def harness(target, layer, seed, captured=False):
    setup = f"""    mov.l shadow_addr,r1
    mov #127,r2
    add #1,r2
    mov.w seed_value,r0
seed_loop:
    mov.b r0,@r1
    add #1,r1
    dt r2
    bf seed_loop
    mov.l priority_addr,r1
    mov #85,r0
    mov.b r0,@r1
    mov.l dirty_addr,r1
    mov #1,r0
    mov.b r0,@r1
    mov.l config_addr,r1
    mov #{0 if target == 0x06038794 else 1},r0
    mov.b r0,@r1
    mov #4,r3
    mov #1,r4
    mov.l ram_base,r5
    mov.l ram_size,r6
    trapa #0x13
    mov.l target,r1
    jsr @r1
    mov #{layer},r4
"""
    constants = f"""
    .align 2
seed_value: .word {seed}
    .align 2
shadow_addr: .long 0x06095286
priority_addr: .long {0x0609617d - layer:#x}
dirty_addr: .long 0x060961a4
config_addr: .long {0x06080af8 + layer * 0x4c:#x}
target: .long {target:#x}
"""
    if captured:
        profile_setup = """    mov.l profile_src,r1
    mov.l profile_dst0,r2
    mov #19,r3
profile_loop0:
    mov.l @r1+,r0
    mov.l r0,@r2
    add #4,r2
    dt r3
    bf profile_loop0
    mov.l profile_dst1,r2
    mov #19,r3
profile_loop1:
    mov.l @r1+,r0
    mov.l r0,@r2
    add #4,r2
    dt r3
    bf profile_loop1
    bra profile_done
    nop
    .align 2
profile_src: .long profile_data
profile_dst0: .long 0x06080af8
profile_dst1: .long 0x06080b44
profile_done:
"""
        setup = setup.replace("    mov #4,r3", profile_setup + "    mov #4,r3", 1)
        constants += """
    .align 2
profile_data: .incbin "profile.bin"
"""
    asm = ASSEMBLY.replace("    mov #4,r3", setup + "    mov #4,r3", 1)
    return asm.replace("@ZOOM_QUOTIENT@", "0x10000").replace(
        '.section .ram,"awx"', constants + '.section .ram,"awx"')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("--scratch", type=Path, required=True)
    parser.add_argument("--qemu", default="qemu-sh4eb")
    parser.add_argument("--work-ram", type=Path, help="Authenticated retail title work RAM")
    args = parser.parse_args()
    dm = args.dm.resolve(strict=True)
    if digest(dm.read_bytes()) != DM_HASH:
        raise ValueError("Retail source identity differs")
    profile = None
    if args.work_ram:
        ram = args.work_ram.read_bytes()
        if hashlib.sha256(ram).hexdigest() != RAM_HASH:
            raise ValueError("Retail work RAM identity differs")
        profile = ram[0x80af8:0x80b44] + ram[0x80b44:0x80b90]
    commands = [shutil.which(x) for x in
                (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld")]
    if not all(commands):
        raise FileNotFoundError("QEMU and SH-4 binutils are required")
    commands = [str(Path(x).resolve()) for x in commands]
    for target in (0x06038794, 0x060387f4):
        for layer, seed in ((0, 0), (0, 255), (0, 90), (1, 0), (1, 255), (1, 90)):
            with tempfile.TemporaryDirectory(prefix="nexus-normal-", dir=args.scratch) as tmp:
                work = Path(tmp)
                (work / "dm.bin").symlink_to(dm)
                if profile is not None:
                    (work / "profile.bin").write_bytes(profile)
                (work / "harness.s").write_text(harness(target, layer, seed, profile is not None))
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
            config = 0x80af8 + layer * 0x4c
            enabled = target == 0x06038794
            expected = bytearray(before)
            expected[config] = int(enabled)
            if enabled:
                expected[0x95299] |= 1 << layer
            else:
                expected[0x95299] &= ~(1 << layer)
            character = 0x952a1 - layer
            mask, value = ((0x80, 0x13), (0xc0, 0 if profile is not None else 0x10))[layer]
            expected[character] = (expected[character] & mask) | value
            expected[0x952a8 + layer*2:0x952aa + layer*2] = bytes(2)
            mask = (0xfc, 0xf3)[layer]
            expected[0x952b3] &= mask
            mask = (0xf0, 0x0f)[layer]
            expected[0x952b5] &= mask
            start = 0x952b8 + layer*4
            expected[start:start+4] = bytes([(0, 0x17)[layer]]) * 4
            priority = int.from_bytes(before[0x4b94c+4*layer:0x4b950+4*layer], "big")
            if priority > 7:
                raise ValueError("Unexpected source priority")
            index = 0x9617d - layer
            expected[index] = priority if enabled else 0
            expected[0x961a4] |= 0x20
            if after[:0xfe000] != expected[:0xfe000]:
                diff = [hex(i) for i in range(0xfe000) if expected[i] != after[i]]
                raise ValueError(f"Unexpected stores for {target:x}/{layer}/{seed}: {diff[:20]} actual={after[0x9617c:0x9617e].hex()}/{after[0x961a4]:02x} expected={expected[0x9617c:0x9617e].hex()}/{expected[0x961a4]:02x}")
            print(f"PASS: {target:08x} layer={layer} seed={seed:02x}")



if __name__ == "__main__":
    main()
