#!/usr/bin/env python3
"""Compare optional bounds dispatch with retail SH-2 instructions."""
import argparse
import ctypes
import hashlib
from pathlib import Path

from verify_nexus_title_camera_sh2 import BASE, CODE, DM_HASH, Machine

RAM_HASH = "c3278e328ec0278b73aaa48819ef74194ea29f32a0b8705b9aec192ccca28ab3"


class DispatchMachine(Machine):
    def plain(self, pc):
        op = self.read(pc, 2)
        if op == 0x8800:
            self.t = self.r[0] == 0
        elif op & 0xf00f == 0x3000:
            self.t = self.r[(op >> 8) & 15] == self.r[(op >> 4) & 15]
        else:
            super().plain(pc)


class Dispatch(ctypes.Structure):
    _fields_ = [(name, ctypes.c_uint32) for name in
                ("target", "argument4", "argument5", "argument6", "argument7")] + [
                    ("invoke", ctypes.c_int)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("ram", type=Path)
    parser.add_argument("native_library", type=Path)
    args = parser.parse_args()
    dm, ram = args.dm.read_bytes(), args.ram.read_bytes()
    if (hashlib.sha256(dm).hexdigest() != DM_HASH or
            hashlib.sha256(ram).hexdigest() != RAM_HASH or len(ram) != 0x100000):
        raise ValueError("Input identity mismatch")
    start, stop = 0x06089dfe, 0x06089e2e
    if ram[start-BASE:stop-BASE] != dm[start-CODE:stop-CODE]:
        raise ValueError("Retail instructions differ")
    native = ctypes.CDLL(str(args.native_library.resolve())).nexus_v1_scene_bounds_dispatch
    native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int,
                       ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint32,
                       ctypes.POINTER(Dispatch)]
    native.restype = ctypes.c_int
    context, frame, stack = 0x06067634, 0x0605b944, 0x060ff800
    # Change the callback and mode in the captured state to cover the
    # conditional paths while retaining the original frame arguments.
    original = int.from_bytes(ram[context-BASE+44:context-BASE+48], "big")
    for target, mode in ((original, None), (0, 0), (0x0608f040, 0),
                         (0x0608f040, 0x01000000), (0x0608f040, 0x02000000),
                         (0x0608f040, 0xff000000)):
        machine = DispatchMachine(ram)
        machine.r[14], machine.r[9], machine.r[15] = context, frame, stack
        machine.write(context + 44, 4, target)
        if mode is not None:
            machine.write(context + 48, 4, mode)
        machine.write(stack, 4, 0x06067634)
        end = machine.run(start, {0x06089e2a, stop})
        expected = (0, 0, 0, 0, 0, 0)
        if end == 0x06089e2a:
            machine.plain(end + 2)
            expected = (machine.r[2], *machine.r[4:8], 1)
        seed = bytearray(ram)
        for address, value in ((context + 44, target), (stack, 0x06067634)):
            seed[address-BASE:address-BASE+4] = value.to_bytes(4, "big")
        if mode is not None:
            seed[context-BASE+48:context-BASE+52] = mode.to_bytes(4, "big")
        dest = ctypes.create_string_buffer(bytes(seed), len(seed))
        result = Dispatch()
        if not native(dest, len(seed), 1, context, frame, 0x06067634, ctypes.byref(result)):
            raise ValueError("Native dispatch rejected")
        actual = tuple(getattr(result, name) for name, _ in Dispatch._fields_)
        if actual != expected:
            raise ValueError(f"Dispatch differs: {actual} != {expected}")
    print("PASS: retail bounds callback dispatch and five conditional cases")


if __name__ == "__main__":
    main()
