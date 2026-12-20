#!/usr/bin/env python3
"""Check bounded retail title fade initialization using original SH instructions."""
import argparse
from pathlib import Path
import shutil
import subprocess
import tempfile

from verify_nexus_title_vdp2_init_sh2 import ASSEMBLY, LINKER, DM_HASH, digest


def harness(mode, duration, seed):
    setup = f"""    mov.l seed_addr,r1
    mov.l seed_value,r0
    mov.l r0,@r1
    add #4,r1
    mov.l r0,@r1
    mov.l shadow_addr,r1
    mov.l seed_value,r0
    mov.l r0,@r1
    add #4,r1
    mov.l r0,@r1
    mov.l dirty_addr,r1
    mov.b r0,@r1
    mov #4,r3
    mov #1,r4
    mov.l ram_base,r5
    mov.l ram_size,r6
    trapa #0x13
    mov.l fade_addr,r1
    mov #{mode},r4
    mov #{duration},r5
    jsr @r1
    nop
"""
    constants = f"""
    .align 2
seed_addr: .long 0x06080af0
shadow_addr: .long 0x06096192
dirty_addr: .long 0x060961a4
seed_value: .long {seed:#x}
fade_addr: .long 0x06038d60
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
    for mode, duration in ((0, 0), (1, 2), (1, 4), (2, 8), (3, 32), (3, 4), (4, 8)):
        for seed in (0, 0xabcdef12):
            with tempfile.TemporaryDirectory(prefix="nexus-fade-", dir=args.scratch) as tmp:
                work = Path(tmp)
                (work / "dm.bin").symlink_to(dm)
                (work / "harness.s").write_text(harness(mode, duration, seed))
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
            descriptor = {0: bytes(8), 1: bytes.fromhex("ff02000000020001" if duration == 2 else "ff04000000040001"),
                          2: bytes.fromhex("fff9ff01fff80002"),
                          3: bytes.fromhex("00e00000ffe00003" if duration == 32 else "00fc0000fffc0003"),
                          4: bytes.fromhex("000700ff00080004")}[mode]
            expected[0x80af0:0x80af8] = descriptor
            expected[0x96193] |= 0x47
            expected[0x96195] &= 0xf8
            expected[0x96196:0x9619c] = (bytes.fromhex("ff01ff01ff01") if mode == 1 else
                                        bytes.fromhex("00ff00ff00ff") if mode == 3 else bytes(6))
            expected[0x961a4] |= 4
            if after[:0xfe000] != expected[:0xfe000]:
                diff = [hex(i) for i in range(0xfe000) if expected[i] != after[i]]
                raise ValueError(f"Unexpected stores for mode {mode} duration {duration}: {diff[:20]}, descriptor={after[0x80af0:0x80af8].hex()}")
            print(f"PASS: mode {mode} duration {duration} seed {seed:08x}")


if __name__ == "__main__":
    main()
