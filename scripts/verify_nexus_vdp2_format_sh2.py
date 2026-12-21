#!/usr/bin/env python3
"""Shared retail SH-2 comparison for normal background format projections."""
import argparse
import os
import random
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from verify_nexus_title_normal_display_sh2 import harness
from verify_nexus_title_vdp2_init_sh2 import DM_HASH, LINKER, digest


def main(layer):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", nargs="?", type=Path, default=os.environ.get("FIRESTAFF_NEXUS_JAPANESE_DM_BIN"))
    parser.add_argument("--native-probe", type=Path, required=True)
    parser.add_argument("--scratch", type=Path, required=True)
    parser.add_argument("--qemu", default=os.environ.get("FIRESTAFF_NEXUS_SH_QEMU", "qemu-sh4eb"))
    args = parser.parse_args()
    if not args.dm:
        print("Nexus retail DM.BIN not configured")
        return 77
    dm = args.dm.resolve(strict=True)
    probe = args.native_probe.resolve(strict=True)
    if digest(dm.read_bytes()) != DM_HASH:
        raise ValueError("Retail DM.BIN identity mismatch")
    commands = [shutil.which(x) for x in (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld")]
    if not all(commands):
        print("QEMU and SH-4 binutils are required")
        return 77
    try:
        import resource
    except ImportError:
        resource = None
    if resource:
        resource.setrlimit(resource.RLIMIT_CORE, (0, 0))
    cases = [bytes(12), bytes([1] * 12), bytes([255] * 12),
             bytes((0, 1, 0, 3, 3, 7, 1, 0, 1, 0, 0x2a, 0xfe))]
    # Exercise each source bit independently, including bits the retail
    # formatter discards. Uniform inputs alone can hide overlapping fields.
    for index in range(12):
        for bit in range(8):
            config = bytearray(12)
            config[index] = 1 << bit
            cases.append(bytes(config))
    rng = random.Random(0x6080b90)
    for _ in range(32):
        cases.append(bytes(rng.randrange(256) for _ in range(12)))
    trials = [(seed, config, (0, 0)) for seed in (0, 90, 255) for config in cases]
    trials += [(seed, config, flags) for seed in (0, 90, 255)
               for config in cases[:4] for flags in ((1, 0), (0, 1), (1, 1), (2, 1))]
    for seed, config, flags in trials:
        with tempfile.TemporaryDirectory(prefix=f"nexus-nbg{layer}-", dir=args.scratch) as tmp:
            work = Path(tmp).resolve()
            (work / "dm.bin").symlink_to(dm)
            asm = harness(0x06038794, layer, seed)
            stores = "    mov.l config_addr,r1\n"
            for index, value in enumerate(config):
                signed = value if value < 128 else value - 256
                stores += f"    mov #{signed},r0\n    mov.b r0,@({index},r1)\n"
            stores += "    mov.l mode_flags,r1\n"
            for index, value in enumerate(flags):
                stores += f"    mov #{value},r0\n    mov.b r0,@({index},r1)\n"
            asm = asm.replace("    mov #4,r3\n", stores + "    mov #4,r3\n", 1)
            asm = asm.replace('.section .ram,"awx"',
                              '.align 2\nmode_flags: .long 0x06096148\n.section .ram,"awx"')
            (work / "harness.s").write_text(asm)
            (work / "link.ld").write_text(LINKER)
            subprocess.run([commands[1], "-big", "-o", "harness.o", "harness.s"],
                           cwd=work, check=True, capture_output=True, timeout=30)
            subprocess.run([commands[2], "-EB", "-T", "link.ld", "-o", "harness", "harness.o"],
                           cwd=work, check=True, capture_output=True, timeout=30)
            result = subprocess.run([commands[0], "./harness"], cwd=work,
                                    check=True, capture_output=True, timeout=15).stdout
        if len(result) != 0x200000:
            raise ValueError("Unexpected SH-2 work RAM output")
        before, after = result[:0x100000], result[0x100000:]
        registers = bytearray([0x5a] * 0x120)
        fields = (
            ((0x28, 0x952a0), (0x30, 0x952a8), (0x3a, 0x952b2)),
            ((0x28, 0x952a0), (0x32, 0x952aa), (0x3a, 0x952b2)),
            ((0x2a, 0x952a2), (0x34, 0x952ac), (0x3a, 0x952b2),
             (0x3c, 0x952b4), (0x48, 0x952c0), (0x4a, 0x952c2)),
            ((0x2a, 0x952a2), (0x36, 0x952ae), (0x3a, 0x952b2),
             (0x3c, 0x952b4), (0x4c, 0x952c4), (0x4e, 0x952c6)),
        )[layer]
        for register, shadow in fields:
            registers[register:register + 2] = before[shadow:shadow + 2]
        native = subprocess.run([probe, f"--nbg{layer}-format-probe"], input=before + registers,
                                capture_output=True, check=True, timeout=15).stdout
        expected = bytearray(registers)
        for register, shadow in fields:
            expected[register:register + 2] = after[shadow:shadow + 2]
        if native != expected:
            diff = [(hex(i), native[i], expected[i]) for i in range(len(expected))
                    if native[i] != expected[i]]
            raise ValueError(f"NBG{layer} projection differs for seed={seed}, config={config.hex()}, flags={flags}: {diff}")
    print(f"PASS: {len(trials)} native NBG{layer} projections match retail SH-2 execution")
    return 0

