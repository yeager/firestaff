#!/usr/bin/env python3
"""Verify the bounds callback registration and direct-call setup in retail SH-2."""
import argparse
import csv
import ctypes
import hashlib
import struct
from pathlib import Path

from verify_nexus_title_camera_sh2 import BASE, CODE, DM_HASH, Machine, signed

TRACE_HASHES = {
    "wram-hi.bin": "68a7162dc7befd35f67d9f9d7e8e929dadcd961a7e9c52fa4a9e618bbdeca702",
    "sh2-memory-read-register-snapshots.csv": "8716afaa1cd2ae7e9aab7b3dd90db5d8e34b123864c2d73bbf5cbdd2bcf7e7a4",
    "sh2-memory-read-trace.csv": "bceefa904ceeffe366223e889216eabfaa8e78060e88d73bbb3e2f461a2f75e6",
    "sh2-memory-read-trace-bundle.txt": "88dbf2fc0bc4e2c1d6438033daf6f3bb7cb203e13aa7ff022b019f9a078d6191",
}

RAM_HASH = "68a7162dc7befd35f67d9f9d7e8e929dadcd961a7e9c52fa4a9e618bbdeca702"
CONTEXT_RAM_HASH = "3ee642a910e59cee979fa3c039ae5f8352fd9db9a45e165f15cf4ec321859100"


class RegisterMachine(Machine):
    def __init__(self, ram):
        super().__init__(ram)
        self.notifications = []

    def write(self, address, size, value):
        if address == 0x21000000 and size == 2:
            self.notifications.append(value & 0xffff)
        else:
            super().write(address, size, value)

    def plain(self, pc):
        op = self.read(pc, 2)
        n, m = (op >> 8) & 15, (op >> 4) & 15
        if op & 0xf00f == 0x6000:  # MOV.B @Rm,Rn
            self.r[n] = signed(self.read(self.r[m], 1), 8) & 0xffffffff
        elif op & 0xff00 == 0xca00:  # XOR #imm,R0
            self.r[0] ^= op & 255
        elif op & 0xf00f == 0x600e:  # EXTS.B Rm,Rn
            self.r[n] = signed(self.r[m] & 255, 8) & 0xffffffff
        else:
            super().plain(pc)


class FaceModeMachine(Machine):
    def plain(self, pc):
        op = self.read(pc, 2)
        n, m = (op >> 8) & 15, (op >> 4) & 15
        if op & 0xf0ff == 0x4011:  # CMP/PZ
            self.t = signed(self.r[n], 32) >= 0
        elif op & 0xf0ff == 0x4021:  # SHAR
            self.r[n] = (signed(self.r[n], 32) >> 1) & 0xffffffff
        elif op & 0xff00 == 0xc800:  # TST #imm,R0
            self.t = (self.r[0] & (op & 255)) == 0
        elif op & 0xff00 == 0xc900:  # AND #imm,R0
            self.r[0] &= op & 255
        elif op & 0xf00f == 0x000e:  # MOV.L @(R0,Rm),Rn
            self.r[n] = self.read((self.r[0] + self.r[m]) & 0xffffffff, 4)
        else:
            super().plain(pc)


class Batch(ctypes.Structure):
    _fields_ = [("target", ctypes.c_uint32), ("direct_node", ctypes.c_uint32),
                ("callback_node", ctypes.c_uint32), ("notification", ctypes.c_uint16)]


class BoundsCall(ctypes.Structure):
    _fields_ = [("node", ctypes.c_uint32), ("argument5", ctypes.c_uint32),
                ("argument6", ctypes.c_uint32)]


class Wait(ctypes.Structure):
    _fields_ = [("status_value", ctypes.c_uint8), ("priority_value", ctypes.c_uint16)]


class WaitMachine(Machine):
    def __init__(self, ram, priority):
        super().__init__(ram)
        self.status_reads = 0
        self.priority = priority
        self.writes = []

    def read(self, address, size):
        if address == 0xfffffe11 and size == 1:
            self.status_reads += 1
            return 0 if self.status_reads == 1 else 0x80
        if address == 0xfffffe92 and size == 2:
            return self.priority
        return super().read(address, size)

    def write(self, address, size, value):
        if (address, size) in ((0xfffffe11, 1), (0xfffffe92, 2)):
            self.writes.append((address, value & ((1 << (size * 8)) - 1)))
        else:
            super().write(address, size, value)

    def plain(self, pc):
        op = self.read(pc, 2)
        n, m = (op >> 8) & 15, (op >> 4) & 15
        if op & 0xf00f == 0x6000:
            self.r[n] = signed(self.read(self.r[m], 1), 8) & 0xffffffff
        elif op & 0xf00f == 0x600c:
            self.r[n] = self.r[m] & 255
        elif op & 0xf00f == 0x3000:
            self.t = self.r[n] == self.r[m]
        elif op & 0xf00f == 0x2000:
            self.write(self.r[n], 1, self.r[m])
        elif op & 0xff00 == 0xcb00:
            self.r[0] |= op & 255
        else:
            super().plain(pc)


