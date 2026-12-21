#!/usr/bin/env python3
"""Compare Nexus text table binding with the retail startup routine."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from verify_nexus_platform_nbg3_sh2 import harness
from verify_nexus_platform_fixed_resources import RLOW_HASH
from verify_nexus_title_vdp2_init_sh2 import DM_HASH, LINKER, digest
from verify_nexus_vdp2_color_ram_control_sh2 import DUMP


def text_harness(seed):
    source = harness(seed).replace("entry: .long 0x060388a0", "entry: .long 0x06039378")
    setup = """    mov.l directory_slot,r1
    mov.l directory,r0
    mov.l r0,@r1
    mov.l descriptor,r1
    mov #16,r2
    mov.w seed,r0
fill_descriptor:
    mov.w r0,@r1
    add #2,r1
    dt r2
    bf fill_descriptor
"""
    source = source.replace(DUMP, setup + DUMP, 1)
    source = source.replace("    mov #3,r4", "    nop")
    source = source.replace("pattern: .long 0x25e7c000",
        "directory_slot: .long 0x060798c8\ndirectory: .long 0x060a0000\ndescriptor: .long 0x06080c98\npattern: .long 0x25e7c000")
    source = source.replace(".space 0x100000-0x10000-555144",
        '.space 0xa0000-0x10000-555144\n.incbin "rlow.bin"\n.space 0x100000-0xa0000-72332')
    return source


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dm", type=Path, default=os.environ.get("FIRESTAFF_NEXUS_JAPANESE_DM_BIN"))
    parser.add_argument("--rlow", type=Path, default=os.environ.get("FIRESTAFF_NEXUS_FIXED_RLOW"))
    parser.add_argument("--scratch", type=Path, required=True)
    parser.add_argument("--native-probe", type=Path, required=True)
    parser.add_argument("--qemu", default=os.environ.get("FIRESTAFF_NEXUS_SH_QEMU", "qemu-sh4eb"))
    args = parser.parse_args()
    tools = [shutil.which(x) for x in (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld")]
    if not args.dm or not args.rlow or not all(tools):
        return 77
    dm, rlow = args.dm.resolve(strict=True), args.rlow.resolve(strict=True)
    if digest(dm.read_bytes()) != DM_HASH or digest(rlow.read_bytes()) != RLOW_HASH:
        raise ValueError("Unexpected retail source")
    with tempfile.TemporaryDirectory(prefix="nexus-text-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "rlow.bin").symlink_to(rlow)
        (work / "link.ld").write_text(LINKER)
        for seed in (0, 0x5aa5, 0xffff, 0x1234):
            (work / "h.s").write_text(text_harness(seed))
            subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True, capture_output=True)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"],
                           cwd=work, check=True, capture_output=True)
            raw = subprocess.check_output([tools[0], "./h"], cwd=work, timeout=15)
            if len(raw) != 0x200000:
                raise ValueError("Unexpected SH output")
            before, after = raw[:0x100000], raw[0x100000:]
            native = subprocess.check_output([str(args.native_probe.resolve()), "--platform-text-probe"],
                                             input=before, timeout=15)
            if native[:0xfe000] != after[:0xfe000]:
                diff = [(hex(i), native[i], after[i]) for i in range(0xfe000) if native[i] != after[i]]
                raise ValueError(f"TEXT seed {seed:x} differs at {diff[:20]}")
    print("PASS: four retail TEXT and TABL binding cases match")
    return 0


if __name__ == "__main__":
    sys.exit(main())
