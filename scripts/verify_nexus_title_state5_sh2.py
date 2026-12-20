#!/usr/bin/env python3
"""Compare the bounded state-five transition with retail SH instructions."""
import argparse
import ctypes
from pathlib import Path
import shutil
import subprocess
import tempfile

from verify_nexus_title_event_queue_reset_sh2 import ASSEMBLY
from verify_nexus_title_vdp2_init_sh2 import LINKER, DM_HASH, digest
from verify_nexus_title_display_sh2 import PROFILE_HASH


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("work_ram", type=Path)
    parser.add_argument("--scratch", type=Path, required=True)
    parser.add_argument("--qemu", default="qemu-sh4eb")
    args = parser.parse_args()
    dm = args.dm.resolve(strict=True)
    data = dm.read_bytes()
    profile = args.work_ram.read_bytes()
    if digest(data) != DM_HASH or digest(profile) != PROFILE_HASH:
        raise ValueError("Retail source identity differs")
    tools = [shutil.which(x) for x in (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld", "cc")]
    if not all(tools):
        raise FileNotFoundError("QEMU, SH-4 binutils and a C compiler are required")
    root = Path(__file__).resolve().parents[1]
    with tempfile.TemporaryDirectory(prefix="nexus-state5-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "profile.bin").write_bytes(profile[0x80af8:0x80bdc])
        (work / "link.ld").write_text(LINKER)
        (work / "native.c").write_text(
            '#include "nexus_v1_title_scene_initial.h"\n'
            'static const unsigned calls[] = {0x060289dc,0x06027342};\n'
            'static int effect(void *c, const Nexus_V1_TitleState0Event *e, uint8_t *r, size_t n) '
            '{ int *i=c; (void)r; (void)n; if (*i>=2 || e->call!=calls[*i]) return 0; '
            '++*i; return 1; }\n'
            '__attribute__((visibility("default"))) int run(const uint8_t *d, size_t n, '
            'uint8_t *r, size_t s, int *p) { int i=0; int ok='
            'nexus_v1_title_state5_step(d,n,r,s,1,p,effect,&i); '
            'return ok && (i==0 || i==2); }\n')
        subprocess.run([tools[3], "-shared", "-fPIC", "-fvisibility=hidden",
                        "-ffunction-sections", "-Wl,--gc-sections", "-I", str(root / "include"),
                        str(work / "native.c"), str(root / "src/nexus/nexus_v1_title_scene_initial.c"),
                        "-o", str(work / "native.so")], check=True)
        native = ctypes.CDLL(str(work / "native.so")).run
        native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
                           ctypes.c_size_t, ctypes.POINTER(ctypes.c_int)]
        for fade in (0, 1, 0xffff):
            setup = ""
            for address in (0x060289dc, 0x06027342):
                setup += (f"    mov.l patch_{address:x},r1\n    mov.w rtsword,r0\n"
                          "    mov.w r0,@r1\n    add #2,r1\n    mov #9,r0\n    mov.w r0,@r1\n")
            setup += """
    mov.l stateaddr,r1
    mov #5,r0
    mov.l r0,@r1
    mov.l fadeaddr,r1
    mov.w fadevalue,r0
    mov.w r0,@r1
    mov.l serviceaddr,r1
    mov #0,r0
    mov.l r0,@r1
    mov.l profileptr,r1
    mov.l profiledst,r2
    mov #57,r3
copyprofile:
    mov.l @r1+,r0
    mov.l r0,@r2
    add #4,r2
    dt r3
    bf copyprofile
"""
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
    mov #1,r9
    mov.l displayfn,r8
    mov.l entry5,r1
    jmp @r1
    nop
    .align 2
wrapperptr: .long wrapper
stateaddr: .long 0x06082d18
fadeaddr: .long 0x06080af6
serviceaddr: .long 0x0604be24
displayfn: .long 0x06038794
profileptr: .long profiledata
profiledst: .long 0x06080af8
entry5: .long 0x06040394
rtsword: .word 0x000b
fadevalue: .word @FADE@
    .align 2
"""
            wrapper = wrapper.replace("@FADE@", str(fade))
            for address in (0x060289dc, 0x06027342):
                wrapper += f"patch_{address:x}: .long {address:#x}\n"
            wrapper += '    .align 2\nprofiledata: .incbin "profile.bin"\n    .align 2\n'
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
                raise ValueError("Native state five failed")
            actual = bytes(ram)
            if actual[:0xfe000] != after[:0xfe000]:
                pos = next(i for i in range(0xfe000) if actual[i] != after[i])
                print([(hex(i), hex(actual[i]), hex(after[i])) for i in range(0xfe000)
                       if actual[i] != after[i]][:40])
                raise ValueError(f"State five mismatch at {pos:#x}: {actual[pos]:02x} vs {after[pos]:02x}")
            print(f"PASS: state 5 fade={fade}")


if __name__ == "__main__":
    main()
