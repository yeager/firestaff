#!/usr/bin/env python3
"""Check the title sprite animation against retail SH instructions."""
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
    descriptors = bytearray()
    for i, (active, index, countdown) in enumerate(((1, 0, 1), (1, 4, 2),
                                                   (0, 12, 1), (1, 74, 1))):
        descriptors += bytes((active, index)) + countdown.to_bytes(2, "big")
        descriptors += (0x06098000 + 16*i).to_bytes(4, "big")
        descriptors += (0x06098100 + 16*i).to_bytes(4, "big")
    payload = descriptors + bytes(range(64)) + bytes([0x5a])*64
    asm = harness(0x0603ebf0, 0, 90)
    asm = asm.replace("    mov #4,r3", """    mov.l sprite_data_ptr,r1
    mov.l sprite_desc,r2
    mov #12,r3
sprite_desc_loop:
    mov.l @r1+,r0
    mov.l r0,@r2
    add #4,r2
    dt r3
    bf sprite_desc_loop
    mov.l sprite_src,r2
    mov #16,r3
sprite_src_loop:
    mov.l @r1+,r0
    mov.l r0,@r2
    add #4,r2
    dt r3
    bf sprite_src_loop
    mov.l sprite_dst,r2
    mov #16,r3
sprite_dst_loop:
    mov.l @r1+,r0
    mov.l r0,@r2
    add #4,r2
    dt r3
    bf sprite_dst_loop
    mov #4,r3""", 1)
    asm = asm.replace('.section .ram,"awx"', """    .align 2
sprite_data: .incbin "sprites.bin"
    .align 2
sprite_data_ptr: .long sprite_data
sprite_desc: .long 0x06082694
sprite_src: .long 0x06098000
sprite_dst: .long 0x06098100
.section .ram,"awx" """)
    with tempfile.TemporaryDirectory(prefix="nexus-sprite-tick-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "sprites.bin").write_bytes(payload)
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
    for i in range(4):
        desc = 0x82694 + 12*i
        if not expected[desc]:
            continue
        count = (int.from_bytes(expected[desc+2:desc+4], "big") - 1) & 0xffff
        expected[desc+2:desc+4] = count.to_bytes(2, "big")
        if count:
            continue
        expected[desc+2:desc+4] = (3).to_bytes(2, "big")
        src = int.from_bytes(expected[desc+4:desc+8], "big") - 0x06000000
        dst = int.from_bytes(expected[desc+8:desc+12], "big") - 0x06000000
        expected[desc+4:desc+8] = (src + 0x06000008).to_bytes(4, "big")
        expected[dst:dst+8] = expected[src:src+8]
        index = (expected[desc+1] + 4) & 255
        expected[desc+1] = index
        if 75 < index < 128:
            expected[desc] = 0
    if expected[:0xfe000] != after[:0xfe000]:
        diff = [hex(i) for i in range(0xfe000) if expected[i] != after[i]]
        raise ValueError(f"Unexpected stores: {diff[:20]}")
    print("PASS: original sprite tick, active, delayed, inactive and completed descriptors")


if __name__ == "__main__":
    main()
