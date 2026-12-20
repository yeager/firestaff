#!/usr/bin/env python3
"""Compare the title configuration state with retail SH instructions."""
import argparse
import ctypes
from pathlib import Path
import shutil
import subprocess
import tempfile

from verify_nexus_title_event_queue_reset_sh2 import ASSEMBLY
from verify_nexus_title_vdp2_init_sh2 import LINKER, DM_HASH, digest


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("--scratch", type=Path, required=True)
    parser.add_argument("--qemu", default="qemu-sh4eb")
    args = parser.parse_args()
    dm = args.dm.resolve(strict=True)
    data = dm.read_bytes()
    if digest(data) != DM_HASH:
        raise ValueError("Retail source identity differs")
    tools = [shutil.which(x) for x in (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld", "cc")]
    if not all(tools):
        raise FileNotFoundError("QEMU, SH-4 binutils and a C compiler are required")
    root = Path(__file__).resolve().parents[1]
    with tempfile.TemporaryDirectory(prefix="nexus-state9-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        (work / "native.c").write_text(
            '#include "nexus_v1_title_scene_initial.h"\n'
            'static int render(void *c, const Nexus_V1_TitleState0Event *e, uint8_t *r, size_t n) '
            '{ (void)c; (void)r; (void)n; return e->call == 0x06034eba && '
            '(e->r4 == 0x0604b31c || e->r4 == 0x0604b37c); }\n'
            '__attribute__((visibility("default"))) int run(const uint8_t *d, size_t n, '
            'uint8_t *r, size_t s, int *p) { return r[0x82d1b] == 10 ? '
            'nexus_v1_title_state10_step(d,n,r,s,1,p,render,0) : r[0x82d1b] == 11 ? '
            'nexus_v1_title_state11_step(d,n,r,s,1,p,render,0) : '
            'nexus_v1_title_state9_step(d,n,r,s,1,p); }\n')
        subprocess.run([tools[3], "-shared", "-fPIC", "-fvisibility=hidden",
                        "-ffunction-sections", "-Wl,--gc-sections", "-I", str(root / "include"),
                        str(work / "native.c"), str(root / "src/nexus/nexus_v1_title_scene_initial.c"),
                        "-o", str(work / "native.so")], check=True)
        native = ctypes.CDLL(str(work / "native.so")).run
        native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
                           ctypes.c_size_t, ctypes.POINTER(ctypes.c_int)]
        for state, timer, cursor, queued, editing, row in (
                (9, 0, 0, 0, 0, 0), (9, 77, 0, 0x85, 0, 0),
                (9, 77, 0, 0x86, 0, 0), (9, 77, 0, 0, 0, 0),
                (9, 77, 1, 0, 1, 0), (9, 77, 1, 0, 1, 3),
                (9, 77, 1, 0, 1, 4), (9, 77, 1, 0, 0, 0),
                (10, 0, 0, 0, 0, 0), (10, 77, 0, 0x86, 0, 0),
                (10, 1, 0, 0x85, 1, 3),
                (11, 0, 0, 0, 0, 0), (11, 1, 0, 0, 0, 0),
                (11, 0, 0, 0x85, 0, 0), (11, 2, 0, 0, 0, 0), (11, 0xffffffff, 0, 0, 0, 0)):
            fields = ((0x06082d18, state), (0x0607983c, cursor),
                      (0x06082d14, editing), (0x06082d28, timer),
                      (0x0604be24, 0), (0x0607985c, 0), (0x06079b50, queued << 24))
            setup = "    mov.l queue,r1\n    mov #0,r0\n    mov #64,r2\nclearqueue:\n"
            setup += "    mov.b r0,@r1\n    add #8,r1\n    dt r2\n    bf clearqueue\n"
            for i in range(len(fields)):
                setup += f"    mov.l addr{i},r1\n    mov.l val{i},r0\n    mov.l r0,@r1\n"
            setup += "    mov.l rowaddr,r1\n    mov.l rowvalue,r0\n    mov.w r0,@r1\n"
            if state in (10, 11):
                setup += "    mov.l patchaddr,r1\n    mov.w rtsword,r0\n    mov.w r0,@r1\n"
                setup += "    add #2,r1\n    mov #9,r0\n    mov.w r0,@r1\n"
            asm = ASSEMBLY.replace("@PENDING@", "0")
            asm = asm.replace("    mov #4,r3", setup + "    mov #4,r3", 1)
            asm = asm.replace("    mov.l entry,r1\n    jsr @r1\n    nop",
                              "    mov.l wrapperptr,r1\n    jsr @r1\n    nop")
            wrapper = """
wrapper:
    mov.l r14,@-r15
    mov.l r13,@-r15
    mov.l r12,@-r15
    mov.l r11,@-r15
    mov.l r10,@-r15
    mov.l r9,@-r15
    mov.l r8,@-r15
    sts.l pr,@-r15
    sts.l macl,@-r15
    add #-8,r15
    mov.l stateaddr,r14
    mov.l timeraddr,r12
    mov.l otheraddr,r10
    mov #1,r9
    mov #0,r13
    mov.l stateentry,r1
    jmp @r1
    nop
    .align 2
wrapperptr: .long wrapper
stateaddr: .long 0x06082d18
timeraddr: .long 0x06082d28
otheraddr: .long 0x06082d24
stateentry: .long @ENTRY@
queue: .long 0x06079b50
rowaddr: .long 0x06082d2c
patchaddr: .long 0x06034eba
rtsword: .word 0x000b
    .align 2
"""
            entry = {9: 0x06040628, 10: 0x06040538, 11: 0x060405b8}[state]
            wrapper = wrapper.replace("@ENTRY@", hex(entry))
            wrapper += f"rowvalue: .long {row:#x}\n"
            for i, (address, value) in enumerate(fields):
                wrapper += f"addr{i}: .long {address:#x}\nval{i}: .long {value:#x}\n"
            asm = asm.replace('.section .ram,"awx"', wrapper + '.section .ram,"awx"')
            (work / "h.s").write_text(asm)
            subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"],
                           cwd=work, check=True, stderr=subprocess.DEVNULL)
            execution = subprocess.run([tools[0], "./h"], cwd=work, capture_output=True, timeout=15)
            if execution.returncode:
                raise ValueError(f"SH failed {execution.returncode}: {execution.stderr!r}")
            raw = execution.stdout
            if len(raw) != 0x200000:
                raise ValueError("Unexpected RAM dump size")
            before, after = raw[:0x100000], raw[0x100000:]
            ram = (ctypes.c_ubyte * len(before)).from_buffer_copy(before)
            processed = ctypes.c_int(-1)
            if not native(data, len(data), ram, len(before), ctypes.byref(processed)) or not processed.value:
                raise ValueError("Native state-nine step failed")
            actual = bytes(ram)
            if actual[:0xfe000] != after[:0xfe000]:
                pos = next(i for i in range(0xfe000) if actual[i] != after[i])
                raise ValueError(f"Configuration state mismatch at {pos:#x}: {actual[pos]:02x} vs {after[pos]:02x}")
            print(f"PASS: state {state} timer={timer} cursor={cursor} queued={queued:02x} editing={editing} row={row}")


if __name__ == "__main__":
    main()
