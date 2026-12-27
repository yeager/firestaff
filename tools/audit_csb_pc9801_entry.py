#!/usr/bin/env python3
"""Audit candidate entry-reachable 16-bit code in the original CSB PC-9801 MZ.

This is conservative static control-flow discovery, not execution. Only near
direct transfers in the initial code segment are followed. Calls and interrupts
are assumed to return to the next instruction. No game bytes are written.
"""

import argparse
from collections import deque
from dataclasses import dataclass
import hashlib
from pathlib import Path
import struct
import sys

from verify_csb_pcrecomp import LOAD_SHA256


@dataclass(frozen=True)
class MzImage:
    load: bytes
    entry_cs: int
    entry_ip: int
    relocations: frozenset


def parse_mz(data):
    """Read the DOS MZ image and relocation words within its declared bounds."""
    if len(data) < 28 or data[:2] != b"MZ":
        raise ValueError("Expected an MZ header")
    last, pages, count, paragraphs = struct.unpack_from("<4H", data, 2)
    if not pages or last > 511:
        raise ValueError("Invalid MZ file length")
    end = (pages - 1) * 512 + (last or 512)
    header = paragraphs * 16
    ip, cs, reloc_start = struct.unpack_from("<3H", data, 20)
    if header < 28 or header > end or end > len(data):
        raise ValueError("Invalid MZ image bounds")
    if count and (reloc_start < 28 or reloc_start + count * 4 > header):
        raise ValueError("Invalid MZ relocation table")
    load = data[header:end]
    relocations = set()
    for i in range(count):
        off, seg = struct.unpack_from("<HH", data, reloc_start + 4 * i)
        pos = seg * 16 + off
        if pos + 2 > len(load):
            raise ValueError("MZ relocation outside load image")
        relocations.update((pos, pos + 1))
    if cs * 16 + ip >= len(load):
        raise ValueError("MZ entry outside load image")
    return MzImage(load, cs, ip, frozenset(relocations))


def audit_entry(image, max_instructions=10000):
    """Discover candidate boundaries in the initial 64 KiB code segment.

    Relocations confined to ordinary instruction operands preserve boundaries.
    Relocations affecting control transfers or encoding bytes stop that path.
    Overlapping decodes are reported and not followed.
    """
    from capstone import Cs, CS_ARCH_X86, CS_MODE_16, CS_GRP_CALL, CS_GRP_JUMP
    from capstone import CS_GRP_RET, CS_GRP_INT, CS_GRP_IRET
    from capstone.x86_const import X86_OP_IMM

    if max_instructions < 1:
        raise ValueError("Instruction limit must be positive")
    decoder = Cs(CS_ARCH_X86, CS_MODE_16)
    decoder.detail = True
    base = image.entry_cs * 16
    code = image.load[base:base + 0x10000]
    pending = deque([image.entry_ip])
    queued = {image.entry_ip}
    starts = set()
    occupied = {}
    boundaries = {}
    exits = []

    def enqueue(ip, origin):
        if 0 <= ip < len(code):
            if ip not in starts and ip not in queued:
                pending.append(ip)
                queued.add(ip)
        else:
            exits.append((origin, "outside-segment-image", ip))

    while pending and len(starts) < max_instructions:
        ip = pending.popleft()
        queued.remove(ip)
        if ip in starts:
            continue
        if ip in occupied:
            exits.append((ip, "overlapping-target", occupied[ip]))
            continue
        starts.add(ip)
        ins = next(decoder.disasm(code[ip:ip + 15], ip, count=1), None)
        if ins is None:
            exits.append((ip, "undecodable", None))
            continue
        relocated = [byte - base - ip for byte in range(base + ip, base + ip + ins.size)
                     if byte in image.relocations]
        operand_bytes = set(range(ins.imm_offset, ins.imm_offset + ins.imm_size))
        operand_bytes.update(range(ins.disp_offset, ins.disp_offset + ins.disp_size))
        transfer = (ins.group(CS_GRP_CALL) or ins.group(CS_GRP_JUMP) or
                    ins.mnemonic.startswith("loop") or ins.mnemonic in ("lcall", "ljmp"))
        if relocated and (transfer or not set(relocated) <= operand_bytes):
            exits.append((ip, "relocated-instruction", None))
            continue
        overlap = next((occupied[b] for b in range(ip, ip + ins.size)
                        if b in occupied), None)
        if overlap is not None:
            exits.append((ip, "overlapping-instruction", overlap))
            continue
        for byte in range(ip, ip + ins.size):
            occupied[byte] = ip
        boundaries[ip] = ins.size
        following = ip + ins.size
        mnemonic = ins.mnemonic.lower()
        if mnemonic in ("lcall", "ljmp"):
            exits.append((ip, "far-transfer", None))
            if mnemonic == "lcall":
                enqueue(following, ip)
        elif ins.group(CS_GRP_RET) or ins.group(CS_GRP_IRET) or mnemonic in (
                "hlt", "ud2", "syscall", "sysenter", "sysexit", "sysret"):
            exits.append((ip, "return-or-stop", None))
        elif ins.group(CS_GRP_CALL) or ins.group(CS_GRP_JUMP) or mnemonic.startswith("loop"):
            direct = len(ins.operands) == 1 and ins.operands[0].type == X86_OP_IMM
            if direct:
                enqueue(ins.operands[0].imm, ip)
            else:
                exits.append((ip, "indirect-transfer", None))
            if mnemonic not in ("jmp",):
                enqueue(following, ip)
        else:
            if ins.group(CS_GRP_INT):
                exits.append((ip, "interrupt-assumed-return", None))
            enqueue(following, ip)
    return {
        "entry_cs": image.entry_cs,
        "entry_ip": image.entry_ip,
        "instruction_sizes": boundaries,
        "exits": exits,
        "limit_reached": bool(pending),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exe", type=Path, required=True,
                        help="locally extracted original PC-9801 CSB.EXE")
    parser.add_argument("--max-instructions", type=int, default=10000)
    parser.add_argument("--list-boundaries", action="store_true",
                        help="also print load-module offsets and instruction sizes")
    args = parser.parse_args()
    try:
        image = parse_mz(args.exe.read_bytes())
        if hashlib.sha256(image.load).hexdigest() != LOAD_SHA256:
            raise ValueError("Unexpected CSB load module")
        result = audit_entry(image, args.max_instructions)
    except (OSError, ValueError, ImportError) as exc:
        print(f"Audit failed: {exc}", file=sys.stderr)
        return 2
    from collections import Counter
    print(f"Entry CS:IP {result['entry_cs']:04x}:{result['entry_ip']:04x}")
    print(f"Candidate instruction boundaries: {len(result['instruction_sizes'])}")
    for reason, count in sorted(Counter(e[1] for e in result["exits"]).items()):
        print(f"{reason}: {count}")
    print(f"Instruction limit reached: {result['limit_reached']}")
    print("Static candidates only. No execution or video verification.")
    if args.list_boundaries:
        for ip, size in sorted(result["instruction_sizes"].items()):
            print(f"{result['entry_cs'] * 16 + ip:#06x} {size}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
