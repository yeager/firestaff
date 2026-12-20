#!/usr/bin/env python3
"""Compare the title's state-six fade transition with retail SH."""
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
    with tempfile.TemporaryDirectory(prefix="nexus-state6-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        (work / "native.c").write_text(
            '#include "nexus_v1_title_scene_initial.h"\n'
            '__attribute__((visibility("default"))) int run(const uint8_t *d, size_t n, '
            'uint8_t *r, size_t s, int *p) { return nexus_v1_title_state6_step(d,n,r,s,1,p); }\n')
        subprocess.run([tools[3], "-shared", "-fPIC", "-fvisibility=hidden",
                        "-ffunction-sections", "-Wl,--gc-sections", "-I", str(root / "include"),
                        str(work / "native.c"), str(root / "src/nexus/nexus_v1_title_scene_initial.c"),
                        "-o", str(work / "native.so")], check=True)
        native = ctypes.CDLL(str(work / "native.so")).run
        native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
                           ctypes.c_size_t, ctypes.POINTER(ctypes.c_int)]
        for fade, count, outer in ((0, 0, 0), (0, 1, 2), (0, 2, 0),
                                   (1, 2, 0), (0, 0xffffffff, 2), (0xffff, 3, 0)):
            fields = ((0x06082d18, 6), (0x0607987c, count), (0x06064634, outer),
                      (0x0604be24, 0), (0x060797ac, 0x1234))
            setup = ""
            for i in range(len(fields)):
                setup += f"    mov.l setup_addr{i},r1\n    mov.l setup_val{i},r0\n    mov.l r0,@r1\n"
            setup += """
    mov.l setup_fadeaddr,r1
    mov.w setup_fadevalue,r0
    mov.w r0,@r1
    bra setup_done
    nop
    .align 2
setup_fadeaddr: .long 0x06080af6
setup_rts: .word 0x000b
"""
            setup += f"setup_fadevalue: .word {fade}\n    .align 2\n"
            for i, (address, value) in enumerate(fields):
                setup += f"setup_addr{i}: .long {address:#x}\nsetup_val{i}: .long {value:#x}\n"
            setup += "setup_done:\n"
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
    mov #0,r13
    mov #6,r4
    mov.l entry7,r1
    jmp @r1
    nop
    .align 2
wrapperptr: .long wrapper
stateaddr: .long 0x06082d18
entry7: .long 0x060401da
    .align 2
"""
            asm = asm.replace('.section .ram,"awx"', wrapper + '.section .ram,"awx"')
            (work / "h.s").write_text(asm)
            subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"],
                           cwd=work, check=True, stderr=subprocess.DEVNULL)
            run = subprocess.run([tools[0], "./h"], cwd=work, capture_output=True, timeout=15, check=True)
            if len(run.stdout) != 0x200000:
                raise ValueError("Unexpected RAM dump size")
            before, after = run.stdout[:0x100000], run.stdout[0x100000:]
            ram = (ctypes.c_ubyte * len(before)).from_buffer_copy(before)
            processed = ctypes.c_int(-1)
            if not native(data, len(data), ram, len(before), ctypes.byref(processed)) or not processed.value:
                raise ValueError("Native state six failed")
            actual = bytes(ram)
            if actual[:0xfe000] != after[:0xfe000]:
                pos = next(i for i in range(0xfe000) if actual[i] != after[i])
                diffs = [(hex(i), hex(actual[i]), hex(after[i])) for i in range(0xfe000)
                         if actual[i] != after[i]][:24]
                print("Differences", diffs)
                raise ValueError(f"State six mismatch at {pos:#x}: {actual[pos]:02x} vs {after[pos]:02x}")
            print(f"PASS: state 6 fade={fade} count={count} outer={outer}")



if __name__ == "__main__":
    main()
