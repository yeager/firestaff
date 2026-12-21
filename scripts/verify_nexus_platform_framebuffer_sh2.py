#!/usr/bin/env python3
"""Compare VDP1 framebuffer interrupt completion with retail SH-2 code."""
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


def interrupt_harness(wait_flag, edsr, pending):
    source = harness(0)
    setup = f"""    mov.l mode_addr,r1
    mov #2,r0
    mov.w r0,@r1
    mov.l wait_addr,r1
    mov #{wait_flag},r0
    mov.l r0,@r1
    mov.l request_addr,r1
    mov #{int(not pending)},r0
    mov.l r0,@r1
    mov.l pending_addr,r1
    mov #{int(pending)},r0
    mov.l r0,@r1
    mov.l operation_addr,r1
    mov #{2 if pending else 0},r0
    mov.l r0,@r1
    mov.l edsr_addr,r1
    mov #{edsr},r0
    mov.w r0,@r1
    mov.l fbcr_addr,r1
    mov.w sentinel,r0
    mov.w r0,@r1
"""
    source = source.replace(DUMP, setup + DUMP, 1)
    source = source.replace("entry: .long 0x060388a0", "entry: .long 0x06086ffc")
    source = source.replace("    mov #3,r4\n" + DUMP, "    nop\n" + DUMP)
    source = source.replace(DUMP + "    mov #1,r3", DUMP + """    mov #4,r3
    mov #1,r4
    mov.l fbcr_addr,r5
    mov #2,r6
    trapa #0x13
    mov #1,r3""")
    source = source.replace("pattern: .long", """mode_addr: .long 0x06097424
wait_addr: .long 0x0609747c
request_addr: .long 0x06097434
pending_addr: .long 0x06097438
operation_addr: .long 0x060967fc
edsr_addr: .long 0x25d00010
fbcr_addr: .long 0x25d00002
sentinel: .word 0x55aa
    .align 2
pattern: .long""")
    return source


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
    with tempfile.TemporaryDirectory(prefix="nexus-fb-irq-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        for wait_flag, edsr, pending in ((0, 0, False), (1, 0, False), (1, 2, False),
                (1, 0, True), (1, 2, True), (0, 2, True)):
            (work / "h.s").write_text(interrupt_harness(wait_flag, edsr, pending))
            subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True, capture_output=True)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"],
                           cwd=work, check=True, capture_output=True)
            raw = subprocess.check_output([tools[0], "./h"], cwd=work, timeout=15)
            if len(raw) != 0x200000 + 2:
                raise ValueError(f"Unexpected SH output size {len(raw)}")
            native = subprocess.check_output([str(args.native_probe.resolve()), "--platform-framebuffer-probe",
                str(edsr)], input=raw[:0x100000], timeout=15)
            if (wait_flag, edsr, pending) == (1, 0, False):
                waiting = native[:0x100000]
                if int.from_bytes(waiting[0x97438:0x9743c], "big") != 1:
                    raise ValueError("Missing pending VDP1 end flag")
                resumed = subprocess.check_output(
                    [str(args.native_probe.resolve()), "--platform-framebuffer-probe", "2"],
                    input=waiting, timeout=15)
                if (int.from_bytes(resumed[0x97438:0x9743c], "big") or
                    int.from_bytes(resumed[0x967fc:0x96800], "big") or
                    int.from_bytes(resumed[-2:], "big") !=
                        (int.from_bytes(waiting[0x972be:0x972c0], "big") | 3)):
                    raise ValueError("Deferred VDP1 completion differs")
            after = raw[0x100000:]
            indices = list(range(0xfe000)) + [0x100000, 0x100001]
            diff = [(hex(i), native[i], after[i]) for i in indices if native[i] != after[i]]
            if diff:
                raise ValueError(f"Framebuffer {wait_flag}/{edsr}/{pending} differs at {diff[:20]}")
    print("PASS: six retail framebuffer interrupt cases match")
    return 0


if __name__ == "__main__":
    sys.exit(main())
