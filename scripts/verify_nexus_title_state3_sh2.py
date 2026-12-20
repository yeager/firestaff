#!/usr/bin/env python3
"""Trace the retail title state-three transition with external calls stubbed."""
import argparse
import ctypes
from pathlib import Path
import shutil
import subprocess
import tempfile

from verify_nexus_title_vdp2_init_sh2 import ASSEMBLY, LINKER, DM_HASH, digest

TARGETS = ((0x060285dc, 1), (0x06022898, 2), (0x06023144, 3),
           (0x0603f690, 4), (0x060388cc, 5), (0x06038794, 6),
           (0x060387f4, 7), (0x06038b30, 8), (0x06038910, 9),
           (0x060380bc, 10), (0x06085e94, 11), (0x0602da98, 12),
           (0x06040796, 13), (0x060409ba, 0))


class Event(ctypes.Structure):
    _fields_ = [(name, ctypes.c_uint32) for name in ("call", "r4", "r5", "r6")]


class Plan(ctypes.Structure):
    _fields_ = [("events", Event * 13), ("count", ctypes.c_size_t),
                ("processed", ctypes.c_int)]


def build_native(work, compiler):
    root = Path(__file__).resolve().parents[1]
    (work / "native.c").write_text(
        '#include "nexus_v1_title_scene_initial.h"\n'
        '__attribute__((visibility("default"))) int run(const uint8_t *d, size_t n, '
        'uint8_t *r, size_t s, Nexus_V1_TitleState3Plan *p) { '
        'return nexus_v1_title_state3_step(d,n,r,s,1,p); }\n')
    subprocess.run([compiler, "-shared", "-fPIC", "-fvisibility=hidden",
                    "-ffunction-sections", "-Wl,--gc-sections", "-I", str(root / "include"),
                    "native.c", str(root / "src/nexus/nexus_v1_title_scene_initial.c"),
                    "-o", "native.so"], cwd=work, check=True)
    native = ctypes.CDLL(str(work / "native.so")).run
    native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
                       ctypes.c_size_t, ctypes.POINTER(Plan)]
    native.restype = ctypes.c_int
    return native


