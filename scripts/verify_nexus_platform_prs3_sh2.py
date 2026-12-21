#!/usr/bin/env python3
"""Compare the embedded platform PRS3 resource with retail SH-2 decoding."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from verify_nexus_title_vdp2_init_sh2 import ASSEMBLY, DM_HASH, LINKER, digest
from verify_nexus_vdp2_color_ram_control_sh2 import DUMP


def harness():
    code = ASSEMBLY.split("    mov.l vblank_wait,r1", 1)[0]
    code += """    mov.l header,r4
    mov.l destination,r5
    mov.l decode,r1
    jsr @r1
    nop
""" + DUMP + """    mov #1,r3
    mov #0,r4
    trapa #0x11
    .align 2
header: .long 0x060488f4
destination: .long 0x060d0000
decode: .long 0x06024cc2
"""
    # Retain the memory initializer's literal pool and helper routines.
    code += ASSEMBLY[ASSEMBLY.index(".align 2\nstack_top:"):]
    return code.replace("@ZOOM_QUOTIENT@", "0")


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
    with tempfile.TemporaryDirectory(prefix="nexus-platform-prs3-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        (work / "h.s").write_text(harness())
        subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True, capture_output=True, timeout=30)
        subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"], cwd=work, check=True, capture_output=True, timeout=30)
        raw = subprocess.check_output([tools[0], "./h"], cwd=work, timeout=15)
        if len(raw) != 0x100000:
            raise ValueError("Unexpected SH output")
        native = subprocess.check_output([str(args.native_probe.resolve()), "--platform-prs3-probe"],
                                         input=raw, timeout=15)
        expected = raw[0xd0000:0xd1000]
        if native != expected:
            diff = [hex(i) for i in range(min(len(native), len(expected))) if native[i] != expected[i]]
            raise ValueError(f"Platform PRS3 differs: {diff[:20]}")
    print("PASS: platform PRS3 matches retail SH decoding")
    return 0


if __name__ == "__main__":
    sys.exit(main())
