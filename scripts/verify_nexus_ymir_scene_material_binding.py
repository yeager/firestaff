#!/usr/bin/env python3
"""Compare bound retail mesh face rows and captured runtime material indices."""
import argparse
import collections
import ctypes
import csv
import hashlib
import struct
from pathlib import Path

from analyze_nexus_ymir_face_to_command import load_hashes
from verify_nexus_ymir_scene_texture_command import load_commands

BASE = 0x06000000


def u16(b, p):
    return struct.unpack_from(">H", b, p)[0]


def u32(b, p):
    return struct.unpack_from(">I", b, p)[0]


def load_headers(retail, repo, dumps):
    hashes = load_hashes(repo)
    models = collections.defaultdict(list)
    for level in range(16):
        name = f"LEV{level:02d}.DGN"
        raw = (retail / name).read_bytes()
        if hashlib.sha256(raw).hexdigest() != hashes.get(name):
            raise ValueError(f"{name} hash mismatch")
        start, blocks = struct.unpack_from(">HH", raw, 0x1c)
        if not start or not blocks or (start+blocks)*2048 > len(raw):
            raise ValueError("Invalid Structure3 envelope")
        data = raw[start*2048:(start+blocks)*2048]
        count = u32(data, 0)
        if not 0 < count <= (len(data)-4)//4:
            raise ValueError("Invalid Structure3 directory")
        for entry in range(count):
            h = u32(data, 4+entry*4)
            if h+40 > len(data):
                raise ValueError("Invalid mesh header")
            nv, nf = struct.unpack_from(">HH", data, h+4)
            vo, fo = u32(data, h+8), u32(data, h+16)
            if vo+nv*12 > len(data) or fo+nf*12 > len(data):
                raise ValueError("Invalid mesh rows")
            key = (nv, nf, hashlib.sha256(data[vo:vo+nv*12]).digest())
            models[key].append((level, entry, data[fo:fo+nf*12]))

    ram = (dumps / "wram-hi.bin").read_bytes()

    def span(address, size):
        off = address - BASE
        return ram[off:off+size] if 0 <= off <= len(ram) and size <= len(ram)-off else b""

    headers = []
    for off in range(0, len(ram)-24, 4):
        nv, nf = struct.unpack_from(">HH", ram, off+4)
        if not 0 < nv <= 8192 or not 0 < nf <= 8192:
            continue
        vertices = span(u32(ram, off+8), nv*12)
        face_address = u32(ram, off+16)
        runtime = span(face_address, nf*12)
        if len(vertices) != nv*12 or len(runtime) != nf*12:
            continue
        key = (nv, nf, hashlib.sha256(vertices).digest())
        for level, entry, source in models.get(key, ()):
            if all(runtime[i:i+8] == source[i:i+8] for i in range(0, nf*12, 12)):
                headers.append((BASE+off, face_address, nf, level, entry, source, runtime))

    return headers


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dumps", "retail", "repo", "library"):
        parser.add_argument("--" + name, type=Path, required=True)
    parser.add_argument("--loader", type=Path)
    parser.add_argument("--frame", type=int, required=True)
    parser.add_argument("--require-meshes", type=int, default=1)
    parser.add_argument("--require-commands", type=int, default=1)
    args = parser.parse_args()
    headers = load_headers(args.retail, args.repo, args.dumps)

    fn = ctypes.CDLL(str(args.library.resolve())).nexus_v1_scene_material_binding
    fn.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                   ctypes.c_size_t, ctypes.POINTER(ctypes.c_uint16)]
    relocate = ctypes.CDLL(str(args.library.resolve())).nexus_v1_scene_material_relocate
    relocate.argtypes = [ctypes.c_uint16] * 3
    relocate.restype = ctypes.c_uint16
    loader = {}
    if args.loader:
        receipt = dict(line.split("=", 1) for line in
                       (args.loader / "sh2-memory-read-trace-bundle.txt").read_text().splitlines()
                       if "=" in line)
        if receipt.get("bundle_complete") != "1" or any(
                receipt.get(k) != "0" for k in ("master_dropped", "slave_dropped")):
            raise ValueError("Incomplete loader trace")
        with (args.loader / "sh2-memory-read-register-snapshots.csv").open(newline="") as stream:
            for row in csv.DictReader(stream):
                if row["instruction_pc"] == "0x60184da":
                    address = int(row["address"], 0)
                    if address in loader:
                        raise ValueError("Duplicate loader address")
                    loader[address] = int(row["r6"], 0) & 0xffff
    stats, seen, offsets = collections.Counter(), set(), set()

    def compare(fields, registers, read):
        ptr = int(registers["r9"], 0)
        matches = [h for h in headers if h[1] <= ptr < h[1]+h[2]*12 and (ptr-h[1]) % 12 == 0]
        if len(matches) != 1:
            stats["unresolved" if not matches else "ambiguous"] += 1
            return
        head, address, nf, level, entry, source, runtime = matches[0]
        index = (ptr-address)//12
        if bytes(read(ptr+i, 1) for i in range(12)) != runtime[index*12:(index+1)*12]:
            raise ValueError("Runtime face differs from snapshot")
        stats["commands"] += 1
        if head in seen:
            return
        seen.add(head)
        offset = ctypes.c_uint16()
        if not fn(source, len(source), runtime, len(runtime), nf, ctypes.byref(offset)):
            stats["mismatch"] += 1
            return
        stats["meshes"] += 1
        stats["faces"] += nf
        offsets.add(offset.value)
        for i in range(nf):
            flags, material = u16(source, i*12+8), u16(source, i*12+10)
            actual = u16(runtime, i*12+10)
            if relocate(flags, material, offset.value) != actual:
                stats["mismatch"] += 1
            base = loader.get(address+i*12+10)
            if base is not None:
                if base != offset.value or relocate(flags, material, base) != actual:
                    stats["mismatch"] += 1
                else:
                    stats["loader_rows"] += 1

    load_commands(args.dumps, args.frame, compare)
    print("Scene material bindings", dict(stats), "offsets", [hex(x) for x in sorted(offsets)])
    return int(stats["meshes"] < args.require_meshes or stats["commands"] < args.require_commands
               or stats["mismatch"] != 0)


if __name__ == "__main__":
    raise SystemExit(main())