class Traversal(ctypes.Structure):
    _fields_ = [("preparation_context", ctypes.c_uint32), ("projection_context", ctypes.c_uint32),
                ("target", ctypes.c_uint32), ("direct_node", ctypes.c_uint32),
                ("callback_node", ctypes.c_uint32), ("notification", ctypes.c_uint16),
                ("phase", ctypes.c_uint), ("executed", ctypes.c_uint)]


def verify_context_initialization(library, dm, ram):
    from verify_nexus_title_render_context_sh2 import ContextMachine
    start, stop = 0x06089a42, 0x06089a7a
    if ram[start-BASE:stop-BASE] != dm[start-CODE:stop-CODE]:
        raise ValueError("Face-work initialization instructions differ")
    initialize_work = library.nexus_v1_scene_context_initialize
    initialize_work.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int]
    machine = ContextMachine(ram)
    # The preceding context initializer resets the depth accumulators.
    machine.write(0x060970c0, 4, 0x7fffffff)
    machine.write(0x060970c4, 4, 0x80000000)
    machine.r[7], machine.r[14] = 0x060970c0, 0x060970c4
    machine.run(start, {stop})
    expected = bytearray(ram)
    for pc, addr, width, value in machine.stores:
        expected[addr-BASE:addr-BASE+width] = value.to_bytes(width, "big")
    native = ctypes.create_string_buffer(ram, len(ram))
    if not initialize_work(native, len(ram), 1):
        raise ValueError("Renderer context initialization failed")
    for offset in (0x96924, 0x96954):
        if native.raw[offset+12:offset+32] != expected[offset+12:offset+32]:
            raise ValueError("Face-work initialization differs from SH-2")
    start, stop = 0x06089190, 0x060891ca
    if ram[start-BASE:stop-BASE] != dm[start-CODE:stop-CODE]:
        raise ValueError("Bounds context instructions differ")
    initialize = library.nexus_v1_scene_bounds_context_initialize
    initialize.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int]
    for values in ((0, 0, 0, 0, 0), (0x06012340, 0xffffffff, 7, 0x80000000, 19),
                   tuple(int.from_bytes(ram[o:o+4], "big") for o in range(0x970a0, 0x970b4, 4))):
        source = bytearray(ram)
        for i, value in enumerate(values):
            source[0x970a0+4*i:0x970a4+4*i] = value.to_bytes(4, "big")
        machine = Machine(source)
        machine.r[14] = 0
        machine.run(start, {stop})
        expected = bytearray(source)
        for address, value in machine.mem.items():
            expected[address-BASE] = value
        native = ctypes.create_string_buffer(bytes(source), len(source))
        if initialize(native, len(source), 0) or native.raw != source:
            raise ValueError("Unverified bounds context changed memory")
        if not initialize(native, len(source), 1) or native.raw != expected:
            raise ValueError("Bounds context stores differ from SH-2")
    start, stop = 0x06089da8, 0x06089de8
    if ram[start-BASE:stop-BASE] != dm[start-CODE:stop-CODE]:
        raise ValueError("Bounds face mode instructions differ")
    modes = library.nexus_v1_scene_bounds_face_modes_initialize
    modes.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int, ctypes.c_uint32]
    node = 0x06067634
    for flags in (0, 0x0800, 0x0860, 0x0fe0, 0x1800, 0x7fff, 0x8000, 0x8800,
                  0x8960, 0x9800, 0xb800, 0xbfe0, 0xffff):
        source = bytearray(ram)
        # Distinct table entries expose incorrect signed shifts and indexes.
        for index in range(64):
            source[0x96800+4*index:0x96804+4*index] = (0x06080000 + 4*index).to_bytes(4, "big")
        source[node-BASE+10:node-BASE+12] = flags.to_bytes(2, "big")
        machine = FaceModeMachine(source)
        machine.r[14], machine.r[12], machine.r[13], machine.r[11] = node, 0x06096924, 0x06096954, 0
        machine.run(start, {stop})
        expected = bytearray(source)
        for address, value in machine.mem.items():
            expected[address-BASE] = value
        native = ctypes.create_string_buffer(bytes(source), len(source))
        if not modes(native, len(source), 1, node) or native.raw != expected:
            raise ValueError(f"Bounds face mode stores differ for {flags:04x}")
    register = library.nexus_v1_scene_bounds_register_face_work
    register.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int, ctypes.POINTER(Batch)]
    machine = RegisterMachine(ram)
    machine.plain(0x06089de8)
    machine.plain(0x06089dea)
    target, callback = machine.r[4], machine.r[5]
    machine.pr = 0x060ff000
    machine.run(0x0608d318, {machine.pr})
    expected = bytearray(ram)
    for _, address, width, value in machine.stores:
        if address != 0x21000000:
            expected[address-BASE:address-BASE+width] = value.to_bytes(width, "big")
    native, batch = ctypes.create_string_buffer(ram, len(ram)), Batch()
    if not register(native, len(ram), 1, ctypes.byref(batch)) or native.raw != expected or (
        batch.target, batch.direct_node, batch.callback_node, batch.notification
    ) != (target, 0x06096924, callback, 0xffff) or machine.notifications != [0xffff]:
        raise ValueError("Face-work registration differs from SH-2")


