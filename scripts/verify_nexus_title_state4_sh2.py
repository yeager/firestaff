#!/usr/bin/env python3
"""Check the title state-four wait and timeout against retail SH code."""
import argparse
from pathlib import Path
import shutil
import subprocess
import tempfile

from verify_nexus_title_state12_sh2 import harness
from verify_nexus_title_vdp2_init_sh2 import LINKER, DM_HASH, digest


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("--scratch", type=Path, required=True)
    parser.add_argument("--qemu", default="qemu-sh4eb")
    args = parser.parse_args()
    dm = args.dm.resolve(strict=True)
    if digest(dm.read_bytes()) != DM_HASH:
        raise ValueError("Retail source identity differs")
    commands = [shutil.which(x) for x in
                (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld")]
    if not all(commands):
        raise FileNotFoundError("QEMU and SH-4 binutils are required")
    commands = [str(Path(x).resolve()) for x in commands]
    for timer, ticks, gate in ((0,1,0), (1799,1,1), (1800,1,0),
                               (0xffffffff,1,0), (0x80000000,0,1)):
        source = harness(timer, ticks, 0, 0, 0).replace(
            "    mov #12,r0", "    mov #4,r0", 1).replace(
            "    mov.l timeout_addr,r7",
            f"    mov.l gate_addr,r1\n    mov #{gate},r0\n    mov.l r0,@r1\n"
            "    mov.l timeout_addr,r7", 1).replace(
            "timeout_addr: .long", "gate_addr: .long 0x06082d14\ntimeout_addr: .long", 1)
        with tempfile.TemporaryDirectory(prefix="nexus-state4-", dir=args.scratch) as tmp:
            work = Path(tmp)
            (work / "dm.bin").symlink_to(dm)
            (work / "harness.s").write_text(source)
            (work / "link.ld").write_text(LINKER)
            subprocess.run([commands[1], "-big", "-o", "harness.o", "harness.s"],
                           cwd=work, check=True, timeout=30, stderr=subprocess.DEVNULL)
            subprocess.run([commands[2], "-EB", "-T", "link.ld", "-o", "harness",
                            "harness.o"], cwd=work, check=True, timeout=30,
                           stderr=subprocess.DEVNULL)
            run = subprocess.run([commands[0], "./harness"], cwd=work,
                                 capture_output=True, check=True, timeout=15)
        if len(run.stdout) != 0x200000:
            raise ValueError("Expected before and after work RAM images")
        before, after = run.stdout[:0x100000], run.stdout[0x100000:]
        expected = bytearray(before)
        total = (timer + ticks) & 0xffffffff
        expected[0x82d24:0x82d28] = total.to_bytes(4, "big")
        if 1800 < total < 0x80000000:
            expected[0x64634:0x64638] = (8).to_bytes(4, "big")
        if int.from_bytes(after[0xf0000:0xf0004], "big") != 0x060f0010:
            raise ValueError("Unexpected external call")
        if expected[:0xfe000] != after[:0xfe000]:
            diff = [hex(i) for i in range(0xfe000) if expected[i] != after[i]]
            raise ValueError(f"Unexpected stores {diff[:20]} for {(timer,ticks,gate)}")
        print(f"PASS: {(timer,ticks,gate)}")


if __name__ == "__main__":
    main()
