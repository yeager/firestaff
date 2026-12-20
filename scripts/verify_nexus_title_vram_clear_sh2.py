#!/usr/bin/env python3
"""Compare the title VRAM clear with the retail SH instructions."""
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
    cases = [
        (0x25e00000, 512, 320, 224, 0),
        (0x25e20000, 640, 384, 100, 0xfffc0002),
        (0x25e00000, 4, 4, 0, 0),
    ]
    with tempfile.TemporaryDirectory(prefix="nexus-vram-clear-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        (work / "native.c").write_text(
            '#include "nexus_v1_title_scene_initial.h"\n'
            '__attribute__((visibility("default"))) int run(const uint8_t *d, size_t n, '
            'const uint8_t *r, size_t s, int v, uint8_t *p, size_t z) '
            '{ return nexus_v1_title_initial_vram_clear(d,n,r,s,v,p,z); }\n')
        subprocess.run([tools[3], "-shared", "-fPIC", "-fvisibility=hidden",
                        "-ffunction-sections", "-Wl,--gc-sections", "-I", str(root / "include"),
                        str(work / "native.c"), str(root / "src/nexus/nexus_v1_title_scene_initial.c"),
                        "-o", str(work / "native.so")], check=True)
        native = ctypes.CDLL(str(work / "native.so")).run
        native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                           ctypes.c_int, ctypes.c_void_p, ctypes.c_size_t]
        native.restype = ctypes.c_int
        for fields in cases:
            init = """
    mov.l ptrslot,r1
    mov.l recordptr,r0
    mov.l r0,@r1
    mov.l recordptr,r1
"""
            for i in range(len(fields)):
                init += f"    mov.l field{i},r0\n    mov.l r0,@r1\n    add #4,r1\n"
            init += """
    mov.l vram,r1
    mov.l fill,r0
    mov.l fillcount,r2
fillloop:
    mov.l r0,@r1
    add #4,r1
    dt r2
    bf fillloop
"""
            literals = """
ptrslot: .long 0x060795b0
recordptr: .long 0x0607965c
vram: .long 0x25e00000
fill: .long 0x5a5a5a5a
fillcount: .long 0x20000
"""
            literals += "".join(f"field{i}: .long {hex(v)}\n" for i, v in enumerate(fields))
            asm = ASSEMBLY.replace("@PENDING@", "0")
            asm = asm.replace("    mov #4,r3", init + "    mov #4,r3", 1)
            asm = asm.replace("entry: .long 0x06024248", "entry: .long 0x06023080")
            asm = asm.replace("base: .long 0x06000000", "base: .long 0x25e00000")
            asm = asm.replace("size: .long 0x00100000", "size: .long 0x00080000")
            asm = asm.replace('.section .ram,"awx"', literals + '.section .ram,"awx"')
            (work / "h.s").write_text(asm)
            subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"],
                           cwd=work, check=True, stderr=subprocess.DEVNULL)
            raw = subprocess.run([tools[0], "./h"], cwd=work, check=True,
                                 capture_output=True, timeout=15).stdout
            if len(raw) != 0x100000:
                raise ValueError(f"Unexpected VRAM dump size {len(raw)}")
            before, after = raw[:0x80000], raw[0x80000:]
            ram = bytearray(0x100000)
            ram[0x795b0:0x795b4] = (0x0607965c).to_bytes(4, "big")
            ram[0x7965c:0x79670] = b"".join(v.to_bytes(4, "big") for v in fields)
            r = (ctypes.c_ubyte * len(ram)).from_buffer(ram)
            vram = bytearray(before)
            v = (ctypes.c_ubyte * len(vram)).from_buffer(vram)
            if native(data, len(data), r, len(ram), 0, v, len(vram)) or bytes(vram) != before:
                raise ValueError("Unverified clear changed VRAM")
            if not native(data, len(data), r, len(ram), 1, v, len(vram)):
                raise ValueError("Native clear failed")
            if bytes(vram) != after:
                raise ValueError("Native clear differs from retail SH")
            ram[0x795b0] |= 1
            previous = bytes(vram)
            if native(data, len(data), r, len(ram), 1, v, len(vram)) or bytes(vram) != previous:
                raise ValueError("Invalid pointer was accepted")
            print(f"PASS: VRAM clear {tuple(hex(f) for f in fields)}")


if __name__ == "__main__":
    main()
