import hashlib
import os
from pathlib import Path
import subprocess
import sys


def execute_source_row(code, planes, mask, color):
    # Execute only the opcodes in the authenticated four-plane block.
    memory = bytearray(256)
    addresses = (0x62, 0x63, 0x72, 0x73)
    for address, value in zip(addresses, planes):
        memory[address] = value
    memory[0xa8], memory[0xa9], memory[0xb7] = mask ^ 255, mask, color
    pc, accumulator = 0, 0
    while pc < len(code):
        opcode = code[pc]
        operand = code[pc + 1]
        pc += 2
        if opcode == 0xb5:
            accumulator = memory[operand]  # X = 0
        elif opcode == 0x25:
            accumulator &= memory[operand]
        elif opcode in (0x0f, 0x1f, 0x2f, 0x3f):
            displacement = code[pc]
            pc += 1
            if not memory[operand] & (1 << (opcode >> 4)):
                pc += displacement if displacement < 128 else displacement - 256
        elif opcode == 0x05:
            accumulator |= memory[operand]
        elif opcode == 0x95:
            memory[operand] = accumulator
        else:
            raise ValueError(f"Unexpected source opcode {opcode:#x}")
    if pc != len(code):
        raise ValueError("Source block ended outside its boundary")
    return tuple(memory[address] for address in addresses)


def compare_native(code, executable):
    cases = []
    expected = []
    for old in range(256):
        planes = tuple((old ^ (plane * 0x55)) & 255 for plane in range(4))
        for color in range(16):
            for mask in (0, 255, 0x55, (old * 73 + color * 17) & 255):
                cases.append(" ".join(map(str, (*planes, mask, color))))
                expected.append(execute_source_row(code, planes, mask, color))
    result = subprocess.run([executable, "--cases"], input="\n".join(cases) + "\n",
                            text=True, capture_output=True, check=True)
    actual = [tuple(map(int, row.split())) for row in result.stdout.splitlines()]
    if actual != expected:
        raise ValueError("Native plane mask differs from source instruction execution")


def main():
    executable = None
    if len(sys.argv) == 3 and sys.argv[1] == "--native-helper":
        executable = sys.argv[2]
    elif len(sys.argv) != 1:
        raise ValueError("Expected --native-helper EXECUTABLE")
    editions = (
        ("JP", "FIRESTAFF_THERON_TRACK02_JP_RAW", "b7afb338ad31be1025b53f9aff12d73a", 0x93218),
        ("US", "FIRESTAFF_THERON_TRACK02_RAW", "f23601102138f87c33025877767ebf76", 0x93a9b),
    )
    checked = 0
    for name, variable, digest, first in editions:
        if not (path := os.environ.get(variable)):
            continue
        raw = Path(path).read_bytes()
        if len(raw) % 2352 or hashlib.md5(raw).hexdigest() != digest:
            raise ValueError(f"Unexpected {name} Track 02 identity")
        payload = b"".join(raw[i + 16:i + 2064] for i in range(0, len(raw), 2352))
        for bank in range(7):
            for copy in (0, 0x104):
                offset = first + bank * 0x40000 + copy
                span = payload[offset:offset + 44]
                if hashlib.sha256(span).hexdigest() != (
                    "39faea4ac47934a396dc277723d1aeb88ad586e665260c7be7f38ae4f7d467ff"
                ):
                    raise ValueError(f"Unexpected {name} plane write at {offset:#x}")
                if bytes.fromhex("49 ff 85 a8") not in payload[offset - 80:offset]:
                    raise ValueError("Missing complement-mask setup")
                for plane in range(4):
                    if span[plane * 11 + 4] != 0x0f + 0x10 * plane:
                        raise ValueError("Unexpected plane selector")
        if executable:
            compare_native(payload[first:first + 44], executable)
        print(f"PASS: {name} source plane writes")
        checked += 1
    if not checked:
        print("SKIP: private Track 02 BINs are not staged")
        return 77
    return 0


if __name__ == "__main__":
    sys.exit(main())
