#!/usr/bin/env python3
"""Compare the title's normal background operations with retail SH routines."""
import argparse
import ctypes
from pathlib import Path
import shutil
import subprocess
import tempfile

from verify_nexus_title_normal_display_sh2 import harness
from verify_nexus_title_vdp2_init_sh2 import LINKER, DM_HASH, digest

PROFILE_HASHES = {
    "35d111b479c41dfe8bd24ec598c250231f85fcb5500122adb451b690d1eccaad",
    # Authenticated retail title HUD capture, also used by the normal display verifier.
    "f61d104f5aff5715ef61fce7fe69d3759ae09be7a8e1a251672c3e0ced1bde39",
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("work_ram", type=Path)
    parser.add_argument("--scratch", type=Path, required=True)
    parser.add_argument("--qemu", default="qemu-sh4eb")
    args = parser.parse_args()
    dm, profile = args.dm.read_bytes(), args.work_ram.read_bytes()
    if digest(dm) != DM_HASH or digest(profile) not in PROFILE_HASHES:
        raise ValueError("Retail source or work RAM identity differs")
    tools = [shutil.which(x) for x in (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld", "cc")]
    if not all(tools):
        raise FileNotFoundError("QEMU, SH-4 binutils and a C compiler are required")
    root = Path(__file__).resolve().parents[1]
    with tempfile.TemporaryDirectory(prefix="nexus-nbg2-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(args.dm.resolve())
        (work / "link.ld").write_text(LINKER)
        (work / "profile.bin").write_bytes(profile[0x80af8:0x80b90])
        (work / "profile2.bin").write_bytes(profile[0x80b90:0x80bdc])
        (work / "native.c").write_text(
            '#include "nexus_v1_title_scene_initial.h"\n'
            '__attribute__((visibility("default"))) int run(const uint8_t *d, size_t n, '
            'uint8_t *r, size_t s, unsigned layer, int enable) { return nexus_v1_title_state2_normal_display('
            'd,n,r,s,1,enable ? NEXUS_V1_TITLE_STATE2_ENABLE_NORMAL : '
            'NEXUS_V1_TITLE_STATE2_DISABLE_NORMAL,layer); }\n')
        subprocess.run([tools[3], "-shared", "-fPIC", "-fvisibility=hidden",
                        "-ffunction-sections", "-Wl,--gc-sections", "-I", str(root / "include"),
                        str(work / "native.c"), str(root / "src/nexus/nexus_v1_title_scene_initial.c"),
                        str(root / "src/nexus/nexus_v1_vdp2_scene_compositor.c"),
                        "-o", str(work / "native.so")], check=True)
        native = ctypes.CDLL(str(work / "native.so")).run
        native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                           ctypes.c_uint, ctypes.c_int]
        for layer, enable, seed in ((l, e, s) for l in range(3) for e in (0, 1)
                                    for s in (0, 0x5a, 0xff)):
            target = 0x06038794 if enable else 0x060387f4
            asm = harness(target, layer, seed, True).replace(
                "priority_addr: .long 0x609617b", "priority_addr: .long 0x609617f").replace("profile_done:", """profile_done:
    mov.l src2,r1
    mov.l dst2,r2
    mov #19,r3
copy2:
    mov.l @r1+,r0
    mov.l r0,@r2
    add #4,r2
    dt r3
    bf copy2
    bra done2
    nop
    .align 2
src2: .long data2
dst2: .long 0x06080b90
data2: .incbin "profile2.bin"
    .align 2
done2:
""")
            (work / "h.s").write_text(asm)
            subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"],
                           cwd=work, check=True, stderr=subprocess.DEVNULL)
            run = subprocess.run([tools[0], "./h"], cwd=work, capture_output=True, timeout=15, check=True)
            if len(run.stdout) != 0x200000:
                raise ValueError("Unexpected RAM dump size")
            before, after = run.stdout[:0x100000], run.stdout[0x100000:]
            ram = (ctypes.c_ubyte * len(before)).from_buffer_copy(before)
            if not native(dm, len(dm), ram, len(before), layer, enable):
                raise ValueError("Native display operation rejected the retail profile")
            actual = bytes(ram)
            if actual[:0xfe000] != after[:0xfe000]:
                pos = next(i for i in range(0xfe000) if actual[i] != after[i])
                print([(hex(i), hex(actual[i]), hex(after[i])) for i in range(0xfe000)
                       if actual[i] != after[i]][:30])
                raise ValueError(f"Display mismatch at {pos:#x}: {actual[pos]:02x} vs {after[pos]:02x}")
            print(f"PASS: NBG{layer} enable={enable} seed={seed:02x}")


if __name__ == "__main__":
    main()
