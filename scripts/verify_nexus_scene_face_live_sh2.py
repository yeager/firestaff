#!/usr/bin/env python3
"""Replay the live face gates with Ymir pointer snapshots and retail SH-2."""
import argparse
import csv
import ctypes
import hashlib
from pathlib import Path

from verify_nexus_scene_face_material_sh2 import MaterialMachine
from verify_nexus_title_camera_sh2 import BASE, DM_HASH, signed


class GateMachine(MaterialMachine):
    def plain(self, pc):
        op = self.read(pc, 2)
        n, m = (op >> 8) & 15, (op >> 4) & 15
        r = self.r
        if op & 0xff00 == 0xc900:
            r[0] &= op & 255
        elif op & 0xf0ff == 0x4011:
            self.t = r[n] < 0x80000000
        elif op & 0xf00f in (0x3003, 0x3007):
            a, b = signed(r[n], 32), signed(r[m], 32)
            self.t = a >= b if op & 15 == 3 else a > b
        elif op & 0xf00f == 0x600f:
            r[n] = signed(r[m] & 65535, 16) & 0xffffffff
        elif op & 0xf00f == 0x600b:
            r[n] = -r[m] & 0xffffffff
        elif op & 0xf00f == 0x6005:
            value = signed(self.read(r[m], 2), 16) & 0xffffffff
            if n != m:
                r[m] += 2
            r[n] = value
        elif op & 0xf00f == 0x000e:
            r[n] = self.read((r[0] + r[m]) & 0xffffffff, 4)
        elif op & 0xf00f == 0x000d:
            r[n] = signed(self.read((r[0] + r[m]) & 0xffffffff, 2), 16) & 0xffffffff
        elif op & 0xf00f == 0x200e:
            self.macl = ((r[n] & 65535) * (r[m] & 65535)) & 0xffffffff
        elif op & 0xf0ff == 0x001a:
            r[n] = self.macl
        elif op & 0xf00f == 0x3000:
            self.t = r[n] == r[m]
        elif op & 0xf0ff == 0x4021:
            self.t = bool(r[n] & 1)
            r[n] = (signed(r[n], 32) >> 1) & 0xffffffff
        elif op & 0xf0ff in (0x4019, 0x4009):
            r[n] >>= 8 if op & 255 == 0x19 else 2
        elif op & 0xf00f == 0x300d:
            product = (signed(r[n], 32) * signed(r[m], 32)) & 0xffffffffffffffff
            self.mach, self.macl = product >> 32, product & 0xffffffff
        elif op & 0xf0ff == 0x000a:
            r[n] = self.mach
        elif op & 0xf00f == 0x200d:
            r[n] = ((r[m] << 16) | (r[n] >> 16)) & 0xffffffff
        elif op & 0xf00f == 0x0007:
            self.macl = (r[n] * r[m]) & 0xffffffff
        elif op & 0xf0ff == 0x4001:
            self.t = bool(r[n] & 1)
            r[n] >>= 1
        else:
            super().plain(pc)


class Material(ctypes.Structure):
    _fields_ = [("control", ctypes.c_uint32)] + [
        (name, ctypes.c_uint16) for name in
        ("mode", "pmod", "palette", "flags", "material")] + [
        ("write_back", ctypes.c_int), ("continuing", ctypes.c_int)]


class Face(ctypes.Structure):
    _fields_ = [("stage", ctypes.c_int), ("address", ctypes.c_uint32),
                ("visibility", ctypes.c_uint32), ("corners", ctypes.c_uint32 * 4),
                ("depths", ctypes.c_int32 * 4), ("material", Material)]


class Bucket(ctypes.Structure):
    _fields_ = [("face", Face), ("bucket", ctypes.c_uint32), ("has_bucket", ctypes.c_int)]


class Words(ctypes.Structure):
    _fields_ = [(k, ctypes.c_uint16) for k in ("control", "pmod", "colour", "source", "size")]


class TextureFace(ctypes.Structure):
    _fields_ = [("corners", ctypes.c_uint32 * 4), ("descriptor_index", ctypes.c_uint16),
                ("words", Words)]


class Texture(ctypes.Structure):
    _fields_ = [("textured", ctypes.c_int), ("command", TextureFace)]


class Bounds(ctypes.Structure):
    _fields_ = [(k, ctypes.c_int16) for k in ("left", "right", "top", "bottom")]


class Palette(ctypes.Structure):
    _fields_ = [("gouraud", ctypes.c_uint16), ("palette_written", ctypes.c_int)]


class Flat(ctypes.Structure):
    _fields_ = [(k, ctypes.c_uint16) for k in ("control", "pmod", "colour", "gouraud")]


class PacketState(ctypes.Structure):
    _fields_ = [(k, ctypes.c_uint16) for k in ("link", "gouraud", "reserved")]


class Packet(ctypes.Structure):
    _fields_ = [("textured", ctypes.c_int), ("data", ctypes.c_uint8 * 32)]


