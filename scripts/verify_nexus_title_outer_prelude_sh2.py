#!/usr/bin/env python3
"""Compare the title frame prefix with the authenticated retail SH-2 instructions."""
import argparse
import ctypes
from pathlib import Path
import shutil
import subprocess
import tempfile

from verify_nexus_title_vdp2_init_sh2 import LINKER, DM_HASH, digest

TARGETS = ((0x06027d0a, 1), (0x0601ec24, 2), (0x0601ebce, 3),
           (0x060401a4, 0))


class Event(ctypes.Structure):
    _fields_ = [(name, ctypes.c_uint32) for name in
                ("call", "r4", "r5", "r6", "arguments")]


CALL = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_void_p, ctypes.POINTER(Event),
                        ctypes.c_void_p, ctypes.c_size_t)


def harness(elapsed, ticks, pending, service, probe):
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
    return f"""
.section .text
.global _start
_start:
    mov.l stack,r15
{chr(10).join(patches)}
    mov.l elapsed_addr,r1
    mov.l elapsed_value,r0
    mov.l r0,@r1
    mov.l pending_addr,r1
    mov.l pending_value,r0
    mov.l r0,@r1
    mov.l service_addr,r1
    mov.l service_value,r0
    mov.l r0,@r1
    mov.l state_addr,r1
    mov #6,r0
    mov.l r0,@r1
    mov.l gate_addr,r1
    mov #1,r0
    mov.l r0,@r1
    mov.l trace_ptr,r1
    mov.l trace_start,r0
    mov.l r0,@r1
    mov #4,r3
    mov #1,r4
    mov.l ram_base,r5
    mov.l ram_size,r6
    trapa #0x13
    mov.l tick_value,r4
    mov.l entry,r1
    jmp @r1
    nop
{chr(10).join(stubs)}
record:
    mov.l trace_ptr,r1
    mov.l @r1,r2
    mov.l r0,@r2
    add #4,r2
    mov.l r4,@r2
    add #4,r2
    mov.l r5,@r2
    add #4,r2
    mov.l r2,@r1
    cmp/eq #2,r0
    bf no_probe
    mov #{probe},r0
    rts
    nop
no_probe:
    mov #0,r0
    rts
    nop
finish:
    mov #4,r3
    mov #1,r4
    mov.l ram_base,r5
    mov.l ram_size,r6
    trapa #0x13
    mov #1,r3
    mov #0,r4
    trapa #0x11
    .align 2
{chr(10).join(literals)}
jump_long: .long 0xd001402b
nop_long: .long 0x00090009
jump_pc: .word 0xd001
jump_reg: .word 0x402b
jump_nop: .word 0x0009
    .align 2
stack: .long 0x060ff000
elapsed_addr: .long 0x06082d58
pending_addr: .long 0x06082d54
service_addr: .long 0x06080c8c
state_addr: .long 0x06082d18
gate_addr: .long 0x0606460c
trace_ptr: .long 0x060f0000
trace_start: .long 0x060f0010
ram_base: .long 0x06000000
ram_size: .long 0x100000
elapsed_value: .long {elapsed:#x}
pending_value: .long {pending}
service_value: .long {service}
tick_value: .long {ticks:#x}
entry: .long 0x06040150
.section .ram,"awx"
.space 0x10000
.incbin "dm.bin"
.space 0x100000-0x10000-555144
.section .hardware,"aw",@nobits
.space 0x400000
.section .work,"aw",@nobits
.space 0x100000
"""


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("--scratch", type=Path, required=True)
    parser.add_argument("--qemu", default="qemu-sh4eb")
    args = parser.parse_args()
    dm_path = args.dm.resolve(strict=True)
    dm = dm_path.read_bytes()
    if digest(dm) != DM_HASH:
        raise ValueError("Retail source identity differs")
    tools = [shutil.which(x) for x in
             (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld", "cc")]
    if not all(tools):
        raise FileNotFoundError("QEMU and SH-4 binutils and C compiler are required")
    root = Path(__file__).resolve().parents[1]
    with tempfile.TemporaryDirectory(prefix="nexus-outer-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm_path)
        (work / "link.ld").write_text(LINKER)
        (work / "native.c").write_text(
            '#include "nexus_v1_title_scene_initial.h"\n'
            '__attribute__((visibility("default"))) int run(const uint8_t *d,size_t n,'
            'uint8_t *r,uint32_t t,int p,Nexus_V1_TitleState0ApplyCall cb,int *out) {'
            'return nexus_v1_title_outer_prelude_apply(d,n,r,0x100000,1,t,p,cb,0,out); }\n')
        subprocess.run([tools[3], "-shared", "-fPIC", "-fvisibility=hidden",
                        "-ffunction-sections", "-Wl,--gc-sections", "-I", str(root / "include"),
                        str(work / "native.c"), str(root / "src/nexus/nexus_v1_title_scene_initial.c"),
                        "-o", str(work / "native.so")], check=True)
        native = ctypes.CDLL(str(work / "native.so")).run
        native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
                           ctypes.c_uint32, ctypes.c_int, CALL, ctypes.POINTER(ctypes.c_int)]
        for elapsed, ticks, pending, service, probe in (
            (0x526, 1, 0, 0, 0), (0x527, 1, 0, 0, 0), (0x527, 1, 0, 1, 1),
            (0x528, 0, 1, 0, 1), (0xffffffff, 1, 0, 1, 1),
            (0x7fffffff, 1, 0, 0, 0), (900, 2, 0, 0, 1)):
            (work / "h.s").write_text(harness(elapsed, ticks, pending, service, probe))
            subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"],
                           cwd=work, check=True, stderr=subprocess.DEVNULL)
            raw = subprocess.run([tools[0], "./h"], cwd=work, capture_output=True,
                                 check=True, timeout=15).stdout
            if len(raw) != 0x200000:
                raise ValueError(f"Unexpected RAM dump size {len(raw)}")
            before, after = raw[:0x100000], raw[0x100000:]
            end = int.from_bytes(after[0xf0000:0xf0004], "big") - 0x060f0010
            records = [tuple(int.from_bytes(after[i+j:i+j+4], "big")
                             for j in (0, 4, 8))
                       for i in range(0xf0010, 0xf0010 + end, 12)]
            calls = []
            @CALL
            def callback(_context, event, _ram, _size):
                e = event.contents
                calls.append((e.call, e.r4, e.r5))
                return 1
            ram = (ctypes.c_ubyte * len(before)).from_buffer_copy(before)
            triggered = ctypes.c_int(-1)
            if not native(dm, len(dm), ram, ticks, probe, callback, ctypes.byref(triggered)):
                raise ValueError("Native prefix rejected the fixture")
            expected_calls = [({1: 0x06027d0a, 2: 0x0601ec24, 3: 0x0601ebce}[ident], r4, r5)
                              for ident, r4, r5 in records]
            # The prefix calls have no defined argument registers.
            if [x[0] for x in calls] != [x[0] for x in expected_calls]:
                raise ValueError(f"Call mismatch: {calls} vs {expected_calls}")
            if bytes(ram)[:0xf0000] != after[:0xf0000]:
                pos = next(i for i in range(0xf0000) if ram[i] != after[i])
                raise ValueError(f"RAM mismatch at {pos:#x}")
            expected_trigger = any(c[0] == 0x0601ec24 for c in calls)
            if triggered.value != int(expected_trigger):
                raise ValueError("Threshold result mismatch")
            for fail_at in range(1, len(calls) + 1):
                count = [0]

                @CALL
                def fail_callback(_context, _event, _ram, _size):
                    count[0] += 1
                    return count[0] != fail_at

                staged = (ctypes.c_ubyte * len(before)).from_buffer_copy(before)
                marker = ctypes.c_int(-1)
                if native(dm, len(dm), staged, ticks, probe, fail_callback,
                          ctypes.byref(marker)) or bytes(staged) != before or marker.value != -1:
                    raise ValueError("Failed callback published partial state")
            print(f"PASS: elapsed={elapsed:#x} ticks={ticks:#x} pending={pending} "
                  f"service={service} probe={probe}")


if __name__ == "__main__":
    main()
