#!/usr/bin/env python3
"""Compare the first title resource transfer with retail SH instructions."""
import argparse
import ctypes
from pathlib import Path
import shutil
import subprocess
import tempfile

from verify_nexus_title_event_queue_reset_sh2 import ASSEMBLY
from verify_nexus_title_vdp2_init_sh2 import LINKER, DM_HASH, digest

TITLE_HASH = "51f1f18b68acf5993b00ffcb458ef2a7372b21595656f3ed5b95520c9a305fc3"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("title", type=Path)
    parser.add_argument("--scratch", type=Path, required=True)
    parser.add_argument("--qemu", default="qemu-sh4eb")
    args = parser.parse_args()
    dm, title = args.dm.resolve(strict=True), args.title.resolve(strict=True)
    data, asset = dm.read_bytes(), title.read_bytes()
    if digest(data) != DM_HASH or digest(asset) != TITLE_HASH:
        raise ValueError("Retail source identity differs")
    tools = [shutil.which(x) for x in (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld", "cc")]
    if not all(tools):
        raise FileNotFoundError("QEMU, SH-4 binutils and a C compiler are required")
    root = Path(__file__).resolve().parents[1]
    with tempfile.TemporaryDirectory(prefix="nexus-titl-load-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "title.bin").symlink_to(title)
        (work / "link.ld").write_text(LINKER.replace(".work (NOLOAD)", ".work"))
        (work / "native.c").write_text(
            '#include "nexus_v1_title_scene_initial.h"\n'
            '__attribute__((visibility("default"))) int run(const uint8_t *d, size_t n, '
            'const uint8_t *t, size_t z, const uint8_t *r, size_t s, int v, '
            'uint8_t *p, size_t q) { return nexus_v1_title_initial_titl_load(d,n,t,z,r,s,v,p,q); }\n')
        subprocess.run([tools[3], "-shared", "-fPIC", "-fvisibility=hidden",
                        "-ffunction-sections", "-Wl,--gc-sections", "-I", str(root / "include"),
                        str(work / "native.c"), str(root / "src/nexus/nexus_v1_title_scene_initial.c"),
                        str(root / "src/nexus/nexus_v1_title_nbg0_source.c"),
                        "-o", str(work / "native.so")], check=True)
        native = ctypes.CDLL(str(work / "native.so")).run
        native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                           ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int,
                           ctypes.c_void_p, ctypes.c_size_t]
        native.restype = ctypes.c_int
        for allocation, offsets in ((8, 0), (16, 0x00040002), (0, 0xfffcfffe)):
            fields = (0x25e00000, 512, 320, 224, offsets)
            addresses = (0x060798d4, 0x060795b0, 0x0607965c, 0x0603f760)
            values = (0x060c0000, 0x0607965c, fields[0], None)
            init = ""
            for i, (address, value) in enumerate(zip(addresses, values)):
                init += f"    mov.l addr{i},r1\n    mov.l val{i},r0\n    mov.l r0,@r1\n"
            for i in range(1, len(fields)):
                init += f"    mov.l desc{i},r1\n    mov.l field{i},r0\n    mov.l r0,@r1\n"
            init += """
    mov.l titlesource,r1
    mov.l titledest,r2
    mov.l titlecount,r3
titleloop:
    mov.l @r1+,r0
    mov.l r0,@r2
    add #4,r2
    dt r3
    bf titleloop
    mov.l vram,r1
    mov.l fill,r0
    mov.l fillcount,r2
fillloop:
    mov.l r0,@r1
    add #4,r1
    dt r2
    bf fillloop
"""
            literals = ".align 2\nallocstub:\n    rts\n    mov #ALLOC,r0\n".replace("ALLOC", str(allocation))
            literals += "titlesource: .long 0x00200000\ntitledest: .long 0x060c0000\ntitlecount: .long 28054\n"
            literals += "vram: .long 0x25e00000\nfill: .long 0x5a5a5a5a\nfillcount: .long 0x20000\n"
            for i, (address, value) in enumerate(zip(addresses, values)):
                literals += f"addr{i}: .long {address:#x}\nval{i}: .long " + (
                    "allocstub" if value is None else hex(value)) + "\n"
            for i in range(1, len(fields)):
                literals += f"desc{i}: .long {0x0607965c + 4*i:#x}\nfield{i}: .long {fields[i]:#x}\n"
            asm = ASSEMBLY.replace("@PENDING@", "0")
            asm = asm.replace("    mov #4,r3", init + "    mov #4,r3", 1)
            asm = asm.replace("entry: .long 0x06024248", "entry: .long 0x0603f644")
            asm = asm.replace("base: .long 0x06000000", "base: .long 0x25e00000")
            asm = asm.replace("size: .long 0x00100000", "size: .long 0x00080000")
            asm = asm.replace('.section .ram,"awx"', literals + '.section .ram,"awx"')
            asm = asm.replace('.section .work,"aw",@nobits\n.space 0x100000',
                '.section .work,"aw"\n.incbin "title.bin"\n.space 0x100000-112216')
            (work / "h.s").write_text(asm)
            subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"],
                           cwd=work, check=True, stderr=subprocess.DEVNULL)
            execution = subprocess.run([tools[0], "./h"], cwd=work, capture_output=True, timeout=15)
            if execution.returncode:
                raise ValueError(f"SH execution failed {execution.returncode}: {execution.stderr!r}")
            raw = execution.stdout
            if len(raw) != 0x100000:
                raise ValueError("Unexpected VRAM dump size")
            before, after = raw[:0x80000], raw[0x80000:]
            ram = bytearray(0x100000)
            ram[0x795b0:0x795b4] = (0x0607965c).to_bytes(4, "big")
            ram[0x7965c:0x79670] = b"".join(v.to_bytes(4, "big") for v in fields)
            r = (ctypes.c_ubyte * len(ram)).from_buffer(ram)
            vram = bytearray(before)
            v = (ctypes.c_ubyte * len(vram)).from_buffer(vram)
            if native(data, len(data), asset, len(asset), r, len(ram), 0, v, len(vram)) or bytes(vram) != before:
                raise ValueError("Unverified transfer changed VRAM")
            if not native(data, len(data), asset, len(asset), r, len(ram), 1, v, len(vram)):
                raise ValueError("Native transfer failed")
            if bytes(vram) != after:
                mismatch = next(i for i, (a, b) in enumerate(zip(vram, after)) if a != b)
                raise ValueError(f"Native transfer differs at {mismatch:#x}: {vram[mismatch]:02x} vs {after[mismatch]:02x}")
            print(f"PASS: TITL load allocator_return={allocation} offsets={offsets:08x}")


if __name__ == "__main__":
    main()
