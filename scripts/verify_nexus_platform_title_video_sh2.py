#!/usr/bin/env python3
"""Compare the title video setup and VDP1 writes with retail SH-2 execution."""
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


def title_harness(seed):
    source = harness(seed)
    calls = """    mov.l tvmr,r1
    mov #0,r4
    mov #0,r5
    jsr @r1
    mov #0,r6
    mov.l video,r1
    jsr @r1
    mov #0,r4
    mov.l window,r1
    jsr @r1
    mov #-1,r4
    mov.l clear_a,r1
    mov #0,r0
    mov.l r0,@r1
    mov.l clear_b,r1
    mov.l r0,@r1
    mov.l entry,r1
    jsr @r1
    mov #3,r4
"""
    source = source.replace("    mov.l entry,r1\n    jsr @r1\n    mov #3,r4\n", calls)
    extra_dump = """    mov #4,r3
    mov #1,r4
    mov.l vdp1,r5
    mov #12,r6
    trapa #0x13
"""
    source = source.replace(DUMP + "    mov #1,r3", DUMP + extra_dump + "    mov #1,r3")
    source = source.replace("pattern: .long", """tvmr: .long 0x06083282
video: .long 0x0608329c
window: .long 0x06083288
clear_a: .long 0x0604be1c
clear_b: .long 0x0604be24
vdp1: .long 0x25d00000
pattern: .long""")
    # Set the clock table and the longword used to derive the erase bounds.
    setup = """    mov.l clock_table,r1
    mov #16,r2
    mov.w seed,r0
fill_clock:
    mov.w r0,@r1
    add #2,r1
    add #17,r0
    dt r2
    bf fill_clock
    mov.l last_addr,r1
    mov.w seed,r0
    mov.w r0,@r1
"""
    source = source.replace(DUMP, setup + DUMP, 1)
    source = source.replace("pattern: .long", """clock_table: .long 0x06097490
last_addr: .long 0x060972b6
pattern: .long""")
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
    with tempfile.TemporaryDirectory(prefix="nexus-title-video-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        for seed in (0, 0x1234, 0x5aa5, 0xffff, 0x8000):
            (work / "h.s").write_text(title_harness(seed))
            subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True, capture_output=True)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"],
                           cwd=work, check=True, capture_output=True)
            raw = subprocess.check_output([tools[0], "./h"], cwd=work, timeout=15)
            if len(raw) != 0x200000 + 12:
                raise ValueError(f"Unexpected SH output size {len(raw)}")
            before, after = raw[:0x100000], raw[0x100000:]
            native = subprocess.check_output([str(args.native_probe.resolve()), "--platform-title-video-probe"],
                                             input=before, timeout=15)
            if len(native) != len(after):
                raise ValueError("Unexpected native output size")
            # The SH harness replaces the blocking wait with an immediate return.
            # Its pending flag is tested independently by the framebuffer regression.
            indices = [i for i in range(0xfe000) if not 0x97434 <= i < 0x97438]
            indices += list(range(0x100000, 0x10000c))
            diff = [(hex(i), native[i], after[i]) for i in indices if native[i] != after[i]]
            if diff:
                raise ValueError(f"Title video {seed:x} differs at {diff[:30]}")
    print("PASS: five retail title video cases match")
    return 0


if __name__ == "__main__":
    sys.exit(main())
