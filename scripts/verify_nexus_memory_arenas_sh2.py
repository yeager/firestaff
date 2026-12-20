#!/usr/bin/env python3
"""Compare the native arena prefix with the original SH instructions."""
import argparse
import ctypes
from pathlib import Path
import shutil
import subprocess
import tempfile

from verify_nexus_title_vdp2_init_sh2 import ASSEMBLY, LINKER, DM_HASH, digest


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("--scratch", type=Path, required=True)
    parser.add_argument("--qemu", default="qemu-sh4eb")
    args = parser.parse_args()
    dm = args.dm.resolve(strict=True)
    if digest(dm.read_bytes()) != DM_HASH:
        raise ValueError("Retail source identity differs")
    qemu = shutil.which(args.qemu)
    if not qemu:
        raise FileNotFoundError(args.qemu)
    root = Path(__file__).resolve().parents[1]
    with tempfile.TemporaryDirectory(prefix="nexus-arenas-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "l.ld").write_text(LINKER)
        subprocess.run(["cc", "-shared", "-fPIC", "-I", str(root / "include"),
                        str(root / "src/nexus/nexus_v1_memory_arenas.c"),
                        "-o", str(work / "native.so")], check=True)
        native = ctypes.CDLL(str(work / "native.so")).nexus_v1_memory_arenas_initialize
        native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
                           ctypes.c_size_t] + [ctypes.c_uint32] * 4
        native.restype = ctypes.c_int
        for a, n, b, m in [(0x200000, 0x48000, 0x280000, 0x28000),
                           (0x201000, 0x12347, 0x2a0000, 0x10000)]:
            seed = """    mov.l seed_word,r0
    mov.l low_base,r1
    mov.l r0,@r1
    mov.l r0,@(4,r1)
    mov.l high_base,r1
    mov.l r0,@r1
    mov.l r0,@(4,r1)
    mov.l globals,r1
    mov #5,r2
seed_globals:
    mov.l r0,@r1
    add #4,r1
    dt r2
    bf seed_globals
"""
            dump = """    mov #4,r3
    mov #1,r4
    mov.l low_dump,r5
    mov.l ram_size,r6
    trapa #0x13
    mov #4,r3
    mov #1,r4
    mov.l ram_base,r5
    mov.l ram_size,r6
    trapa #0x13
    mov #1,r3
    mov #0,r4
    trapa #0x11
"""
            asm = ASSEMBLY.replace("@ZOOM_QUOTIENT@", "0x10000")
            for label, value in [("low_base", a), ("low_size", n),
                                 ("high_base", b), ("high_size", m)]:
                old = next(line for line in asm.splitlines() if line.startswith(label + ":"))
                asm = asm.replace(old, f"{label}: .long {value}")
            asm = asm.replace("    mov.l memory_init,r1", seed + "    mov.l memory_init,r1", 1)
            asm = asm.replace("    mov.l vblank_wait,r1", dump + "    mov.l vblank_wait,r1", 1)
            asm = asm.replace('.section .ram,"awx"', """seed_word: .long 0x5a5a5a5a
globals: .long 0x060798bc
low_dump: .long 0x00200000
.section .ram,"awx" """)
            (work / "h.s").write_text(asm)
            subprocess.run(["sh4-linux-gnu-as", "-big", "-o", "h.o", "h.s"], cwd=work, check=True)
            subprocess.run(["sh4-linux-gnu-ld", "-EB", "-T", "l.ld", "-o", "h", "h.o"],
                           cwd=work, check=True, stderr=subprocess.DEVNULL)
            original = subprocess.run([qemu, "./h"], cwd=work, check=True,
                                      capture_output=True, timeout=20).stdout
            if len(original) != 0x200000:
                raise ValueError("Unexpected capture size")
            low = bytearray(0x100000)
            high = bytearray(0x100000)
            for base in (a, b):
                offset = base - 0x200000
                low[offset:offset+8] = b"\x5a" * 8
            high[0x798bc:0x798d0] = b"\x5a" * 20
            low_buf = (ctypes.c_ubyte * len(low)).from_buffer(low)
            high_buf = (ctypes.c_ubyte * len(high)).from_buffer(high)
            before_low, before_high = bytes(low), bytes(high)
            if native(low_buf, len(low), high_buf, len(high), a, n, a, m):
                raise ValueError("Overlapping arenas were accepted")
            if bytes(low) != before_low or bytes(high) != before_high:
                raise ValueError("Rejected initialization changed memory")
            if not native(low_buf, len(low), high_buf, len(high), a, n, b, m):
                raise ValueError("Native initialization failed")
            if low != original[:0x100000] or high[0x798bc:0x798d0] != original[0x1798bc:0x1798d0]:
                raise ValueError("Native arena prefix differs from SH")
    print("PASS: native arena prefix matches retail SH for both layouts")


if __name__ == "__main__":
    main()
