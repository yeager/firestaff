#!/usr/bin/env python3
"""Compare the title's queue reset with the retail SH instructions."""
import argparse
import ctypes
from pathlib import Path
import shutil
import subprocess
import tempfile

from verify_nexus_title_vdp2_init_sh2 import LINKER, DM_HASH, digest

ASSEMBLY = """
.section .text
.global _start
_start:
    mov.l stack,r15
    mov.l external,r1
    mov.l return_pair,r0
    mov.l r0,@r1
    mov.l pending,r1
    mov.l pending_value,r0
    mov.l r0,@r1
    mov.l owner,r1
    mov.l seed,r0
    mov.l r0,@r1
    mov.l cursor,r1
    mov.l seed,r0
    mov.l r0,@r1
    mov.l count,r1
    mov.l r0,@r1
    mov.l extra,r1
    mov.l r0,@r1
    mov #4,r3
    mov #1,r4
    mov.l base,r5
    mov.l size,r6
    trapa #0x13
    mov.l entry,r1
    jsr @r1
    nop
    mov #4,r3
    mov #1,r4
    mov.l base,r5
    mov.l size,r6
    trapa #0x13
    mov #1,r3
    mov #0,r4
    trapa #0x11
    .align 2
stack: .long 0x060ff000
external: .long 0x06023cd8
return_pair: .long 0x000b0009
pending: .long 0x060797ac
pending_value: .long @PENDING@
owner: .long 0x06049b58
cursor: .long 0x06079810
count: .long 0x06079814
extra: .long 0x0607983c
seed: .long 0x12345678
entry: .long 0x06024248
base: .long 0x06000000
size: .long 0x00100000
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
    dm = args.dm.resolve(strict=True)
    data = dm.read_bytes()
    if digest(data) != DM_HASH:
        raise ValueError("Retail source identity differs")
    tools = [shutil.which(x) for x in (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld", "cc")]
    if not all(tools):
        raise FileNotFoundError("QEMU, SH-4 binutils and a C compiler are required")
    root = Path(__file__).resolve().parents[1]
    with tempfile.TemporaryDirectory(prefix="nexus-queue-reset-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        (work / "native.c").write_text(
            '#include "nexus_v1_title_scene_initial.h"\n'
            '__attribute__((visibility("default"))) int run(const uint8_t *d, size_t n, '
            'uint8_t *r, size_t s, int v) { return nexus_v1_title_event_queue_reset(d,n,r,s,v); }\n')
        subprocess.run([tools[3], "-shared", "-fPIC", "-fvisibility=hidden",
                        "-ffunction-sections", "-Wl,--gc-sections", "-I", str(root / "include"),
                        str(work / "native.c"), str(root / "src/nexus/nexus_v1_title_scene_initial.c"),
                        "-o", str(work / "native.so")], check=True)
        native = ctypes.CDLL(str(work / "native.so")).run
        native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
                           ctypes.c_size_t, ctypes.c_int]
        native.restype = ctypes.c_int
        for pending in (0, 0x06081234):
            # Run the real 06023CD8 with its service flag disabled.
            stub = """    mov.l external,r1
    mov.l return_pair,r0
    mov.l r0,@r1
"""
            setup = """    mov.l disabled,r1
    mov #0,r0
    mov.l r0,@r1
"""
            asm = ASSEMBLY.replace("@PENDING@", hex(pending)).replace(stub, setup)
            asm = asm.replace(".section .ram", "disabled: .long 0x0604be24\n.section .ram")
            (work / "h.s").write_text(asm)
            subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"],
                           cwd=work, check=True, stderr=subprocess.DEVNULL)
            raw = subprocess.run([tools[0], "./h"], cwd=work, check=True,
                                 capture_output=True, timeout=15).stdout
            if len(raw) != 0x200000:
                raise ValueError("Unexpected RAM dump size")
            before, after = raw[:0x100000], raw[0x100000:]
            ram = (ctypes.c_ubyte * len(before)).from_buffer_copy(before)
            if native(data, len(data), ram, len(before), 0) or bytes(ram) != before:
                raise ValueError("Unverified reset changed RAM")
            if not native(data, len(data), ram, len(before), 1):
                raise ValueError("Native reset failed")
            if bytes(ram)[:0xfe000] != after[:0xfe000]:
                raise ValueError("Native reset differs from retail SH")
            print(f"PASS: queue reset pending={pending:08x}")


if __name__ == "__main__":
    main()
