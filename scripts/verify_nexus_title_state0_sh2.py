#!/usr/bin/env python3
"""Compare title state-zero direct stores and calls with retail SH-2 code."""
import argparse
import ctypes
from pathlib import Path
import shutil
import subprocess
import tempfile

import verify_nexus_title_state2_sh2 as trace
from verify_nexus_title_vdp2_init_sh2 import LINKER, DM_HASH, digest

TARGETS = ((0x06024248, 1), (0x06023080, 2), (0x06038794, 3),
           (0x0603f644, 4), (0x0603f690, 5), (0x06038d60, 6),
           (0x06038b30, 7), (0x06085e94, 8))


class Event(ctypes.Structure):
    _fields_ = [(name, ctypes.c_uint32) for name in ("call", "r4", "r5", "r6", "arguments")]


class Plan(ctypes.Structure):
    _fields_ = [("events", Event * 9), ("count", ctypes.c_size_t), ("processed", ctypes.c_int)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("--scratch", type=Path, required=True)
    parser.add_argument("--qemu", default="qemu-sh4eb")
    args = parser.parse_args()
    dm = args.dm.resolve(strict=True)
    data = dm.read_bytes()
    if digest(data) != DM_HASH:
        raise ValueError("Retail source identity differs")
    tools = [shutil.which(x) for x in (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld")]
    if not all(tools):
        raise FileNotFoundError("QEMU and SH-4 binutils are required")
    root = Path(__file__).resolve().parents[1]
    with tempfile.TemporaryDirectory(prefix="nexus-state0-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        trace.TARGETS = TARGETS
        asm = trace.harness(0, 0x1234, 1, 0x5678, 1, 0x1234)
        asm = asm.replace("entry: .long 0x060408fa", "entry: .long 0x060402c6")
        asm = asm.replace("    mov.l entry,r1\n    jmp @r1", """    mov.l zero_timer,r10
    mov.l zero_scale,r11
    mov.l zero_counter,r12
    mov #0,r13
    mov #1,r9
    mov.l entry,r1
    jmp @r1""")
        asm = asm.replace('.section .ram,"awx"',
                          'zero_timer: .long 0x06082d24\n'
                          'zero_scale: .long 0x06082d38\n'
                          'zero_counter: .long 0x06082d28\n'
                          '.section .ram,"awx"', 1)
        asm = asm.replace("    mov.l r5,@r2\n    add #4,r2\n    mov.l r2,@r1",
                          "    mov.l r5,@r2\n    add #4,r2\n"
                          "    mov.l r6,@r2\n    add #4,r2\n    mov.l r2,@r1")
        (work / "harness.s").write_text(asm)
        subprocess.run([tools[1], "-big", "-o", "harness.o", "harness.s"], cwd=work, check=True)
        subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "harness", "harness.o"],
                       cwd=work, check=True)
        raw = subprocess.run([tools[0], "./harness"], cwd=work, check=True,
                             capture_output=True, timeout=15).stdout
        if len(raw) != 0x200000:
            raise ValueError("Unexpected work RAM dump size")
        before, after = raw[:0x100000], raw[0x100000:]
        (work / "native.c").write_text(
            '#include "nexus_v1_title_scene_initial.h"\n'
            '__attribute__((visibility("default"))) int run(const uint8_t *d, size_t n, '
            'uint8_t *r, size_t s, int v, Nexus_V1_TitleState0Plan *p) { '
            'return nexus_v1_title_state0_step(d,n,r,s,v,p); }\n')
        subprocess.run(["cc", "-shared", "-fPIC", "-fvisibility=hidden", "-ffunction-sections",
                        "-Wl,--gc-sections", "-I", str(root / "include"), str(work / "native.c"),
                        str(root / "src/nexus/nexus_v1_title_scene_initial.c"),
                        "-o", str(work / "native.so")], check=True)
        native = ctypes.CDLL(str(work / "native.so")).run
        native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
                           ctypes.c_size_t, ctypes.c_int, ctypes.POINTER(Plan)]
        native.restype = ctypes.c_int
        ram = (ctypes.c_ubyte * len(before)).from_buffer_copy(before)
        plan = Plan()
        if not native(data, len(data), ram, len(before), 1, ctypes.byref(plan)) or not plan.processed:
            raise ValueError("Native state-zero step failed")
        end = int.from_bytes(after[0xf0000:0xf0004], "big") - 0x06000000
        if end != 0xf0010 + plan.count * 16:
            raise ValueError("Unexpected call count")
        ids = dict(TARGETS)
        for i in range(plan.count):
            p = 0xf0010 + i * 16
            ident, r4, r5, r6 = [int.from_bytes(after[p+j:p+j+4], "big") for j in (0, 4, 8, 12)]
            event = plan.events[i]
            if ident != ids[event.call] or (event.arguments & 1 and r4 != event.r4) or (
                    event.arguments & 2 and r5 != event.r5) or (
                    event.arguments & 4 and r6 != event.r6):
                raise ValueError(f"Call {i} differs: {(ident, r4, r5, r6)} vs "
                                 f"{(ids[event.call], event.r4, event.r5, event.r6)}")
        expected = bytearray(after[:0xf0000])
        if bytes(ram)[:0xf0000] != expected:
            diff = [hex(i) for i in range(0xf0000) if ram[i] != expected[i]]
            raise ValueError(f"RAM differs at {[(p, ram[int(p, 16)], expected[int(p, 16)]) for p in diff[:20]]}")
        print("PASS: state-zero stores and nine ordered calls match retail SH-2")


if __name__ == "__main__":
    main()
