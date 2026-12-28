#!/usr/bin/env python3
"""Compare the title's color-ratio shadow writes with retail SH-2."""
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
    parser.add_argument("--state3", action="store_true", help="verify the zero-ratio title transition")
    args = parser.parse_args()
    dm = args.dm.resolve(strict=True)
    data = dm.read_bytes()
    if digest(data) != DM_HASH:
        raise ValueError("Retail source identity differs")
    tools = [shutil.which(x) for x in (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld", "cc")]
    if not all(tools):
        raise FileNotFoundError("QEMU, SH-4 binutils and a C compiler are required")
    root = Path(__file__).resolve().parents[1]
    with tempfile.TemporaryDirectory(prefix="nexus-color-ratio-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        function = "nexus_v1_title_state3_color_control" if args.state3 else "nexus_v1_title_initial_color_ratio"
        ratio = 0 if args.state3 else 31
        (work / "native.c").write_text(
            '#include "nexus_v1_title_scene_initial.h"\n'
            '__attribute__((visibility("default"))) int run(const uint8_t *d, size_t n, '
            f'uint8_t *r, size_t s, int v) {{ return {function}(d,n,r,s,v); }}\n')
        subprocess.run([tools[3], "-shared", "-fPIC", "-fvisibility=hidden",
                        "-ffunction-sections", "-Wl,--gc-sections", "-I", str(root / "include"),
                        str(work / "native.c"), str(root / "src/nexus/nexus_v1_title_scene_initial.c"),
                        "-o", str(work / "native.so")], check=True)
        native = ctypes.CDLL(str(work / "native.so")).run
        native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
                           ctypes.c_size_t, ctypes.c_int]
        native.restype = ctypes.c_int
        for seed in (0, 0xabcdef12, 0xffffffff):
            addresses = (0x6096170, 0x6096182, 0x609618a, 0x60961a4)
            setup = "".join(f"    mov.l ratio_{i},r1\n    mov.l ratio_seed,r0\n"
                            "    mov.l r0,@r1\n" for i in range(len(addresses)))
            asm = ASSEMBLY.replace("@PENDING@", "0").replace("entry: .long 0x06024248",
                                                                       "entry: .long 0x06085e94")
            asm = asm.replace("    mov #4,r3", setup +
                f"    mov.l ratio_mask,r4\n    mov #{ratio},r5\n    mov #4,r3", 1)
            literals = "".join(f"ratio_{i}: .long {a:#x}\n" for i, a in enumerate(addresses))
            asm = asm.replace(".section .ram", "    .align 2\n" + literals +
                f"ratio_seed: .long {seed:#x}\nratio_mask: .long 0x104\n.section .ram", 1)
            # Restore the call arguments after the initial RAM dump.
            asm = asm.replace("    mov.l entry,r1\n    jsr @r1",
                f"    mov.l ratio_mask,r4\n    mov #{ratio},r5\n    mov.l entry,r1\n    jsr @r1")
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
            if native(data, len(data), ram, len(before), 0) or bytes(ram) != before:
                raise ValueError("Unverified call changed RAM")
            if not native(data, len(data), ram, len(before), 1) or bytes(ram)[:0xfe000] != after[:0xfe000]:
                raise ValueError("Color ratio differs from retail SH")
            print(f"PASS: color ratio seed={seed:08x}")


if __name__ == "__main__":
    main()
