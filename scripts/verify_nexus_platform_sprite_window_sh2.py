#!/usr/bin/env python3
"""Compare the startup sprite window reset with retail SH-2 execution."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from verify_nexus_platform_nbg3_sh2 import harness
from verify_nexus_title_vdp2_init_sh2 import DM_HASH, LINKER, digest
from verify_nexus_vdp2_color_ram_control_sh2 import DUMP


def window_harness(seed):
    source = harness(seed).replace("entry: .long 0x060388a0", "entry: .long 0x06038a24")
    setup = """    mov.l window,r1
    mov #8,r2
    mov.w seed,r0
fill_window:
    mov.w r0,@r1
    add #2,r1
    dt r2
    bf fill_window
"""
    source = source.replace(DUMP, setup + DUMP, 1)
    source = source.replace("    mov #3,r4", "    mov #0,r4\n    mov #0,r5\n    mov #0,r6")
    source = source.replace("pattern: .long 0x25e7c000",
                            "window: .long 0x06096192\npattern: .long 0x25e7c000")
    return source


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", nargs="?", type=Path, default=os.environ.get("FIRESTAFF_NEXUS_JAPANESE_DM_BIN"))
    parser.add_argument("--scratch", type=Path, required=True)
    parser.add_argument("--native-probe", type=Path, required=True)
    parser.add_argument("--qemu", default=os.environ.get("FIRESTAFF_NEXUS_SH_QEMU", "qemu-sh4eb"))
    args = parser.parse_args()
    tools = [shutil.which(x) for x in (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld")]
    if not args.dm or not all(tools):
        return 77
    dm = args.dm.resolve(strict=True)
    if digest(dm.read_bytes()) != DM_HASH:
        raise ValueError("Unexpected retail program")
    with tempfile.TemporaryDirectory(prefix="nexus-window-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        for seed in (0, 0x5aa5, 0xffff, 0x1234):
            (work / "h.s").write_text(window_harness(seed))
            subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True, capture_output=True)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"],
                           cwd=work, check=True, capture_output=True)
            raw = subprocess.check_output([tools[0], "./h"], cwd=work, timeout=15)
            if len(raw) != 0x200000:
                raise ValueError("Unexpected SH output")
            before, after = raw[:0x100000], raw[0x100000:]
            native = subprocess.check_output([str(args.native_probe.resolve()), "--platform-sprite-window-probe"],
                                             input=before, timeout=15)
            if native[:0xfe000] != after[:0xfe000]:
                diff = [(hex(i), native[i], after[i]) for i in range(0xfe000) if native[i] != after[i]]
                raise ValueError(f"Sprite window seed {seed:x} differs at {diff[:20]}")
    print("PASS: four retail sprite window reset cases match")
    return 0


if __name__ == "__main__":
    sys.exit(main())
