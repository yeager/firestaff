#!/usr/bin/env python3
"""Compare bounded title confirmation effects with the retail SH routines."""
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
    mov.l disabled,r1
    mov #0,r0
    mov.l r0,@r1
    mov.l renderer,r1
    mov.l r0,@r1
    mov #4,r3
    mov #1,r4
    mov.l base,r5
    mov.l size,r6
    trapa #0x13
    mov.l selection,r1
    mov #18,r4
    jsr @r1
    nop
    mov.l queue,r1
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
disabled: .long 0x0604be24
renderer: .long 0x0607985c
selection: .long 0x06024b44
queue: .long 0x06024226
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
    tools = [shutil.which(x) for x in
             (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld", "cc")]
    if not all(tools):
        raise FileNotFoundError("QEMU, SH-4 binutils and a C compiler are required")
    root = Path(__file__).resolve().parents[1]
    with tempfile.TemporaryDirectory(prefix="nexus-state12-effects-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        (work / "h.s").write_text(ASSEMBLY)
        subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True)
        subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"],
                       cwd=work, check=True, stderr=subprocess.DEVNULL)
        (work / "native.c").write_text(
            '#include "nexus_v1_title_scene_initial.h"\n'
            '__attribute__((visibility("default"))) int run(const uint8_t *d, size_t n, '
            'uint8_t *r, size_t s, int v, uint32_t c, uint32_t a) { '
            'return nexus_v1_title_state12_local_effect(d,n,r,s,v,c,a); }\n')
        subprocess.run([tools[3], "-shared", "-fPIC", "-fvisibility=hidden",
                        "-ffunction-sections", "-Wl,--gc-sections", "-I", str(root / "include"),
                        "native.c", str(root / "src/nexus/nexus_v1_title_scene_initial.c"),
                        "-o", "native.so"], cwd=work, check=True)
        native = ctypes.CDLL(str(work / "native.so")).run
        native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
                           ctypes.c_size_t, ctypes.c_int, ctypes.c_uint32, ctypes.c_uint32]
        native.restype = ctypes.c_int
        raw = subprocess.run([tools[0], "./h"], cwd=work, check=True,
                             capture_output=True, timeout=15).stdout
        if len(raw) != 0x200000:
            raise ValueError("Expected before and after RAM")
        before, after = raw[:0x100000], raw[0x100000:]
        source = ctypes.create_string_buffer(data)
        ram = ctypes.create_string_buffer(before, len(before))
        for call, arg in ((0x06024b44, 18), (0x06024226, 0)):
            if not native(source, len(data), ram, len(before), 1, call, arg):
                raise ValueError(f"Native effect rejected {call:x}")
        actual = ram.raw
        if actual[:0xfe000] != after[:0xfe000]:
            diffs = [hex(i) for i in range(0xfe000) if actual[i] != after[i]]
            raise ValueError(f"Unexpected stores {diffs[:20]}")
        for call, arg, offset in ((0x06024b44, 18, 0x7985c), (0x06024226, 0, 0x4be24)):
            ram = ctypes.create_string_buffer(before, len(before))
            ram[offset] = b"\x01"
            saved = ram.raw
            if native(source, len(data), ram, len(before), 1, call, arg) or ram.raw != saved:
                raise ValueError("Unsupported effect changed RAM")
    print("PASS: title selection and disabled-sound queue match retail SH stores")


if __name__ == "__main__":
    main()
