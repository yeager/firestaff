#!/usr/bin/env python3
"""Verify the retail state-three VDP2 color control call."""
import argparse
from pathlib import Path
import shutil
import subprocess
import tempfile

from verify_nexus_title_normal_display_sh2 import harness
from verify_nexus_title_vdp2_init_sh2 import DM_HASH, LINKER, digest


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("--scratch", type=Path, required=True)
    parser.add_argument("--qemu", default="qemu-sh4eb")
    args = parser.parse_args()
    dm = args.dm.resolve(strict=True)
    if digest(dm.read_bytes()) != DM_HASH:
        raise ValueError("Retail source identity differs")
    tools = [shutil.which(x) for x in
             (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld")]
    if not all(tools):
        raise FileNotFoundError("QEMU and SH binutils are required")
    for seed in (0, 0xffff, 0x5aa5):
        asm = harness(0x06085e94, 0, 90)
        asm = asm.replace("    mov #4,r3", """    mov.l control_a,r1
    mov.w control_seed,r0
    mov.w r0,@r1
    mov.l control_b,r1
    mov.w control_seed,r0
    mov.w r0,@r1
    mov #4,r3""", 1)
        asm = asm.replace("    mov.l target,r1\n    jsr @r1\n    mov #0,r4",
                          """    mov.w control_arg,r4
    mov #0,r5
    mov #0,r6
    mov.l target,r1
    jsr @r1
    nop""")
        asm = asm.replace('.section .ram,"awx"', f"""    .align 2
control_a: .long 0x06096170
control_b: .long 0x06096182
control_seed: .word {seed}
control_arg: .word 0x104
.section .ram,"awx" """)
        with tempfile.TemporaryDirectory(prefix="nexus-color-control-", dir=args.scratch) as tmp:
            work = Path(tmp)
            (work / "dm.bin").symlink_to(dm)
            (work / "harness.s").write_text(asm)
            (work / "link.ld").write_text(LINKER)
            subprocess.run([tools[1], "-big", "-o", "h.o", "harness.s"], cwd=work, check=True, timeout=30)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"], cwd=work, check=True, timeout=30)
            data = subprocess.run([tools[0], "./h"], cwd=work, capture_output=True,
                                  check=True, timeout=15).stdout
        if len(data) != 0x200000:
            raise ValueError("Unexpected capture size")
        before, after = data[:0x100000], data[0x100000:]
        expected = bytearray(before)
        value = (seed & ~0x300 & ~0x40) | 0x41
        expected[0x96170:0x96172] = value.to_bytes(2, "big")
        expected[0x96182:0x96184] = (seed & 0xff00).to_bytes(2, "big")
        expected[0x961a4] |= 0x98
        if expected[:0xfe000] != after[:0xfe000]:
            diff = [hex(i) for i in range(0xfe000) if expected[i] != after[i]]
            raise ValueError(f"Unexpected stores for {seed:x}: {[(x, expected[int(x,16)], after[int(x,16)]) for x in diff[:20]]}")
        print(f"PASS: retail VDP2 color control seed={seed:04x}")


if __name__ == "__main__":
    main()
