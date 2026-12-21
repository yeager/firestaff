#!/usr/bin/env python3
"""Compare VDP2 priority shadow writes with retail SH-2 execution."""
import argparse
import os
from pathlib import Path
import random
import shutil
import subprocess
import sys
import tempfile

from verify_nexus_title_vdp2_init_sh2 import DM_HASH, LINKER, digest
from verify_nexus_vdp2_color_ram_control_sh2 import harness as color_harness


def harness(mask, value, seed, dirty):
    code = color_harness(seed, dirty, (mask, value, 0))
    code = code.replace("shadow_addr: .long 0x06096164", "shadow_addr: .long 0x06096174")
    code = code.replace("control_addr: .long 0x060858c8", "control_addr: .long 0x06085b04")
    code = code.replace("    mov.w r0,@r1\n    mov.l dirty_addr,r1",
        """    mov #8,r2
seed_loop:
    mov.w r0,@r1
    add #2,r1
    dt r2
    bf seed_loop
    mov.l dirty_addr,r1""", 1)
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
        print("Retail DM.BIN, QEMU and SH binutils are required")
        return 77
    dm = args.dm.resolve(strict=True)
    if digest(dm.read_bytes()) != DM_HASH:
        raise ValueError("Retail source identity differs")
    rng = random.Random(0x6085b04)
    masks = [0, 0xffff, 0x4013c] + [1 << i for i in range(16)]
    masks += [rng.getrandbits(19) for _ in range(16)]
    with tempfile.TemporaryDirectory(prefix="nexus-priority-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        for mask in masks:
            for value, seed, dirty in ((0, 0, 0), (7, 0x5aa5, 0x0040), (255, 0xffff, 0x1234)):
                (work / "h.s").write_text(harness(mask, value, seed, dirty))
                subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True, capture_output=True, timeout=30)
                subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"], cwd=work, check=True, capture_output=True, timeout=30)
                raw = subprocess.check_output([tools[0], "./h"], cwd=work, timeout=15)
                if len(raw) != 0x200000:
                    raise ValueError("Unexpected SH work RAM output")
                before, after = raw[:0x100000], raw[0x100000:]
                native = subprocess.check_output([str(args.native_probe.resolve()), "--priority-probe",
                                                  hex(mask), str(value)], input=before, timeout=15)
                if native[:0xfe000] != after[:0xfe000]:
                    diff = [hex(i) for i in range(0xfe000) if native[i] != after[i]]
                    raise ValueError(f"Priority differs mask={mask:x} value={value}: {diff[:20]}")
    print(f"PASS: {len(masks) * 3} native priority cases match retail SH execution")
    return 0


if __name__ == "__main__":
    sys.exit(main())
