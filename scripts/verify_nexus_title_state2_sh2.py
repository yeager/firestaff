#!/usr/bin/env python3
"""Trace bounded title state-two processing with original SH instructions.

External display and sound routines are replaced by call-recording stubs.
The trace establishes calls and arguments, not their hardware effects.
"""
import argparse
import ctypes
from pathlib import Path
import shutil
import subprocess
import tempfile

from verify_nexus_title_vdp2_init_sh2 import ASSEMBLY, LINKER, DM_HASH, digest


class Event(ctypes.Structure):
    _fields_ = [(name, ctypes.c_uint32) for name in ("call", "r4", "r5")]


class Plan(ctypes.Structure):
    _fields_ = [("events", Event * 5), ("count", ctypes.c_size_t),
                ("processed", ctypes.c_int)]


def build_native(work, compiler):
    root = Path(__file__).resolve().parents[1]
    (work / "native.c").write_text(
        '#include "nexus_v1_title_scene_initial.h"\n'
        '__attribute__((visibility("default"))) int run(const uint8_t *d, size_t n, '
        'uint8_t *r, size_t s, uint32_t t, uint32_t m, Nexus_V1_TitleState2Plan *p) { '
        'return nexus_v1_title_state2_step(d,n,r,s,1,t,m,p); }\n')
    subprocess.run([compiler, "-shared", "-fPIC", "-fvisibility=hidden",
                    "-ffunction-sections", "-Wl,--gc-sections", "-I", str(root / "include"),
                    "native.c", str(root / "src/nexus/nexus_v1_title_scene_initial.c"),
                    "-o", "native.so"], cwd=work, check=True)
    library = ctypes.CDLL(str(work / "native.so"))
    native = library.run
    native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                       ctypes.c_uint32, ctypes.c_uint32, ctypes.POINTER(Plan)]
    native.restype = ctypes.c_int
    return native

TARGETS = ((0x06038d60, 1), (0x060388cc, 2), (0x06038794, 3),
           (0x060387f4, 4), (0x06038908, 5), (0x0603f5ee, 6))


def harness(state, timer, ticks, counter, mask, word):
    patches, literals = [], []
    for address, ident in TARGETS + ((0x060409ba, 0),):
        name = f"target_{ident}"
        literals.append(f"{name}: .long {address:#x}")
        patches.append(f"    mov.l {name},r1")
        if address & 3:
            for op in ("jump_pc", "jump_reg", "jump_nop"):
                patches.extend((f"    mov.w {op},r0", "    mov.w r0,@r1", "    add #2,r1"))
        else:
            patches.extend(("    mov.l jump_long,r0", "    mov.l r0,@r1", "    add #4,r1",
                            "    mov.l nop_long,r0", "    mov.l r0,@r1", "    add #4,r1"))
        patches.extend((f"    mov.l stubptr_{ident},r0", "    mov.l r0,@r1"))
        literals.append(f"stubptr_{ident}: .long " + (f"stub_{ident}" if ident else "finish"))
    setup = "\n".join(patches) + f"""
    mov.l trace_base,r1
    mov.l trace_start,r0
    mov.l r0,@r1
    mov.l state_addr,r14
    mov.l state_value,r0
    mov.l r0,@r14
    mov.l timer_addr,r11
    mov.l timer_value,r0
    mov.l r0,@r11
    mov.l counter_addr,r12
    mov.l counter_value,r0
    mov.l r0,@r12
    mov.l word_addr,r10
    mov.w word_value,r0
    mov.w r0,@r10
    mov.w mask_value,r0
    extu.w r0,r9
    mov.l tick_value,r0
    mov.l r0,@-r15
    mov.l stubptr_3,r8
    mov.l target_3,r8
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
    stubs = ""
    for _, ident in TARGETS:
        stubs += f"stub_{ident}:\n"
        if ident == 6:
            stubs += """    mov.l trace_base,r1
    mov.l timer_addr,r2
    mov.l @r2,r0
    mov.l r0,@(4,r1)
    mov.l counter_addr,r2
    mov.l @r2,r0
    mov.l r0,@(8,r1)
"""
        stubs += f"    mov #{ident},r0\n    bra record\n    nop\n"
    stubs += """record:
    mov.l trace_base,r1
    mov.l @r1,r2
    mov.l r0,@r2
    add #4,r2
    mov.l r4,@r2
    add #4,r2
    mov.l r5,@r2
    add #4,r2
    mov.l r2,@r1
    rts
    nop