class FlatPacket(ctypes.Structure):
    _fields_ = [("flat", ctypes.c_int), ("data", ctypes.c_uint8 * 32)]


class Submission(ctypes.Structure):
    _fields_ = [("submitted", ctypes.c_int), ("address", ctypes.c_uint32), ("bucket", ctypes.c_uint32)]


class NodeSubmission(ctypes.Structure):
    _fields_ = [("processed", ctypes.c_uint32), ("submitted", ctypes.c_uint32)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path)
    parser.add_argument("library", type=Path)
    args = parser.parse_args()
    ram = (args.capture / "wram-hi.bin").read_bytes()
    dm = (args.capture / "DM.BIN").read_bytes()
    trace = args.capture / "sh2-memory-read-register-snapshots.csv"
    if hashlib.sha256(dm).hexdigest() != DM_HASH or hashlib.sha256(ram).hexdigest() != (
        "a7a2de3b5eb22fae665faba46190ad5932fa4678a2956e7a3424042352632cc3"
    ):
        raise ValueError("Retail image identity differs")
    digest = hashlib.sha256()
    with trace.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    if digest.hexdigest() != "eb73bbb1069c12bc407aee72f5e93c98cc0cf8ceba1e25e0f804cc2305db9b1c":
        raise ValueError("Trace identity differs")
    if ram[0x8f098:0x8f1e4] != dm[0x7f098:0x7f1e4]:
        raise ValueError("Retail gate instructions differ")
    library = ctypes.CDLL(str(args.library.resolve()))
    fn = library.nexus_v1_scene_face_prepare_live
    fn.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int, ctypes.c_uint32,
                   ctypes.c_size_t, ctypes.c_size_t, ctypes.POINTER(Face)]
    bucket = library.nexus_v1_scene_face_bucket_live
    bucket.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int, ctypes.c_uint32,
                       ctypes.c_size_t, ctypes.c_size_t, ctypes.POINTER(Bucket)]
    texture = library.nexus_v1_scene_face_texture_live
    texture.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int,
                        ctypes.POINTER(Bucket), ctypes.POINTER(Texture)]
    clip = library.nexus_v1_scene_clip_face
    clip.argtypes = [ctypes.POINTER(ctypes.c_uint32), Bounds,
                     ctypes.POINTER(ctypes.c_uint32), ctypes.POINTER(ctypes.c_uint32)]
    palette = library.nexus_v1_scene_face_palette_live
    palette.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int, ctypes.c_uint32,
                        ctypes.c_uint32, ctypes.POINTER(Palette)]
    shade = library.nexus_v1_scene_shade_index
    shade.argtypes = [ctypes.c_uint32, ctypes.POINTER(ctypes.c_int32), ctypes.c_int32,
                      ctypes.POINTER(ctypes.c_uint32)]
    packet = library.nexus_v1_scene_face_packet_live
    packet.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int, ctypes.c_uint32,
                        ctypes.POINTER(Bucket), ctypes.c_uint32, ctypes.POINTER(PacketState),
                        ctypes.POINTER(Packet)]
    flat = library.nexus_v1_scene_face_flat_fields
    flat.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int, ctypes.POINTER(Material),
                     ctypes.c_uint32, ctypes.POINTER(Flat)]
    gouraud = library.nexus_v1_scene_face_gouraud_live
    gouraud.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int, ctypes.c_uint32,
                        ctypes.c_uint32, ctypes.c_uint32, ctypes.POINTER(ctypes.c_uint16)]
    flat_packet = library.nexus_v1_scene_face_flat_packet_live
    flat_packet.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int, ctypes.c_uint32,
                            ctypes.POINTER(Bucket), ctypes.c_uint32, ctypes.c_void_p,
                            ctypes.c_size_t, ctypes.POINTER(FlatPacket)]
    allocate = library.nexus_v1_scene_face_command_allocate
    allocate.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int, ctypes.c_uint32,
                         ctypes.POINTER(Bucket), ctypes.POINTER(ctypes.c_uint32)]
    submit = library.nexus_v1_scene_face_submit_staged
    submit.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int, ctypes.c_uint32,
                       ctypes.c_size_t, ctypes.c_size_t, ctypes.POINTER(Submission)]
    submit_node = library.nexus_v1_scene_node_submit_staged
    submit_node.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int, ctypes.c_uint32,
                            ctypes.c_size_t, ctypes.POINTER(NodeSubmission)]
    seen, counts, skipped = set(), [0] * 4, 0
    derived_seed = None
    with trace.open(newline="") as stream:
        for row in csv.DictReader(stream):
            if row["instruction_pc"] != "0x608f0c2":
                continue
            node, face, vis_end, screen, camera, flags = (
                int(row[k], 0) for k in ("r4", "r9", "r8", "r3", "r6", "r1"))
            key = (node, face, vis_end, screen, camera, flags)
            if key in seen:
                continue
            seen.add(key)
            if not (
                BASE <= node <= BASE + len(ram) - 48 and node % 4 == 0 and
                BASE <= face <= BASE + len(ram) - 12 and face % 2 == 0 and
                BASE + 4 <= vis_end <= BASE + len(ram) and vis_end % 4 == 0 and
                BASE <= screen <= BASE + len(ram) - 4 and screen % 4 == 0 and
                BASE <= camera <= BASE + len(ram) - 12 and camera % 4 == 0
            ):
                skipped += 1
                continue
            # Reconstruct the entry operands from the captured registers.
            image = bytearray(ram)
            def put(address, value):
                image[address-BASE:address-BASE+4] = (value & 0xffffffff).to_bytes(4, "big")
            put(node, 1)
            put(node + 4, face)
            put(node + 8, vis_end - 4)
            put(vis_end - 4, flags)
            put(BASE + 0x96880 + 40, camera)
            put(BASE + 0x96880 + 44, screen)
            indices = [int.from_bytes(image[face-BASE+i*2:face-BASE+i*2+2], "big") for i in range(4)]
            if max(indices) > 4096 or screen-BASE+max(indices)*4+4 > len(ram) or (
                camera-BASE+max(indices)*12+12 > len(ram)
            ):
                skipped += 1
                continue
            stage = check(image, node, face, vis_end, screen, camera, fn, bucket, shade)
            if stage == 3 and not derived_seed:
                derived_seed = (image, node, face, vis_end, screen, camera)
            counts[stage] += 1
    if not sum(counts):
        raise ValueError("No matching face operands")
    if not derived_seed:
        raise ValueError("No admitted face for derived gate checks")
    image, node, face, vis_end, screen, camera = derived_seed
    # Change only gate operands derived from the admitted captured face.
    # These cases exercise branches absent from the captured sample.
    for expected in (0, 1, 2):
        changed = bytearray(image)
        def put(address, value):
            changed[address-BASE:address-BASE+4] = (value & 0xffffffff).to_bytes(4, "big")
        if expected == 0:
            put(BASE + 0x96880 + 48, 0)
            put(vis_end - 4, 0x80000000)
        else:
            for i in range(4):
                index = int.from_bytes(changed[face-BASE+i*2:face-BASE+i*2+2], "big")
                if expected == 1:
                    put(screen + index*4, 0x80000000)
                else:
                    put(camera + index*12 + 8, 0)
        actual = check(changed, node, face, vis_end, screen, camera, fn, bucket, shade)
        if actual != expected:
            raise ValueError(f"Derived gate {actual} != {expected}")
    # Exercise the source depth-choice overrides and the zero-material exit.
    for mode in (0, 1, 0x1001, 2):
        for flags in (0, 0x1000, 0x2000):
            changed = bytearray(image)
            changed[node-BASE+40:node-BASE+44] = mode.to_bytes(4, "big")
            changed[node-BASE+44:node-BASE+48] = (0x12340001).to_bytes(4, "big")
            changed[face-BASE+8:face-BASE+10] = flags.to_bytes(2, "big")
            if check(changed, node, face, vis_end, screen, camera, fn, bucket, shade) != 3:
                raise ValueError("Derived depth-choice face was culled")
    for light in (0, 27, 31, 127, 255):
        changed = bytearray(image)
        changed[0x96880+48:0x96880+52] = (0x1000).to_bytes(4, "big")
        changed[vis_end-BASE-4:vis_end-BASE] = (0x80000000 | light).to_bytes(4, "big")
        if check(changed, node, face, vis_end, screen, camera, fn, bucket, shade) != 3:
            raise ValueError("Derived backface lighting was culled")
    changed = bytearray(image)
    changed[node-BASE+44:node-BASE+48] = bytes(4)
    changed[face-BASE+8:face-BASE+12] = bytes(4)
    if check(changed, node, face, vis_end, screen, camera, fn, bucket, shade) != 3:
        raise ValueError("Derived direct material did not reach material")
    changed[face-BASE+8:face-BASE+12] = bytes.fromhex("40000800")
    changed[0x747a8:0x747a8+16] = bytes(16)
    if check(changed, node, face, vis_end, screen, camera, fn, bucket, shade) != 3:
        raise ValueError("Derived remapped material did not reach material")
    check_texture(image, node, vis_end, bucket, texture, clip, packet, flat_packet)
    check_palette(image, node, palette)
    check_flat(image, flat)
    check_gouraud(image, node, face, gouraud)
    check_allocate(image, node, allocate)
    check_submit(image, node, bucket, shade, allocate, packet, flat_packet, submit, submit_node)
    # Invalid calls must preserve both the image and the caller's result.
    for verified, address, index, vertices in ((0, node, 0, 65536),
            (1, BASE - 4, 0, 65536), (1, node, 1, 65536), (1, node, 0, 0)):
        buf = ctypes.create_string_buffer(bytes(image), len(image))
        result = Face()
        ctypes.memset(ctypes.byref(result), 0x5a, ctypes.sizeof(result))
        before = bytes(result)
        if fn(buf, len(image), verified, address, index, vertices, ctypes.byref(result)):
            raise ValueError("Invalid input accepted")
        if buf.raw != image or bytes(result) != before:
            raise ValueError("Invalid input changed state")
    print("SH-2 face gates", dict(zip(("visibility", "screen", "depth", "material"), counts)),
          "unavailable final-RAM operands", skipped)


