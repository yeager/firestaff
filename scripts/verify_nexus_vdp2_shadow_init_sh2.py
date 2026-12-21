#!/usr/bin/env python3
"""Compare the native VDP2 shadow initializer with retail SH-2 instructions.

The harness maps work RAM and executes 06085060 after the retail memory
initializer. Diagnostic seeds exercise reserved bytes and the dirty flag.
"""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from verify_nexus_title_vdp2_init_sh2 import ASSEMBLY, DM_HASH, LINKER

WRITE = """    mov #4,r3
    mov #1,r4
    mov.l shadow_addr,r5
    mov #1,r6
    shll8 r6
    trapa #0x13
    mov #4,r3
    mov #1,r4
    mov.l dirty_addr,r5
    mov #2,r6
    trapa #0x13
"""


def harness(seed, dirty):
    code = ASSEMBLY.split("    mov.l vblank_wait,r1", 1)[0]
    if seed:
        code += """    mov.l shadow_addr,r1
    mov.w seed_word,r0
    mov #0,r2
    mov #1,r3
    shll8 r3
    shlr r3
seed_loop:
    mov.w r0,@r1
    add #2,r1
    dt r3
    bf seed_loop
"""
    if dirty is not None:
        code += f"""    mov.l dirty_addr,r1
    mov #{dirty},r0
    mov.w r0,@r1
"""
    code += """    mov.l reset_addr,r1
    jsr @r1
    nop
""" + WRITE + """    mov #1,r3
    mov #0,r4
    trapa #0x11
    .align 2
shadow_addr: .long 0x06095274
dirty_addr: .long 0x06097404
reset_addr: .long 0x06085060
seed_word: .word 0x5a5a
    .align 2
"""
    # Retain the common memory initializer's literal pool and RAM mapping.
    code += ASSEMBLY[ASSEMBLY.index(".align 2\nstack_top:"):].replace("@ZOOM_QUOTIENT@", "0")
    return code


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", nargs="?", type=Path, default=os.environ.get("FIRESTAFF_NEXUS_JAPANESE_DM_BIN"))
    parser.add_argument("--scratch", type=Path, required=True)
    parser.add_argument("--native-probe", type=Path, required=True)
    parser.add_argument("--qemu", default=os.environ.get("FIRESTAFF_NEXUS_SH_QEMU", "qemu-sh4eb"))
    args = parser.parse_args()
    if not args.dm:
        print("Nexus retail DM.BIN not configured")
        return 77
    dm = args.dm.resolve(strict=True)
    data = dm.read_bytes()
    if len(data) != 555144 or hashlib.sha256(data).hexdigest() != DM_HASH:
        raise ValueError("Retail DM.BIN identity mismatch")
    tools = [shutil.which(x) for x in (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld")]
    if not all(tools):
        print("QEMU and SH binutils are required")
        return 77
    with tempfile.TemporaryDirectory(prefix="nexus-shadow-", dir=args.scratch) as directory:
        work = Path(directory)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        for seed, dirty in ((False, None), (True, 0), (True, 2)):
            (work / "harness.s").write_text(harness(seed, dirty))
            subprocess.run([tools[1], "-big", "-o", "harness.o", "harness.s"], cwd=work, check=True, timeout=30)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "harness", "harness.o"], cwd=work, check=True, timeout=30)
            expected = subprocess.check_output([tools[0], "./harness"], cwd=work, timeout=15)
            if len(expected) != 258:
                raise ValueError("Unexpected SH output")
            # Obtain the actual initialized input by skipping the reset call.
            source = harness(seed, dirty).replace("    jsr @r1\n    nop\n" + WRITE,
                                                  "    nop\n    nop\n" + WRITE, 1)
            (work / "harness.s").write_text(source)
            subprocess.run([tools[1], "-big", "-o", "harness.o", "harness.s"], cwd=work, check=True, timeout=30)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "harness", "harness.o"], cwd=work, check=True, timeout=30)
            initial = subprocess.check_output([tools[0], "./harness"], cwd=work, timeout=15)
            actual = subprocess.check_output([str(args.native_probe.resolve()), "--shadow-init-probe"],
                                             input=initial, timeout=15)
            if actual != expected:
                offsets = [hex(i) for i, (a, b) in enumerate(zip(actual, expected)) if a != b]
                raise ValueError(f"Native shadow differs from retail at {offsets}")
    print("PASS: native VDP2 shadow initialization matches retail SH execution in three cases")
    return 0


if __name__ == "__main__":
    sys.exit(main())
