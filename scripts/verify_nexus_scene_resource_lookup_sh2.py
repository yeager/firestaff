#!/usr/bin/env python3
"""Compare work RAM resource lookup against the retail SH routine."""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from verify_nexus_title_vdp2_init_sh2 import LINKER

HIGH_HASH = "b6b06d9914443170757416b7f4732aae1021d7f32addf4a83b618d87d0f9789d"
LOW_HASH = "335f1b2e31897f0613c6a137b31e319ec37726048b9fb482c0ce0d36a76f338e"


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
    if (hashlib.sha256(high).hexdigest() != HIGH_HASH or
            hashlib.sha256(low).hexdigest() != LOW_HASH):
        raise ValueError("Unexpected captured work RAM")
    with tempfile.TemporaryDirectory(prefix="nexus-scene-lookup-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "high.bin").symlink_to(args.high.resolve())
        (work / "low.bin").symlink_to(args.low.resolve())
        (work / "link.ld").write_text(LINKER.replace(".work (NOLOAD)", ".work"))
        for table, index in ((0, 0), (0, 1), (0, 2), (1, 0), (1, 1), (1, 2), (2, 0), (3, 0)):
            asm = f"""
.section .text
.global _start
_start:
    mov.l stack,r15
    mov.l entry,r1
    mov.l tag,r4
    mov #{index},r5
    mov #{table},r6
    jsr @r1
    nop
    mov.l result,r1
    mov.l r0,@r1
    mov #4,r3
    mov #1,r4
    mov r1,r5
    mov #4,r6
    trapa #0x13
    mov #1,r3
    mov #0,r4
    trapa #0x11
    .align 2
stack: .long 0x060fe000
entry: .long 0x060285dc
tag: .long 0x50414c54
result: .long 0x060ff000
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
            expected = subprocess.check_output([tools[0], "./h"], cwd=work, timeout=15)
            native = subprocess.check_output([str(args.native_probe.resolve()), "--resource-lookup-probe",
                str(table), str(index)], input=high + low, timeout=15)
            if len(expected) != 4 or native != expected:
                raise ValueError(f"Lookup differs for table {table}, index {index}")
    print("PASS: eight retail resource lookups across both work RAM banks match")
    return 0


if __name__ == "__main__":
    sys.exit(main())