def check_submit(image, node, bucket, shade, allocate, packet, flat_packet, submit, submit_node):
    for mode in (0, 0x100, 0x200):
        for projection in (0, 1):
            changed = bytearray(image)
            def put(offset, value):
                changed[offset:offset+4] = (value & 0xffffffff).to_bytes(4, "big")
            put(0x96880, 0x80000000); put(0x96884, 8); put(0x96888, 1024)
            bias = 0x40000 if projection else 0x80000
            put(0x8f450, bias)
            put(0x96880+48, mode); put(0x96880+52, 0)
            put(0x96880+36, BASE+0xd4000)
            put(node-BASE+20, BASE+0xd0000); put(node-BASE+24, BASE+0xe0000)
            put(node-BASE+28, 2); put(node-BASE+32, BASE+0xff300); put(node-BASE+36, 0x1234)
            put(node-BASE+40, 0); put(node-BASE+44, 0x12340001 | (projection << 14))
            face = int.from_bytes(changed[node-BASE+4:node-BASE+8], "big")
            vis = int.from_bytes(changed[node-BASE+8:node-BASE+12], "big")
            put(vis-BASE, 0)
            changed[0xd0000:0xd1000] = b"\xff" * 4096
            for i in range(4):
                index = int.from_bytes(changed[face-BASE+i*2:face-BASE+i*2+2], "big")
                put(0xd4000+index*4, index % 32)
            expected = ctypes.create_string_buffer(bytes(changed), len(changed))
            actual = ctypes.create_string_buffer(bytes(changed), len(changed))
            b, address, index, result = Bucket(), ctypes.c_uint32(), ctypes.c_uint32(), Submission()
            if not bucket(expected, len(changed), 1, node, 0, 65536, ctypes.byref(b)) or not b.has_bucket:
                raise ValueError("Submission seed has no bucket")
            if not shade(b.face.visibility, b.face.depths, bias, ctypes.byref(index)) or not allocate(
                    expected, len(changed), 1, node, ctypes.byref(b), ctypes.byref(address)):
                raise ValueError("Submission reference allocation failed")
            slot = address.value-BASE
            if projection:
                state = PacketState(*(int.from_bytes(expected.raw[slot+i:slot+i+2], "big") for i in (2, 28, 30)))
                out = Packet()
                ok = packet(expected, len(changed), 1, node, ctypes.byref(b), index.value,
                            ctypes.byref(state), ctypes.byref(out))
            else:
                out = FlatPacket()
                template = (ctypes.c_uint8 * 32).from_buffer_copy(expected.raw[slot:slot+32])
                ok = flat_packet(expected, len(changed), 1, node, ctypes.byref(b), index.value,
                                 template, 32, ctypes.byref(out))
            if not ok:
                raise ValueError("Submission reference packet failed")
            ctypes.memmove(ctypes.addressof(expected)+slot, bytes(out.data), 32)
            if not submit(actual, len(changed), 1, node, 0, 65536, ctypes.byref(result)) or (
                not result.submitted or result.address != address.value or result.bucket != b.bucket or
                actual.raw != expected.raw
            ):
                raise ValueError("Composed submission differs")

            # Relocate two copies of the captured face to exercise the loop,
            # including its command links and mutable material records.
            face_bytes = changed[face-BASE:face-BASE+12]
            changed[0xd2000:0xd2018] = face_bytes * 2
            changed[0xd2100:0xd2108] = bytes(8)
            put(node-BASE, 2); put(node-BASE+4, BASE+0xd2000); put(node-BASE+8, BASE+0xd2100)
            expected = ctypes.create_string_buffer(bytes(changed), len(changed))
            actual = ctypes.create_string_buffer(bytes(changed), len(changed))
            for i in range(2):
                if not submit(expected, len(changed), 1, node, i, 65536, ctypes.byref(result)) or not result.submitted:
                    raise ValueError("Individual node face failed")
            node_result = NodeSubmission()
            if not submit_node(actual, len(changed), 1, node, 65536, ctypes.byref(node_result)) or (
                    node_result.processed != 2 or node_result.submitted != 2 or actual.raw != expected.raw):
                raise ValueError("Node face loop differs")

    # Unsupported modes and unverified images must fail before any stores.
    # A visibility rejection must succeed without allocating a command.
    for verified, mode, culled in ((0, 0, False), (1, 0x300, False), (1, 0, True)):
        changed = bytearray(image)
        changed[0x96880+48:0x96880+52] = mode.to_bytes(4, "big")
        if culled:
            vis = int.from_bytes(changed[node-BASE+8:node-BASE+12], "big") - BASE
            changed[vis:vis+4] = (0x80000000).to_bytes(4, "big")
        buf = ctypes.create_string_buffer(bytes(changed), len(changed))
        result = Submission()
        ctypes.memset(ctypes.byref(result), 0x5a, ctypes.sizeof(result))
        before = bytes(result)
        ok = submit(buf, len(changed), verified, node, 0, 65536, ctypes.byref(result))
        if buf.raw != changed or bool(ok) != culled:
            raise ValueError("Submission rejection changed RAM or returned the wrong status")
        if (culled and (result.submitted or result.address or result.bucket)) or (
                not culled and bytes(result) != before):
            raise ValueError("Submission rejection changed the wrong output")
    for count, overlap in ((0, False), (2, True)):
        changed = bytearray(image)
        changed[node-BASE:node-BASE+4] = count.to_bytes(4, 'big')
        if overlap:
            changed[node-BASE+8:node-BASE+12] = node.to_bytes(4, 'big')
        buf = ctypes.create_string_buffer(bytes(changed), len(changed))
        result = NodeSubmission()
        ok = submit_node(buf, len(changed), 1, node, 65536, ctypes.byref(result))
        if bool(ok) != (count == 0) or buf.raw != changed:
            raise ValueError('Node loop boundary changed state')


