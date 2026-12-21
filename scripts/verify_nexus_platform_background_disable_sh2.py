#!/usr/bin/env python3
"""Compare the three platform background disables against retail SH-2 code."""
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


def layer_harness(seed, layer):
    source = harness(seed)
    source = source.replace("    mov #3,r4", f"    mov #{layer},r4")
    # Use the configurations created by the platform setup.
    fields = ((1, 1, 0, 0, 0, 1, 1, 0, 0),
              (1, 0, 0, 0, 0, 1, 0, 0, 0),
              (1, 0, 0, 0, 0, 1, 0, 0, 0))[layer]
    setup = ["    mov.l layer_config,r1", "    mov #0,r0", "    mov #14,r2",
             "clear_layer:", "    mov.w r0,@r1", "    add #2,r1",
             "    dt r2", "    bf clear_layer", "    mov.l layer_config,r1"]
    for i, value in enumerate(fields):
        if value:
            setup.extend([f"    mov #{value},r0", f"    mov.b r0,@({i},r1)"])
    if layer == 0:
        pattern = 0x25e00000
    elif layer == 1:
        pattern = 0x25e5c000
    else:
        pattern = 0x25e60000
    setup.extend(["    mov.l layer_pattern,r0", "    add #12,r1",
                  "    mov.l r0,@r1", "    mov.l r0,@(4,r1)",
                  "    mov.l r0,@(8,r1)", "    mov.l r0,@(12,r1)"])
    source = source.replace(DUMP, "\n".join(setup) + "\n" + DUMP, 1)
    source = source.replace("pattern: .long 0x25e7c000",
        f"pattern: .long 0x25e7c000\nlayer_config: .long {0x06080af8 + layer * 0x4c:#x}\nlayer_pattern: .long {pattern:#x}")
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
    with tempfile.TemporaryDirectory(prefix="nexus-disable-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        for layer in range(3):
            for seed in (0, 0x5aa5, 0xffff, 0x1234):
                (work / "h.s").write_text(layer_harness(seed, layer))
                subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True, capture_output=True)
                subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"],
                               cwd=work, check=True, capture_output=True)
                raw = subprocess.check_output([tools[0], "./h"], cwd=work, timeout=15)
                if len(raw) != 0x200000:
                    raise ValueError("Unexpected SH output")
                before, after = raw[:0x100000], raw[0x100000:]
                native = subprocess.check_output([str(args.native_probe.resolve()),
                    "--platform-disable-probe", str(layer)], input=before, timeout=15)
                if native[:0xfe000] != after[:0xfe000]:
                    diff = [(hex(i), native[i], after[i]) for i in range(0xfe000) if native[i] != after[i]]
                    raise ValueError(f"NBG{layer} seed {seed:x} differs at {diff[:20]}")
    print("PASS: twelve retail NBG0–2 disable cases match")
    return 0


if __name__ == "__main__":
    sys.exit(main())
