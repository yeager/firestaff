#!/usr/bin/env python3
"""Audit the original CSB NEC16 graphics initialization sequence statically."""
import argparse
from collections import deque
import hashlib
from pathlib import Path
import struct
import sys

from audit_dm1_pc34_sound_data import bounded_read, decode_lz91_module, MAX_PACKED

PACKED_SHA256 = "05ad75081685844bd8628972ccae74a5fdce09078b4a90749fa7cd4e00c87a8b"
MODULE_SHA256 = "c6c1059b26860218e0e77b0f747bcfb851cc6da547f212a094462742888e309a"


def read_fixups(packed, module_size):
    """Read LZ91 delta relocations as load-module word offsets."""
    if len(packed) < 32 or packed[28:32] != b"LZ91":
        raise ValueError("Expected LZ91")
    header = struct.unpack_from("<14H", packed)
    pos = (header[4] + header[11]) * 16 + 0x158
    offset = 0
    fixups = set()
    for _ in range(10000):
        if pos >= len(packed):
            break
        delta = packed[pos]
        pos += 1
        if delta == 0:
            if pos + 2 > len(packed):
                break
            delta = struct.unpack_from("<H", packed, pos)[0]
            pos += 2
            if delta == 1:
                return frozenset(fixups)
            if delta == 0:
                offset += 0xfff0
                continue
        offset += delta
        if offset + 2 > module_size:
            raise ValueError("Relocation outside module")
        fixups.add(offset)
    raise ValueError("Invalid relocation stream")


def find_init(module):
    """Find source-defined BIOS operations followed by 16-color enable."""
    from capstone import Cs, CS_ARCH_X86, CS_MODE_16
    decoder = Cs(CS_ARCH_X86, CS_MODE_16)
    expected = [
        ("mov", "ah, 0x40"), ("int", "0x18"),
        ("mov", "ah, 0x42"), ("mov", "ch, 0xc0"), ("int", "0x18"),
        ("mov", "ah, 0x12"), ("int", "0x18"),
        ("mov", "al, 1"), ("out", "0x6a, al"),
    ]
    matches = []
    pos = 0
    while True:
        pos = module.find(bytes((0xcd, 0x18)), pos)
        if pos < 0:
            return matches
        if pos >= 2:
            ins = list(decoder.disasm(module[pos - 2:pos + 20], pos - 2, count=len(expected)))
            if [(i.mnemonic, i.op_str) for i in ins] == expected:
                matches.append(pos - 2)
        pos += 2


def find_vector_install(module, fixups, data_segment):
    """Find a source-shaped FFh set-vector call to a DOS AH=25h helper.

    Return the call and DOS interrupt module offsets. The pointer's source
    symbol cannot be established from this instruction pattern alone.
    """
    from capstone import Cs, CS_ARCH_X86, CS_MODE_16
    decoder = Cs(CS_ARCH_X86, CS_MODE_16)
    matches = []
    for fixup in sorted(fixups):
        call = fixup - 3
        if call < 9 or call + 5 > len(module) or module[call] != 0x9a:
            continue
        dest, segment = struct.unpack_from("<HH", module, call + 1)
        helper = segment * 16 + dest
        if helper >= len(module):
            continue
        before = list(decoder.disasm(module[call - 9:call], call - 9))
        if (len(before) != 5 or
                [(i.mnemonic, i.op_str) for i in before[:1] + before[2:]] !=
                [("push", "ds"), ("push", "ax"), ("mov", "ax, 0xff"), ("push", "ax")] or
                before[1].mnemonic != "mov" or not before[1].op_str.startswith("ax, ")):
            continue
        code = list(decoder.disasm(module[helper:helper + 20], dest, count=7))
        expected = [("push", "bp"), ("mov", "bp, sp"), ("mov", "ah, 0x25"),
                    ("mov", "al, byte ptr [bp + 6]"), ("push", "ds"),
                    ("lds", "dx, ptr [bp + 8]"), ("int", "0x21")]
        if [(i.mnemonic, i.op_str) for i in code] == expected:
            try:
                table_offset = int(before[1].op_str.split(", ")[1], 0)
            except (ValueError, IndexError):
                continue
            table = data_segment * 16 + table_offset
            # ReDMCSB's P31J video vector contains 21 far pointers.
            if table + 21 * 4 > len(module):
                continue
            targets = []
            for slot in range(21):
                pos = table + slot * 4
                ip, cs = struct.unpack_from("<HH", module, pos)
                if pos + 2 not in fixups or cs * 16 + ip >= len(module):
                    break
                targets.append((cs, ip))
            # Source slots 17 through 20 all use F8170_Return0.
            if len(targets) == 21 and len(set(targets[17:])) == 1:
                matches.append((call, helper + code[-1].address - dest, table, targets))
    return matches