def check_allocate(image, node, allocate):
    for empty in (False, True):
        changed = bytearray(image)
        def put(offset, value, width=4):
            changed[offset:offset+width] = value.to_bytes(width, "big")
        put(0x96888, 8)
        put(node-BASE+20, BASE+0xd0000)
        put(node-BASE+24, BASE+0xe0000)
        put(node-BASE+28, 2)
        put(0xd0004, 0xffff if empty else 0, 2)
        put(0xd0006, 0xffff if empty else 1, 2)
        machine = GateMachine(bytes(changed))
        machine.r[0], machine.r[4] = 1, node
        machine.run(0x608f322, {0x608f360})
        buf = ctypes.create_string_buffer(bytes(changed), len(changed))
        bucket, address = Bucket(), ctypes.c_uint32()
        bucket.has_bucket, bucket.bucket = 1, 1
        if not allocate(buf, len(changed), 1, node, ctypes.byref(bucket), ctypes.byref(address)):
            raise ValueError("Command allocation failed")
        if address.value != machine.r[12]:
            raise ValueError("Command slot differs")
        for location, length in ((node+28, 4), (BASE+0xd0004, 4), (BASE+0xe0020+2, 2)):
            for offset in range(0, length, 2):
                start = location+offset-BASE
                if int.from_bytes(buf.raw[start:start+2], "big") != machine.read(location+offset, 2):
                    raise ValueError("Command link differs")
        if not empty:
            put(0xd0006, 7, 2)
            buf = ctypes.create_string_buffer(bytes(changed), len(changed))
            before = address.value
            if allocate(buf, len(changed), 1, node, ctypes.byref(bucket), ctypes.byref(address)) or (
                    buf.raw != changed or address.value != before):
                raise ValueError("Invalid link changed state")


