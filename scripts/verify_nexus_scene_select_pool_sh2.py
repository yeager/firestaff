#!/usr/bin/env python3
"""Compare the bounded VDP1 pool switch with the retail SH-2 routine."""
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
    if digest(dm.read_bytes()) != DM_HASH:
        raise ValueError("Retail source identity differs")
    tools = [shutil.which(x) for x in (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld", "cc")]
    if not all(tools):
        raise FileNotFoundError("QEMU, SH-4 binutils and a C compiler are required")
    root = Path(__file__).resolve().parents[1]
    with tempfile.TemporaryDirectory(prefix="nexus-select-pool-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        (work / "native.c").write_text(
            '#include "nexus_v1_scene_depth_bucket.h"\n'
            '__attribute__((visibility("default"))) int run(uint8_t *r, size_t n, '
            'uint8_t *v, size_t m, uint16_t a, int ok) '
            '{ return nexus_v1_scene_select_render_pool(r,n,v,m,a,ok); }\n')
        subprocess.run([tools[3], "-shared", "-fPIC", "-fvisibility=hidden",
                        "-ffunction-sections", "-Wl,--gc-sections", "-I", str(root / "include"),
                        str(work / "native.c"), str(root / "src/nexus/nexus_v1_scene_depth_bucket.c"),
                        "-o", str(work / "native.so")], check=True)
        native = ctypes.CDLL(str(work / "native.so")).run
        native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
                           ctypes.c_size_t, ctypes.c_uint16, ctypes.c_int]
        native.restype = ctypes.c_int
        for selector, argument in ((0, 0), (1, 1), (0, 0xffff)):
            writes = [(0x6095204, selector), (0x6095228, 0x25c10000),
                      (0x609522c, 0x12345678), (0x6095230, 0x060b0000),
                      (0x6095234, 0x24681357), (0x6095238, 0x25c20000),
                      (0x609523c, 0xabcd9876), (0x6095240, 0x060b2000),
                      (0x6095244, 0x43211234), (0x60951d0, 0x11112222),
                      (0x60951e4, 0x060b4000)]
            setup = "".join(f"    mov.l addr_{i},r1\n    mov.l value_{i},r0\n"
                            "    mov.l r0,@r1\n" for i in range(len(writes)))
            literals = "".join(f"addr_{i}: .long {addr:#x}\nvalue_{i}: .long {value:#x}\n"
                               for i, (addr, value) in enumerate(writes))
            asm = ASSEMBLY.replace("@PENDING@", "0").replace(
                "entry: .long 0x06024248", "entry: .long 0x06083572")
            asm = asm.replace("    mov #4,r3", setup + "    mov #4,r3", 1)
            asm = asm.replace("    mov.l entry,r1", f"    mov.l argument,r4\n    mov.l entry,r1", 1)
            asm = asm.replace("    mov #1,r3", "    mov #4,r3\n    mov #1,r4\n"
                              "    mov.l video,r5\n    mov.l video_size,r6\n    trapa #0x13\n"
                              "    mov #1,r3", 1)
            asm = asm.replace(".section .ram", "    .align 2\n" + literals +
                              f"argument: .long {argument:#x}\nvideo: .long 0x25c00000\n"
                              "video_size: .long 0x80000\n.section .ram", 1)
            (work / "h.s").write_text(asm)
            subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"],
                           cwd=work, check=True, stderr=subprocess.DEVNULL)
            raw = subprocess.run([tools[0], "./h"], cwd=work, check=True,
                                 capture_output=True, timeout=15).stdout
            if len(raw) != 0x280000:
                raise ValueError(f"Unexpected dump size {len(raw):x}")
            before, after, video = raw[:0x100000], raw[0x100000:0x200000], raw[0x200000:]
            ram = (ctypes.c_ubyte * len(before)).from_buffer_copy(before)
            vram = (ctypes.c_ubyte * 0x80000)()
            if native(ram, len(before), vram, len(vram), argument, 0) or bytes(ram) != before:
                raise ValueError("Unverified call changed RAM")
            ram[0x95204:0x95208] = (2).to_bytes(4, "big")
            invalid = bytes(ram)
            if native(ram, len(before), vram, len(vram), argument, 1) or bytes(ram) != invalid or any(vram):
                raise ValueError("Invalid selector changed memory")
            ram[0x95204:0x95208] = selector.to_bytes(4, "big")
            if not native(ram, len(before), vram, len(vram), argument, 1):
                raise ValueError("Native pool switch rejected")
            if bytes(ram)[:0xfe000] != after[:0xfe000] or bytes(vram) != video:
                differences = [hex(i) for i, (a, b) in enumerate(zip(ram, after))
                               if a != b and i < 0xfe000]
                raise ValueError(f"Pool switch differs at {differences[:20]}, "
                                 f"VRAM equal={bytes(vram) == video}")
            print(f"PASS: pool switch {selector=}, {argument=}")


if __name__ == "__main__":
    main()
