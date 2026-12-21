#!/usr/bin/env python3
"""Compare platform PALT binding with the retail instructions and captured RAM."""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from verify_nexus_scene_resource_lookup_sh2 import HIGH_HASH, LOW_HASH
from verify_nexus_title_vdp2_init_sh2 import LINKER
from verify_nexus_vdp2_color_ram_control_sh2 import DUMP


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--high", type=Path, default=os.environ.get("FIRESTAFF_NEXUS_SCENE_LOOKUP_HIGH"))
    parser.add_argument("--low", type=Path, default=os.environ.get("FIRESTAFF_NEXUS_SCENE_LOOKUP_LOW"))
    parser.add_argument("--scratch", type=Path, required=True)
    parser.add_argument("--native-probe", type=Path, required=True)
    parser.add_argument("--qemu", default=os.environ.get("FIRESTAFF_NEXUS_SH_QEMU", "qemu-sh4eb"))
    args = parser.parse_args()
    tools = [shutil.which(x) for x in (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld")]
    if not args.high or not args.low or not all(tools):
        return 77
    high, low = args.high.read_bytes(), args.low.read_bytes()
    if hashlib.sha256(high).hexdigest() != HIGH_HASH or hashlib.sha256(low).hexdigest() != LOW_HASH:
        raise ValueError("Unexpected captured work RAM")
    with tempfile.TemporaryDirectory(prefix="nexus-platform-palette-bind-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "high.bin").symlink_to(args.high.resolve())
        (work / "low.bin").symlink_to(args.low.resolve())
        (work / "link.ld").write_text(LINKER.replace(".work (NOLOAD)", ".work"))
        asm = """ .section .text
.global _start
_start:
    mov.l stack,r15
    mov.l patch,r1
    mov.w jump,r0
    mov.w r0,@r1
    mov #9,r0
    mov.w r0,@(2,r1)
""" + DUMP + """    mov.l continuation,r8
    mov.l lookup,r1
    mov.l tag,r4
    mov #1,r6
    mov.l entry,r2
    jmp @r2
    nop
after_block:
""" + DUMP + """    mov #1,r3
    mov #0,r4
    trapa #0x11
    .align 2
stack: .long 0x060fe000
patch: .long 0x06038014
jump: .word 0x482b
    .align 2
continuation: .long after_block
lookup: .long 0x060285dc
tag: .long 0x50414c54
entry: .long 0x06037fd8
ram_base: .long 0x06000000
ram_size: .long 0x100000
.section .ram,"awx"
.incbin "high.bin"
.section .work,"aw",@progbits
.incbin "low.bin"
.section .hardware,"aw",@nobits
.space 0x400000
"""
        (work / "h.s").write_text(asm)
        subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True, capture_output=True)
        subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"],
                       cwd=work, check=True, capture_output=True)
        raw = subprocess.check_output([tools[0], "./h"], cwd=work, timeout=15)
        if len(raw) != 0x200000:
            raise ValueError("Unexpected SH output")
        before, after = raw[:0x100000], raw[0x100000:]
        native = subprocess.check_output([str(args.native_probe.resolve()), "--platform-palette-bind-probe"],
                                         input=before + low, timeout=15)
        if native[:0xfd000] != after[:0xfd000]:
            diff = [hex(i) for i in range(0xfd000) if native[i] != after[i]]
            raise ValueError(f"Platform palette binding differs at {diff[:20]}")
        invalid = bytearray(before)
        invalid[0x798c8:0x798cc] = bytes(4)
        result = subprocess.run([str(args.native_probe.resolve()), "--platform-palette-bind-probe"],
                                input=invalid + low, capture_output=True, timeout=15)
        if result.returncode == 0 or result.stdout:
            raise ValueError("Missing palette table was accepted")
    print("PASS: retail platform palette binding and missing-table rejection match")
    return 0


if __name__ == "__main__":
    sys.exit(main())