def check_gouraud(image, node, face, gouraud):
    for workspace in (False, True):
        for back in (False, True):
            changed = bytearray(image)
            def put(offset, value):
                changed[offset:offset+4] = value.to_bytes(4, "big")
            put(0x96880+48, 0x200)
            put(0x96880+36, BASE+0xd0000)
            put(0x96880+52, BASE+0xff200 if workspace else 0)
            put(0xff200, BASE+0x747a8)
            put(node-BASE+32, BASE+0xff300)
            put(node-BASE+36, 0x1234)
            for i in range(4):
                index = int.from_bytes(changed[face-BASE+i*2:face-BASE+i*2+2], "big")
                put(0xd0000+index*4, index % 32)
            machine = GateMachine(bytes(changed))
            stack, packet = BASE+0xff000, BASE+0xff100
            machine.r[4], machine.r[5], machine.r[9], machine.r[12], machine.r[14] = (
                node, BASE+0x96880, face, packet, stack)
            machine.write(stack+24, 4, BASE+0xd0000)
            machine.write(stack+40, 4, 2 if back else 1)
            machine.run(0x608f658, {0x608f72a})
            buf = ctypes.create_string_buffer(bytes(changed), len(changed))
            result = ctypes.c_uint16()
            if not gouraud(buf, len(changed), 1, node, face, 0x80000000 if back else 0,
                           ctypes.byref(result)) or result.value != machine.read(packet+28, 2):
                raise ValueError("Gouraud allocation differs")
            for address in (node+32, node+34, node+36, node+38,
                            BASE+0xff300, BASE+0xff302, BASE+0xff304, BASE+0xff306):
                if int.from_bytes(buf.raw[address-BASE:address-BASE+2], "big") != machine.read(address, 2):
                    raise ValueError("Gouraud store differs")


