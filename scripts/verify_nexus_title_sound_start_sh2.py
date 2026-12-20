#!/usr/bin/env python3
"""Verify the title sound command descriptor and queue against retail SH code."""
import argparse
from pathlib import Path
import shutil
import subprocess
import tempfile

from verify_nexus_title_vdp2_init_sh2 import ASSEMBLY, LINKER, DM_HASH, digest


def harness(slot):
    setup = f"""    mov.l patch_log,r1
    mov.l jump_long,r0
    mov.l r0,@r1
    add #4,r1
    mov.l nop_long,r0
    mov.l r0,@r1
    add #4,r1
    mov.l log_ptr,r0
    mov.l r0,@r1
    mov.l queue_addr,r1
    mov.l occupied,r0
    mov #64,r2
seed_queue:
    mov.l r0,@r1
    mov.l r0,@(4,r1)
    add #8,r1
    dt r2
    bf seed_queue
"""
    if slot >= 0:
        setup += f"""    mov.l free_addr,r1
    mov #0,r0
    mov.w r0,@r1
    mov #-1,r0
    mov.w r0,@r1
"""
    setup += """    mov #4,r3
    mov #1,r4
    mov.l ram_base,r5
    mov.l ram_size,r6
    trapa #0x13
    mov #32,r4
    mov #31,r5
    mov.l sound_entry,r1
    jsr @r1
    nop
"""
    constants = f"""
    .align 2
queue_addr: .long 0x060792ec
free_addr: .long {0x060792ec + max(slot, 0) * 8:#x}
occupied: .long 0x11112222
sound_entry: .long 0x0603f690
patch_log: .long 0x06024084
jump_long: .long 0xd001402b
nop_long: .long 0x00090009
log_ptr: .long log_stub
log_addr: .long 0x060f0000
log_stub:
    mov.l log_addr_local,r1
    mov.l r4,@r1
    mov.l r5,@(4,r1)
    mov #1,r0
    mov.l r0,@(8,r1)
    rts
    nop
    .align 2
log_addr_local: .long 0x060f0000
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
    for slot in (0, 7, 63, -1):
        with tempfile.TemporaryDirectory(prefix="nexus-title-sound-start-", dir=args.scratch) as tmp:
            work = Path(tmp)
            (work / "dm.bin").symlink_to(dm)
            (work / "harness.s").write_text(harness(slot))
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
        expected[0x82d3c:0x82d54] = bytes.fromhex(
            "000000200000001fffffffffffffffff0000000000000000")
        if slot >= 0:
            at = 0x792ec + slot * 8
            expected[at:at+8] = bytes.fromhex("00000333201fffff")
        else:
            expected[0xf0000:0xf000c] = bytes.fromhex("06046a64000002b300000001")
        if expected[:0xfe000] != after[:0xfe000]:
            diff = [hex(i) for i in range(0xfe000) if expected[i] != after[i]]
            raise ValueError(f"Unexpected stores {diff[:20]} for slot {slot}")
        print(f"PASS: queue slot {slot}")


if __name__ == "__main__":
    main()