def verify_render_walk(library, ram):
    from verify_nexus_title_render_context_sh2 import ContextMachine
    class Dispatch(ctypes.Structure):
        _fields_ = [(name, ctypes.c_uint32) for name in
                    ("target", "argument4", "argument5", "argument6", "argument7")] + [
                        ("invoke", ctypes.c_int)]
    idle = library.nexus_v1_scene_bounds_title_callback_idle
    idle.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(Dispatch)]
    for gate in (0, 1, 0x80000000):
        source = bytearray(ram)
        source[0x64608:0x6460c] = gate.to_bytes(4, "big")
        machine = ContextMachine(source)
        stop = machine.run(0x0601485c, {0x06014866, 0x0601486a})
        dest = ctypes.create_string_buffer(bytes(source), len(source))
        request = Dispatch(target=0x0601484a, invoke=1)
        if bool(idle(None, dest, len(source), ctypes.byref(request))) != (stop == 0x06014866) or dest.raw != source:
            raise ValueError("Title callback idle gate differs from SH-2")
    class Node(ctypes.Structure):
        _fields_ = [(name, ctypes.c_uint32) for name in ("address", "mesh", "parent")] + [
            ("matrix", ctypes.c_int32 * 12)]

    class Submission(ctypes.Structure):
        _fields_ = [("processed", ctypes.c_uint32), ("submitted", ctypes.c_uint32)]

    p, z, i, u = ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int, ctypes.c_uint32
    def function(name, types):
        result = getattr(library, "nexus_v1_" + name)
        result.argtypes = types
        return result

    begin = function("scene_bounds_begin_node", [p, z, i, ctypes.POINTER(Node), ctypes.POINTER(Traversal)])
    service = function("scene_bounds_service", [p, z, i, ctypes.POINTER(Traversal), i])
    modes = function("scene_bounds_face_modes_initialize", [p, z, i, u])
    register = function("scene_bounds_register_face_work", [p, z, i, ctypes.POINTER(Batch)])
    submit = function("scene_node_submit_staged", [p, z, i, u, z, ctypes.POINTER(Submission)])
    dispatch = function("scene_bounds_face_dispatch", [p, z, i, ctypes.POINTER(Traversal), ctypes.POINTER(Dispatch)])
    finish = function("scene_bounds_finish_node", [p, z, i, ctypes.POINTER(Traversal)])
    callback = ctypes.CFUNCTYPE(i, p, p, z, ctypes.POINTER(Dispatch))
    walk = function("scene_bounds_walk_node_render", [p, z, i, ctypes.POINTER(Node), callback, p])
    seed = bytearray(ram)
    # Bind the captured node to the first transform slot for this replay.
    seed[0x971d4:0x971d8] = bytes(4)
    node = Node(0x06067634, struct.unpack_from(">I", ram, 0x67634 + 24)[0], 0)
    node.matrix[:] = struct.unpack_from(">12i", ram, 0x97174)
    expected = ctypes.create_string_buffer(bytes(seed), len(seed))
    actual = ctypes.create_string_buffer(bytes(seed), len(seed))
    state, batch, request, result = Traversal(), Batch(), Dispatch(), Submission()
    if not begin(expected, len(seed), 1, ctypes.byref(node), ctypes.byref(state)):
        raise ValueError("Captured node preparation failed")
    for _ in range(2):
        for event in (0, 1, 2):
            if not service(expected, len(seed), 1, ctypes.byref(state), event):
                raise ValueError("Bounds pass failed")
    if not modes(expected, len(seed), 1, node.address) or not register(expected, len(seed), 1, ctypes.byref(batch)):
        raise ValueError("Face-work registration failed")
    vertices = struct.unpack_from(">H", expected.raw, node.mesh-BASE+2)[0]
    processed = submitted = 0
    for address in (batch.direct_node, batch.callback_node):
        if not submit(expected, len(seed), 1, address, vertices, ctypes.byref(result)):
            raise ValueError("Captured face work failed")
        processed += result.processed
        submitted += result.submitted
    if not processed:
        raise ValueError("Captured face work was empty")
    if not dispatch(expected, len(seed), 1, ctypes.byref(state), ctypes.byref(request)):
        raise ValueError("Node callback dispatch failed")
    calls = []
    @callback
    def record(context, image, size, data):
        calls.append(bytes(data.contents))
        return 1
    if not finish(expected, len(seed), 1, ctypes.byref(state)) or not walk(
        actual, len(seed), 1, ctypes.byref(node), record, None
    ) or actual.raw != expected.raw or calls != ([bytes(request)] if request.invoke else []):
        raise ValueError("Rendered bounds walk differs from staged operations")
    @callback
    def reject(context, image, size, data):
        return 0
    if request.invoke:
        actual = ctypes.create_string_buffer(bytes(seed), len(seed))
        if walk(actual, len(seed), 1, ctypes.byref(node), reject, None) or actual.raw != seed:
            raise ValueError("Rejected callback changed RAM")
    scene_walk = function("scene_bounds_walk_render",
                          [p, z, i, ctypes.POINTER(Node), z, callback, p, ctypes.POINTER(z)])
    nodes = (Node * 3)(node, Node(), node)
    expected = ctypes.create_string_buffer(bytes(seed), len(seed))
    actual = ctypes.create_string_buffer(bytes(seed), len(seed))
    calls.clear()
    for item in (nodes[0], nodes[2]):
        if not walk(expected, len(seed), 1, ctypes.byref(item), record, None):
            raise ValueError("Repeated node walk failed")
    machine = ContextMachine(expected.raw)
    machine.r[14], machine.r[12] = 0x06096924, 0x06096954
    machine.run(0x06089558, {0x06089564})
    published = bytearray(expected.raw)
    for pc, addr, width, value in machine.stores:
        published[addr-BASE:addr-BASE+width] = value.to_bytes(width, "big")
    ctypes.memmove(expected, bytes(published), len(published))
    expected_calls = calls[:]
    calls.clear()
    node_count = z(99)
    if not scene_walk(actual, len(seed), 1, nodes, 3, record, None, ctypes.byref(node_count)) or \
            node_count.value != 2 or actual.raw != expected.raw or calls != expected_calls:
        raise ValueError("Scene bounds walk differs from ordered node walks")
    nodes[2].mesh ^= 4
    before = actual.raw
    node_count.value = 99
    if scene_walk(actual, len(seed), 1, nodes, 3, record, None, ctypes.byref(node_count)) or \
            actual.raw != before or node_count.value != 99:
        raise ValueError("Invalid scene walk changed its output")
    return processed, submitted


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("ram", type=Path)
    parser.add_argument("native_library", type=Path)
    parser.add_argument("--trace", type=Path, help="Pinned Ymir bounds preparation trace")
    parser.add_argument("--context-only", action="store_true", help="Verify only the bounds context stores using the cell-bounds capture")
    parser.add_argument("--render-walk-only", action="store_true", help="Replay the rendered bounds walk using the cell-bounds capture")
    args = parser.parse_args()
    dm, ram = args.dm.read_bytes(), args.ram.read_bytes()
    if args.context_only or args.render_walk_only:
        if hashlib.sha256(dm).hexdigest() != DM_HASH or hashlib.sha256(ram).hexdigest() != CONTEXT_RAM_HASH:
            raise ValueError("Context input identity mismatch")
        library = ctypes.CDLL(str(args.native_library.resolve()))
        if args.context_only:
            verify_context_initialization(library, dm, ram)
            print("Bounds context stores match SH-2")
        else:
            for start, stop in ((0x0601485c, 0x0601486a), (0x060148b8, 0x060148bc)):
                if ram[start-BASE:stop-BASE] != dm[start-CODE:stop-CODE]:
                    raise ValueError("Title callback gate instructions differ")
            processed, submitted = verify_render_walk(library, ram)
            print(f"Rendered bounds walk matches staged operations, {processed} faces, {submitted} submissions")
        return
    if hashlib.sha256(dm).hexdigest() != DM_HASH or hashlib.sha256(ram).hexdigest() != RAM_HASH:
        raise ValueError("Input identity mismatch")
    for start, end in ((0x06089d7c, 0x06089da8), (0x0608d318, 0x0608d328),
                       (0x06089534, 0x06089558), (0x06089c42, 0x06089c66),
                       (0x06089d66, 0x06089d6e), (0x06089d7a, 0x06089d7c),
                       (0x0608d328, 0x0608d344)):
        if ram[start-BASE:end-BASE] != dm[start-CODE:end-CODE]:
            raise ValueError("Retail instructions differ")

    # Inspect the call setup without executing the asynchronous hardware calls.
    machine = Machine(ram)
    machine.r[8] = 0x0608d318
    pc, calls = 0x06089d7c, []
    while pc < 0x06089da8:
        op = machine.read(pc, 2)
        if op & 0xf0ff == 0x400b:
            calls.append((machine.r[(op >> 8) & 15], machine.r[4], machine.r[5]))
            machine.plain(pc + 2)
            pc += 4
        else:
            machine.plain(pc)
            pc += 2
    expected = [(0x0608d318, 0x0608a308, 0x060968f8),
                (0x0608a308, 0x060968cc, None),
                (0x0608d328, None, None),
                (0x0608d318, 0x0608a376, 0x060968f8),
                (0x0608a376, 0x060968cc, None),
                (0x0608d328, None, None)]
    if len(calls) != len(expected) or any(
        any(want is not None and got != want for got, want in zip(call, target))
        for call, target in zip(calls, expected)
    ):
        raise ValueError(f"Unexpected call sequence {calls}")

    library = ctypes.CDLL(str(args.native_library.resolve()))
    verify_context_initialization(library, dm, ram)
    wait = library.nexus_v1_scene_bounds_wait
    wait.argtypes = [ctypes.c_uint8, ctypes.c_uint16, ctypes.POINTER(Wait)]
    for priority in (0, 0x1234, 0xffff):
        machine = WaitMachine(ram, priority)
        machine.pr = 0x060ff000
        machine.run(0x0608d328, {machine.pr})
        result = Wait(0x55, 0x5555)
        if wait(0, priority, ctypes.byref(result)) != 2 or (
            result.status_value, result.priority_value
        ) != (0x55, 0x5555):
            raise ValueError("Pending hardware wait changed output")
        if wait(0x80, priority, ctypes.byref(result)) != 1 or machine.writes != [
            (0xfffffe11, result.status_value), (0xfffffe92, result.priority_value)
        ] or machine.status_reads != 2:
            raise ValueError("Hardware wait writes differ")
    resolve = library.nexus_v1_scene_bounds_call_from_work_ram
    resolve.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int, ctypes.POINTER(BoundsCall)]
    source = ctypes.create_string_buffer(ram, len(ram))
    for flag in range(256):
        source[0x971d7] = bytes([flag])
        for start, stop in ((0x06089534, 0x06089554), (0x06089c42, 0x06089c62)):
            machine = RegisterMachine(ram)
            machine.write(0x060971d7, 1, flag)
            machine.r[15] = 0x060ff000
            machine.run(start, {stop})
            machine.plain(stop + 2)
            call = BoundsCall()
            if not resolve(source, len(ram), 1, ctypes.byref(call)) or (
                call.node, call.argument5, call.argument6
            ) != tuple(machine.r[4:7]):
                raise ValueError(f"Bounds call differs at {start:08x}, flag {flag}")
    machine = Machine(ram)
    machine.r[14] = int.from_bytes(ram[0x97110:0x97114], "big")
    machine.plain(0x06089d66)
    machine.plain(0x06089d7a)
    if machine.r[4] != int.from_bytes(ram[machine.r[14] - BASE + 24:
                                              machine.r[14] - BASE + 28], "big"):
        raise ValueError("Bounds preparation mesh pointer differs")
    native = library.nexus_v1_scene_bounds_register_batch
    native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int,
                       ctypes.c_uint32, ctypes.c_int, ctypes.POINTER(Batch)]
    native.restype = ctypes.c_int
    context = 0x060969ac
    direct = int.from_bytes(ram[0x969c4:0x969c8], "big")
    callback = int.from_bytes(ram[0x969c8:0x969cc], "big")
    for flags, target in ((0, 0x0608a308), (1, 0x0608a376)):
        machine = RegisterMachine(ram)
        machine.r[4], machine.r[5], machine.pr = target, callback, 0x060ff000
        machine.run(0x0608d318, {machine.pr})
        expected_ram = bytearray(ram)
        for _, address, width, value in machine.stores:
            if address == 0x21000000:
                continue
            expected_ram[address-BASE:address-BASE+width] = value.to_bytes(width, "big")
        dest, batch = ctypes.create_string_buffer(ram, len(ram)), Batch()
        if not native(dest, len(ram), 1, context, flags, ctypes.byref(batch)) or (
            batch.target, batch.direct_node, batch.callback_node, batch.notification
        ) != (target, direct, callback, 0xffff) or machine.notifications != [0xffff] or dest.raw != expected_ram:
            raise ValueError("Native callback registration differs")
    for context, flags, verified in ((0x060969ad, 0, 1), (0x060ffff0, 0, 1),
                                     (0x060969ac, 2, 1), (0x060969ac, 0, 0)):
        dest, batch = ctypes.create_string_buffer(ram, len(ram)), Batch()
        if native(dest, len(ram), verified, context, flags, ctypes.byref(batch)) or dest.raw != ram:
            raise ValueError("Invalid registration changed RAM")
    if args.trace:
        for name, digest in TRACE_HASHES.items():
            if hashlib.sha256((args.trace / name).read_bytes()).hexdigest() != digest:
                raise ValueError(f"Trace identity differs: {name}")
        if (args.trace / "wram-hi.bin").read_bytes() != ram:
            raise ValueError("Trace RAM differs")
        prepare = library.nexus_v1_scene_bounds_prepare
        prepare.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int] + [ctypes.c_uint32]*4
        execute = library.nexus_v1_scene_bounds_execute_batch
        execute.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int, ctypes.c_uint32,
                            ctypes.POINTER(Batch), ctypes.c_int]
        begin = library.nexus_v1_scene_bounds_begin
        begin.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int] + [
            ctypes.c_uint32]*5 + [ctypes.POINTER(Traversal)]
        service = library.nexus_v1_scene_bounds_service
        service.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int,
                            ctypes.POINTER(Traversal), ctypes.c_int]
        begin_live = library.nexus_v1_scene_bounds_begin_from_work_ram
        begin_live.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int,
                               ctypes.POINTER(Traversal)]
        class SceneTransform(ctypes.Structure):
            _fields_ = [(name, ctypes.c_uint32) for name in
                        ("address", "mesh_address", "parent_address")] + [
                            ("matrix", ctypes.c_int32 * 12)]
        publish = library.nexus_v1_scene_node_publish_bounds
        publish.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int,
                            ctypes.c_uint32, ctypes.POINTER(ctypes.c_int32)]
        begin_node = library.nexus_v1_scene_bounds_begin_node
        begin_node.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int,
                               ctypes.POINTER(SceneTransform), ctypes.POINTER(Traversal)]
        finish_node = library.nexus_v1_scene_bounds_finish_node
        modes = library.nexus_v1_scene_bounds_face_modes_initialize
        modes.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int, ctypes.c_uint32]
        finish_node.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int,
                                ctypes.POINTER(Traversal)]
        endpoints = library.nexus_v1_scene_depth_store_node_endpoints
        endpoints.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int]
        class FaceDispatch(ctypes.Structure):
            _fields_ = [(name, ctypes.c_uint32) for name in
                        ("target", "argument4", "argument5", "argument6", "argument7")] + [
                            ("invoke", ctypes.c_int)]
        face_dispatch = library.nexus_v1_scene_bounds_face_dispatch
        face_dispatch.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int,
                                  ctypes.POINTER(Traversal), ctypes.POINTER(FaceDispatch)]
        face_callback = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_void_p, ctypes.c_void_p,
                                         ctypes.c_size_t, ctypes.POINTER(FaceDispatch))
        walk_node = library.nexus_v1_scene_bounds_walk_node
        walk_node.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int,
                              ctypes.POINTER(SceneTransform), face_callback, ctypes.c_void_p]
        project = library.nexus_v1_scene_bounds_project
        flags_fn = library.nexus_v1_scene_bounds_face_flags
        for fn in (project, flags_fn):
            fn.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int,
                           ctypes.c_uint32, ctypes.c_uint32]
        with (args.trace / "sh2-memory-read-register-snapshots.csv").open() as stream:
            rows = list(csv.DictReader(stream))
        if len(rows) != 61:
            raise ValueError("Unexpected trace length")
        walk_face_count = 0
        walk_targets = {}
        for row in rows:
            node, a, b, context = (int(row[f"r{i}"], 0) for i in range(4, 8))
            dest = ctypes.create_string_buffer(ram, len(ram))
            if not prepare(dest, len(ram), 1, node, context, a, b):
                raise ValueError("Preparation rejected captured node")
            for mode, operation in ((0, project), (1, flags_fn)):
                batch = Batch()
                if not native(dest, len(ram), 1, context, mode, ctypes.byref(batch)):
                    raise ValueError("Registration rejected captured context")
                expected = ctypes.create_string_buffer(dest.raw, len(ram))
                for is_callback, address in ((0, batch.direct_node), (1, batch.callback_node)):
                    if not operation(expected, len(ram), 1, address, 0x06096880) or not execute(
                        dest, len(ram), 1, 0x06096880, ctypes.byref(batch), is_callback
                    ) or dest.raw != expected.raw:
                        raise ValueError("Batch execution differs from the direct operation")
                unchanged = dest.raw
                batch.target ^= 4
                if execute(dest, len(ram), 1, 0x06096880, ctypes.byref(batch), 0) or dest.raw != unchanged:
                    raise ValueError("Invalid batch changed RAM")
            for order in ((0, 1), (1, 0)):
                actual, state = ctypes.create_string_buffer(ram, len(ram)), Traversal()
                if not begin(actual, len(ram), 1, node, context, 0x06096880, a, b, ctypes.byref(state)):
                    raise ValueError("Traversal rejected captured node")
                before, state_before = actual.raw, bytes(state)
                if finish_node(actual, len(ram), 1, ctypes.byref(state)) or (
                    actual.raw != before or bytes(state) != state_before
                ):
                    raise ValueError("Premature endpoint selection changed traversal")
                for phase in range(2):
                    if state.phase != phase or state.executed or state.notification != 0xffff:
                        raise ValueError("Unexpected traversal boundary")
                    before, state_before = actual.raw, bytes(state)
                    if service(actual, len(ram), 1, ctypes.byref(state), 2) or (
                        actual.raw != before or bytes(state) != state_before
                    ):
                        raise ValueError("Premature wait changed traversal")
                    for event in order:
                        if not service(actual, len(ram), 1, ctypes.byref(state), event):
                            raise ValueError("Traversal operation failed")
                        before, state_before = actual.raw, bytes(state)
                        if service(actual, len(ram), 1, ctypes.byref(state), event) or (
                            actual.raw != before or bytes(state) != state_before
                        ):
                            raise ValueError("Repeated operation changed traversal")
                    if not service(actual, len(ram), 1, ctypes.byref(state), 2):
                        raise ValueError("Traversal wait failed")
                if state.phase != 2 or actual.raw != dest.raw:
                    raise ValueError("Traversal result differs from individual operations")
                # Exercise the retail optional-call modes with the traced mesh.
                probe = ctypes.create_string_buffer(actual.raw, len(ram))
                traversal_node = int.from_bytes(ram[0x97110:0x97114], "big") - BASE
                ctypes.memmove(ctypes.addressof(probe) + traversal_node + 24, node.to_bytes(4, "big"), 4)
                for target, mode in ((0x0608f040, 0), (0x0608f040, 0x01000000),
                                     (0x0608f040, 0x02000000), (0, 0)):
                    ctypes.memmove(ctypes.addressof(probe) + traversal_node + 44,
                                   struct.pack(">II", target, mode), 8)
                    result = FaceDispatch()
                    if not face_dispatch(probe, len(ram), 1, ctypes.byref(state), ctypes.byref(result)):
                        raise ValueError("Live face dispatch rejected")
                    offset = ((probe.raw[0x971d7] ^ 1) * 48) & 255
                    offset = offset if offset < 128 else offset - 256
                    read = lambda address: struct.unpack_from(">I", probe, address - BASE)[0]
                    expected = (0,) * 6
                    if target and mode == 0:
                        expected = (target, traversal_node + BASE, read(0x060969b4), read(0x060969b0), read(0x060969b8), 1)
                    elif target and mode == 0x01000000:
                        expected = (target, traversal_node + BASE, 0x06097174 + offset, 0, 0, 1)
                    if tuple(getattr(result, name) for name, _ in FaceDispatch._fields_) != expected:
                        raise ValueError("Live face dispatch arguments differ")
                selected = ctypes.create_string_buffer(actual.raw, len(ram))
                if not endpoints(selected, len(ram), 1) or not finish_node(
                    actual, len(ram), 1, ctypes.byref(state)
                ) or state.phase != 3 or actual.raw != selected.raw:
                    raise ValueError("Endpoint selection differs from the live records")
                before, state_before = actual.raw, bytes(state)
                if finish_node(actual, len(ram), 1, ctypes.byref(state)) or (
                    actual.raw != before or bytes(state) != state_before
                ):
                    raise ValueError("Repeated endpoint selection changed traversal")
            # Restore the captured call registers in the traversal globals.
            live = ctypes.create_string_buffer(ram, len(ram))
            traversal_node = int.from_bytes(ram[0x97110:0x97114], "big") - BASE
            ctypes.memmove(ctypes.addressof(live) + traversal_node + 24, node.to_bytes(4, "big"), 4)
            if (a, b) == (0x06097114, 0x06097174):
                live[0x971d7] = b"\x01"
            elif (a, b) == (0x06097144, 0x060971a4):
                live[0x971d7] = b"\x00"
            else:
                raise ValueError("Unexpected captured stack slot")
            explicit = ctypes.create_string_buffer(live.raw, len(ram))
            live_state, explicit_state = Traversal(), Traversal()
            if not begin_live(live, len(ram), 1, ctypes.byref(live_state)) or not begin(
                explicit, len(ram), 1, node, context, 0x06096880, a, b, ctypes.byref(explicit_state)
            ) or live.raw != explicit.raw or bytes(live_state) != bytes(explicit_state):
                raise ValueError("Live call differs from captured call arguments")
            # Use the captured matrix and mesh to check the atomic handoff.
            # The traversal node's mesh pointer is patched as in the live test above.
            actual = ctypes.create_string_buffer(ram, len(ram))
            ctypes.memmove(ctypes.addressof(actual) + traversal_node + 24, node.to_bytes(4, "big"), 4)
            slot = 0 if a == 0x06097114 else 1
            ctypes.memmove(ctypes.addressof(actual) + 0x971d4, slot.to_bytes(4, "big"), 4)
            transform = SceneTransform(traversal_node + BASE, node, 0)
            transform.matrix[:] = struct.unpack_from(">12i", ram, b - BASE)
            expected = ctypes.create_string_buffer(actual.raw, len(ram))
            state, expected_state = Traversal(), Traversal()
            if not publish(expected, len(ram), 1, transform.address, transform.matrix) or not begin_live(
                expected, len(ram), 1, ctypes.byref(expected_state)
            ) or not begin_node(actual, len(ram), 1, ctypes.byref(transform), ctypes.byref(state)) or (
                actual.raw != expected.raw or bytes(state) != bytes(expected_state)
            ):
                raise ValueError("Node handoff differs from publication and live preparation")
            # Compare the composed walk with the individual operations. The
            # callback here records dispatch only, without submitting faces.
            seed = ctypes.create_string_buffer(ram, len(ram))
            ctypes.memmove(ctypes.addressof(seed) + traversal_node + 24, node.to_bytes(4, "big"), 4)
            ctypes.memmove(ctypes.addressof(seed) + 0x971d4, slot.to_bytes(4, "big"), 4)
            composed = ctypes.create_string_buffer(seed.raw, len(ram))
            reference = ctypes.create_string_buffer(actual.raw, len(ram))
            ref_state = Traversal.from_buffer_copy(bytes(state))
            for phase in range(2):
                for event in (0, 1, 2):
                    if not service(reference, len(ram), 1, ctypes.byref(ref_state), event):
                        raise ValueError("Reference walk failed")
            if not modes(reference, len(ram), 1, transform.address):
                raise ValueError("Reference face mode setup failed")
            dispatch = FaceDispatch()
            if not face_dispatch(reference, len(ram), 1, ctypes.byref(ref_state), ctypes.byref(dispatch)):
                raise ValueError("Reference face dispatch failed")
            observed = []
            @face_callback
            def record_face(context, image, size, request):
                observed.append(bytes(request.contents))
                return 1
            if not finish_node(reference, len(ram), 1, ctypes.byref(ref_state)) or not walk_node(
                composed, len(ram), 1, ctypes.byref(transform), record_face, None
            ) or composed.raw != reference.raw or observed != ([bytes(dispatch)] if dispatch.invoke else []):
                raise ValueError("Composed bounds walk differs from individual operations")
            if row is rows[0]:
                original_dispatch = dispatch
                for mode in (0, 0x01000000, 0x02000000):
                    patched = ctypes.create_string_buffer(seed.raw, len(ram))
                    ctypes.memmove(ctypes.addressof(patched) + traversal_node + 44,
                                   struct.pack(">II", 0x0608f040, mode), 8)
                    reference = ctypes.create_string_buffer(patched.raw, len(ram))
                    ref_state = Traversal()
                    if not begin_node(reference, len(ram), 1, ctypes.byref(transform), ctypes.byref(ref_state)):
                        raise ValueError("Patched preparation failed")
                    for phase in range(2):
                        for event in (0, 1, 2):
                            if not service(reference, len(ram), 1, ctypes.byref(ref_state), event):
                                raise ValueError("Patched bounds pass failed")
                    if not modes(reference, len(ram), 1, transform.address):
                        raise ValueError("Patched face mode setup failed")
                    dispatch = FaceDispatch()
                    if not face_dispatch(reference, len(ram), 1, ctypes.byref(ref_state),
                                         ctypes.byref(dispatch)) or bool(dispatch.invoke) != (mode < 0x02000000):
                        raise ValueError("Patched dispatch differs")
                    if dispatch.invoke:
                        ctypes.memmove(ctypes.addressof(reference) + 0xff000, b"TEST", 4)
                    if not finish_node(reference, len(ram), 1, ctypes.byref(ref_state)):
                        raise ValueError("Patched endpoint selection failed")
                    calls = []
                    @face_callback
                    def submit_face(context, image, size, request):
                        calls.append(bytes(request.contents))
                        ctypes.memmove(image + 0xff000, b"TEST", 4)
                        return 1
                    actual_walk = ctypes.create_string_buffer(patched.raw, len(ram))
                    if not walk_node(actual_walk, len(ram), 1, ctypes.byref(transform),
                                     submit_face, None) or actual_walk.raw != reference.raw or (
                        calls != ([bytes(dispatch)] if dispatch.invoke else [])
                    ):
                        raise ValueError("Patched composed face call differs")
                    if dispatch.invoke:
                        @face_callback
                        def reject_patched(context, image, size, request):
                            ctypes.memset(image, 0x55, 4)
                            return 0
                        before = patched.raw
                        if walk_node(patched, len(ram), 1, ctypes.byref(transform),
                                     reject_patched, None) or patched.raw != before:
                            raise ValueError("Rejected patched face call changed RAM")
                dispatch = original_dispatch
            if dispatch.invoke:
                walk_face_count += 1
                walk_targets[dispatch.target] = walk_targets.get(dispatch.target, 0) + 1
                rejected = ctypes.create_string_buffer(seed.raw, len(ram))
                @face_callback
                def reject_face(context, image, size, request):
                    ctypes.memset(image, 0x55, 4)
                    return 0
                if walk_node(rejected, len(ram), 1, ctypes.byref(transform), reject_face, None) or (
                    rejected.raw != seed.raw
                ):
                    raise ValueError("Rejected face submission changed RAM")
            before_walk = seed.raw
            if walk_node(seed, len(ram), 0, ctypes.byref(transform), record_face, None) or seed.raw != before_walk:
                raise ValueError("Invalid bounds walk changed RAM")
            before, state_before = actual.raw, bytes(state)
            transform.mesh_address ^= 4
            if begin_node(actual, len(ram), 1, ctypes.byref(transform), ctypes.byref(state)) or (
                actual.raw != before or bytes(state) != state_before
            ):
                raise ValueError("Stale mesh binding changed traversal")
            transform.mesh_address ^= 4
            ctypes.memmove(ctypes.addressof(actual) + 0x971d4, (2).to_bytes(4, "big"), 4)
            before = actual.raw
            if begin_node(actual, len(ram), 1, ctypes.byref(transform), ctypes.byref(state)) or (
                actual.raw != before or bytes(state) != state_before
            ):
                raise ValueError("Invalid matrix slot changed traversal")
        targets = ", ".join(f"{target:08x}={count}" for target, count in sorted(walk_targets.items()))
        print(f"Composed bounds walk: {len(rows)} nodes, {walk_face_count} face callbacks ({targets})")
    print("PASS: retail bounds call setup and callback registration")


if __name__ == "__main__":
    main()