def check_flat(image, flat):
    for mode in (0, 0x100, 0x200, 0x4000, 0x4100, 0x4200):
        for projection in (0, 2, 3):
            for palette in (0, 8):
                for shade in (0, 1, 16, 31):
                    changed = bytearray(image)
                    def put(offset, value):
                        changed[offset:offset+4] = value.to_bytes(4, "big")
                    put(0x96880+48, mode)
                    put(0x96880+52, BASE+0xff200)
                    put(0xff204, BASE+0x747a8)
                    material = Material(1 if projection == 2 else 0x5b6d, projection,
                                        0x456, palette, 0, 0, 0, 1)
                    machine = GateMachine(bytes(changed))
                    stack, packet = BASE+0xff000, BASE+0xff100
                    machine.r[0], machine.r[5], machine.r[11], machine.r[12], machine.r[13], machine.r[14] = (
                        projection, BASE+0x96880, shade, packet, material.control, stack)
                    machine.write(stack+36, 4, mode & 0xc000)
                    machine.write(stack+48, 4, material.pmod)
                    machine.write(stack+52, 4, palette)
                    machine.write(packet+28, 2, 0)
                    entry = 0x608f79c if mode & 0x200 else 0x608f58c if mode & 0x100 else 0x608f87c
                    machine.run(entry, {0x608f8ce})
                    buf = ctypes.create_string_buffer(bytes(changed), len(changed))
                    result = Flat()
                    if not flat(buf, len(changed), 1, ctypes.byref(material), shade, ctypes.byref(result)):
                        raise ValueError("Flat fields rejected")
                    actual = (result.control, result.pmod, result.colour, result.gouraud)
                    expected = tuple(machine.read(packet+offset, 2) for offset in (0, 4, 6, 28))
                    if actual != expected:
                        raise ValueError(f"Flat fields differ {mode:x}/{projection}/{palette}/{shade}: "
                                         f"{actual} != {expected}; stores {machine.stores[-5:]}")


def check_palette(image, node, palette):
    for workspace in (False, True):
        for shade in (0, 1, 16, 2047):
            changed = bytearray(image)
            def put(offset, value):
                changed[offset:offset+4] = value.to_bytes(4, "big")
            put(0x96880 + 52, BASE + 0xff200 if workspace else 0)
            put(0xff200, BASE + 0x747a8)
            put(node - BASE + 32, BASE + 0xff300)
            put(node - BASE + 36, 0x1234)
            machine = GateMachine(bytes(changed))
            packet = BASE + 0xff100
            machine.r[4], machine.r[5], machine.r[11], machine.r[12] = (
                node, BASE + 0x96880, shade, packet)
            machine.run(0x608f4f2, {0x608f522})
            native = ctypes.create_string_buffer(bytes(changed), len(changed))
            result = Palette()
            if not palette(native, len(changed), 1, node, shade, ctypes.byref(result)):
                raise ValueError("Palette resolution failed")
            if bool(result.palette_written) != workspace or result.gouraud != machine.read(packet + 28, 2):
                raise ValueError("Palette Gouraud word differs")
            for address, length in ((node + 32, 8), (BASE + 0xff300, 8)):
                for offset in range(0, length, 2):
                    start = address + offset - BASE
                    if int.from_bytes(native.raw[start:start+2], "big") != machine.read(address+offset, 2):
                        raise ValueError("Palette store differs")
    changed = bytearray(image)
    changed[0x96880+52:0x96880+56] = (BASE - 4).to_bytes(4, "big")
    native = ctypes.create_string_buffer(bytes(changed), len(changed))
    result = Palette()
    if palette(native, len(changed), 1, node, 0, ctypes.byref(result)) or native.raw != changed:
        raise ValueError("Invalid palette workspace changed state")


