#!/usr/bin/env python3
"""Verify the retail state-three NBG0 scroll reset against SH-2 execution."""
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
    for dirty in (0, 1, 2, 0xffff):
        asm = harness(0x06038910, 0, 90)
        asm = asm.replace("dirty_addr: .long 0x60961a4",
                          "dirty_addr: .long 0x6097404")
        asm = asm.replace("    mov.l dirty_addr,r1\n    mov #1,r0\n    mov.b r0,@r1",
                          "    mov.l dirty_addr,r1\n    mov.w dirty_seed,r0\n    mov.w r0,@r1")
        asm = asm.replace("seed_value: .word 90",
                          f"seed_value: .word 90\ndirty_seed: .word {dirty}")
        asm = asm.replace("    mov.l target,r1\n    jsr @r1\n    mov #0,r4",
                          "    mov #0,r5\n    mov #0,r6\n    mov.l target,r1\n    jsr @r1\n    mov #0,r4")
        with tempfile.TemporaryDirectory(prefix="nexus-scroll-", dir=args.scratch) as tmp:
            work = Path(tmp)
            (work / "dm.bin").symlink_to(dm)
            (work / "harness.s").write_text(asm)
            (work / "link.ld").write_text(LINKER)
            subprocess.run([tools[1], "-big", "-o", "h.o", "harness.s"], cwd=work, check=True, timeout=30)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"], cwd=work, check=True, timeout=30)
            data = subprocess.run([tools[0], "./h"], cwd=work, capture_output=True,
                                  check=True, timeout=15).stdout
        if len(data) != 0x200000:
            raise ValueError("Unexpected work RAM size")
        before, after = data[:0x100000], data[0x100000:]
        expected = bytearray(before)
        expected[0x952e8:0x952f0] = bytes(8)
        expected[0x97400:0x97404] = (4).to_bytes(4, "big")
        # The scroll reset selects the bank without marking it dirty.
        if expected[:0xfe000] != after[:0xfe000]:
            diff = [hex(i) for i in range(0xfe000) if expected[i] != after[i]]
            raise ValueError(f"Unexpected stores for dirty={dirty}: {diff[:20]} before={before[0x97404:0x97406].hex()} after={after[0x97404:0x97406].hex()}")
        print(f"PASS: retail NBG0 scroll reset dirty={dirty}")


if __name__ == "__main__":
    main()
