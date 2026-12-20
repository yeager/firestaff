#!/usr/bin/env python3
"""Verify title sound transfer arguments using the retail SH instructions."""
import argparse
from pathlib import Path
import shutil
import subprocess
import tempfile

from verify_nexus_title_vdp2_init_sh2 import ASSEMBLY, LINKER, DM_HASH, RAM_HASH, digest


def harness(command):
    setup = f"""    mov.l patch_allocator,r1
    mov.l return_pair,r0
    mov.l r0,@r1
    mov.l patch_mailbox,r1
    mov.l r0,@r1
    mov.l patch_finish,r1
    mov.l r0,@r1
    mov.l patch_transfer,r1
    mov.l trace_stub_ptr,r0
    mov.l r0,@r1
    mov.l bank_src,r1
    mov.l bank_dst,r2
    mov.l bank_count,r3
bank_copy:
    mov.l @r1+,r0
    mov.l r0,@r2
    add #4,r2
    dt r3
    bf bank_copy
    mov.l table_ptr,r1
    mov.l bank_dst,r0
    mov.l r0,@r1
    mov #{command},r4
    mov.l sound_ptr,r1
    jsr @r1
    nop
"""
    constants = """
    .align 2
patch_allocator: .long 0x06023db4
patch_mailbox: .long 0x0608b76c
patch_finish: .long 0x0608b8ce
patch_transfer: .long 0x0603f750
trace_stub_ptr: .long trace_stub
bank_src: .long bank_data
bank_dst: .long 0x060b8020
bank_count: .long 0x8c2c / 4
table_ptr: .long 0x06082d08
sound_ptr: .long 0x0603f5ee
trace_stub:
    mov.l trace_ptr,r1
    mov.l r4,@r1
    mov.l r5,@(4,r1)
    mov.l r6,@(8,r1)
    rts
    nop
    .align 2
trace_ptr: .long 0x060f0000
bank_data:
    .incbin "bank.bin"
"""
    return ASSEMBLY.replace("    mov #4,r3", setup + "    mov #4,r3", 1).replace(
        "@ZOOM_QUOTIENT@", "0x10000").replace(
        '.section .ram,"awx"', constants + '\n.section .ram,"awx"')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("ram", type=Path)
    parser.add_argument("--scratch", type=Path, required=True)
    parser.add_argument("--qemu", default="qemu-sh4eb")
    args = parser.parse_args()
    dm, ram = args.dm.resolve(strict=True), args.ram.read_bytes()
    if digest(dm.read_bytes()) != DM_HASH or digest(ram) != RAM_HASH:
        raise ValueError("Retail source or captured RAM identity differs")
    commands = [shutil.which(x) for x in
                (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld")]
    if not all(commands):
        raise FileNotFoundError("QEMU and SH-4 binutils are required")
    commands = [str(Path(x).resolve()) for x in commands]
    table = int.from_bytes(ram[0x82d08:0x82d0c], "big") - 0x06000000
    for command in range(5):
        source = int.from_bytes(ram[table + command*4:table + command*4 + 4], "big")
        offset = source - 0x06000000
        if ram[offset:offset+4] != bytes.fromhex("0040001c"):
            raise ValueError("Unexpected title sound dimensions")
        with tempfile.TemporaryDirectory(prefix="nexus-title-sound-", dir=args.scratch) as tmp:
            work = Path(tmp)
            (work / "dm.bin").symlink_to(dm)
            (work / "bank.bin").write_bytes(ram[0xb8020:0xc0c4c])
            (work / "harness.s").write_text(harness(command))
            (work / "link.ld").write_text(LINKER)
            subprocess.run([commands[1], "-big", "-o", "harness.o", "harness.s"],
                           cwd=work, check=True, timeout=30)
            subprocess.run([commands[2], "-EB", "-T", "link.ld", "-o", "harness",
                            "harness.o"], cwd=work, check=True, timeout=30,
                           stderr=subprocess.DEVNULL)
            run = subprocess.run([commands[0], "./harness"], cwd=work,
                                 capture_output=True, check=True, timeout=15)
        if len(run.stdout) != 0x100000:
            raise ValueError("Expected one work RAM image")
        trace = run.stdout[0xf0000:0xf000c]
        actual = tuple(int.from_bytes(trace[i:i+4], "big") for i in (0, 4, 8))
        if actual != (0x25e5c000, source + 4, 0x1c00):
            raise ValueError(f"Unexpected transfer arguments {actual}")
        print(f"PASS: command {command} source {source + 4:08x} size 7168")


if __name__ == "__main__":
    main()
