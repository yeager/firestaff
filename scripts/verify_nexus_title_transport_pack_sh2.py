#!/usr/bin/env python3
"""Compare the title transport packer with the retail SH-2 routine."""
import argparse
import ctypes
from pathlib import Path
import shutil
import subprocess
import tempfile

from verify_nexus_title_vdp2_init_sh2 import LINKER, DM_HASH, digest


HARNESS = """
.section .text
.global _start
_start:
    mov.l stack,r15
    mov.l source,r1
    mov.l queue,r2
    mov #64,r3
copy:
    mov.l @r1+,r0
    mov.l r0,@r2
    add #4,r2
    mov.l @r1+,r0
    mov.l r0,@r2
    add #4,r2
    dt r3
    bf copy
    mov.l descriptor,r4
    mov.l destination,r5
    mov.l entry,r1
    jsr @r1
    nop
    mov.l result,r1
    mov.l r0,@r1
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
source: .long fixture
queue: .long 0x060792ec
descriptor: .long 0x06090400
destination: .long 0x06090000
result: .long 0x06090404
entry: .long 0x06021582
base: .long 0x06000000
size: .long 0x00100000
fixture:
    .incbin "queue.bin"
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
    qemu, assembler, linker, cc = [
        shutil.which(x) for x in (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld", "cc")
    ]
    if not all((qemu, assembler, linker, cc)):
        raise FileNotFoundError("QEMU, SH-4 binutils and a C compiler are required")
    root = Path(__file__).resolve().parents[1]
    with tempfile.TemporaryDirectory(prefix="nexus-transport-pack-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        (work / "h.s").write_text(HARNESS)
        (work / "native.c").write_text(
            '#include "nexus_v1_title_scene_initial.h"\n'
            '__attribute__((visibility("default"))) int run(const uint8_t *d, size_t n, '
            'const uint8_t *r, size_t s, uint8_t *p, size_t c, size_t *k) { '
            'return nexus_v1_title_transport_pack(d,n,r,s,1,p,c,k); }\n'
        )
        subprocess.run([cc, "-shared", "-fPIC", "-fvisibility=hidden",
                        "-ffunction-sections", "-Wl,--gc-sections", "-I", str(root / "include"),
                        str(work / "native.c"), str(root / "src/nexus/nexus_v1_title_scene_initial.c"),
                        "-o", str(work / "native.so")], check=True)
        native = ctypes.CDLL(str(work / "native.so")).run
        native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
                           ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                           ctypes.POINTER(ctypes.c_size_t)]
        for mode in ("empty", "initial", "mixed", "full"):
            # Controlled queue states exercise the retail routine's filters.
            queue = bytearray(b"\xff" * 512)
            for i in range(64):
                entry = bytes((0, i, 3, 0x33, 32, 39, 0xff, 0xff))
                if mode == "full" or (mode == "initial" and i == 0) or (mode == "mixed" and i % 3):
                    queue[i*8:i*8+8] = entry
                if mode == "mixed" and i % 5 == 0:
                    queue[i*8+2] = 9
            (work / "queue.bin").write_bytes(queue)
            # The fixture is included by the assembler.
            subprocess.run([assembler, "-big", "-o", "h.o", "h.s"], cwd=work, check=True)
            subprocess.run([linker, "-EB", "-T", "link.ld", "-o", "h", "h.o"],
                           cwd=work, check=True, stderr=subprocess.DEVNULL)
            raw = subprocess.run([qemu, "./h"], cwd=work, capture_output=True,
                                 check=True, timeout=15).stdout
            if len(raw) != 0x100000:
                raise ValueError("Unexpected RAM dump size")
            ram = bytearray(raw)
            ram[0x792ec:0x794ec] = queue
            ram_view = (ctypes.c_ubyte * len(ram)).from_buffer(ram)
            output = (ctypes.c_ubyte * 512)()
            count = ctypes.c_size_t()
            if not native(data, len(data), ram_view, len(ram), output, 512, ctypes.byref(count)):
                raise ValueError("Native packing failed")
            expected_count = int.from_bytes(raw[0x90402:0x90404], "big")
            expected_bytes = int.from_bytes(raw[0x90404:0x90408], "big")
            if (count.value != expected_count or count.value * 8 != expected_bytes or
                    bytes(output)[:expected_bytes] != raw[0x90000:0x90000+expected_bytes]):
                raise ValueError(f"Native packing differs for {mode}")
            if count.value and native(data, len(data), ram_view, len(ram), output,
                                      expected_bytes - 1, ctypes.byref(count)):
                raise ValueError("Insufficient capacity accepted")
            print(f"PASS: {mode}, {count.value} records")


if __name__ == "__main__":
    main()
