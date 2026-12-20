#!/usr/bin/env python3
"""Check the title state-twelve timer and input branch against retail SH code."""
import argparse
from pathlib import Path
import shutil
import subprocess
import tempfile

from verify_nexus_title_vdp2_init_sh2 import ASSEMBLY, LINKER, DM_HASH, digest

TARGETS = ((0x0601ec24, 1), (0x0601ebce, 2), (0x06024b44, 3),
           (0x06024226, 4), (0x060409ba, 0))


def harness(timer, ticks, buttons, pending, probe):
    patches, literals, stubs = [], [], []
    for address, ident in TARGETS:
        patches.append(f"    mov.l addr_{ident},r1")
        if address & 3:
            for op in ("jump_pc", "jump_reg", "jump_nop"):
                patches.extend((f"    mov.w {op},r0", "    mov.w r0,@r1", "    add #2,r1"))
        else:
            patches.extend(("    mov.l jump_long,r0", "    mov.l r0,@r1", "    add #4,r1",
                            "    mov.l nop_long,r0", "    mov.l r0,@r1", "    add #4,r1"))
        patches.extend((f"    mov.l ptr_{ident},r0", "    mov.l r0,@r1"))
        literals.extend((f"addr_{ident}: .long {address:#x}",
                         f"ptr_{ident}: .long " + (f"stub_{ident}" if ident else "finish")))
        if ident:
            stubs.append(f"stub_{ident}:\n    mov #{ident},r0\n    bra record\n    nop")
    setup = "\n".join(patches) + """
    mov.l trace_base,r1
    mov.l trace_start,r0
    mov.l r0,@r1
    mov.l state_addr,r14
    mov #12,r0
    mov.l r0,@r14
    mov.l timer_addr,r10
    mov.l timer_value,r0
    mov.l r0,@r10
    mov.l pending_addr,r1
    mov.l pending_value,r0
    mov.l r0,@r1
    mov.l input_addr,r1
    mov.w input_value,r0
    mov.w r0,@r1
    mov.l timeout_addr,r7
    mov #0,r0
    mov.l r0,@r7
    mov #0,r9
    mov.l tick_value,r0
    mov.l r0,@-r15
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
{chr(10).join(stubs)}
record:
    mov.l trace_base,r1
    mov.l @r1,r2
    mov.l r0,@r2
    add #4,r2
    mov.l r4,@r2
    add #4,r2
    mov.l r2,@r1
    cmp/eq #4,r0
    bt finish
    cmp/eq #1,r0
    bf no_probe
    mov #{probe},r0
    rts
    nop
no_probe:
    mov #0,r0
    rts
    nop
    .align 2
{chr(10).join(literals)}
jump_long: .long 0xd001402b
nop_long: .long 0x00090009
jump_pc: .word 0xd001
jump_reg: .word 0x402b
jump_nop: .word 0x0009
    .align 2
trace_base: .long 0x060f0000
trace_start: .long 0x060f0010
state_addr: .long 0x06082d18
timer_addr: .long 0x06082d24
timer_value: .long {timer:#x}
tick_value: .long {ticks:#x}
pending_addr: .long 0x06082d54
pending_value: .long {pending:#x}
input_addr: .long 0x0604b990
timeout_addr: .long 0x06064634
entry: .long 0x060403ee
input_value: .word {buttons:#x}
    .align 2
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
    for case in ((0,1,0,0,0), (1799,1,0x800,0,0), (0,1,0x800,0,1),
                 (0,1,0x800,1,1), (1800,1,0x800,0,1), (0xffffffff,1,0,0,0)):
        with tempfile.TemporaryDirectory(prefix="nexus-state12-", dir=args.scratch) as tmp:
            work = Path(tmp)
            (work / "dm.bin").symlink_to(dm)
            (work / "harness.s").write_text(harness(*case))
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
        timer, ticks, buttons, pending, probe = case
        total = (timer + ticks) & 0xffffffff
        signed = total if total < 0x80000000 else total - 0x100000000
        expected = bytearray(before)
        def put(offset, value):
            expected[offset:offset+4] = value.to_bytes(4, "big")
        put(0x82d24, total)
        calls = []
        if signed > 1800:
            put(0x64634, 8)
        elif buttons & 0x800:
            put(0x82d18, 4)
            if not pending:
                put(0x82d54, 0)
                calls.append(1)
                if probe:
                    calls.append(2)
            calls.extend((3,4))
        end = int.from_bytes(after[0xf0000:0xf0004], "big") - 0x06000000
        if not 0xf0010 <= end <= 0xf1000 or (end - 0xf0010) % 8:
            raise ValueError("Invalid trace")
        trace = [int.from_bytes(after[i:i+4], "big") for i in range(0xf0010,end,8)]
        if trace != calls:
            raise ValueError(f"Unexpected calls {trace} for {case}")
        expected[0xf0000:0xf1000] = after[0xf0000:0xf1000]
        if expected[:0xfe000] != after[:0xfe000]:
            diff = [hex(i) for i in range(0xfe000) if expected[i] != after[i]]
            raise ValueError(f"Unexpected stores {[(i, expected[int(i, 16)], after[int(i, 16)]) for i in diff[:20]]} for {case}")
        print(f"PASS: {case}")


if __name__ == "__main__":
    main()
