#!/usr/bin/env python3
"""Compare the title outer dispatch call with the retail SH-2 branch sequence."""
import argparse
import ctypes
import hashlib
from pathlib import Path
import subprocess
import tempfile

from verify_nexus_title_camera_sh2 import BASE, CODE, DM_HASH
from verify_nexus_title_setup_sh2 import SetupMachine


class Event(ctypes.Structure):
    _fields_ = [(name, ctypes.c_uint32) for name in ("call", "r4", "r5", "r6")] + [
        ("arguments", ctypes.c_uint)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("--scratch", type=Path, required=True)
    args = parser.parse_args()
    dm = args.dm.read_bytes()
    if hashlib.sha256(dm).hexdigest() != DM_HASH:
        raise ValueError("Retail source identity differs")
    ram = bytearray(0x100000)
    ram[CODE-BASE:CODE-BASE+len(dm)] = dm
    root = Path(__file__).resolve().parents[1]
    with tempfile.TemporaryDirectory(prefix="nexus-dispatch-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "native.c").write_text(
            '#include "nexus_v1_title_scene_initial.h"\n'
            '__attribute__((visibility("default"))) int run(const uint8_t *d,size_t n,'
            'uint32_t s,Nexus_V1_TitleState0Event *e) {'
            'return nexus_v1_title_outer_dispatch_call(d,n,s,e); }\n')
        subprocess.run(["cc", "-shared", "-fPIC", "-fvisibility=hidden",
                        "-ffunction-sections", "-Wl,--gc-sections", "-I", str(root / "include"),
                        str(work / "native.c"),
                        str(root / "src/nexus/nexus_v1_title_scene_initial.c"),
                        "-o", str(work / "native.so")], check=True)
        native = ctypes.CDLL(str(work / "native.so")).run
        native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32,
                           ctypes.POINTER(Event)]
        source = ctypes.create_string_buffer(dm)
        calls_at = {0x06011084: 0x060319a0, 0x06011090: 0x0601f3f8,
                    0x0601109a: 0x0601f3f8, 0x060110a4: 0x0601f3f8}
        for state in (0, 1, 2, 3, 4, 5, 6, 8, 0xffffffff):
            m = SetupMachine(ram)
            m.r[0], m.r[12], m.r[13] = state, 0x060319a0, 0x0601f3f8
            pc = m.run(0x0601107e, set(calls_at) | {0x06011072})
            event = Event()
            if not native(source, len(dm), state, ctypes.byref(event)):
                raise ValueError("Native dispatch rejected source")
            if pc == 0x06011072:
                if event.call:
                    raise ValueError(f"Unexpected call for {state}")
            else:
                m.plain(pc+2)  # JSR delay slot
                if event.call != calls_at[pc] or (event.arguments and event.r4 != m.r[4]):
                    raise ValueError(f"Call mismatch for {state}")
            print(f"PASS: outer state {state:#x}")
        # The return from 060319A0 replaces R14 before the remaining tests.
        m = SetupMachine(ram)
        m.r[0], m.r[12], m.r[13] = 4, 0x060319a0, 0x0601f3f8
        m.run(0x0601107e, {0x06011084})
        m.r[0] = 3
        pc = m.run(0x06011088, {0x06011090})
        m.plain(pc+2)
        if m.r[4] != 2:
            raise ValueError("Post-call dispatch differs")
        print("PASS: outer state four follows the returned state")


if __name__ == "__main__":
    main()
