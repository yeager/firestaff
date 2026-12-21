#!/usr/bin/env python3
"""Verify the 0608A308 projection call arguments against retail SH-2."""
import argparse
import hashlib
from pathlib import Path

from verify_nexus_scene_bounds_transform_sh2 import DispatchMachine
from verify_nexus_title_camera_sh2 import BASE, CODE, DM_HASH

RAM_HASH = "c3278e328ec0278b73aaa48819ef74194ea29f32a0b8705b9aec192ccca28ab3"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("ram", type=Path)
    args = parser.parse_args()
    dm, ram = args.dm.read_bytes(), args.ram.read_bytes()
    if hashlib.sha256(dm).hexdigest() != DM_HASH or hashlib.sha256(ram).hexdigest() != RAM_HASH:
        raise ValueError("Input identity mismatch")
    start, call = 0x0608a308, 0x0608a332
    if ram[start-BASE:call+4-BASE] != dm[start-CODE:call+4-CODE]:
        raise ValueError("Retail instructions differ")
    node, context, stack = 0x060ff000, 0x06096880, 0x060ff800
    # Relocate the node and context pointers while retaining retail values.
    source, camera, screen = 0x060615a0, 0x06096924, 0x06096954
    matrix, dividend, scale, depth = 0x060968cc, 0x06097070, 0x060970c0, 0x060970c8
    machine = DispatchMachine(ram)
    for address, value in ((node, 3), (node+12, source), (node+24, camera),
                           (node+28, screen), (context+20, dividend),
                           (context+24, scale), (context+28, depth), (context+68, matrix)):
        machine.write(address, 4, value)
    machine.r[4], machine.r[15], machine.pr = node, stack, 0x060ff900
    machine.dispatch(start, call)
    if machine.r[3] != 0x0608ed00:
        raise ValueError("Unexpected projection target")
    machine.plain(call+2)  # JSR delay slot loads the matrix argument.
    if tuple(machine.r[4:8]) != (matrix, source, camera, screen):
        raise ValueError("Projection register arguments differ")
    if tuple(machine.read(machine.r[15]+4*i, 4) for i in range(4)) != (3, dividend, scale, depth):
        raise ValueError("Projection stack arguments differ")
    print("PASS: retail projection call registers and stack arguments")


if __name__ == "__main__":
    main()
