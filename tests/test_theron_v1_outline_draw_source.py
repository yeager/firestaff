#!/usr/bin/env python3
"""Check JP source and optional bounded live outline evidence."""
import hashlib
import os
from pathlib import Path
import re
import struct
import subprocess
import sys


def main():
    raw_path = os.environ.get("FIRESTAFF_THERON_TRACK02_JP_RAW")
    if not raw_path:
        print("SKIP: private JP Track 02 is not staged")
        return 77
    raw = Path(raw_path).read_bytes()
    if (len(raw) % 2352 or hashlib.sha256(raw).hexdigest() !=
            "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb"):
        raise ValueError("Unexpected JP Track 02 identity")
    payload = b"".join(raw[i + 16:i + 2064] for i in range(0, len(raw), 2352))
    windows = (
        (0x70, 0xba4a, "73a7202c2f150085b7208159a001b101c8c9"),
        (0x70, 0xba72, "c3b8a5afc5b1f01a38e5b11a85ada6b1a4b04439a5aec5b0"),
        (0x70, 0xbb5d, "86bb84ba85b820dfb8441ea5b81865ba38e908900bf00985"),
        (0x70, 0xbb7e, "8040201008040201"),
        (0x70, 0xbb86, "78030173aa20020002000302f302006220200058a6bbbd7e"),
        (0x68, 0x4e2c, "858a868b8a1869038507a901200545a48ad00a20"),
        (0x68, 0x4e56, "02204aba0214091aff"),
    )
    for bank, address, text in windows:
        offset = 0x81800 + (bank - 0x68) * 0x2000 + (address & 0x1fff)
        expected = bytes.fromhex(text)
        if payload[offset:offset + len(expected)] != expected:
            raise ValueError(f"Unexpected JP bank {bank:02x} address {address:04x}")
    probe = os.environ.get("FIRESTAFF_THERON_V1_OUTLINE_PROBE")
    trace = os.environ.get("FIRESTAFF_THERON_V1_OUTLINE_VWR")
    if bool(probe) != bool(trace):
        raise ValueError("Both outline capture paths are required")
    if probe:
        binary = os.environ.get("FIRESTAFF_THERON_V1_OUTLINE_TEST_BINARY")
        if not binary:
            raise ValueError("A compiled outline test binary is required")
        p = Path(probe).read_bytes()
        v = Path(trace).read_bytes()
        if hashlib.sha256(p).hexdigest() != "bdf5fd71338997646eb47601eea6bf74f7fa901c3fba2c419053a27f1cae4e36":
            raise ValueError("Unexpected outline probe identity")
        if hashlib.sha256(v).hexdigest() != "8cf0578ae8e230e6a492999867437e098cd411e147baaabb9a05ab34de1cd74f":
            raise ValueError("Unexpected outline VWR identity")
        records = [dict(re.findall(rb"(\w+)=(\w+)", l)) for l in p.splitlines()]
        row = records[5]
        for key, value in ((b"frame", b"4235"), (b"surface", b"03"), (b"color", b"02"),
                           (b"x1", b"02"), (b"x2", b"14"), (b"y1", b"09"),
                           (b"y2", b"1a"), (b"ptr", b"4e59")):
            if row[key] != value:
                raise ValueError("Unexpected source record")
        writes = []
        for line in v.splitlines():
            fields = dict(re.findall(rb"(\w+)=(\w+)", line))
            writes.append((int(fields[b"frame"]), fields[b"pc"],
                           int(fields[b"address"], 16), int(fields[b"value"], 16)))
        start = next(i for i, (frame, pc, address, _) in enumerate(writes)
                     if frame == 4235 and pc == b"bb54" and address == 0x4890)
        selected = writes[start:start + 192]
        # Top and bottom, followed by the two vertical segments.
        tiles = ([(b"bb54", 0x4890 + x * 16) for x in range(3)] +
                 [(b"bb54", 0x49b0 + x * 16) for x in range(3)] +
                 [(b"bbb4", 0x4890 + y * 0x90) for y in range(3)] +
                 [(b"bbb4", 0x48b0 + y * 0x90) for y in range(3)])
        expected_writes = [(pc, base + i) for pc, base in tiles for i in range(16)]
        if len(selected) != 192 or [(pc, addr) for _, pc, addr, _ in selected] != expected_writes:
            raise ValueError("Incomplete or unexpected outline VWR order")
        # The native VDC observer reports the actual committed word addresses.
        native_addresses = [int(value) for value in
                            subprocess.check_output([binary, "--addresses"], text=True).splitlines()]
        if native_addresses != [addr for _, _, addr, _ in selected]:
            raise ValueError("Native VDC outline write order differs from capture")
        sample = subprocess.check_output([binary, "--sample"])
        mask = subprocess.check_output([binary, "--mask"])
        if len(sample) != 0x10000 or len(mask) != 0x10000:
            raise ValueError("Unexpected native output size")
        final = {addr: value for _, _, addr, value in selected}
        for address, value in final.items():
            covered = struct.unpack_from("<H", mask, 2 * address)[0]
            expected = struct.unpack_from("<H", sample, 2 * address)[0]
            if value & covered != expected:
                raise ValueError(f"Native outline differs at VDC word {address:04x}")
    print("PASS: authentic JP outline source" + (" and live VWR" if probe else ""))
    return 0


if __name__ == "__main__":
    sys.exit(main())
