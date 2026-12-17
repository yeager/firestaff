#!/usr/bin/env python3
"""Bind Nexus scene node rotations to Ymir SCU input writes."""
import argparse
import csv
import ctypes
import json
from pathlib import Path
import struct

from analyze_nexus_ymir_dsp_trig import analyze as analyze_trig, number

# Return addresses after the angle load and call in the traversal.
ANGLE_OFFSETS = {
    0x6089b76: 4, 0x6089b80: 6, 0x6089ba0: 8,
    0x6089b8c: 6, 0x6089b96: 4,
    0x6089bac: 4, 0x6089bb6: 8,
    0x6089bc2: 8, 0x6089bcc: 4, 0x6089bd6: 6,
    0x6089be2: 8, 0x6089bec: 6,
    0x6089c0a: 6, 0x6089c14: 8, 0x6089c1e: 4,
}
OPERATION_STORES = {
    0x6089b78, 0x6089b84, 0x6089b98, 0x6089ba4, 0x6089bae, 0x6089bba,
    0x6089bc4, 0x6089bce, 0x6089bda, 0x6089be4, 0x6089bf0,
    0x6089c0c, 0x6089c16, 0x6089c20,
}
ORDERS = ((4, 6, 8), (6, 4, 8), (4, 8, 6),
          (8, 4, 6), (8, 6, 4), (6, 8, 4))


class Rotation(ctypes.Structure):
    _fields_ = [("angle", ctypes.c_uint16), ("operation", ctypes.c_uint8)]


class Node(ctypes.Structure):
    _fields_ = [("kind", ctypes.c_uint16), ("translation", ctypes.c_int32 * 3),
                ("mesh", ctypes.c_uint32), ("sibling", ctypes.c_uint32),
                ("child", ctypes.c_uint32), ("count", ctypes.c_size_t),
                ("rotations", Rotation * 3)]


def read_rows(path):
    with path.open(newline="") as stream:
        return list(csv.DictReader(stream))


