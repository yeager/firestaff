#!/usr/bin/env python3
"""Compare the bounded scene shade setup with the retail SH-2 prefix."""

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
    with tempfile.TemporaryDirectory(prefix="nexus-shade-setup-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        (work / "native.c").write_text(
            '#include "nexus_v1_scene_depth_bucket.h"\n'
            '__attribute__((visibility("default"))) int run(uint8_t *r, size_t n, int v) '
            '{ return nexus_v1_scene_render_prepare_shade(r,n,v); }\n')
        subprocess.run([tools[3], "-shared", "-fPIC", "-fvisibility=hidden",
                        "-ffunction-sections", "-Wl,--gc-sections", "-I", str(root / "include"),
                        str(work / "native.c"), str(root / "src/nexus/nexus_v1_scene_depth_bucket.c"),
                        "-o", str(work / "native.so")], check=True)
        native = ctypes.CDLL(str(work / "native.so")).run
        native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int]
        native.restype = ctypes.c_int
        for pending, selector in ((0, 0), (1, 0), (1, 1)):
            # Replace the continuation at 06089516 with a branch to the
            # original epilogue at 06089564. The prefix executes unchanged.
            writes = [(0x6089516, 0xa0250009), (0x60951b0, pending),
                      (0x6095204, selector), (0x6097108, 0x060b0000),
                      (0x609710c, 0x060b2000), (0x6097104, 32), (0x6095234, 0x18140000),
                      (0x6095244, 0x18740000), (0x60968b8, 0x12345678)]
            setup = "".join(f"    mov.l addr_{i},r1\n    mov.l value_{i},r0\n"
                            "    mov.l r0,@r1\n" for i in range(len(writes)))
            literals = "".join(f"addr_{i}: .long {addr:#x}\nvalue_{i}: .long {value:#x}\n"
                               for i, (addr, value) in enumerate(writes))
            asm = ASSEMBLY.replace("@PENDING@", "0").replace(
                "entry: .long 0x06024248", "entry: .long 0x060894d0")
            asm = asm.replace("    mov #4,r3", setup + "    mov #4,r3", 1)
            asm = asm.replace(".section .ram", "    .align 2\n" + literals + ".section .ram", 1)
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
            if native(ram, len(before), 0) or bytes(ram) != before:
                raise ValueError("Unverified call changed RAM")
            if native(ram, len(before) - 1, 1) or bytes(ram) != before:
                raise ValueError("Invalid RAM size changed RAM")
            if pending:
                ram[0x95204:0x95208] = (2).to_bytes(4, "big")
                invalid = bytes(ram)
                if native(ram, len(before), 1) or bytes(ram) != invalid:
                    raise ValueError("Invalid selector changed RAM")
                ram[0x95204:0x95208] = selector.to_bytes(4, "big")
            if not native(ram, len(before), 1) or bytes(ram)[:0xfe000] != after[:0xfe000]:
                raise ValueError(f"Shade setup differs for {pending=}, {selector=}")
            print(f"PASS: shade setup {pending=}, {selector=}")


if __name__ == "__main__":
    main()
