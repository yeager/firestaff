#!/usr/bin/env python3
"""Compare the title sound request table with the retail SH routines."""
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
    with tempfile.TemporaryDirectory(prefix="nexus-sound-queue-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        (work / "native.c").write_text(
            '#include "nexus_v1_title_scene_initial.h"\n'
            '__attribute__((visibility("default"))) int append(const uint8_t *d, size_t n, '
            'uint8_t *r, size_t s, int *i) { return nexus_v1_title_sound_queue_append(d,n,r,s,1,'
            '0x86,0x10104,0,1,i); }\n'
            '__attribute__((visibility("default"))) int contains(const uint8_t *d, size_t n, '
            'uint8_t *r, size_t s, unsigned c, int *v) '
            '{ return nexus_v1_title_sound_queue_contains(d,n,r,s,1,c,v); }\n')
        subprocess.run([tools[3], "-shared", "-fPIC", "-fvisibility=hidden",
                        "-ffunction-sections", "-Wl,--gc-sections", "-I", str(root / "include"),
                        str(work / "native.c"), str(root / "src/nexus/nexus_v1_title_scene_initial.c"),
                        "-o", str(work / "native.so")], check=True)
        lib = ctypes.CDLL(str(work / "native.so"))
        lib.append.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
                               ctypes.c_size_t, ctypes.POINTER(ctypes.c_int)]
        lib.contains.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
                                 ctypes.c_size_t, ctypes.c_uint, ctypes.POINTER(ctypes.c_int)]
        for slot in (0, 31, 63, -1):
            setup = """
    mov.l queue,r1
    mov #-123,r0
    mov #64,r2
fillqueue:
    mov.b r0,@r1
    add #8,r1
    dt r2
    bf fillqueue
"""
            if slot >= 0:
                setup += "    mov.l freeentry,r1\n    mov #0,r0\n    mov.b r0,@r1\n"
            asm = ASSEMBLY.replace("@PENDING@", "0")
            asm = asm.replace("    mov #4,r3", setup + "    mov #4,r3", 1)
            asm = asm.replace("entry: .long 0x06024248", "entry: .long 0x0602d650")
            asm = asm.replace("    mov.l entry,r1\n    jsr @r1\n    nop", """
    mov.l command,r4
    mov.l argument,r5
    mov #0,r6
    mov #1,r7
    mov.l entry,r1
    jsr @r1
    nop
    mov.l results,r1
    mov.l r0,@r1
    mov.l command,r4
    mov.l query,r1
    jsr @r1
    nop
    mov.l results,r1
    mov.l r0,@(4,r1)
    mov #-123,r4
    mov.l query,r1
    jsr @r1
    nop
    mov.l results,r1
    mov.l r0,@(8,r1)
""")
            constants = f"""
    .align 2
queue: .long 0x06079b50
freeentry: .long {0x06079b50 + max(slot, 0) * 8:#x}
command: .long 0x86
argument: .long 0x10104
query: .long 0x0602dae0
results: .long 0x060f1000
"""
            asm = asm.replace('.section .ram,"awx"', constants + '.section .ram,"awx"')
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
            index = ctypes.c_int(-2)
            if not lib.append(data, len(data), ram, len(before), ctypes.byref(index)) or index.value != slot:
                raise ValueError("Unexpected native queue slot")
            if bytes(ram)[0x79b50:0x79d50] != after[0x79b50:0x79d50]:
                raise ValueError("Queue differs from retail SH")
            for command, offset in ((0x86, 0xf1004), (0x85, 0xf1008)):
                found = ctypes.c_int(-1)
                if not lib.contains(data, len(data), ram, len(before), command, ctypes.byref(found)):
                    raise ValueError("Native query failed")
                if found.value != int.from_bytes(after[offset:offset+4], "big"):
                    raise ValueError("Query differs from retail SH")
            print(f"PASS: sound queue slot={slot}")


if __name__ == "__main__":
    main()