def trace_candidate(module, fixups, entry, target, limit=10000):
    """Explore direct transfers with assumed call/interrupt returns.

    Return the direct far-call/jump edges on a candidate path, or None.
    Addresses are relative to the load segment. This is not execution.
    """
    from capstone import Cs, CS_ARCH_X86, CS_MODE_16, CS_GRP_CALL, CS_GRP_JUMP, CS_GRP_RET, CS_GRP_IRET
    from capstone.x86_const import X86_OP_IMM
    decoder = Cs(CS_ARCH_X86, CS_MODE_16)
    decoder.detail = True
    pending = deque([entry])
    previous = {entry: None}
    while pending and len(previous) <= limit:
        cs, ip = current = pending.popleft()
        off = cs * 16 + ip
        if off == target:
            edges = []
            while previous[current] is not None:
                parent, kind = previous[current]
                if kind == "far":
                    edges.append((parent, current))
                current = parent
            return list(reversed(edges))
        if not 0 <= off < len(module):
            continue
        ins = next(decoder.disasm(module[off:off + 15], ip, count=1), None)
        if ins is None:
            continue
        following = (cs, (ip + ins.size) & 0xffff)
        edges = []
        if ins.mnemonic in ("lcall", "ljmp"):
            raw = bytes(ins.bytes)
            if len(raw) == 5 and raw[0] in (0x9a, 0xea) and off + 3 in fixups:
                dest, segment = struct.unpack_from("<HH", raw, 1)
                edges.append(((segment, dest), "far"))
            if ins.mnemonic == "lcall":
                edges.append((following, "return"))
        elif ins.group(CS_GRP_RET) or ins.group(CS_GRP_IRET) or ins.mnemonic in ("hlt", "ud2"):
            continue
        elif ins.group(CS_GRP_CALL) or ins.group(CS_GRP_JUMP) or ins.mnemonic.startswith("loop"):
            if len(ins.operands) == 1 and ins.operands[0].type == X86_OP_IMM:
                edges.append(((cs, ins.operands[0].imm & 0xffff), "direct"))
            if ins.mnemonic != "jmp":
                edges.append((following, "return"))
        else:
            edges.append((following, "next"))
        for dest, kind in edges:
            if dest not in previous:
                previous[dest] = (current, kind)
                pending.append(dest)
    return None


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--driver", type=Path, required=True, help="locally extracted original NEC16")
    args = parser.parse_args()
    try:
        _, packed = bounded_read(args.driver, MAX_PACKED)
        if hashlib.sha256(packed).hexdigest() != PACKED_SHA256:
            raise ValueError("Unexpected NEC16 edition")
        module, _, _ = decode_lz91_module(packed)
        if hashlib.sha256(module).hexdigest() != MODULE_SHA256:
            raise ValueError("Unexpected decoded module")
        fixups = read_fixups(packed, len(module))
        matches = find_init(module)
        if len(matches) != 1:
            raise ValueError("Expected one graphics initialization sequence")
        entry = struct.unpack_from("<HH", packed,
                                   (struct.unpack_from("<H", packed, 8)[0] +
                                    struct.unpack_from("<H", packed, 22)[0]) * 16)
        path = trace_candidate(module, fixups, (entry[1], entry[0]), matches[0])
        if path is None:
            raise ValueError("No direct candidate path within the bound")
        # The Borland startup loads the relocated data segment into DX.
        # This is an edition-specific diagnostic for the pinned driver.
        if (entry[1], entry[0]) != (0, 0) or module[:1] != b"\xba" or 1 not in fixups:
            raise ValueError("Unexpected driver startup")
        data_segment = struct.unpack_from("<H", module, 1)[0]
        vector = find_vector_install(module, fixups, data_segment)
        if len(vector) != 1:
            raise ValueError("Expected one source-shaped FFh vector setter")
        call, interrupt, table, targets = vector[0]
        vector_path = trace_candidate(module, fixups, (entry[1], entry[0]), interrupt)
        if vector_path is None:
            raise ValueError("No direct candidate path to vector setter within the bound")
        print(f"Graphics initialization at module offset {matches[0]:#x}; {len(fixups)} fixups")
        print(f"FFh vector setter candidate at {call:#x}; DOS interrupt at {interrupt:#x}")
        print(f"Video vector candidate at {table:#x}: {len(targets)} relocated far pointers")
        for (cs, ip), (target_cs, target_ip) in path:
            print(f"Far call/jump {cs:04x}:{ip:04x} -> {target_cs:04x}:{target_ip:04x}")
        print("Far edges to DOS vector setter:")
        for (cs, ip), (target_cs, target_ip) in vector_path:
            print(f"Far call/jump {cs:04x}:{ip:04x} -> {target_cs:04x}:{target_ip:04x}")
        print("Static candidate path only. Calls and interrupts may return; no hardware execution.")
        return 0
    except (OSError, ValueError, ImportError) as exc:
        print(f"Audit failed: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