"""
    constants = f"""
{stubs}    .align 2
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
timer_addr: .long 0x06082d64
counter_addr: .long 0x06082d28
word_addr: .long 0x06082d2e
state_value: .long {state}
timer_value: .long {timer}
counter_value: .long {counter}
tick_value: .long {ticks}
entry: .long 0x060408fa
word_value: .word {word}
mask_value: .word {mask}
    .align 2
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
                (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld", "cc")]
    if not all(commands):
        raise FileNotFoundError("QEMU and SH-4 binutils are required")
    commands = [str(Path(x).resolve()) for x in commands]
    for case in ((1, 9, 2, 1, 1, 4), (2, 9, 2, 1, 1, 4),
                 (2, 0, 1, 1, 1, 4), (2, 0, 1, 1, 1, 2),
                 (2, 0, 1, 2, 1, 2), (2, 0, 1, 0, 0, 4),
                 (2, 0, 1, 0, 0, 0x7fff), (2, 0, 1, 0, 0, 0xffff),
                 (2, 0x80000000, 1, 0, 0, 0)):
        with tempfile.TemporaryDirectory(prefix="nexus-state2-", dir=args.scratch) as tmp:
            work = Path(tmp)
            (work / "dm.bin").symlink_to(dm)
            (work / "harness.s").write_text(harness(*case))
            (work / "link.ld").write_text(LINKER)
            subprocess.run([commands[1], "-big", "-o", "harness.o", "harness.s"],
                           cwd=work, check=True, timeout=30)
            subprocess.run([commands[2], "-EB", "-T", "link.ld", "-o", "harness",
                            "harness.o"], cwd=work, check=True, timeout=30)
            run = subprocess.run([commands[0], "./harness"], cwd=work,
                                 capture_output=True, check=False, timeout=15)
            native = build_native(work, commands[3])
            native_ram = ctypes.create_string_buffer(run.stdout[:0x100000], 0x100000)
            dm_bytes = ctypes.create_string_buffer(dm.read_bytes())
            plan = Plan()
            if not native(dm_bytes, dm.stat().st_size, native_ram, 0x100000, case[2], case[4],
                          ctypes.byref(plan)):
                raise ValueError(f"Native state-two step rejected {case}")
        if run.returncode:
            raise ValueError(f"QEMU exit {run.returncode}, stdout={len(run.stdout)}, stderr={run.stderr[:300]!r}")
        if len(run.stdout) != 0x200000:
            raise ValueError("Expected before and after work RAM images")
        before, after = run.stdout[:0x100000], run.stdout[0x100000:]
        state, timer, ticks, counter, mask, word = case
        expected = bytearray(before)
        trace = []
        def put(offset, value, size=4):
            expected[offset:offset+size] = value.to_bytes(size, "big")
        if state == 2:
            remaining = timer - ticks
            put(0x82d64, remaining & 0xffffffff)
            if remaining <= 0:
                if mask & counter:
                    put(0x82d64, 30)
                    if word == 4:
                        trace = [(1, 4, 8)]
                        put(0x82d18, 3)
                    else:
                        trace = [(2, None, None), (3, 0, None), (4, 1, None)]
                        put(0x82d28, counter ^ mask)
                else:
                    trace = [(1, 3, 32), (5, None, None),
                             (4, 0, None), (3, 1, None)]
                    word = (word + 1) & 0xffff
                    trace.append((6, word if word < 0x8000 else word - 0x10000, None))
                    put(0x82d2e, word, 2)
                    # The sound call observes the subtracted timer and the
                    # previous selection before the following stores.
                    put(0xf0004, remaining & 0xffffffff)
                    put(0xf0008, counter)
                    put(0x82d64, 10)
                    put(0x82d28, counter ^ mask)
        ptr = int.from_bytes(after[0xf0000:0xf0004], "big") - 0x06000000
        if ptr < 0xf0010 or ptr > 0xf1000 or (ptr - 0xf0010) % 12:
            raise ValueError("Invalid trace pointer")
        actual = []
        for offset in range(0xf0010, ptr, 12):
            values = [int.from_bytes(after[offset+i:offset+i+4], "big")
                      for i in (0, 4, 8)]
            actual.append(values)
        if len(actual) != len(trace) or any(
                a[0] != e[0] or any(v is not None and (v & 0xffffffff) != a[i]
                for i, v in enumerate(e[1:], 1)) for a, e in zip(actual, trace)):
            raise ValueError(f"Unexpected calls for {case}: {actual}")
        ids = dict(TARGETS)
        native_trace = [(ids.get(e.call), e.r4, e.r5) for e in plan.events[:plan.count]]
        if not plan.processed == (state == 2) or len(native_trace) != len(trace) or any(
                a[0] != e[0] or any(v is not None and (v & 0xffffffff) != a[i]
                                   for i, v in enumerate(e[1:], 1))
                for a, e in zip(native_trace, trace)):
            raise ValueError(f"Native calls differ for {case}: {native_trace}")
        native_expected = bytearray(before)
        for offset in (0x82d18, 0x82d28, 0x82d2e, 0x82d64):
            size = 2 if offset == 0x82d2e else 4
            native_expected[offset:offset+size] = after[offset:offset+size]
        if native_ram.raw != native_expected:
            raise ValueError(f"Native RAM stores differ for {case}")
        expected[0xf0000:ptr] = after[0xf0000:ptr]
        if after[:0xfe000] != expected[:0xfe000]:
            diff = [hex(i) for i in range(0xfe000) if expected[i] != after[i]]
            raise ValueError(f"Unexpected stores for {case}: {diff[:20]}")
        print(f"PASS: state={state} timer={timer} ticks={ticks} calls={[x[0] for x in trace]}")


if __name__ == "__main__":
    main()
