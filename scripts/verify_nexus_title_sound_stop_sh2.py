#!/usr/bin/env python3
"""Verify the retail state-three sound-command cancellation."""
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
    for seed in (0x85, 0x42, 0xff):
        asm = harness(0x0602da98, 0, 90)
        asm = asm.replace("    mov #4,r3", """    mov.l queue_start,r1
    mov #64,r2
    mov.w queue_seed,r0
queue_loop:
    mov.b r0,@r1
    add #8,r1
    dt r2
    bf queue_loop
    mov #4,r3""", 1)
        asm = asm.replace("    mov.l target,r1\n    jsr @r1\n    mov #0,r4",
                          """    mov #-123,r4
    mov #0,r5
    mov #0,r6
    mov.l target,r1
    jsr @r1
    nop""")
        asm = asm.replace('.section .ram,"awx"', f"""    .align 2
queue_start: .long 0x06079b50
queue_seed: .word {seed}
.section .ram,"awx" """)
        with tempfile.TemporaryDirectory(prefix="nexus-sound-stop-", dir=args.scratch) as tmp:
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
        for i in range(64):
            offset = 0x79b50 + i * 8
            if expected[offset] == 0x85:
                expected[offset] = 0
        if expected[:0xfe000] != after[:0xfe000]:
            diff = [hex(i) for i in range(0xfe000) if expected[i] != after[i]]
            raise ValueError(f"Unexpected stores for {seed:x}: {diff[:20]}")
        print(f"PASS: retail sound cancellation seed={seed:02x}")


if __name__ == "__main__":
    main()
