#!/usr/bin/env python3
"""Verify the bounded title zoom transition in original SH instructions.

The harness supplies the camera word and zero R13 at 060408D6.
The harness stops before the next state's processing at 060408FA.
"""
import argparse
from pathlib import Path
import shutil
import subprocess
import tempfile

from verify_nexus_title_vdp2_init_sh2 import ASSEMBLY, LINKER, DM_HASH, digest


def harness(sample, gate):
    setup = """    mov.l end_addr,r1
    mov.w jump_pc,r0
    mov.w r0,@r1
    add #2,r1
    mov.w jump_reg,r0
    mov.w r0,@r1
    add #2,r1
    mov.w jump_nop,r0
    mov.w r0,@r1
    add #2,r1
    mov.l finish_target,r0
    mov.l r0,@r1
    mov.l camera_pointer,r1
    mov.l camera_object,r0
    mov.l r0,@r1
    mov.l camera_object,r1
    mov.w camera_word,r0
    mov.w r0,@(2,r1)
    mov.l gate_addr,r1
    mov.w gate_value,r0
    extu.w r0,r0
    mov.l r0,@r1
    mov.l state_addr,r14
    mov.l word_addr,r10
    mov.w word_seed,r0
    mov.w r0,@r10
    mov.l first_addr,r12
    mov.l seed_first,r0
    mov.l r0,@r12
    mov.l second_addr,r1
    mov.l seed_second,r0
    mov.l r0,@r1
    mov #0,r13
    mov #4,r3
    mov #1,r4
    mov.l ram_base,r5
    mov.l ram_size,r6
    trapa #0x13
    mov.l entry,r1
    jmp @r1
    nop
finish:
"""
    constants = f"""
    .align 2
end_addr: .long 0x060408fa
finish_target: .long finish
camera_pointer: .long 0x06064564
camera_object: .long 0x060f0000
gate_addr: .long 0x06082d18
state_addr: .long 0x06082d18
word_addr: .long 0x06082d2e
first_addr: .long 0x06082d28
second_addr: .long 0x06082d64
seed_first: .long 0x55667788
seed_second: .long 0x11223344
entry: .long 0x060408d6
camera_word: .word {sample}
gate_value: .word {gate}
word_seed: .word 0x1234
jump_pc: .word 0xd001
jump_reg: .word 0x402b
jump_nop: .word 0x0009
"""
    marker = "    mov #4,r3"
    asm = ASSEMBLY.replace(marker, setup + marker, 1)
    return asm.replace("@ZOOM_QUOTIENT@", "0x10000").replace(
        '.section .ram,"awx"', constants + '.section .ram,"awx"')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("--scratch", type=Path, required=True)
    parser.add_argument("--qemu", default="qemu-sh4eb")
    args = parser.parse_args()
    dm = args.dm.resolve(strict=True)
    source = dm.read_bytes()
    if digest(source) != DM_HASH:
        raise ValueError("Retail source identity differs")
    # Both gates dereference the same camera pointer and read its second word.
    for offset, instructions in ((0x30856, "d33d62328521e22430278939"),
                                 (0x308da, "d21c63228531e32030378909"),
                                 (0x3094c, "06064564")):
        expected = bytes.fromhex(instructions)
        if source[offset:offset + len(expected)] != expected:
            raise ValueError(f"Camera gate instructions differ at {offset:x}")
    commands = [shutil.which(x) for x in
                (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld")]
    if not all(commands):
        raise FileNotFoundError("QEMU and SH-4 binutils are required")
    commands = [str(Path(x).resolve()) for x in commands]
    for sample, gate in ((32, 1), (33, 1), (36, 0), (37, 1), (-1, 1), (32, 2), (32, 0)):
        with tempfile.TemporaryDirectory(prefix="nexus-transition-", dir=args.scratch) as tmp:
            work = Path(tmp)
            (work / "dm.bin").symlink_to(dm)
            (work / "harness.s").write_text(harness(sample, gate))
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
        transition = sample <= 32 and gate == 1
        if transition:
            expected[0x82d18:0x82d1c] = (2).to_bytes(4, "big")
            expected[0x82d2e:0x82d30] = b"\xff\xff"
            expected[0x82d28:0x82d2c] = bytes(4)
            expected[0x82d64:0x82d68] = bytes(4)
        if after[:0xfe000] != expected[:0xfe000]:
            diff = [(hex(i), hex(expected[i]), hex(after[i])) for i in range(0xfe000)
                    if expected[i] != after[i]]
            raise ValueError(f"Original transition differs for sample={sample}, gate={gate}: {diff[:20]}")
        print(f"PASS: sample={sample} gate={gate} transition={int(transition)}")


if __name__ == "__main__":
    main()