def check_texture(image, node, vis_end, bucket, texture, clip, packet_fn, flat_packet):
    for mode, material_mode in ((0x100, 1), (0x100, 0), (0, 1), (0x200, 1), (0x200, 0)):
        changed = bytearray(image)
        def put(offset, value):
            changed[offset:offset+4] = (value & 0xffffffff).to_bytes(4, "big")
        put(vis_end - BASE - 4, 0)
        put(node - BASE + 44, 0x12340001 | (material_mode << 14))
        put(0x96880, 0x80000000)
        put(0x96884, 8)
        put(0x96888, 1024)
        put(0x96880 + 48, mode)
        put(0x96880 + 52, 0)
        if mode == 0x200:
            put(0x96880 + 36, BASE+0xd0000)
            put(node-BASE+32, BASE+0xff300)
            put(node-BASE+36, 0x1234)
            face = int.from_bytes(changed[node-BASE+4:node-BASE+8], "big")
            for i in range(4):
                index = int.from_bytes(changed[face-BASE+i*2:face-BASE+i*2+2], "big")
                put(0xd0000+index*4, index % 32)
        native = ctypes.create_string_buffer(bytes(changed), len(changed))
        b, result = Bucket(), Texture()
        if not bucket(native, len(changed), 1, node, 0, 65536, ctypes.byref(b)) or not b.has_bucket:
            raise ValueError("Texture seed has no bucket")
        if not texture(native, len(changed), 1, ctypes.byref(b), ctypes.byref(result)):
            raise ValueError("Texture resolution failed")
        if bool(result.textured) != (mode in (0, 0x100, 0x200) and material_mode == 1):
            raise ValueError("Texture branch differs")
        if material_mode == 0:
            check_flat_packet(native, changed, node, b, mode, clip, flat_packet)
        if not result.textured:
            continue
        edges = [signed(int.from_bytes(changed[0x97450+i*4:0x97454+i*4], "big"), 32)
                 for i in range(4)]
        corners, control = (ctypes.c_uint32 * 4)(), ctypes.c_uint32()
        if not clip(b.face.corners, Bounds(*edges), corners, ctypes.byref(control)):
            raise ValueError("Clip failed")
        if list(corners) != list(result.command.corners):
            raise ValueError("Texture corners differ")
        machine = GateMachine(bytes(changed))
        stack, packet = BASE + 0xff000, BASE + 0xff100
        machine.r[4], machine.r[5], machine.r[10], machine.r[12], machine.r[13], machine.r[14] = (
            node, BASE + 0x96880, b.face.material.control, packet, control.value, stack)
        machine.r[9] = b.face.address
        machine.write(stack + 24, 4, BASE+0xd0000)
        machine.write(stack + 40, 4, 2 if b.face.visibility & 0x80000000 else 1)
        machine.write(stack + 28, 4, mode)
        machine.write(stack + 44, 4, b.face.material.mode)
        machine.write(stack + 48, 4, b.face.material.pmod)
        machine.write(stack + 52, 4, b.face.material.palette)
        if machine.run(0x608f4cc, {0x608f8ce}) != 0x608f8ce:
            raise ValueError("Texture replay failed")
        actual = result.command.words
        for offset, field in ((0, "control"), (4, "pmod"), (6, "colour"),
                              (8, "source"), (10, "size")):
            if getattr(actual, field) != machine.read(packet + offset, 2):
                raise ValueError(f"Texture word differs at {offset}")
        if result.command.descriptor_index != machine.r[13] & 0x7ff:
            raise ValueError("Texture descriptor differs")
        state = PacketState(0x123, 0x456, 0xffff)
        for workspace in (False, True):
            staged = bytearray(native.raw)
            def store(offset, value):
                staged[offset:offset+4] = value.to_bytes(4, "big")
            if workspace:
                store(0x96880+52, BASE+0xff200)
                store(0xff200, BASE+0x747a8)
                store(node-BASE+32, BASE+0xff300)
                store(node-BASE+36, 0x1234)
            buf = ctypes.create_string_buffer(bytes(staged), len(staged))
            output = Packet()
            if not packet_fn(buf, len(staged), 1, node, ctypes.byref(b), 1,
                          ctypes.byref(state), ctypes.byref(output)) or not output.textured:
                raise ValueError("Packet composition failed")
            data = bytes(output.data)
            words = [int.from_bytes(data[i:i+2], "big") for i in range(0, 32, 2)]
            fields = result.command.words
            expected = [fields.control, state.link, fields.pmod, fields.colour,
                        fields.source, fields.size]
            for corner in result.command.corners:
                expected.extend((corner >> 16, corner & 65535))
            gouraud = (0x1234 if mode == 0x200 or workspace else
                       (1 + int.from_bytes(staged[0x96880+56:0x96880+60], "big")) & 65535) if mode else 0
            if words != expected + [gouraud, state.reserved]:
                raise ValueError("Composed packet differs")
            if workspace and mode:
                store(0x96880+32, BASE-4)
                buf = ctypes.create_string_buffer(bytes(staged), len(staged))
                before = bytes(output)
                if packet_fn(buf, len(staged), 1, node, ctypes.byref(b), 1,
                          ctypes.byref(state), ctypes.byref(output)) or buf.raw != staged or bytes(output) != before:
                    raise ValueError("Failed packet did not roll back palette stores")


def check_flat_packet(native, image, node, bucket, mode, clip, fn):
    edges = [signed(int.from_bytes(image[0x97450+i*4:0x97454+i*4], "big"), 32) for i in range(4)]
    corners, control = (ctypes.c_uint32 * 4)(), ctypes.c_uint32()
    if not clip(bucket.face.corners, Bounds(*edges), corners, ctypes.byref(control)):
        raise ValueError("Flat clip failed")
    template = (ctypes.c_uint8 * 32).from_buffer_copy(image[0xff100:0xff120])
    machine = GateMachine(bytes(image))
    stack, packet = BASE+0xff000, BASE+0xff100
    machine.r[4], machine.r[5], machine.r[9], machine.r[10], machine.r[11], machine.r[12], machine.r[13], machine.r[14] = (
        node, BASE+0x96880, bucket.face.address, bucket.face.material.control, 1, packet, control.value, stack)
    for offset, value in ((24, BASE+0xd0000), (28, mode), (36, mode & 0xc000),
                          (40, 2 if bucket.face.visibility & 0x80000000 else 1),
                          (44, bucket.face.material.mode), (48, bucket.face.material.pmod),
                          (52, bucket.face.material.palette)):
        machine.write(stack+offset, 4, value)
    for i, corner in enumerate(corners):
        machine.write(packet+12+i*4, 4, corner)
    machine.run(0x608f4cc, {0x608f8ce})
    result = FlatPacket()
    if not fn(native, len(image), 1, node, ctypes.byref(bucket), 1, template, 32, ctypes.byref(result)) or not result.flat:
        raise ValueError("Flat packet rejected")
    expected = bytes(machine.read(packet+i, 1) for i in range(32))
    if bytes(result.data) != expected:
        raise ValueError("Flat packet differs")


