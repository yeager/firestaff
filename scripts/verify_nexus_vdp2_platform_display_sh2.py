#!/usr/bin/env python3
"""Compare the retail platform display setup block with native execution."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from verify_nexus_title_vdp2_init_sh2 import DM_HASH, LINKER, digest
from verify_nexus_vdp2_start_priorities_sh2 import harness as priorities_harness
from verify_nexus_vdp2_color_ram_control_sh2 import DUMP


def harness(mode, occupied, video):
    code = priorities_harness(0x5aa5, 0x0040)
    code = code.replace("control_addr: .long 0x06037c3a", "control_addr: .long 0x06037c30")
    if video:
        code = code.replace("control_addr: .long 0x06037c30", "control_addr: .long 0x06037c2a")
    code = code.replace("patch_addr: .long 0x06037c6c", "patch_addr: .long 0x06037c76")
    setup = """    mov.l mode_addr,r1
    mov.w mode_word,r0
    mov.w r0,@r1
    mov.l slots_addr,r1
    mov #9,r2
    mov #0,r0
slot_loop:
    mov.l r0,@r1
    add #4,r1
    dt r2
    bf slot_loop
    mov.l slots_addr,r1
    mov.l occupied_word,r0
    mov.l r0,@r1
"""
    code = code.replace("    mov.l patch_addr,r1\n", setup + "    mov.l patch_addr,r1\n", 1)
    code = code.replace("patch_addr: .long", f"""mode_addr: .long 0x06095286
mode_word: .word {0x8000 | (mode << 12)}
    .align 2
slots_addr: .long 0x060961ac
occupied_word: .long {occupied:#x}
patch_addr: .long""")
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
        print("Retail DM.BIN, QEMU and SH binutils are required")
        return 77
    dm = args.dm.resolve(strict=True)
    if digest(dm.read_bytes()) != DM_HASH:
        raise ValueError("Retail source identity differs")
    with tempfile.TemporaryDirectory(prefix="nexus-platform-display-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        for video in (False, True):
            for mode in range(3):
                for occupied in (0, 0x10000, 0x4013c):
                    (work / "h.s").write_text(harness(mode, occupied, video))
                    subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True, capture_output=True, timeout=30)
                    subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"], cwd=work, check=True, capture_output=True, timeout=30)
                    raw = subprocess.check_output([tools[0], "./h"], cwd=work, timeout=15)
                    if len(raw) != 0x200000:
                        raise ValueError("Unexpected SH work RAM output")
                    before, after = raw[:0x100000], raw[0x100000:]
                    probe = "--platform-video-probe" if video else "--platform-display-probe"
                    native = subprocess.check_output([str(args.native_probe.resolve()), probe],
                                                     input=before, timeout=15)
                    if native[:0xfe000] != after[:0xfe000]:
                        diff = [hex(i) for i in range(0xfe000) if native[i] != after[i]]
                        raise ValueError(f"Platform display differs for video={video} mode={mode} slot={occupied:x}: {diff[:20]}")
    print("PASS: 18 native platform display and video setups match retail SH execution")
    return 0


if __name__ == "__main__":
    sys.exit(main())
