#!/usr/bin/env python3
"""Verify the bounded title zoom/scroll tick against retail SH instructions.

QEMU user mode lacks the Saturn division unit. The harness substitutes a
checked signed division for the three expected inputs of this bounded path.
It executes the original zoom, scroll and scale-decrement instructions.
"""
import argparse
from pathlib import Path
import shutil
import subprocess
import tempfile

from verify_nexus_title_vdp2_init_sh2 import ASSEMBLY, LINKER, DM_HASH, digest, profile


def harness(scale, ticks, sample):
    inverse = (1 << 32) // scale
    y_arg, x_arg = (scale - 65536) * 60, (scale - 65536) * 160
    y_result, x_result = (y_arg << 16) // scale, (x_arg << 16) // scale
    # Enter the original input gate at 06040848 with the scale global
    # bound to R11 and the caller's tick on the stack. The preceding
    # input-processing call is replaced by RTS. Stop at 060408d6.
    dirty = {1: 0, 7: 1, 2: 2, 3: 0xffff, 4: 0, 2000: 0xffff}[ticks]
    setup = """    mov.l div_addr,r1
    mov.l jump0,r0
    mov.l r0,@r1
    add #4,r1
    mov.l jump1,r0
    mov.l r0,@r1
    add #4,r1
    mov.l div_target,r0
    mov.l r0,@r1
    mov.l end_addr,r1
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
    mov.l input_call,r1
    mov.l return_pair,r0
    mov.l r0,@r1
    mov.l input_pointer,r1
    mov.l input_object,r0
    mov.l r0,@r1
    mov.l input_object,r1
    mov.w input_sample,r0
    mov.w r0,@(2,r1)
    mov.l flag_addr,r1
    mov #1,r0
    mov.w r0,@r1
    mov.l dirty_addr,r1
    mov.w dirty_value,r0
    mov.w r0,@r1
    mov.l control_addr,r1
    mov.w @r1,r0
    or #1,r0
    mov.w r0,@r1
    mov.l scale_addr,r11
    mov.l scale_value,r0
    mov.l r0,@r11
    mov.l tick_value,r0
    mov.l r0,@-r15
    mov #4,r3
    mov #1,r4
    mov.l ram_base,r5
    mov.l ram_size,r6
    trapa #0x13
    mov.l tick_entry,r1
    jmp @r1
    nop
finish:
"""
    marker = "    mov #4,r3"
    asm = ASSEMBLY.replace(marker, setup + marker, 1)
    constants = f"""
    .align 2
div_addr: .long 0x060873c4
jump0: .long 0xd001402b
jump1: .long 0x00090009
div_target: .long div_stub
end_addr: .long 0x060408d6
finish_target: .long finish
input_call: .long 0x06018faa
input_pointer: .long 0x06064564
input_object: .long 0x060f0000
input_sample: .word {sample}
    .align 2
flag_addr: .long 0x06082d30
dirty_addr: .long 0x06097404
dirty_value: .word {dirty}
    .align 2
control_addr: .long 0x06095310
scale_addr: .long 0x06082d38
scale_value: .long {scale:#x}
tick_value: .long {ticks:#x}
tick_entry: .long 0x06040848
div_scale: .long {scale:#x}
div_one: .long 0x10000
div_x_arg: .long {x_arg:#x}
div_y_arg: .long {y_arg:#x}
div_zoom: .long {inverse:#x}
div_x: .long {x_result:#x}
div_y: .long {y_result:#x}
jump_pc: .word 0xd001
jump_reg: .word 0x402b
jump_nop: .word 0x0009
    .align 2
div_stub:
    mov.l check_scale,r0
    cmp/eq r0,r5
    bf invalid
    mov.l check_one,r0
    cmp/eq r0,r4
    bt zoom_result
    mov.l check_x,r0
    cmp/eq r0,r4
    bt x_result
    mov.l check_y,r0
    cmp/eq r0,r4
    bt y_result
invalid:
    mov #0,r0
    rts
    nop
zoom_result:
    mov.l result_zoom,r0
    rts
    nop
x_result:
    mov.l result_x,r0
    rts
    nop
y_result:
    mov.l result_y,r0
    rts
    nop
    .align 2
check_scale: .long {scale:#x}
check_one: .long 0x10000
check_x: .long {x_arg:#x}
check_y: .long {y_arg:#x}
result_zoom: .long {inverse:#x}
result_x: .long {x_result:#x}
result_y: .long {y_result:#x}
"""
    return asm.replace('@ZOOM_QUOTIENT@', hex(inverse)).replace(
        '.section .ram,"awx"', constants + '.section .ram,"awx"')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("--scratch", type=Path, required=True)
    parser.add_argument("--qemu", default="qemu-sh4eb")
    args = parser.parse_args()
    dm = args.dm.resolve(strict=True)
    data = dm.read_bytes()
    if digest(data) != DM_HASH or data[0x30384:0x30388] != bytes.fromhex("00018200"):
        raise ValueError("Retail source identity differs")
    commands = [shutil.which(x) for x in
                (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld")]
    if not all(commands):
        raise FileNotFoundError("QEMU and SH-4 binutils are required")
    commands = [str(Path(x).resolve()) for x in commands]
    for scale, ticks, sample in ((0x18200, 1, 0), (0x14000, 7, 36),
                                 (0x10000, 2, 0), (0x18200, 2000, 0),
                                 (0x18200, 3, 37), (0x18200, 4, -1)):
        with tempfile.TemporaryDirectory(prefix="nexus-zoom-", dir=args.scratch) as tmp:
            work = Path(tmp)
            (work / "dm.bin").symlink_to(dm)
            (work / "harness.s").write_text(harness(scale, ticks, sample))
            (work / "link.ld").write_text(LINKER)
            subprocess.run([commands[1], "-big", "-o", "harness.o", "harness.s"],
                           cwd=work, check=True, timeout=30)
            subprocess.run([commands[2], "-EB", "-T", "link.ld", "-o", "harness",
                            "harness.o"], cwd=work, check=True, timeout=30)
            run = subprocess.run([commands[0], "./harness"], cwd=work,
                                 capture_output=True, check=True, timeout=15)
        if len(run.stdout) != 0x200000:
            raise ValueError("Expected before and after work RAM images")
        before, ram = run.stdout[:0x100000], run.stdout[0x100000:]
        if sample > 36:
            if before[:0xFE000] != ram[:0xFE000]:
                raise ValueError("Input gate unexpectedly executed the zoom tick")
            print(f"PASS: sample={sample} skips zoom")
            continue
        changed = [i for i in range(0xFE000) if before[i] != ram[i]]
        allowed = ((0x82d38, 0x82d3c), (0x952e8, 0x952f8), (0x95310, 0x95312), (0x97400, 0x97406))
        if any(not any(lo <= i < hi for lo, hi in allowed) for i in changed):
            unexpected = [hex(i) for i in changed
                          if not any(lo <= i < hi for lo, hi in allowed)]
            raise ValueError(f"Unexpected original writes: {unexpected[:20]}")
        dirty = {1: 0, 7: 1, 2: 2, 3: 0xffff, 4: 0, 2000: 0xffff}[ticks]
        if int.from_bytes(ram[0x97400:0x97404], "big") != 4 or int.from_bytes(
                ram[0x97404:0x97406], "big") != (1 if dirty <= 1 else dirty):
            raise ValueError(f"Unexpected display shadow control: {ram[0x97400:0x97406].hex()}")
        regs = profile(ram)
        inverse = (1 << 32) // scale
        x = (((scale - 65536) * 160) << 16) // scale
        y = (((scale - 65536) * 60) << 16) // scale
        expected = max(65536, scale - ticks * 48)
        if (int.from_bytes(ram[0x82d38:0x82d3c], "big") != expected or
            int.from_bytes(regs[0x78:0x7c], "big") != inverse or
            int.from_bytes(regs[0x7c:0x80], "big") != inverse or
            int.from_bytes(regs[0x70:0x74], "big") != x or
            int.from_bytes(regs[0x74:0x78], "big") != y or
            regs[0x99] & 1):
            raise ValueError(f"Original title zoom tick differs for {scale:x}: {ticks}")
        print(f"PASS: scale={scale:05x} ticks={ticks} next={expected:05x} "
              f"zoom={inverse:04x} scroll={x:08x},{y:08x}")


if __name__ == "__main__":
    main()