def check(image, node, face, vis_end, screen, camera, fn, bucket, shade):
    indices = [int.from_bytes(image[face-BASE+i*2:face-BASE+i*2+2], "big") for i in range(4)]
    machine = GateMachine(bytes(image))
    stack = BASE + 0xff000
    machine.r[4], machine.r[6], machine.r[8], machine.r[9], machine.r[14] = (
        node, camera, vis_end - 4, face, stack)
    machine.write(stack + 20, 4, screen)
    mode = int.from_bytes(image[0x96880+48:0x96880+52], "big")
    machine.write(stack + 32, 4, mode & 0x1000)
    stop = machine.run(0x608f098, {0x608f8ce, 0x608f16c, 0x608f1d6})
    if stop == 0x608f16c:
        stop = machine.run(stop, {0x608f1d6, 0x608f1e4})
        stage = 2 if stop == 0x608f1d6 else 3
    else:
        stage = 0 if stop == 0x608f8ce else 1
    buf = ctypes.create_string_buffer(bytes(image), len(image))
    result = Face()
    if not fn(buf, len(image), 1, node, 0, 65536, ctypes.byref(result)):
        raise ValueError(f"Native rejected {node:x}/{face:x}")
    if result.stage != stage or result.address != face:
        raise ValueError(f"Gate differs {node:x}/{face:x}: {result.stage} != {stage}")
    if stage >= 1:
        corners = [machine.read(stack + i*4, 4) for i in range(4)]
        if list(result.corners) != corners:
            raise ValueError("Screen corners differ")
    if stage >= 2:
        depths = [signed(machine.read(camera + i*12 + 8, 4), 32) for i in indices]
        if list(result.depths) != depths:
            raise ValueError("Camera depths differ")
    reject = stage in (1, 2)
    if stage == 3:
        stop = machine.run(0x608f1e4, {0x608f1d6, 0x608f29c})
        reject = stop == 0x608f1d6
        if bool(result.material.continuing) == reject:
            raise ValueError(f"Material continuation differs: {stop:x}, native {result.material.continuing}, "
                             f"control {result.material.control:x}, node {node:x}, face {face:x}")
        if not reject:
            # Run the retail depth choice using the gate's live sum, min and max.
            machine.run(0x608f29c, {0x608f2d2})
            selected = signed(machine.r[0], 32)
            machine.run(0x608f2d2, {0x608f2f4})
            index = ctypes.c_uint32()
            if not shade(result.visibility, result.depths, 0x80000, ctypes.byref(index)) or index.value != machine.r[11]:
                raise ValueError(f"Lighting index differs: {index.value:x} != {machine.r[11]:x}")
            # Derive a valid renderer depth range from these captured depths.
            changed = bytearray(image)
            near = min(result.depths)
            for offset, value in ((0, near), (4, 8), (8, 1024)):
                changed[0x96880+offset:0x96884+offset] = (value & 0xffffffff).to_bytes(4, "big")
            native = ctypes.create_string_buffer(bytes(changed), len(changed))
            result_bucket = Bucket()
            if not bucket(native, len(changed), 1, node, 0, 65536, ctypes.byref(result_bucket)):
                raise ValueError("Native bucket rejected")
            machine.run(0x608f2f4, {0x608f304})
            for offset in (12, 16):
                start = node - BASE + offset
                if int.from_bytes(native.raw[start:start+4], "big") != machine.read(node+offset, 4):
                    raise ValueError(f"Node depth extrema differ at {node+offset:x}: "
                                     f"{int.from_bytes(native.raw[start:start+4], 'big'):x} != "
                                     f"{machine.read(node+offset, 4):x}; selected {selected:x}")
            expected = min(1023, max(0, selected - near) >> 8)
            if not result_bucket.has_bucket or result_bucket.bucket != expected:
                raise ValueError(f"Depth bucket differs: {result_bucket.bucket} != {expected}")
    if reject:
        machine.run(0x608f1d6, {0x608f8ce})
    for address in (vis_end - 4, face + 8):
        offset = address - BASE
        if int.from_bytes(buf.raw[offset:offset+4], "big") != machine.read(address, 4):
            raise ValueError(f"Live store differs at {address:08x}")
    return stage


if __name__ == "__main__":
    main()