def harness(mode):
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
    setup = "\n".join(patches) + f"""
    mov.l trace_base,r1
    mov.l trace_start,r0
    mov.l r0,@r1
    mov.l state_addr,r14
    mov #3,r0
    mov.l r0,@r14
    mov.l fade_addr,r1
    mov #{mode},r0
    mov.w r0,@r1
    mov.l other_addr,r10
    mov #42,r0
    mov.l r0,@r10
    mov.l addr_6,r8
    mov.l tag,r9
    mov.l stride,r12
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
{chr(10).join(stubs)}
record:
    mov.l trace_base,r1
    mov.l @r1,r2
    mov.l r0,@r2
    add #4,r2
    mov.l r4,@r2
    add #4,r2
    mov.l r5,@r2
    add #4,r2
    mov.l r6,@r2
    add #4,r2
    mov.l r7,@r2
    add #4,r2
    mov.l r2,@r1
    cmp/eq #13,r0
    bt finish
    mov.l fake_resource,r0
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
fake_resource: .long 0x060f2000
state_addr: .long 0x06082d18
fade_addr: .long 0x06080af6
other_addr: .long 0x06082d24
tag: .long 0x5449544c
stride: .long 0x200
entry: .long 0x060406ec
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
                (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld", "cc")]
    if not all(commands):
        raise FileNotFoundError("QEMU and SH-4 binutils are required")
    commands = [str(Path(x).resolve()) for x in commands]
    for mode in (4, 0):
        with tempfile.TemporaryDirectory(prefix="nexus-state3-", dir=args.scratch) as tmp:
            work = Path(tmp)
            (work / "dm.bin").symlink_to(dm)
            (work / "harness.s").write_text(harness(mode))
            (work / "link.ld").write_text(LINKER)
            subprocess.run([commands[1], "-big", "-o", "harness.o", "harness.s"],
                           cwd=work, check=True, timeout=30, stderr=subprocess.DEVNULL)
            subprocess.run([commands[2], "-EB", "-T", "link.ld", "-o", "harness",
                            "harness.o"], cwd=work, check=True, timeout=30,
                           stderr=subprocess.DEVNULL)
            run = subprocess.run([commands[0], "./harness"], cwd=work,
                                 capture_output=True, check=True, timeout=15)
            native = build_native(work, commands[3])
            native_ram = ctypes.create_string_buffer(run.stdout[:0x100000], 0x100000)
            dm_bytes = ctypes.create_string_buffer(dm.read_bytes())
            plan = Plan()
            if not native(dm_bytes, dm.stat().st_size, native_ram, 0x100000, ctypes.byref(plan)):
                raise ValueError(f"Native state-three step rejected mode {mode}")
        if len(run.stdout) != 0x200000:
            raise ValueError("Expected before and after work RAM images")
        before, after = run.stdout[:0x100000], run.stdout[0x100000:]
        end = int.from_bytes(after[0xf0000:0xf0004], "big") - 0x06000000
        if not 0xf0010 <= end <= 0xf1000 or (end - 0xf0010) % 20:
            raise ValueError("Invalid trace")
        trace = [tuple(int.from_bytes(after[i+j:i+j+4], "big") for j in range(0,20,4))
                 for i in range(0xf0010, end, 20)]
        native_expected = bytearray(before)
        for offset in (0x82d18, 0x82d24):
            native_expected[offset:offset+4] = after[offset:offset+4]
        if native_ram.raw != native_expected or not plan.processed:
            raise ValueError(f"Native state-three stores differ in mode {mode}")
        if plan.count != (0 if mode == 4 else 13):
            raise ValueError(f"Native state-three call count differs in mode {mode}")
        expected = bytearray(before)
        if mode == 4:
            if trace:
                raise ValueError("A pending fade must not issue calls")
        else:
            expected[0x82d18:0x82d1c] = (12).to_bytes(4, "big")
            expected[0x82d24:0x82d28] = bytes(4)
            if [event[0] for event in trace] != [1,2,3,1,2,3,1,2,3,4,5,6,7,8,9,10,11,12,13]:
                raise ValueError(f"Unexpected call order: {trace}")
            for i in range(3):
                region = dm.read_bytes()[0x3bc30+i*8:0x3bc38+i*8]
                words = [int.from_bytes(region[j:j+2], "big") for j in (0,2,4)]
                if trace[i*3][1:4] != (0x5449544c, words[0], 4) or \
                   trace[i*3+1][1:3] != tuple(words[1:]):
                    raise ValueError(f"Unexpected resource request {i}")
                event = plan.events[i]
                if (event.call, event.r4, event.r5, event.r6) != (0x5449544c, *words):
                    raise ValueError(f"Native resource request differs at {i}")
            for i, (address, ident) in enumerate(TARGETS[3:12], 3):
                event = plan.events[i]
                if event.call != address:
                    raise ValueError(f"Native call differs at {i}")
                for actual, expected_arg in zip((event.r4, event.r5, event.r6),
                                                trace[i + 6][1:4]):
                    # Only arguments specified by the source plan are meaningful.
                    if actual and actual != expected_arg:
                        raise ValueError(f"Native arguments differ at {i}")
            last = plan.events[12]
            if (last.call, last.r4, last.r5, last.r6) != (0x06038d60, 3, 4, 0):
                raise ValueError("Native fade request differs")
            for index, args in ((9,(32,31)), (11,(0,)), (12,(1,)),
                                (13,(0,65536,65536)), (14,(0,0,0)),
                                (15,(1,0,0)), (16,(260,0)),
                                (17,(0xffffff85,)), (18,(3,4))):
                if trace[index][1:1+len(args)] != args:
                    raise ValueError(f"Unexpected arguments at {index}: {trace[index]}")
        expected[0xf0000:0xf1000] = after[0xf0000:0xf1000]
        if expected[:0xfe000] != after[:0xfe000]:
            diff = [hex(i) for i in range(0xfe000) if expected[i] != after[i]]
            raise ValueError(f"Unexpected stores: {diff[:20]}")
        print(f"PASS: state 3 fade mode {mode}, {len(trace)} external calls")


if __name__ == "__main__":
    main()