def analyze(dump, dm_bin, frame, native_library=None, root=None):
    trig = analyze_trig(dump, dm_bin, frame, native_library)
    if trig["mismatches"]:
        raise ValueError("DSP input mismatch")
    reads = [r for r in read_rows(dump / "sh2-memory-read-register-snapshots.csv")
             if number(r["pr"]) in ANGLE_OFFSETS]
    port_writes = read_rows(dump / "sh2-memory-write-trace.csv")
    sequences = []
    translations = [w for w in port_writes if number(w["caller_target"]) == 0x6089a80
                    and number(w["instruction_pc"]) in (0x6089b3c, 0x6089b42, 0x6089b48, 0x6089b4e)]
    pending = []
    for write in port_writes:
        pc, target = number(write["instruction_pc"]), number(write["caller_target"])
        if target == 0x60426a4:
            pending.append(write)
        elif pc in OPERATION_STORES and target == 0x6089a80:
            # Other callers can issue DSP trigonometry before the first node.
            pending = pending[-3:]
            if len(pending) != 3 or [number(w["instruction_pc"]) for w in pending] != [
                    0x6042722, 0x6042724, 0x6042726]:
                raise ValueError("Incomplete scene DSP input sequence")
            sequences.append(pending + [write])
            pending = []
    if (not reads or len(reads) != len(sequences) or len(reads) % 3 or
            len(translations) != len(reads) // 3 * 4):
        raise ValueError("Incomplete scene rotation sequence")
    ram = (dump / "wram-hi.bin").read_bytes()
    native = native_inputs = None
    if native_library:
        library = ctypes.CDLL(str(native_library.resolve()))
        native = library.nexus_v1_scene_node_decode
        native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(Node)]
        native_inputs = library.nexus_v1_scene_node_dsp_inputs
        native_inputs.argtypes = [ctypes.POINTER(Node), ctypes.c_void_p, ctypes.c_size_t,
                                 ctypes.POINTER(ctypes.c_uint32)]
        data = dm_bin.read_bytes()
        data_buffer = ctypes.create_string_buffer(data)
    walked = None
    if root is not None:
        pending, visited, walked = [root], set(), []
        while pending:
            address = pending.pop()
            offset = address - 0x06000000
            if address % 4 or offset < 0 or offset + 36 > len(ram) or address in visited or len(visited) >= 4096:
                raise ValueError("Invalid or repeated scene node address")
            visited.add(address)
            kind = struct.unpack_from(">H", ram, offset + 2)[0]
            if kind < len(ORDERS):
                walked.append(address)
            sibling, child = struct.unpack_from(">II", ram, offset + 28)
            if sibling:
                pending.append(sibling)
            if child:
                pending.append(child)
        observed = [number(reads[i]["r13"]) for i in range(0, len(reads), 3)]
        if walked != observed:
            raise ValueError("Scene walk differs from the observed rotation order")
        if native:
            walk = library.nexus_v1_scene_node_walk
            walk.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32, ctypes.c_uint32,
                             ctypes.POINTER(ctypes.c_uint32), ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)]
            memory = ctypes.create_string_buffer(ram)
            count = ctypes.c_size_t()
            if not walk(memory, len(ram), 0x06000000, root, None, 0, ctypes.byref(count)):
                raise ValueError("Native scene walk rejected the capture")
            addresses = (ctypes.c_uint32 * count.value)()
            if not walk(memory, len(ram), 0x06000000, root, addresses, count.value, ctypes.byref(count)):
                raise ValueError("Native scene walk failed")
            native_order = [address for address in addresses
                            if struct.unpack_from(">H", ram, address - 0x06000000 + 2)[0] < len(ORDERS)]
            if native_order != walked:
                raise ValueError("Native scene walk differs from the observed rotation order")
    kinds = {}
    for start in range(0, len(reads), 3):
        group = reads[start:start + 3]
        address = number(group[0]["r13"])
        if any(number(r["r13"]) != address or int(r["vdp1_frame"]) != frame for r in group):
            raise ValueError("Scene node changed within rotation sequence")
        offset = address - 0x06000000
        if offset < 0 or offset + 36 > len(ram):
            raise ValueError("Scene node outside captured WRAM")
        raw = ram[offset:offset + 36]
        kind = struct.unpack_from(">H", raw, 2)[0]
        if kind >= len(ORDERS):
            raise ValueError("Unexpected scene node kind")
        kinds[kind] = kinds.get(kind, 0) + 1
        decoded = None
        if native:
            decoded = Node()
            buffer = ctypes.create_string_buffer(raw)
            if not native(buffer, len(raw), ctypes.byref(decoded)) or decoded.count != 3:
                raise ValueError("Native node decoder rejected a captured node")
        translation = translations[start // 3 * 4:start // 3 * 4 + 4]
        if ([number(w["instruction_pc"]) for w in translation] !=
                [0x6089b3c, 0x6089b42, 0x6089b48, 0x6089b4e] or
                [number(w["value"]) % 2**32 for w in translation] !=
                [*struct.unpack_from(">3I", raw, 12), 3]):
            raise ValueError("Scene translation differs from captured node")
        if native_inputs:
            words = (ctypes.c_uint32 * 16)()
            if not native_inputs(ctypes.byref(decoded), data_buffer, len(data), words):
                raise ValueError("Native scene DSP input generation failed")
            expected_words = [number(w["value"]) % 2**32 for w in translation]
            expected_words.extend(number(w["value"]) % 2**32
                                  for seq in sequences[start:start + 3] for w in seq)
            if list(words) != expected_words:
                raise ValueError("Native scene DSP inputs differ from capture")
        for i, (read, sequence, field) in enumerate(
                zip(group, sequences[start:start + 3], ORDERS[kind])):
            write = sequence[3]
            magnitude = number(read["r4"])
            angle = (32768 - magnitude if number(read["r7"]) else magnitude)
            if number(read["r6"]):
                angle = -angle
            expected = struct.unpack_from(">H", raw, field)[0]
            operation = field // 2 + 2
            if (ANGLE_OFFSETS[number(read["pr"])] != field or angle % 65536 != expected or
                    int(write["vdp1_frame"]) != frame or number(write["value"]) != operation):
                raise ValueError("Scene rotation does not match captured node")
            if decoded and (decoded.kind != kind or decoded.rotations[i].angle != expected or
                            decoded.rotations[i].operation != operation):
                raise ValueError("Native node decoder differs from capture")
    return {"frame": frame, "nodes": len(reads) // 3, "rotations": len(reads),
            "kinds": kinds, "walk_verified": walked is not None,
            "limits": "Node fields are taken from capture-end WRAM."}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dump", type=Path)
    parser.add_argument("dm_bin", type=Path)
    parser.add_argument("--frame", required=True, type=int)
    parser.add_argument("--native-library", type=Path)
    parser.add_argument("--root", type=lambda value: int(value, 0),
                        help="Verify the complete traversal from this captured Saturn address")
    args = parser.parse_args()
    print(json.dumps(analyze(args.dump, args.dm_bin, args.frame, args.native_library, args.root), indent=2))


if __name__ == "__main__":
    main()
