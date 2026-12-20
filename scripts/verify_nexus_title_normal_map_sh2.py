#!/usr/bin/env python3
"""Compare normal-background VRAM initialization with the retail SH routine."""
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
    mov.l vram,r1
    mov.l count,r2
    mov.l seed,r0
fill:
    mov.l r0,@r1
    add #4,r1
    dt r2
    bf fill
    bsr dump
    nop
    mov.l entry,r1
    mov #@LAYER@,r4
    mov #0,r5
    jsr @r1
    mov #0,r6
    bsr dump
    nop
    mov #1,r3
    mov #0,r4
    trapa #0x11
dump:
    mov #4,r3
    mov #1,r4
    mov.l vram,r5
    mov.l size,r6
    trapa #0x13
    rts
    nop
    .align 2
stack: .long 0x060ff000
vram: .long 0x25e00000
size: .long 0x80000
count: .long 0x20000
seed: .long @SEED@
entry: .long @ENTRY@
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
    dm = args.dm.read_bytes()
    if digest(dm) != DM_HASH:
        raise ValueError("Retail source identity differs")
    tools = [shutil.which(x) for x in (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld", "cc")]
    if not all(tools):
        raise FileNotFoundError("QEMU, SH-4 binutils and a C compiler are required")
    root = Path(__file__).resolve().parents[1]
    ram = bytearray(0x100000)
    ram[0x10000:0x10000 + len(dm)] = dm
    with tempfile.TemporaryDirectory(prefix="nexus-normal-map-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(args.dm.resolve())
        (work / "link.ld").write_text(LINKER)
        (work / "native.c").write_text(
            '#include "nexus_v1_title_scene_initial.h"\n'
            '__attribute__((visibility("default"))) int run(const uint8_t *d,size_t n,'
            'const uint8_t *r,uint8_t *v,unsigned l) { return '
            'l == 3 ? nexus_v1_title_maps_initialize(d,n,r,0x100000,1,v,0x80000) : '
            'nexus_v1_title_normal_map_initialize(d,n,r,0x100000,1,l,v,0x80000); }\n')
        subprocess.run([tools[3], "-shared", "-fPIC", "-fvisibility=hidden", "-ffunction-sections",
                        "-Wl,--gc-sections", "-I", str(root / "include"), str(work / "native.c"),
                        str(root / "src/nexus/nexus_v1_title_scene_initial.c"),
                        "-o", str(work / "native.so")], check=True)
        native = ctypes.CDLL(str(work / "native.so")).run
        native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_uint]
        for layer in range(4):
            for seed in (0, 0x5a, 0xff):
                asm = (ASSEMBLY.replace("@LAYER@", str(layer))
                       .replace("@SEED@", hex(seed * 0x01010101))
                       .replace("@ENTRY@", "0x06038108" if layer == 3 else "0x060380bc"))
                (work / "h.s").write_text(asm)
                subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True)
                subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"],
                               cwd=work, check=True, stderr=subprocess.DEVNULL)
                raw = subprocess.run([tools[0], "./h"], cwd=work, capture_output=True,
                                     timeout=15, check=True).stdout
                if len(raw) != 0x100000:
                    raise ValueError("Unexpected VRAM dump size")
                vram = (ctypes.c_ubyte * 0x80000).from_buffer_copy(raw[:0x80000])
                if not native(dm, len(dm), bytes(ram), vram, layer) or bytes(vram) != raw[0x80000:]:
                    print([(hex(i), hex(vram[i]), hex(raw[0x80000+i])) for i in range(0x80000)
                           if vram[i] != raw[0x80000+i]][:20])
                    raise ValueError(f"VRAM mismatch layer={layer} seed={seed:02x}")
                label = "all maps" if layer == 3 else f"NBG{layer} map"
                print(f"PASS: {label} seed={seed:02x}")


if __name__ == "__main__":
    main()
