#!/usr/bin/env python3
"""Compare raw platform palette bus writes with retail SH-2 execution."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from verify_nexus_platform_palette_sh2 import harness
from verify_nexus_title_vdp2_init_sh2 import DM_HASH, LINKER, digest
from verify_nexus_vdp2_color_ram_control_sh2 import DUMP

APERTURE = """    mov #4,r3
    mov #1,r4
    mov.l aperture_addr,r5
    mov.l aperture_size,r6
    trapa #0x13
"""


def upload_harness(mode, bank):
    code = harness("alternating" if mode == 2 else None)
    a = code.index("    mov.l upload_fn,r1")
    b = code.index("    mov.l end_patch,r1", a)
    code = code[:a] + code[b:]
    a = code.index("    mov.l dirty,r1")
    b = code.index(DUMP, a)
    code = code[:a] + f"""    mov.l mode_addr,r1
    mov.w mode_word,r0
    mov.w r0,@r1
    mov.l bank_addr,r1
    mov.w bank_word,r0
    mov.w r0,@r1
""" + code[b:]
    if mode == 2:
        code = code.replace(DUMP, """    mov.l table,r1
    mov #16,r2
seed_upload:
    mov r2,r0
    and #1,r0
    mov.w r0,@r1
    add #2,r1
    dt r2
    bf seed_upload
""" + DUMP, 1)
    code = code.replace(DUMP, DUMP + APERTURE)
    code = code.replace("    mov.l trace_end,r1\n    mov.l r9,@r1\n", "")
    code = code.replace(".section .ram,", f"""mode_addr: .long 0x06095286
bank_addr: .long 0x06096168
aperture_addr: .long 0x25f00000
aperture_size: .long 0x3000
mode_word: .word {mode << 12}
bank_word: .word {bank << 12}
.section .ram,""")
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
    with tempfile.TemporaryDirectory(prefix="nexus-palette-upload-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        for mode, bank in ((0, 0), (0, 7), (1, 3), (2, 4), (3, 1)):
            (work / "h.s").write_text(upload_harness(mode, bank))
            subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True, capture_output=True, timeout=30)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"], cwd=work, check=True, capture_output=True, timeout=30)
            raw = subprocess.check_output([tools[0], "./h"], cwd=work, timeout=15)
            size = 0x100000 + 0x3000
            if len(raw) != size * 2:
                raise ValueError(f"Unexpected SH output size {len(raw)}")
            before, after = raw[:size], raw[size:]
            native = subprocess.check_output([str(args.native_probe.resolve()), "--platform-palette-upload-probe"],
                                             input=before, timeout=15)
            if native != after[0x100000:]:
                diff = [hex(i) for i in range(len(native)) if native[i] != after[0x100000+i]]
                raise ValueError(f"Palette bus writes differ for mode={mode} bank={bank}: {diff[:20]}")
    print("PASS: five retail palette bus write cases match")
    return 0


if __name__ == "__main__":
    sys.exit(main())
