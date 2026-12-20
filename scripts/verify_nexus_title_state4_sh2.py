#!/usr/bin/env python3
"""Check the title state-four wait and timeout against retail SH code."""
import argparse
import ctypes
from pathlib import Path
import shutil
import subprocess
import tempfile

from verify_nexus_title_state12_sh2 import harness
from verify_nexus_title_vdp2_init_sh2 import LINKER, DM_HASH, digest


def build_native(work, compiler):
    root = Path(__file__).resolve().parents[1]
    (work / "native.c").write_text(
        '#include "nexus_v1_title_scene_initial.h"\n'
        '__attribute__((visibility("default"))) int run(const uint8_t *d, size_t n, '
        'uint8_t *r, size_t s, uint32_t t, int *p) { '
        'return nexus_v1_title_state4_step(d,n,r,s,1,t,p); }\n')
    subprocess.run([compiler, "-shared", "-fPIC", "-fvisibility=hidden",
                    "-ffunction-sections", "-Wl,--gc-sections", "-I", str(root / "include"),
                    "native.c", str(root / "src/nexus/nexus_v1_title_scene_initial.c"),
                    "-o", "native.so"], cwd=work, check=True)
    native = ctypes.CDLL(str(work / "native.so")).run
    native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                       ctypes.c_uint32, ctypes.POINTER(ctypes.c_int)]
    native.restype = ctypes.c_int
    return native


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
                (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld", "cc")]
    if not all(commands):
        raise FileNotFoundError("QEMU and SH-4 binutils are required")
    commands = [str(Path(x).resolve()) for x in commands]
    for state, timer, ticks in ((4,0,1), (4,1799,1), (4,1800,1),
                                (4,0xffffffff,1), (4,0x80000000,0)):
        source = harness(timer, ticks, 0, 0, 0).replace(
            "    mov #12,r0", f"    mov #{state},r0", 1)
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
            native = build_native(work, commands[3])
            native_ram = ctypes.create_string_buffer(run.stdout[:0x100000], 0x100000)
            dm_bytes = ctypes.create_string_buffer(dm.read_bytes())
            processed = ctypes.c_int(-1)
            if not native(dm_bytes, dm.stat().st_size, native_ram, 0x100000, ticks,
                          ctypes.byref(processed)) or processed.value != (state == 4):
                raise ValueError(f"Native state-four step rejected {(state,timer,ticks)}")
            inactive = ctypes.create_string_buffer(run.stdout[:0x100000], 0x100000)
            inactive[0x82d1b] = b"\x0d"
            original = inactive.raw
            if not native(dm_bytes, dm.stat().st_size, inactive, 0x100000, ticks,
                          ctypes.byref(processed)) or processed.value or inactive.raw != original:
                raise ValueError("Native inactive state changed")
        if len(run.stdout) != 0x200000:
            raise ValueError("Expected before and after work RAM images")
        before, after = run.stdout[:0x100000], run.stdout[0x100000:]
        expected = bytearray(before)
        total = (timer + ticks) & 0xffffffff
        if state == 4:
            expected[0x82d24:0x82d28] = total.to_bytes(4, "big")
            if 1800 < total < 0x80000000:
                expected[0x64634:0x64638] = (8).to_bytes(4, "big")
        if int.from_bytes(after[0xf0000:0xf0004], "big") != 0x060f0010:
            raise ValueError("Unexpected external call")
        if expected[:0xfe000] != after[:0xfe000]:
            diff = [hex(i) for i in range(0xfe000) if expected[i] != after[i]]
            raise ValueError(f"Unexpected stores {diff[:20]} for {(timer,ticks)}")
        if native_ram.raw != expected:
            raise ValueError(f"Native state-four stores differ for {(state,timer,ticks)}")
        print(f"PASS: {(state,timer,ticks)}")


if __name__ == "__main__":
    main()
