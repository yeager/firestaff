#!/usr/bin/env python3
"""Compare the platform texture upload and back table with retail SH-2 code."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from verify_nexus_platform_prs3_sh2 import harness
from verify_nexus_title_vdp2_init_sh2 import DM_HASH, LINKER, digest
from verify_nexus_vdp2_color_ram_control_sh2 import DUMP

VRAM = """    mov #4,r3
    mov #1,r4
    mov.l vram,r5
    mov.l vram_size,r6
    trapa #0x13
"""


def upload_harness():
    code = harness()
    code = code.replace(DUMP, """    mov.l vram,r1
    mov.l vram_words,r2
    mov #-1,r0
    seed_vram:
    mov.l r0,@r1
    add #4,r1
    dt r2
    bf seed_vram
""" + DUMP + VRAM + """    mov.l texture_dest,r4
    mov.l destination,r5
    mov.l texture_size,r6
    mov.l copy_fn,r1
    jsr @r1
    nop
    mov.l back,r4
    mov.l texture_size,r5
    mov #0,r6
    mov.l fill_fn,r1
    jsr @r1
    nop
    mov.l back_fn,r1
    jsr @r1
    nop
""" + DUMP + VRAM)
    code = code.replace("header: .long", """vram: .long 0x25e00000
vram_size: .long 0x80000
vram_words: .long 0x20000
texture_size: .long 0x1000
copy_fn: .long 0x06041f6c
fill_fn: .long 0x06027cb0
back_fn: .long 0x06023e52
back: .long 0x25e7c000
header: .long""")
    # The decode destination is in work RAM. The copy destination is VRAM.
    code = code.replace("destination: .long 0x060d0000",
                        "destination: .long 0x060d0000\ntexture_dest: .long 0x25e7e000")
    return code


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
        raise ValueError("Retail source identity differs")
    with tempfile.TemporaryDirectory(prefix="nexus-platform-texture-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        (work / "h.s").write_text(upload_harness())
        subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True, capture_output=True, timeout=30)
        subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"], cwd=work, check=True, capture_output=True, timeout=30)
        raw = subprocess.check_output([tools[0], "./h"], cwd=work, timeout=15)
        size = 0x180000
        if len(raw) != 2 * size:
            raise ValueError(f"Unexpected SH output size {len(raw)}")
        before, after = raw[:size], raw[size:]
        native = subprocess.check_output([str(args.native_probe.resolve()), "--platform-texture-probe"],
                                         input=before, timeout=15)
        if native[:0xfe000] != after[:0xfe000] or native[0x100000:] != after[0x100000:]:
            ram_diff = [hex(i) for i in range(0xfe000) if native[i] != after[i]]
            vram_diff = [hex(i) for i in range(0x80000) if native[0x100000+i] != after[0x100000+i]]
            raise ValueError(f"Texture differs: RAM {ram_diff[:20]}, VRAM {vram_diff[:20]}")
    print("PASS: platform texture and back table match retail SH execution")
    return 0


if __name__ == "__main__":
    sys.exit(main())
