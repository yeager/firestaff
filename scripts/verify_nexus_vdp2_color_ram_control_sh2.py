#!/usr/bin/env python3
"""Compare the VDP2 color RAM control shadow with retail SH-2 execution."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from verify_nexus_title_vdp2_init_sh2 import ASSEMBLY, DM_HASH, LINKER, digest

DUMP = """    mov #4,r3
    mov #1,r4
    mov.l ram_base,r5
    mov.l ram_size,r6
    trapa #0x13
"""


def harness(seed, dirty, args):
    code = ASSEMBLY.split("    mov.l vblank_wait,r1", 1)[0]
    code += """    mov.l shadow_addr,r1
    mov.w seed_word,r0
    mov.w r0,@r1
    mov.l dirty_addr,r1
    mov.w dirty_word,r0
    mov.w r0,@r1
""" + DUMP
    code += """    mov.l mode_arg,r4
    mov.l offset_arg,r5
    mov.l entry_arg,r6
    mov.l control_addr,r1
    jsr @r1
    nop
""" + DUMP + """    mov #1,r3
    mov #0,r4
    trapa #0x11
    .align 2
shadow_addr: .long 0x06096164
dirty_addr: .long 0x060961a4
control_addr: .long 0x060858c8
"""
    code += f"""mode_arg: .long {args[0]}
offset_arg: .long {args[1]}
entry_arg: .long {args[2]}
seed_word: .word {seed}
dirty_word: .word {dirty}
"""
    return code + ASSEMBLY[ASSEMBLY.index(".align 2\nstack_top:"):].replace("@ZOOM_QUOTIENT@", "0")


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
    cases = [(0, 0, (6, 1, 1)), (0xffff, 0x1234, (6, 1, 1)),
             (0x5aa5, 0x0040, (0, 0, 0)), (0x5aa5, 0x0001, (255, 255, 255))]
    cases += [(0x5aa5, 0, tuple((1 << bit) if j == field else 0 for j in range(3)))
              for field in range(3) for bit in range(8)]
    with tempfile.TemporaryDirectory(prefix="nexus-color-ram-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        for seed, dirty, values in cases:
            (work / "h.s").write_text(harness(seed, dirty, values))
            subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True, capture_output=True, timeout=30)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"], cwd=work, check=True, capture_output=True, timeout=30)
            raw = subprocess.check_output([tools[0], "./h"], cwd=work, timeout=15)
            if len(raw) != 0x200000:
                raise ValueError("Unexpected SH work RAM output")
            before, after = raw[:0x100000], raw[0x100000:]
            native = subprocess.check_output([str(args.native_probe.resolve()), "--color-ram-control-probe",
                                              *map(str, values)], input=before, timeout=15)
            # The SH harness's call stack is outside the game state.
            if native[:0xfe000] != after[:0xfe000]:
                diff = [(hex(i), native[i], after[i]) for i in range(0xfe000)
                        if native[i] != after[i]]
                raise ValueError(f"Color RAM control differs for {seed:x}/{dirty:x}/{values}: {diff[:20]}")
    print(f"PASS: {len(cases)} native color RAM control cases match retail SH execution")
    return 0


if __name__ == "__main__":
    sys.exit(main())
