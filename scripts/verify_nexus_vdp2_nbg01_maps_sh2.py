#!/usr/bin/env python3
"""Compare NBG0 and NBG1 map registers with the retail SH-2 routine."""
import argparse
import itertools
import os
from pathlib import Path
import random
import shutil
import subprocess
import sys
import tempfile

from verify_nexus_title_normal_display_sh2 import harness
from verify_nexus_title_vdp2_init_sh2 import DM_HASH, LINKER, digest


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", nargs="?", type=Path, default=os.environ.get("FIRESTAFF_NEXUS_JAPANESE_DM_BIN"))
    parser.add_argument("--native-probe", type=Path, required=True)
    parser.add_argument("--scratch", type=Path, required=True)
    parser.add_argument("--qemu", default=os.environ.get("FIRESTAFF_NEXUS_SH_QEMU", "qemu-sh4eb"))
    args = parser.parse_args()
    commands = [shutil.which(x) for x in (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld")]
    if not args.dm or not all(commands):
        return 77
    import resource
    resource.setrlimit(resource.RLIMIT_CORE, (0, 0))
    dm = args.dm.resolve(strict=True)
    probe = args.native_probe.resolve(strict=True)
    if digest(dm.read_bytes()) != DM_HASH:
        raise ValueError("Retail DM.BIN identity mismatch")
    configs = []
    for a, b, c in itertools.product((0, 1, 2, 255), repeat=3):
        config = bytearray(12)
        config[1], config[2], config[6] = a, b, c
        configs.append(bytes(config))
    rng = random.Random(0x6080af8)
    configs += [bytes(rng.randrange(256) for _ in range(12)) for _ in range(16)]
    count = 0
    for layer, seed, config in itertools.product((0, 1), (0, 90, 255), configs):
        with tempfile.TemporaryDirectory(prefix="nexus-normal-maps-", dir=args.scratch) as tmp:
            work = Path(tmp).resolve()
            (work / "dm.bin").symlink_to(dm)
            stores = "    mov.l config_addr,r1\n"
            for i, value in enumerate(config):
                signed = value if value < 128 else value - 256
                stores += f"    mov #{signed},r0\n    mov.b r0,@({i},r1)\n"
            asm = harness(0x06038794, layer, seed).replace("    mov #4,r3\n", stores + "    mov #4,r3\n", 1)
            (work / "h.s").write_text(asm)
            (work / "l.ld").write_text(LINKER)
            subprocess.run([commands[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True, capture_output=True, timeout=30)
            subprocess.run([commands[2], "-EB", "-T", "l.ld", "-o", "h", "h.o"], cwd=work, check=True, capture_output=True, timeout=30)
            result = subprocess.run([commands[0], "./h"], cwd=work, check=True, capture_output=True, timeout=15).stdout
        if len(result) != 0x200000:
            raise ValueError("Unexpected SH-2 work RAM output")
        before, after = result[:0x100000], result[0x100000:]
        fields = ((0x3c, 0x952b4), (0x40 + layer * 4, 0x952b8 + layer * 4),
                  (0x42 + layer * 4, 0x952ba + layer * 4))
        registers = bytearray([0x5a] * 0x120)
        for reg, shadow in fields:
            registers[reg:reg + 2] = before[shadow:shadow + 2]
        native = subprocess.run([probe, "--nbg01-maps-probe", str(layer)], input=before + registers,
                                capture_output=True, check=True, timeout=15).stdout
        expected = bytearray(registers)
        for reg, shadow in fields:
            expected[reg:reg + 2] = after[shadow:shadow + 2]
        if native != expected:
            diff = [(hex(i), native[i], expected[i]) for i in range(len(expected)) if native[i] != expected[i]]
            raise ValueError(f"NBG{layer} maps differ for seed={seed}, config={config.hex()}: {diff}")
        count += 1
    print(f"PASS: {count} native NBG0/NBG1 map projections match retail SH-2 execution")
    return 0


if __name__ == "__main__":
    sys.exit(main())
