#!/usr/bin/env python3
"""Compare the retail CD status caller with supplied driver results."""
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


def status_harness(first, second):
    source = harness(0).replace("entry: .long 0x060388a0", "entry: .long 0x0601e780")
    setup = """    mov.l driver,r1
    mov.l patch_code,r0
    mov.l r0,@r1
    mov.l patch_nops,r0
    mov.l r0,@(4,r1)
    mov.l stub_address,r0
    mov.l r0,@(8,r1)
    mov.l logger,r1
    mov.l return_code,r0
    mov.l r0,@r1
    mov.l counter,r1
    mov #0,r0
    mov.l r0,@r1
"""
    source = source.replace(DUMP, setup + DUMP, 1).replace("    mov #3,r4", "    nop")
    source = source.replace("pattern: .long 0x25e7c000", """driver: .long 0x06040bbc
patch_code: .long 0xd001402b
patch_nops: .long 0x00090009
stub_address: .long status_stub
logger: .long 0x06024084
return_code: .long 0x000b0009
counter: .long 0x00200000
pattern: .long 0x25e7c000""")
    stub = f"""    .align 2
status_stub:
    mov.l stub_counter,r1
    mov.l @r1,r2
    tst r2,r2
    bf second_call
    mov #1,r2
    mov.l r2,@r1
    mov.l first_value,r0
    rts
    nop
second_call:
    mov.l second_value,r0
    rts
    nop
    .align 2
stub_counter: .long 0x00200000
first_value: .long {first & 0xffffffff:#x}
second_value: .long {second & 0xffffffff:#x}
"""
    return source.replace('.section .ram,"awx"', stub + '.section .ram,"awx"')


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
    with tempfile.TemporaryDirectory(prefix="nexus-cd-status-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        for first, second in ((0, 0), (0, 6), (1, 7), (-1, 10), (0, 1), (2, -1)):
            (work / "h.s").write_text(status_harness(first, second))
            subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True, capture_output=True)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"],
                           cwd=work, check=True, capture_output=True)
            raw = subprocess.check_output([tools[0], "./h"], cwd=work, timeout=15)
            if len(raw) != 0x200000:
                raise ValueError("Unexpected SH output")
            before, after = raw[:0x100000], raw[0x100000:]
            native = subprocess.check_output([str(args.native_probe.resolve()), "--platform-cd-status-probe",
                str(first), str(second)], input=before, timeout=15)
            if native[:0xfe000] != after[:0xfe000]:
                diff = [(hex(i), native[i], after[i]) for i in range(0xfe000) if native[i] != after[i]]
                raise ValueError(f"CD status {first}, {second} differs at {diff[:20]}")
    print("PASS: six retail CD status caller cases match")
    return 0


if __name__ == "__main__":
    sys.exit(main())
