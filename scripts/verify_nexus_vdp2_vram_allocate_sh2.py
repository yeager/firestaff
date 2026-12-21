#!/usr/bin/env python3
"""Compare platform VRAM bank allocations with retail SH-2 execution."""
import argparse
import os
from pathlib import Path
import random
import shutil
import subprocess
import sys
import tempfile

from verify_nexus_title_vdp2_init_sh2 import DM_HASH, LINKER, digest
from verify_nexus_vdp2_vram_mask_sh2 import harness as mask_harness, DUMP


def harness(mask, words, mode, request):
    code = mask_harness(mask, words)
    setup = """    mov.l mode_addr,r1
    mov.w mode_word,r0
    mov.w r0,@r1
    mov.l control_addr,r1
    mov.w control_word,r0
    mov.w r0,@r1
    mov.l extra_addr,r1
    mov.w r0,@r1
    mov.l flags_addr,r1
    mov.w r0,@r1
    mov.l dirty_seed_addr,r1
    mov #0,r0
    mov.b r0,@r1
"""
    code = code.replace(DUMP, setup + DUMP, 1)
    code = code.replace("""    mov.l mask_arg,r4
    mov.l clear_addr,r1
    jsr @r1
    nop
""", f"""    mov.l mask_arg,r4
    mov.l request_arg,r5
    mov #0,r6
    mov.l clear_addr,r1
    jsr @r1
    nop
    mov.l result_addr,r1
    mov.l r0,@r1
""")
    code = code.replace("clear_addr: .long 0x060859cc", f"""clear_addr: .long 0x060859f6
mode_addr: .long 0x06095286
control_addr: .long 0x0609616a
result_addr: .long 0x060ff800
mode_word: .word {0x8000 | (mode << 12)}
control_word: .word 0x5aa5
    .align 2
request_arg: .long {request}""")
    code = code.replace("request_arg: .long", """extra_addr: .long 0x06096168
flags_addr: .long 0x06095298
dirty_seed_addr: .long 0x060961a4
request_arg: .long""")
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
    rng = random.Random(0x60859f6)
    with tempfile.TemporaryDirectory(prefix="nexus-vram-allocate-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        for mode in range(3):
            count = 8 if mode == 1 else 4
            for mask in [1 << bit for bit in range(8, 16)] + [0x4013c]:
                for scenario in range(4):
                    words = [0] * 9
                    if scenario == 1:
                        words[0] = 0x10000
                    elif scenario == 2:
                        words[:count] = [0x10000] * count
                    elif scenario == 3:
                        words = [rng.getrandbits(32) for _ in range(9)]
                        words[3] = mask
                        words[8] = 0
                    request = 256 if mask == 0x4013c else (mask.bit_length() + scenario) % 8
                    (work / "h.s").write_text(harness(mask, words, mode, request))
                    subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True, capture_output=True, timeout=30)
                    subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"], cwd=work, check=True, capture_output=True, timeout=30)
                    raw = subprocess.check_output([tools[0], "./h"], cwd=work, timeout=15)
                    if len(raw) != 0x200000:
                        raise ValueError("Unexpected SH work RAM output")
                    before, after = raw[:0x100000], raw[0x100000:]
                    native = subprocess.check_output([str(args.native_probe.resolve()), "--vram-allocate-probe", hex(mask)],
                                                     input=before, timeout=15)
                    retail_address = int.from_bytes(after[0xff800:0xff804], "big")
                    # Exhaustion can leave the last slot offset in r0.
                    # Only addresses in the VRAM bank range denote success.
                    if retail_address < 0x25f00000:
                        retail_address = 0
                    if (len(native) != 0x100004 or native[:0xfe000] != after[:0xfe000] or
                            int.from_bytes(native[-4:], "big") != retail_address):
                        diff = [hex(i) for i in range(0xfe000) if native[i] != after[i]]
                        raise ValueError(f"Allocation differs for mode={mode} mask={mask:x} scenario={scenario}: "
                                         f"{diff[:20]} control={native[0x96168:0x9616a].hex()}/"
                                         f"{after[0x96168:0x9616a].hex()} "
                                         f"addresses={native[-4:].hex()}/{after[0xff800:0xff804].hex()}")
    print("PASS: 108 native VRAM bank allocations match retail SH execution")
    return 0


if __name__ == "__main__":
    sys.exit(main())
