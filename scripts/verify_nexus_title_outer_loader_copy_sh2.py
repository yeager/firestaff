#!/usr/bin/env python3
"""Compare the outer loader's mode-two copy with retail SH-2 execution."""
import argparse
import ctypes
import hashlib
from pathlib import Path
import subprocess
import tempfile

from verify_nexus_title_loader_copy_sh2 import CopyMachine, DM_SHA, LOW, signed

LOW_SHA = "af206e44b6270d1aebb104e5e67e78930012a8f2a7e0d26514b0ac1ffe84c8cb"
HIGH_SHA = "f61d104f5aff5715ef61fce7fe69d3759ae09be7a8e1a251672c3e0ced1bde39"


class LoaderMachine(CopyMachine):
    def __init__(self, dm, low, high):
        super().__init__(dm, low)
        self.high = high

    def read(self, address, size):
        if address == 0x060792ac and size == 4:
            return int.from_bytes(self.high[0x792ac:0x792b0], "big")
        return super().read(address, size)

    def plain(self, pc):
        op = self.read(pc, 2)
        if op >> 8 == 0x88:
            self.t = self.r[0] == (op & 255)
        elif op == 0x8441:
            self.r[0] = self.read(self.r[4] + 1, 1)
        elif op >> 8 == 0x80:
            self.write(self.r[(op >> 4) & 15] + (op & 15), 1, self.r[0])
        else:
            super().plain(pc)


class SystemMachine(LoaderMachine):
    def read(self, address, size):
        if (0x06000000 <= address <= 0x0600ffff - size + 1 or
                0x0607923c <= address <= 0x060792ac - size + 4):
            return int.from_bytes(self.high[address-0x06000000:address-0x06000000+size], "big")
        return super().read(address, size)

    def plain(self, pc):
        op = self.read(pc, 2)
        if op == 0x0002:  # STC SR,R0
            self.r[0] = 0
        elif op == 0x400e:  # LDC R0,SR
            pass
        elif op == 0x2039:  # AND R3,R0
            self.r[0] &= self.r[3]
        elif op == 0xcbf0:  # OR #F0,R0
            self.r[0] |= 0xf0
        elif op & 0xf00f == 0x000e:  # MOV.L @(R0,Rm),Rn
            n, m = (op >> 8) & 15, (op >> 4) & 15
            self.r[n] = self.read((self.r[0] + self.r[m]) & 0xffffffff, 4)
        else:
            super().plain(pc)


class LowDispatchMachine(LoaderMachine):
    def plain(self, pc):
        op = self.read(pc, 2)
        if op == 0x3423:  # CMP/GE R2,R4
            value = self.r[4]
            self.t = (value if value < 0x80000000 else value - 0x100000000) >= self.r[2]
        elif op == 0x4411:  # CMP/PZ R4
            self.t = self.r[4] < 0x80000000
        elif op == 0x0eee:  # MOV.L @(R0,R14),R14
            self.r[14] = self.read((self.r[0] + self.r[14]) & 0xffffffff, 4)
        else:
            super().plain(pc)


class SoundPacketMachine(LowDispatchMachine):
    def read(self, address, size):
        if 0x06000000 <= address <= 0x06100000 - size:
            return int.from_bytes(self.high[address-0x06000000:address-0x06000000+size], "big")
        return super().read(address, size)

    def plain(self, pc):
        op = self.read(pc, 2)
        if op >> 8 == 0x84:  # MOV.B @(disp,Rm),R0
            value = self.read(self.r[(op >> 4) & 15] + (op & 15), 1)
            self.r[0] = (value if value < 128 else value - 256) & 0xffffffff
        else:
            super().plain(pc)


class BootHeaderMachine(LoaderMachine):
    def write(self, address, size, value):
        if 0x06010000 <= address <= 0x06010000 + len(self.dm) - size:
            offset = address - 0x06010000
            self.dm[offset:offset+size] = (value & ((1 << (size*8))-1)).to_bytes(size, "big")
        else:
            super().write(address, size, value)


class SwtchrEntryMachine(CopyMachine):
    def __init__(self, low, high, device):
        super().__init__(b"", low)
        self.high, self.device, self.stack = high, device, bytearray(256)
        self.r[15] = 0x060ff080
        self.calls = []

    def read(self, address, size):
        if address == 0x22020004 and size == 1:
            return self.device
        if 0x060ff000 <= address <= 0x060ff100 - size:
            offset = address - 0x060ff000
            return int.from_bytes(self.stack[offset:offset+size], "big")
        if 0x06000000 <= address <= 0x06100000 - size:
            offset = address - 0x06000000
            return int.from_bytes(self.high[offset:offset+size], "big")
        return super().read(address, size)

    def write(self, address, size, value):
        if 0x060ff000 <= address <= 0x060ff100 - size:
            offset = address - 0x060ff000
            self.stack[offset:offset+size] = value.to_bytes(size, "big")
        else:
            super().write(address, size, value)

    def plain(self, pc):
        op = self.read(pc, 2)
        if op & 0xff0f in (0x3403, 0x3407):
            left = signed(self.r[4], 32)
            right = signed(self.r[(op >> 4) & 15], 32)
            self.t = left >= right if op & 15 == 3 else left > right
        else:
            super().plain(pc)

    def entry(self, mode, service_result):
        self.r[4] = mode
        return self.run_entry(0x00200010, service_result)

    def resume(self, mode, descriptor, service_result):
        self.r[0] = descriptor
        return self.run_entry(0x00200036 if mode else 0x00200048, service_result)

    def run_entry(self, pc, service_result):
        for _ in range(256):
            if pc in (0x00200032, 0x00200044):
                return (0x00200064, self.r[4], self.r[14], 0)
            if pc == 0x00200058:
                return (0x06010000, self.r[4], 0, 0)
            op = self.read(pc, 2)
            high = op >> 8
            if high in (0x89, 0x8b):
                taken = self.t if high == 0x89 else not self.t
                pc = pc + 4 + signed(op & 255, 8)*2 if taken else pc + 2
            elif op >> 12 == 10:
                dest = pc + 4 + signed(op & 4095, 12)*2
                self.plain(pc + 2)
                pc = dest
            elif op >> 12 == 11:
                dest = pc + 4 + signed(op & 4095, 12)*2
                self.pr = pc + 4
                self.plain(pc + 2)
                pc = dest
            elif op & 0xf0ff == 0x400b:
                target = self.r[(op >> 8) & 15]
                self.pr = pc + 4
                self.plain(pc + 2)
                if target == 0x00203504:
                    self.calls.append((target, *self.r[4:7]))
                    self.r[0] = service_result
                else:
                    self.calls.append((target, 0, 0, 0))
                    self.r[0] = 0
                pc += 4
            elif op == 0x000b:
                dest = self.pr
                self.plain(pc + 2)
                pc = dest
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR entry instruction budget exceeded")


class SwtchrIrqMachine(SwtchrEntryMachine):
    def __init__(self, low, high, status):
        super().__init__(low, high, 0)
        self.status = status

    def read(self, address, size):
        if address == 0x25890008 and size == 2:
            return self.status
        return super().read(address, size)

    def plain(self, pc):
        op = self.read(pc, 2)
        if op >> 8 == 0xc8:
            self.t = (self.r[0] & (op & 255)) == 0
        else:
            super().plain(pc)

    def check(self, error_result):
        self.pr = 0xffffffff
        pc = 0x002001e6
        for _ in range(64):
            if pc == 0xffffffff:
                return self.r[0]
            op = self.read(pc, 2)
            high = op >> 8
            if high in (0x89, 0x8b):
                taken = self.t if high == 0x89 else not self.t
                pc = pc + 4 + signed(op & 255, 8)*2 if taken else pc + 2
            elif op & 0xf0ff == 0x400b:
                dest = self.r[(op >> 8) & 15]
                self.pr = pc + 4
                self.plain(pc + 2)
                pc = dest
            elif op & 0xf0ff == 0x402b:
                dest = self.r[(op >> 8) & 15]
                self.plain(pc + 2)
                self.calls.append(dest)
                self.r[0] = error_result
                pc = self.pr
            elif op == 0x000b:
                dest = self.pr
                self.plain(pc + 2)
                pc = dest
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR IRQ instruction budget exceeded")


class SwtchrDescriptorMachine(SwtchrEntryMachine):
    def begin(self, descriptor, owner, status):
        self.r[4:6] = [descriptor, owner]
        pc = 0x00200064
        for _ in range(64):
            if pc == 0x00200090:
                return (self.r[3], self.r[4], 0, 0)
            op = self.read(pc, 2)
            if op >> 12 == 11:
                dest = pc + 4 + signed(op & 4095, 12)*2
                if dest != 0x002001e6:
                    raise ValueError("Unexpected descriptor call")
                self.plain(pc + 2)
                irq = SwtchrIrqMachine(self.low, self.high, status)
                self.r[0] = irq.check(0xffffffff)
                self.calls.extend(irq.calls)
                pc += 4
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR descriptor instruction budget exceeded")

    def resolve(self, argument):
        self.r[4] = argument
        pc = 0x002036bc
        for _ in range(64):
            if pc == 0x002036fe:
                self.plain(pc + 2)
                return (self.r[3], *self.r[4:7])
            if pc == 0x0020370c:
                return (0x00204660, self.r[4], 0, 0)
            op = self.read(pc, 2)
            high = op >> 8
            if high in (0x89, 0x8b):
                taken = self.t if high == 0x89 else not self.t
                pc = pc + 4 + signed(op & 255, 8)*2 if taken else pc + 2
            elif op >> 12 == 10:
                dest = pc + 4 + signed(op & 4095, 12)*2
                self.plain(pc + 2)
                pc = dest
            elif op == 0x8801:
                self.t = self.r[0] == 1
                pc += 2
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR descriptor resolution budget exceeded")

    def resume_descriptor(self, result):
        self.r[0] = result
        pc = 0x00203702
        for _ in range(32):
            if pc == 0x0020370c:
                return (0x00204660, self.r[4], 0, 0)
            if pc == 0x00203716:
                self.plain(pc + 2)
                return (self.r[2], self.r[4], 0, 0)
            op = self.read(pc, 2)
            if op == 0x4e11:
                self.t = signed(self.r[14], 32) >= 0
                pc += 2
            elif op == 0x4411:
                self.t = signed(self.r[4], 32) >= 0
                pc += 2
            elif op >> 8 in (0x89, 0x8b):
                taken = self.t if op >> 8 == 0x89 else not self.t
                pc = pc + 4 + signed(op & 255, 8)*2 if taken else pc + 2
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR descriptor return budget exceeded")


class SwtchrStatusMachine(SwtchrEntryMachine):
    def __init__(self, low, high):
        super().__init__(low, bytearray(high), 0)

    def write(self, address, size, value):
        if 0x060ff000 <= address <= 0x060ff100 - size:
            super().write(address, size, value)
        elif 0x06000000 <= address <= 0x06100000 - size:
            offset = address - 0x06000000
            self.high[offset:offset+size] = value.to_bytes(size, "big")
        else:
            super().write(address, size, value)

    def bind_work(self, control):
        self.r[4], self.pr, self.r[15] = control, 0xffffffff, 0x060ff080
        pc = 0x00203678
        for _ in range(100000):
            if pc == 0xffffffff:
                return self.r[0]
            op = self.read(pc, 2)
            n, m = (op >> 8) & 15, (op >> 4) & 15
            if op & 0xf00f == 0x3003:
                self.t = signed(self.r[n], 32) >= signed(self.r[m], 32)
                pc += 2
            elif op & 0xf00f == 0x0006:
                self.write((self.r[0] + self.r[n]) & 0xffffffff, 4, self.r[m])
                pc += 2
            elif op >> 8 in (0x89, 0x8b, 0x8d, 0x8f):
                high = op >> 8
                taken = self.t if high in (0x89, 0x8d) else not self.t
                target = pc + 4 + signed(op & 255, 8)*2 if taken else pc + (4 if high in (0x8d, 0x8f) else 2)
                if high in (0x8d, 0x8f):
                    self.plain(pc + 2)
                pc = target
            elif op >> 12 in (10, 11) or op & 0xf0ff in (0x400b, 0x402b):
                direct = op >> 12 in (10, 11)
                target = pc + 4 + signed(op & 4095, 12)*2 if direct else self.r[n]
                if op >> 12 == 11 or op & 0xf0ff == 0x400b:
                    self.pr = pc + 4
                self.plain(pc + 2)
                if target == 0x00204660:
                    nested = SwtchrStatusMachine(self.low, self.high)
                    self.r[0] = nested.check_status(self.r[4])
                    self.low, self.high = nested.low, nested.high
                    self.calls.extend(nested.calls)
                    pc = self.pr
                else:
                    pc = target
            elif op == 0x000b:
                target = self.pr
                self.plain(pc + 2)
                pc = target
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR work bind budget exceeded")

    def close_device(self, responses):
        self.pr, self.r[15] = 0xffffffff, 0x060ff080
        pc = 0x00207c06
        replies = iter(responses)
        for _ in range(512):
            if pc == 0xffffffff:
                return self.r[0]
            op = self.read(pc, 2)
            if op >> 8 in (0x89, 0x8b, 0x8d, 0x8f):
                high = op >> 8
                taken = self.t if high in (0x89, 0x8d) else not self.t
                target = pc + 4 + signed(op & 255, 8)*2 if taken else pc + (4 if high in (0x8d, 0x8f) else 2)
                if high in (0x8d, 0x8f):
                    self.plain(pc + 2)
                pc = target
            elif op >> 12 == 11:
                target = pc + 4 + signed(op & 4095, 12)*2
                self.pr = pc + 4
                self.plain(pc + 2)
                if target == 0x00207a5c:
                    self.calls.append(target)
                    self.r[0] = next(replies)
                    pc = self.pr
                elif target == 0x00207bfe:
                    pc = target
                else:
                    raise ValueError(f"Unexpected SWTCHR close call {target:x}")
            elif op == 0x000b:
                target = self.pr
                self.plain(pc + 2)
                pc = target
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR close budget exceeded")

    def probe_device(self, argument, stack_word, replies):
        self.r[4], self.pr, self.r[15] = argument, 0xffffffff, 0x060ff080
        self.write(self.r[15] - 20, 4, stack_word)
        pc = 0x00205112
        replies = iter(replies)
        for _ in range(1024):
            if pc == 0xffffffff:
                return self.r[0]
            op = self.read(pc, 2)
            n = (op >> 8) & 15
            if op >> 8 in (0x89, 0x8b, 0x8d, 0x8f):
                high = op >> 8
                taken = self.t if high in (0x89, 0x8d) else not self.t
                target = pc + 4 + signed(op & 255, 8)*2 if taken else pc + (4 if high in (0x8d, 0x8f) else 2)
                if high in (0x8d, 0x8f):
                    self.plain(pc + 2)
                pc = target
            elif op >> 12 in (10, 11) or op & 0xf0ff == 0x400b:
                direct = op >> 12 in (10, 11)
                target = pc + 4 + signed(op & 4095, 12)*2 if direct else self.r[n]
                if op >> 12 == 11 or not direct:
                    self.pr = pc + 4
                self.plain(pc + 2)
                if target in (0x002077e6, 0x00207a5c):
                    reply = next(replies, None)
                    if reply is None:
                        raise ValueError(f"SWTCHR probe extra call {target:x} at {pc:x}: {self.calls}")
                    expected_target, response = reply
                    if target != expected_target:
                        raise ValueError("SWTCHR probe service order changed")
                    packet = self.read(self.r[6], 8).to_bytes(8, "big") if target == 0x002077e6 else None
                    self.calls.append((target, self.r[4] if packet else None,
                                       self.r[5] if packet else None, packet))
                    self.r[0] = response
                    pc = self.pr
                else:
                    pc = target
            elif op == 0x000b:
                target = self.pr
                self.plain(pc + 2)
                pc = target
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR probe instruction budget exceeded")

    def setup_device(self, control, probe, check, initialized, probe_spec=None):
        self.r[4], self.pr, self.r[15] = control, 0xffffffff, 0x060ff080
        pc = 0x002043e0
        for _ in range(512):
            if pc == 0xffffffff:
                return self.r[0]
            op = self.read(pc, 2)
            n = (op >> 8) & 15
            if op == 0x0029:  # MOVT R0
                self.r[0] = int(self.t)
                pc += 2
            elif op & 0xf0ff == 0x600c:
                self.r[n] &= 255
                pc += 2
            elif op >> 8 == 0x88:
                self.t = self.r[0] == signed(op & 255, 8) & 0xffffffff
                pc += 2
            elif op >> 8 in (0x89, 0x8b, 0x8d, 0x8f):
                high = op >> 8
                taken = self.t if high in (0x89, 0x8d) else not self.t
                target = pc + 4 + signed(op & 255, 8)*2 if taken else pc + (4 if high in (0x8d, 0x8f) else 2)
                if high in (0x8d, 0x8f):
                    self.plain(pc + 2)
                pc = target
            elif op >> 12 in (10, 11) or op & 0xf0ff in (0x400b, 0x402b):
                direct = op >> 12 in (10, 11)
                target = pc + 4 + signed(op & 4095, 12)*2 if direct else self.r[n]
                tail = op & 0xf0ff == 0x402b
                if op >> 12 == 11 or op & 0xf0ff == 0x400b:
                    self.pr = pc + 4
                self.plain(pc + 2)
                if op >> 12 == 10:
                    pc = target
                    continue
                if target == 0x00203678:
                    nested = SwtchrStatusMachine(self.low, self.high)
                    self.r[0] = nested.bind_work(self.r[4]) if self.r[4] else nested.clear_work()
                    self.low, self.high = nested.low, nested.high
                    self.calls.extend(nested.calls)
                elif target == 0x00204660:
                    nested = SwtchrStatusMachine(self.low, self.high)
                    self.r[0] = nested.check_status(self.r[4])
                    self.low, self.high = nested.low, nested.high
                    self.calls.extend(nested.calls)
                elif target == 0x0020510e and probe_spec is not None:
                    nested = SwtchrStatusMachine(self.low, self.high)
                    self.r[0] = nested.probe_device(0xffffffff, *probe_spec)
                    self.low, self.high = nested.low, nested.high
                    self.calls.extend(nested.calls)
                elif target in (0x00206f40, 0x0020510e, 0x00204914, 0x002035ec):
                    arg = 0xffffffff if target == 0x0020510e else self.r[4]
                    self.calls.append((target, arg, self.r[5] if target == 0x002035ec else 0))
                    self.r[0] = (probe if target == 0x0020510e else check if target == 0x00204914
                                 else initialized if target == 0x002035ec else 0)
                else:
                    raise ValueError(f"Unexpected SWTCHR setup call {target:x}")
                pc = self.pr if tail else pc + 4
            elif op == 0x000b:
                target = self.pr
                self.plain(pc + 2)
                pc = target
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR device setup budget exceeded")

    def open_device(self, count, table, control, transfer, setup):
        self.r[4:7] = [count, table, control]
        self.pr, self.r[15] = 0xffffffff, 0x060ff080
        pc = 0x00203504
        for _ in range(512):
            if pc == 0xffffffff:
                return self.r[0]
            op = self.read(pc, 2)
            n, m = (op >> 8) & 15, (op >> 4) & 15
            if op & 0xf00f in (0x3003, 0x3007):
                a, b = signed(self.r[n], 32), signed(self.r[m], 32)
                self.t = a >= b if op & 15 == 3 else a > b
                pc += 2
            elif op & 0xf0ff == 0x4011:
                self.t = signed(self.r[n], 32) >= 0
                pc += 2
            elif op >> 8 == 0xc8:
                self.t = not (self.r[0] & (op & 255))
                pc += 2
            elif op >> 8 == 0x88:
                self.t = self.r[0] == signed(op & 255, 8) & 0xffffffff
                pc += 2
            elif op >> 8 in (0x89, 0x8b, 0x8d, 0x8f):
                high = op >> 8
                taken = self.t if high in (0x89, 0x8d) else not self.t
                target = pc + 4 + signed(op & 255, 8)*2 if taken else pc + (4 if high in (0x8d, 0x8f) else 2)
                if high in (0x8d, 0x8f):
                    self.plain(pc + 2)
                pc = target
            elif op >> 12 in (10, 11):
                target = pc + 4 + signed(op & 4095, 12)*2
                if op >> 12 == 11:
                    self.pr = pc + 4
                self.plain(pc + 2)
                if op >> 12 == 11:
                    if target != 0x002043e0:
                        raise ValueError(f"Unexpected direct open call {target:x}")
                    self.calls.append((target, self.r[4], 0))
                    self.r[0] = setup
                    pc += 4
                else:
                    pc = target
            elif op & 0xf0ff in (0x400b, 0x402b):
                target = self.r[n]
                tail = op & 255 == 0x2b
                if not tail:
                    self.pr = pc + 4
                self.plain(pc + 2)
                if target == 0x060007c0:
                    self.calls.append((target, self.r[4], self.r[5]))
                    self.r[0] = 0
                elif target == 0x002044c0:
                    nested = SwtchrStatusMachine(self.low, self.high)
                    nested.initialize_work(self.r[4])
                    self.low, self.high = nested.low, nested.high
                    self.r[0] = 0
                elif target == 0x00206190:
                    nested = SwtchrStatusMachine(self.low, self.high)
                    self.r[0] = nested.enable_device(self.r[4], transfer)
                    self.low, self.high = nested.low, nested.high
                    self.calls.extend((a, b, c) for a, b, c, _ in nested.calls)
                elif target == 0x002043e0:
                    self.calls.append((target, self.r[4], 0))
                    self.r[0] = setup
                elif target == 0x00204660:
                    nested = SwtchrStatusMachine(self.low, self.high)
                    self.r[0] = nested.check_status(self.r[4])
                    self.low, self.high = nested.low, nested.high
                    self.calls.extend((a, b, c) for a, b, c, _ in nested.calls)
                else:
                    raise ValueError(f"Unexpected SWTCHR open call {target:x}")
                pc = self.pr if tail else pc + 4
            elif op == 0x000b:
                target = self.pr
                self.plain(pc + 2)
                pc = target
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR open budget exceeded")

    def enable_device(self, mode, response):
        self.r[4], self.r[5], self.pr, self.r[15] = mode, 0, 0xffffffff, 0x060ff080
        pc = 0x00206190
        for _ in range(128):
            if pc == 0xffffffff:
                return self.r[0]
            op = self.read(pc, 2)
            n, m = (op >> 8) & 15, (op >> 4) & 15
            if op & 0xf00f == 0x000e:
                self.r[n] = self.read((self.r[0] + self.r[m]) & 0xffffffff, 4)
                pc += 2
            elif op & 0xf00f == 0x0006:
                self.write((self.r[0] + self.r[n]) & 0xffffffff, 4, self.r[m])
                pc += 2
            elif op & 0xf00f == 0x200b:
                self.r[n] |= self.r[m]
                pc += 2
            elif op >> 8 in (0x89, 0x8b):
                taken = self.t if op >> 8 == 0x89 else not self.t
                pc = pc + 4 + signed(op & 255, 8)*2 if taken else pc + 2
            elif op >> 12 == 10:
                target = pc + 4 + signed(op & 4095, 12)*2
                self.plain(pc + 2)
                pc = target
            elif op & 0xf0ff == 0x400b:
                target = self.r[n]
                self.pr = pc + 4
                self.plain(pc + 2)
                if target != 0x00206f68:
                    raise ValueError("Unexpected SWTCHR device enable call")
                self.calls.append((target, self.r[4], self.r[5], 0))
                self.r[0] = response
                pc += 4
            elif op == 0x000b:
                target = self.pr
                self.plain(pc + 2)
                pc = target
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR device enable budget exceeded")

    def clear_work(self):
        self.r[4], self.pr, self.r[15] = 0, 0xffffffff, 0x060ff080
        pc = 0x00203678
        for _ in range(128):
            op = self.read(pc, 2)
            if op >> 8 in (0x89, 0x8b, 0x8d, 0x8f):
                high = op >> 8
                taken = self.t if high in (0x89, 0x8d) else not self.t
                target = pc + 4 + signed(op & 255, 8)*2 if taken else pc + (4 if high in (0x8d, 0x8f) else 2)
                if high in (0x8d, 0x8f):
                    self.plain(pc + 2)
                pc = target
            elif op >> 12 == 10:
                target = pc + 4 + signed(op & 4095, 12)*2
                self.plain(pc + 2)
                pc = target
            elif op & 0xf0ff == 0x402b:
                target = self.r[(op >> 8) & 15]
                self.plain(pc + 2)
                if target != 0x00204660:
                    raise ValueError("Unexpected SWTCHR clear call")
                nested = SwtchrStatusMachine(self.low, self.high)
                value = nested.check_status(self.r[4])
                self.low, self.high = nested.low, nested.high
                self.calls.extend(nested.calls)
                return value
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR work clear budget exceeded")

    def initialize_work(self, count):
        self.r[4], self.pr, self.r[15] = count, 0xffffffff, 0x060ff080
        pc = 0x002044c0
        for _ in range(10000):
            if pc == 0xffffffff:
                return
            op = self.read(pc, 2)
            n, m = (op >> 8) & 15, (op >> 4) & 15
            if op & 0xf00f == 0x3003:
                self.t = signed(self.r[n], 32) >= signed(self.r[m], 32)
                pc += 2
            elif op & 0xf00f == 0x0006:
                self.write((self.r[0] + self.r[n]) & 0xffffffff, 4, self.r[m])
                pc += 2
            elif op >> 8 in (0x89, 0x8b, 0x8d, 0x8f):
                high = op >> 8
                taken = self.t if high in (0x89, 0x8d) else not self.t
                target = pc + 4 + signed(op & 255, 8)*2 if taken else pc + (4 if high in (0x8d, 0x8f) else 2)
                if high in (0x8d, 0x8f):
                    self.plain(pc + 2)
                pc = target
            elif op >> 12 in (10, 11):
                target = pc + 4 + signed(op & 4095, 12)*2
                if op >> 12 == 11:
                    self.pr = pc + 4
                self.plain(pc + 2)
                pc = target
            elif op == 0x000b:
                target = self.pr
                self.plain(pc + 2)
                pc = target
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR work initialization budget exceeded")
    def finish_start(self, frame, status_word):
        self.r[12], self.r[14] = 0x06010000, 0
        self.r[15] = 0x060ff080
        self.stack[0x80:0x88] = frame
        pc = 0x002000be
        for _ in range(100000):
            if pc == 0x00200186:
                return bytes(self.stack[0x80:0x88]), self.r[0]
            op = self.read(pc, 2)
            n = (op >> 8) & 15
            if op & 0xf0ff == 0x4010:  # DT
                self.r[n] = (self.r[n] - 1) & 0xffffffff
                self.t = self.r[n] == 0
                pc += 2
            elif op & 0xf0ff == 0x4018:  # SHLL8
                self.r[n] = (self.r[n] << 8) & 0xffffffff
                pc += 2
            elif op & 0xf00f == 0x3003:
                self.t = signed(self.r[n], 32) >= signed(self.r[(op >> 4) & 15], 32)
                pc += 2
            elif op >> 8 in (0x89, 0x8b):
                taken = self.t if op >> 8 == 0x89 else not self.t
                pc = pc + 4 + signed(op & 255, 8)*2 if taken else pc + 2
            elif op >> 12 == 10:
                target = pc + 4 + signed(op & 4095, 12)*2
                self.plain(pc + 2)
                pc = target
            elif op >> 12 == 11 or op & 0xf0ff == 0x400b:
                target = (pc + 4 + signed(op & 4095, 12)*2 if op >> 12 == 11
                          else self.r[n])
                self.plain(pc + 2)
                if target == 0x002001e6:
                    nested = SwtchrIrqMachine(self.low, self.high, status_word)
                    self.r[0] = nested.check(0)
                elif target in (0x00203c34, 0x00203904):
                    if self.r[4]:
                        raise ValueError("Expected null SWTCHR record")
                    nested = SwtchrStatusMachine(self.low, self.high)
                    self.r[0] = nested.check_status(0xfffffff5 if target == 0x00203c34 else 0)
                else:
                    raise ValueError(f"Unexpected SWTCHR continuation call {target:x}")
                self.low, self.high = nested.low, nested.high
                self.calls.extend(nested.calls)
                pc += 4
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR start continuation budget exceeded")
    def null_initialize(self):
        self.r[4], self.pr = 0, 0xffffffff
        pc = 0x00203aa6
        for _ in range(64):
            if pc == 0xffffffff:
                return self.r[0]
            op = self.read(pc, 2)
            if op >> 8 in (0x89, 0x8b):
                taken = self.t if op >> 8 == 0x89 else not self.t
                pc = pc + 4 + signed(op & 255, 8)*2 if taken else pc + 2
            elif op >> 12 == 10:
                target = pc + 4 + signed(op & 4095, 12)*2
                self.plain(pc + 2)
                pc = target
            elif op >> 12 == 11:
                target = pc + 4 + signed(op & 4095, 12)*2
                self.pr = pc + 4
                self.plain(pc + 2)
                if target != 0x00204660:
                    raise ValueError("Unexpected null initialization call")
                nested = SwtchrStatusMachine(self.low, self.high)
                self.r[0] = nested.check_status(self.r[4])
                self.low, self.high = nested.low, nested.high
                self.calls.extend(nested.calls)
                pc += 4
            elif op == 0x000b:
                target = self.pr
                self.plain(pc + 2)
                pc = target
            elif op == 0x4f22:
                self.r[15] -= 4
                self.write(self.r[15], 4, self.pr)
                pc += 2
            elif op == 0x4f26:
                self.pr = self.read(self.r[15], 4)
                self.r[15] += 4
                pc += 2
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR null initialization budget exceeded")

    def check_status(self, requested):
        self.r[4], self.pr = requested, 0xffffffff
        pc = 0x00204660
        for _ in range(128):
            if pc == 0xffffffff:
                return self.r[0]
            op = self.read(pc, 2)
            high = op >> 8
            if high in (0x89, 0x8b, 0x8d, 0x8f):
                taken = self.t if high in (0x89, 0x8d) else not self.t
                dest = pc + 4 + signed(op & 255, 8)*2 if taken else pc + (
                    4 if high in (0x8d, 0x8f) else 2)
                if high in (0x8d, 0x8f):
                    self.plain(pc + 2)
                pc = dest
            elif high == 0x88:
                self.t = self.r[0] == signed(op & 255, 8) & 0xffffffff
                pc += 2
            elif op >> 12 == 10:
                dest = pc + 4 + signed(op & 4095, 12)*2
                self.plain(pc + 2)
                pc = dest
            elif op & 0xf0ff == 0x400b:
                dest = self.r[(op >> 8) & 15]
                self.pr = pc + 4
                self.plain(pc + 2)
                self.calls.append((dest, self.r[4], self.r[5], 0))
                pc += 4
            elif op == 0x000b:
                dest = self.pr
                self.plain(pc + 2)
                pc = dest
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR status instruction budget exceeded")

    def finish_descriptor(self, service, status):
        self.r[0], self.pr = service, 0xffffffff
        self.write(self.r[15], 4, 0)
        self.write(self.r[15] + 4, 4, self.pr)
        self.write(self.r[15] + 8, 4, 0)
        pc = 0x00203702
        for _ in range(64):
            if pc == 0xffffffff:
                # The enclosing 00200094 passes the result to 0020385A.
                self.r[4] = self.r[0]
                return (0x0020385a, self.r[4], 0, 0)
            op = self.read(pc, 2)
            high = op >> 8
            if op == 0x4e11:
                self.t = signed(self.r[14], 32) >= 0
                pc += 2
            elif op == 0x4411:
                self.t = signed(self.r[4], 32) >= 0
                pc += 2
            elif high in (0x89, 0x8b):
                taken = self.t if high == 0x89 else not self.t
                pc = pc + 4 + signed(op & 255, 8)*2 if taken else pc + 2
            elif op & 0xf0ff in (0x400b, 0x402b):
                dest = self.r[(op >> 8) & 15]
                if dest != 0x00204660:
                    raise ValueError("Unexpected descriptor status call")
                self.plain(pc + 2)
                self.r[0] = status
                pc = self.pr if op & 255 == 0x2b else pc + 4
            elif op == 0x000b:
                dest = self.pr
                self.plain(pc + 2)
                pc = dest
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR descriptor finish budget exceeded")

    def prepare_record(self, argument):
        self.r[4], self.pr = argument, 0xffffffff
        pc = 0x0020385a
        for _ in range(4096):
            if pc in (0x0020387c, 0x0020388e):
                self.plain(pc + 2)
                return (0x00204660, self.r[4], 0, 0)
            if pc == 0x002038be:
                self.plain(pc + 2)
                return (0x00204774, self.r[4], self.r[5], self.r[6])
            op = self.read(pc, 2)
            high = op >> 8
            if high in (0x89, 0x8b, 0x8d, 0x8f):
                taken = self.t if high in (0x89, 0x8d) else not self.t
                dest = pc + 4 + signed(op & 255, 8)*2 if taken else pc + (
                    4 if high in (0x8d, 0x8f) else 2)
                if high in (0x8d, 0x8f):
                    self.plain(pc + 2)
                pc = dest
            elif op >> 12 in (10, 11):
                dest = pc + 4 + signed(op & 4095, 12)*2
                if op >> 12 == 11:
                    self.pr = pc + 4
                self.plain(pc + 2)
                pc = dest
            elif op & 0xf0ff == 0x400b:
                dest = self.r[(op >> 8) & 15]
                self.pr = pc + 4
                self.plain(pc + 2)
                pc = dest
            elif op == 0x000b:
                dest = self.pr
                self.plain(pc + 2)
                pc = dest
            elif op & 0xf0ff == 0x4011:
                self.t = signed(self.r[(op >> 8) & 15], 32) >= 0
                pc += 2
            elif op & 0xf00f == 0x3003:
                self.t = signed(self.r[(op >> 8) & 15], 32) >= signed(self.r[(op >> 4) & 15], 32)
                pc += 2
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR record allocation budget exceeded")

    def initialize_record(self, record):
        self.r[4], self.pr = record, 0xffffffff
        pc = 0x002058ec
        for _ in range(128):
            if pc == 0xffffffff:
                return self.r[0]
            op = self.read(pc, 2)
            if op >> 12 in (10, 11):
                dest = pc + 4 + signed(op & 4095, 12)*2
                if op >> 12 == 11:
                    self.pr = pc + 4
                self.plain(pc + 2)
                pc = dest
            elif op == 0x000b:
                dest = self.pr
                self.plain(pc + 2)
                pc = dest
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR record initialization budget exceeded")

    def service(self, destination, descriptor, identifier, first_result, second_result):
        self.r[4:7] = [destination, descriptor, identifier]
        self.pr = 0xffffffff
        pc = 0x0020621a
        for _ in range(512):
            if pc == 0xffffffff:
                return self.r[0]
            op = self.read(pc, 2)
            high = op >> 8
            if high in (0x89, 0x8b, 0x8d, 0x8f):
                taken = self.t if high in (0x89, 0x8d) else not self.t
                dest = pc + 4 + signed(op & 255, 8)*2 if taken else pc + (
                    4 if high in (0x8d, 0x8f) else 2)
                if high in (0x8d, 0x8f):
                    self.plain(pc + 2)
                pc = dest
            elif op >> 12 in (10, 11):
                dest = pc + 4 + signed(op & 4095, 12)*2
                if op >> 12 == 11:
                    self.pr = pc + 4
                self.plain(pc + 2)
                pc = dest
            elif op & 0xf0ff == 0x400b:
                dest = self.r[(op >> 8) & 15]
                self.pr = pc + 4
                self.plain(pc + 2)
                if dest == 0x0020794e:
                    self.calls.append((dest, *self.r[4:7]))
                    self.r[0] = first_result
                elif dest == 0x002069e0:
                    self.calls.append((dest, self.r[4], 0, 0))
                    self.r[0] = second_result
                elif dest in (0x00200238, 0x0020052c):
                    a, b = signed(self.r[1], 32), signed(self.r[0], 32)
                    q = abs(a) // abs(b)
                    self.r[0] = (-q if (a < 0) != (b < 0) else q) & 0xffffffff
                else:
                    pc = dest
                    continue
                pc += 4
            elif op == 0x000b:
                dest = self.pr
                self.plain(pc + 2)
                pc = dest
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR service execution budget exceeded")

    def slot_four_service(self, pointer, respond):
        self.r[4], self.pr = pointer, 0xffffffff
        pc = 0x00207fe4
        for _ in range(256):
            if pc == 0xffffffff:
                return self.r[0]
            op = self.read(pc, 2)
            high = op >> 8
            if high in (0x89, 0x8b, 0x8d, 0x8f):
                taken = self.t if high in (0x89, 0x8d) else not self.t
                dest = pc + 4 + signed(op & 255, 8)*2 if taken else pc + (
                    4 if high in (0x8d, 0x8f) else 2)
                if high in (0x8d, 0x8f):
                    self.plain(pc + 2)
                pc = dest
            elif op >> 12 in (10, 11) or op & 0xf0ff == 0x400b:
                if op >> 12 in (10, 11):
                    dest = pc + 4 + signed(op & 4095, 12)*2
                    is_call = op >> 12 == 11
                else:
                    dest, is_call = self.r[(op >> 8) & 15], True
                if is_call:
                    self.pr = pc + 4
                self.plain(pc + 2)
                if not is_call:
                    pc = dest
                    continue
                if dest == 0x00208610:
                    saved_pr = self.pr
                    self.r[0] = self.slot_io(dest, respond)
                    self.pr = saved_pr
                elif dest in (0x00208aaa, 0x00208d3c, 0x00208572, 0x002032f2):
                    args = tuple(self.r[4:7]) if dest in (0x00208aaa, 0x00208d3c) else (
                        self.r[4], 0, 0)
                    self.calls.append((dest, args))
                    self.r[0] = respond(dest, args, None)[0]
                else:
                    raise ValueError(f"Unexpected SWTCHR slot-four call {dest:x}")
                pc += 4
            elif op == 0x000b:
                dest = self.pr
                self.plain(pc + 2)
                pc = dest
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR slot-four budget exceeded")

    def command_packet(self, start, args, response):
        self.r[4:8] = args
        self.pr = 0xffffffff
        pc = start
        for _ in range(128):
            if pc == 0xffffffff:
                return self.r[0]
            op = self.read(pc, 2)
            if op & 0xf0ff == 0x400b:
                target = self.r[(op >> 8) & 15]
                self.pr = pc + 4
                self.plain(pc + 2)
                if target != 0x00208fcc:
                    raise ValueError(f"Unexpected SWTCHR command target {target:x}")
                size = 5 if start == 0x00208a28 else 8
                packet = bytes(self.read(self.r[5] + i, 1) for i in range(size))
                self.calls.append((target, self.r[4], packet))
                self.r[0] = response
                pc += 4
            elif op == 0x000b:
                dest = self.pr
                self.plain(pc + 2)
                pc = dest
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR command budget exceeded")

    def query_helper(self, pointers, respond):
        self.r[4:7], self.pr = pointers, 0xffffffff
        pc = 0x00208ec0
        for _ in range(256):
            if pc == 0xffffffff:
                return self.r[0]
            op = self.read(pc, 2)
            high = op >> 8
            if high in (0x89, 0x8b, 0x8d, 0x8f):
                taken = self.t if high in (0x89, 0x8d) else not self.t
                dest = pc + 4 + signed(op & 255, 8)*2 if taken else pc + (
                    4 if high in (0x8d, 0x8f) else 2)
                if high in (0x8d, 0x8f):
                    self.plain(pc + 2)
                pc = dest
            elif op & 0xf0ff == 0x400b:
                dest = self.r[(op >> 8) & 15]
                self.pr = pc + 4
                self.plain(pc + 2)
                if dest == 0x00208fc8:
                    packet = bytes(self.read(self.r[5] + i, 1) for i in range(8))
                    status, words = respond(0x00203392, self.r[4], None)
                    self.calls.append((0x00203392, self.r[4], None, packet))
                    for i, word in enumerate(words):
                        self.write(self.r[6] + 4*i, 4, word)
                    self.r[0] = status
                elif dest == 0x0020333a:
                    self.calls.append((dest, self.r[4], self.r[5], None))
                    self.r[0] = respond(dest, self.r[4], None)[0]
                else:
                    raise ValueError(f"Unexpected SWTCHR query call {dest:x}")
                pc += 4
            elif op == 0x000b:
                dest = self.pr
                self.plain(pc + 2)
                pc = dest
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR query budget exceeded")

    def slot_seven_service(self, pointer, respond, native_query=False):
        self.r[4], self.pr = pointer, 0xffffffff
        pc = 0x0020821c
        for _ in range(1024):
            if pc == 0xffffffff:
                return self.r[0]
            op = self.read(pc, 2)
            high = op >> 8
            if high in (0x89, 0x8b, 0x8d, 0x8f):
                taken = self.t if high in (0x89, 0x8d) else not self.t
                dest = pc + 4 + signed(op & 255, 8)*2 if taken else pc + (
                    4 if high in (0x8d, 0x8f) else 2)
                if high in (0x8d, 0x8f):
                    self.plain(pc + 2)
                pc = dest
            elif op >> 12 in (10, 11) or op & 0xf0ff == 0x400b:
                if op >> 12 in (10, 11):
                    dest = pc + 4 + signed(op & 4095, 12)*2
                    is_call = op >> 12 == 11
                else:
                    dest, is_call = self.r[(op >> 8) & 15], True
                if is_call:
                    self.pr = pc + 4
                self.plain(pc + 2)
                if not is_call:
                    pc = dest
                    continue
                saved_pr = self.pr
                if dest == 0x00208ec0:
                    pointers = self.r[4:7]
                    if native_query:
                        self.r[0] = self.query_helper(pointers, respond)
                    else:
                        status, values = respond(dest, 0, None)
                        self.calls.append((dest, 0, None, None))
                        if not status:
                            for ptr, value in zip(pointers, values):
                                self.write(ptr, 4, value)
                        self.r[0] = status
                elif dest in (0x00208e70, 0x00208e98):
                    args = self.r[4:8]
                    self.command_packet(dest, args, respond(0x00208fcc, 0x200, None)[0])
                elif dest == 0x00208610:
                    self.r[0] = self.slot_io(dest, respond)
                elif dest == 0x00208572:
                    self.r[0] = self.small_tick_helper(dest, self.r[4], respond)
                elif dest == 0x0020763e:
                    self.calls.append((dest, 0, None, None))
                    self.r[0] = respond(dest, 0, None)[0]
                else:
                    raise ValueError(f"Unexpected SWTCHR slot-seven call {dest:x}")
                self.pr = saved_pr
                pc += 4
            elif op == 0x000b:
                dest = self.pr
                self.plain(pc + 2)
                pc = dest
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR slot-seven budget exceeded")

    def slot_six_service(self, pointer, respond):
        self.r[4], self.pr = pointer, 0xffffffff
        pc = 0x002083f4
        for _ in range(4096):
            if pc == 0xffffffff:
                return self.r[0]
            op = self.read(pc, 2)
            high = op >> 8
            if high in (0x89, 0x8b, 0x8d, 0x8f):
                taken = self.t if high in (0x89, 0x8d) else not self.t
                dest = pc + 4 + signed(op & 255, 8)*2 if taken else pc + (
                    4 if high in (0x8d, 0x8f) else 2)
                if high in (0x8d, 0x8f):
                    self.plain(pc + 2)
                pc = dest
            elif op >> 12 in (10, 11) or op & 0xf0ff == 0x400b:
                if op >> 12 in (10, 11):
                    dest = pc + 4 + signed(op & 4095, 12)*2
                    is_call = op >> 12 == 11
                else:
                    dest, is_call = self.r[(op >> 8) & 15], True
                if is_call:
                    self.pr = pc + 4
                self.plain(pc + 2)
                if not is_call:
                    pc = dest
                    continue
                saved_pr = self.pr
                if dest == 0x00208a28:
                    args = self.r[4:8]
                    self.command_packet(dest, args, respond(0x00208fcc, 64, None)[0])
                elif dest == 0x00208610:
                    self.r[0] = self.slot_io(dest, respond)
                elif dest == 0x00208572:
                    self.r[0] = self.small_tick_helper(dest, self.r[4], respond)
                else:
                    raise ValueError(f"Unexpected SWTCHR slot-six call {dest:x}")
                self.pr = saved_pr
                pc += 4
            elif op == 0x000b:
                dest = self.pr
                self.plain(pc + 2)
                pc = dest
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR slot-six budget exceeded")

    def slot_five_service(self, pointer, respond):
        self.r[4], self.pr = pointer, 0xffffffff
        pc = 0x002080f8
        for _ in range(256):
            if pc == 0xffffffff:
                return self.r[0]
            op = self.read(pc, 2)
            high = op >> 8
            if high in (0x89, 0x8b, 0x8d, 0x8f):
                taken = self.t if high in (0x89, 0x8d) else not self.t
                dest = pc + 4 + signed(op & 255, 8)*2 if taken else pc + (
                    4 if high in (0x8d, 0x8f) else 2)
                if high in (0x8d, 0x8f):
                    self.plain(pc + 2)
                pc = dest
            elif op >> 12 in (10, 11) or op & 0xf0ff == 0x400b:
                if op >> 12 in (10, 11):
                    dest = pc + 4 + signed(op & 4095, 12)*2
                    is_call = op >> 12 == 11
                else:
                    dest, is_call = self.r[(op >> 8) & 15], True
                if is_call:
                    self.pr = pc + 4
                self.plain(pc + 2)
                if not is_call:
                    pc = dest
                    continue
                if dest == 0x00208610:
                    saved_pr = self.pr
                    self.r[0] = self.slot_io(dest, respond)
                    self.pr = saved_pr
                elif dest in (0x002089e4, 0x002089ba, 0x00208df6, 0x00208572):
                    args = tuple(self.r[4:7]) if dest in (0x002089e4, 0x002089ba, 0x00208df6) else (
                        self.r[4], 0, 0)
                    if dest in (0x002089ba, 0x002089e4):
                        args = (args[0], args[1], 0)
                    self.calls.append((dest, args))
                    self.r[0] = respond(dest, args, None)[0]
                else:
                    raise ValueError(f"Unexpected SWTCHR slot-five call {dest:x}")
                pc += 4
            elif op == 0x000b:
                dest = self.pr
                self.plain(pc + 2)
                pc = dest
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR slot-five budget exceeded")

    def slot_three_service(self, pointer, respond, full_args=False):
        self.r[4], self.pr = pointer, 0xffffffff
        pc = 0x00207f56
        for _ in range(256):
            if pc == 0xffffffff:
                return self.r[0]
            op = self.read(pc, 2)
            high = op >> 8
            if high in (0x89, 0x8b, 0x8d, 0x8f):
                taken = self.t if high in (0x89, 0x8d) else not self.t
                dest = pc + 4 + signed(op & 255, 8)*2 if taken else pc + (
                    4 if high in (0x8d, 0x8f) else 2)
                if high in (0x8d, 0x8f):
                    self.plain(pc + 2)
                pc = dest
            elif op >> 12 in (10, 11) or op & 0xf0ff == 0x400b:
                if op >> 12 in (10, 11):
                    dest = pc + 4 + signed(op & 4095, 12)*2
                    is_call = op >> 12 == 11
                else:
                    dest, is_call = self.r[(op >> 8) & 15], True
                if is_call:
                    self.pr = pc + 4
                self.plain(pc + 2)
                if not is_call:
                    pc = dest
                    continue
                if dest == 0x00208610:
                    saved_pr = self.pr
                    self.r[0] = self.slot_io(dest, respond)
                    self.pr = saved_pr
                elif dest in (0x00208d0e, 0x00204f70):
                    args = tuple(self.r[4:7]) if dest == 0x00208d0e else (0, 0, 0)
                    self.calls.append((dest, args) if full_args else (dest, args[0], None, None))
                    self.r[0] = respond(dest, args if full_args else args[0], None)[0]
                else:
                    raise ValueError(f"Unexpected SWTCHR slot-three call {dest:x}")
                pc += 4
            elif op == 0x000b:
                dest = self.pr
                self.plain(pc + 2)
                pc = dest
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR slot-three budget exceeded")

    def slot_two_service(self, pointer, respond):
        self.r[4], self.pr = pointer, 0xffffffff
        pc = 0x00207e02
        for _ in range(512):
            if pc == 0xffffffff:
                return self.r[0]
            op = self.read(pc, 2)
            high = op >> 8
            if high in (0x89, 0x8b, 0x8d, 0x8f):
                taken = self.t if high in (0x89, 0x8d) else not self.t
                dest = pc + 4 + signed(op & 255, 8)*2 if taken else pc + (
                    4 if high in (0x8d, 0x8f) else 2)
                if high in (0x8d, 0x8f):
                    self.plain(pc + 2)
                pc = dest
            elif op >> 12 in (10, 11) or op & 0xf0ff == 0x400b:
                if op >> 12 in (10, 11):
                    dest = pc + 4 + signed(op & 4095, 12)*2
                    is_call = op >> 12 == 11
                else:
                    dest, is_call = self.r[(op >> 8) & 15], True
                if is_call:
                    self.pr = pc + 4
                self.plain(pc + 2)
                if not is_call:
                    pc = dest
                    continue
                if dest == 0x00208610:
                    saved_pr = self.pr
                    self.r[0] = self.slot_io(dest, respond)
                    self.pr = saved_pr
                elif dest in (0x00208b2e, 0x00208b72, 0x00208ba0):
                    args = tuple(self.r[4:7]) if dest == 0x00208b72 else (
                        self.r[4] if dest == 0x00208b2e else 0, 0, 0)
                    self.calls.append((dest, args))
                    result, words = respond(dest, args)
                    if dest == 0x00208b2e:
                        self.write(self.r[5], 4, words[0])
                        self.write(self.r[5] + 4, 4, words[1])
                    elif dest == 0x00208ba0:
                        self.write(self.r[4], 4, words[1])
                    self.r[0] = result
                else:
                    raise ValueError(f"Unexpected SWTCHR slot-two call {dest:x}")
                pc += 4
            elif op == 0x000b:
                dest = self.pr
                self.plain(pc + 2)
                pc = dest
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR slot-two budget exceeded")

    def slot_io(self, start, respond):
        self.pr = 0xffffffff
        pc = start
        for _ in range(128):
            if pc == 0xffffffff:
                return self.r[0]
            op = self.read(pc, 2)
            if op & 0xf0ff == 0x400b:
                target = self.r[(op >> 8) & 15]
                self.pr = pc + 4
                self.plain(pc + 2)
                if target == 0x00208fcc:
                    packet = bytes(self.read(self.r[5] + i, 1) for i in range(8))
                    self.calls.append((target, self.r[4], None, packet))
                    self.r[0] = respond(target, self.r[4], None)[0]
                elif target == 0x00204d12:
                    self.calls.append((target, 0, None, None))
                    self.write(self.r[4], 1, respond(target, 0, None)[0])
                    self.r[0] = 0
                else:
                    raise ValueError(f"Unexpected SWTCHR slot I/O {target:x}")
                pc += 4
            elif op == 0x000b:
                dest = self.pr
                self.plain(pc + 2)
                pc = dest
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR slot I/O budget exceeded")

    def slot_one_service(self, pointer, respond):
        self.r[4], self.pr = pointer, 0xffffffff
        pc = 0x00207da0
        for _ in range(256):
            if pc == 0xffffffff:
                return self.r[0]
            op = self.read(pc, 2)
            high = op >> 8
            if high in (0x89, 0x8b, 0x8d, 0x8f):
                taken = self.t if high in (0x89, 0x8d) else not self.t
                dest = pc + 4 + signed(op & 255, 8)*2 if taken else pc + (
                    4 if high in (0x8d, 0x8f) else 2)
                if high in (0x8d, 0x8f):
                    self.plain(pc + 2)
                pc = dest
            elif op >> 12 in (10, 11) or op & 0xf0ff == 0x400b:
                if op >> 12 in (10, 11):
                    dest = pc + 4 + signed(op & 4095, 12)*2
                    is_call = op >> 12 == 11
                else:
                    dest = self.r[(op >> 8) & 15]
                    is_call = True
                if is_call:
                    self.pr = pc + 4
                self.plain(pc + 2)
                if dest == 0x00208572:
                    saved_pr = self.pr
                    self.r[0] = self.small_tick_helper(dest, self.r[4], respond)
                    self.pr = saved_pr
                elif dest in (0x00208808, 0x00208610):
                    saved_pr = self.pr
                    self.r[0] = self.slot_io(dest, respond)
                    self.pr = saved_pr
                else:
                    raise ValueError(f"Unexpected slot-one call {dest:x}")
                pc += 4
            elif op == 0x000b:
                dest = self.pr
                self.plain(pc + 2)
                pc = dest
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR slot-one budget exceeded")

    def slot_dispatch(self, index, counter_pointer):
        self.r[4], self.r[5] = index, counter_pointer
        pc = 0x00207ba0
        for _ in range(64):
            if pc >= 0x00207bfe:
                return pc, self.r[4]
            op = self.read(pc, 2)
            high = op >> 8
            if high in (0x89, 0x8b, 0x8d, 0x8f):
                taken = self.t if high in (0x89, 0x8d) else not self.t
                dest = pc + 4 + signed(op & 255, 8)*2 if taken else pc + (
                    4 if high in (0x8d, 0x8f) else 2)
                if high in (0x8d, 0x8f):
                    self.plain(pc + 2)
                pc = dest
            elif op >> 12 == 10:
                dest = pc + 4 + signed(op & 4095, 12)*2
                self.plain(pc + 2)
                pc = dest
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR slot dispatch budget exceeded")

    def small_tick_helper(self, start, argument, respond):
        self.r[4], self.pr = argument, 0xffffffff
        pc = start
        for _ in range(128):
            if pc == 0xffffffff:
                return self.r[0]
            op = self.read(pc, 2)
            high = op >> 8
            if high in (0x89, 0x8b, 0x8d, 0x8f):
                taken = self.t if high in (0x89, 0x8d) else not self.t
                dest = pc + 4 + signed(op & 255, 8)*2 if taken else pc + (
                    4 if high in (0x8d, 0x8f) else 2)
                if high in (0x8d, 0x8f):
                    self.plain(pc + 2)
                pc = dest
            elif op >> 12 in (10, 11) or op & 0xf0ff == 0x400b:
                if op >> 12 in (10, 11):
                    dest = pc + 4 + signed(op & 4095, 12)*2
                else:
                    dest = self.r[(op >> 8) & 15]
                is_call = op >> 12 != 10
                if is_call:
                    self.pr = pc + 4
                self.plain(pc + 2)
                if not is_call:
                    pc = dest
                    continue
                if dest != 0x002032ea:
                    raise ValueError(f"Unexpected SWTCHR helper call {dest:x}")
                self.calls.append((dest, self.r[4], None, None))
                self.r[0] = respond(dest, self.r[4], None)[0]
                pc += 4
            elif op == 0x000b:
                dest = self.pr
                self.plain(pc + 2)
                pc = dest
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR tick helper budget exceeded")

    def tick_full(self, respond, prepare_responses, native_helpers=False):
        self.pr = 0xffffffff
        pc = 0x00207a5c
        for _ in range(1024):
            if pc == 0xffffffff:
                return self.r[0]
            op = self.read(pc, 2)
            high = op >> 8
            if high in (0x89, 0x8b, 0x8d, 0x8f):
                taken = self.t if high in (0x89, 0x8d) else not self.t
                dest = pc + 4 + signed(op & 255, 8)*2 if taken else pc + (
                    4 if high in (0x8d, 0x8f) else 2)
                if high in (0x8d, 0x8f):
                    self.plain(pc + 2)
                pc = dest
            elif op >> 12 in (10, 11) or op & 0xf0ff == 0x400b:
                if op >> 12 in (10, 11):
                    dest = pc + 4 + signed(op & 4095, 12)*2
                    is_call = op >> 12 == 11
                else:
                    dest = self.r[(op >> 8) & 15]
                    is_call = True
                if is_call:
                    self.pr = pc + 4
                self.plain(pc + 2)
                if native_helpers and dest in (0x00207b28, 0x00208572):
                    saved_pr = self.pr
                    self.r[0] = self.small_tick_helper(dest, self.r[4], respond)
                    self.pr = saved_pr
                elif dest == 0x0020763e:
                    saved_pr = self.pr
                    self.r[0] = self.prepare_service(self.r[4], prepare_responses)
                    self.pr = saved_pr
                elif dest == 0x00208598:
                    saved_pr = self.pr
                    self.reset_work_area()
                    self.pr = saved_pr
                elif native_helpers and dest == 0x00207ba0:
                    saved_pr, pointer = self.pr, self.r[5]
                    handler, actual_pointer = self.slot_dispatch(self.r[4], pointer)
                    self.pr = saved_pr
                    if handler in (0x00207da0, 0x00207f56, 0x00207fe4, 0x002080f8, 0x0020821c, 0x00207e02, 0x002083f4):
                        saved_pr = self.pr
                        if handler == 0x00207da0:
                            self.r[0] = self.slot_one_service(actual_pointer, respond)
                        elif handler == 0x00207f56:
                            self.r[0] = self.slot_three_service(actual_pointer, respond)
                        elif handler == 0x00207fe4:
                            self.r[0] = self.slot_four_service(actual_pointer, respond)
                        elif handler == 0x00207e02:
                            self.r[0] = self.slot_two_service(actual_pointer, respond)
                        elif handler == 0x002083f4:
                            self.r[0] = self.slot_six_service(actual_pointer, respond)
                        elif handler == 0x0020821c:
                            self.r[0] = self.slot_seven_service(actual_pointer, respond, native_query=True)
                        else:
                            self.r[0] = self.slot_five_service(actual_pointer, respond)
                        self.pr = saved_pr
                    else:
                        count = self.read(actual_pointer, 4)
                        result, new_count = respond(handler, 0, count)
                        self.calls.append((handler, 0, count, None))
                        self.write(actual_pointer, 4, new_count)
                        self.r[0] = result
                elif is_call and dest in (0x00208572, 0x002032f2, 0x00207b28, 0x00207ba0, 0x00201234):
                    count = self.read(self.r[5], 4) if dest == 0x00207ba0 else None
                    result, new_count = respond(dest, self.r[4], count)
                    self.calls.append((dest, self.r[4], count, None))
                    if count is not None:
                        self.write(self.r[5], 4, new_count)
                    self.r[0] = result
                else:
                    pc = dest
                    continue
                pc += 4
            elif op == 0x000b:
                dest = self.pr
                self.plain(pc + 2)
                pc = dest
            else:
                try:
                    self.plain(pc)
                except ValueError as exc:
                    raise ValueError(f"Tick at {pc:08x}, regs={self.r}, calls={self.calls}: {exc}") from exc
                pc += 2
        raise ValueError("SWTCHR tick instruction budget exceeded")

    def prepare_service(self, argument, responses):
        self.r[4], self.pr = argument, 0xffffffff
        pc = 0x0020763e
        for _ in range(256):
            if pc == 0xffffffff:
                return self.r[0]
            op = self.read(pc, 2)
            high = op >> 8
            if high in (0x89, 0x8b, 0x8d, 0x8f):
                taken = self.t if high in (0x89, 0x8d) else not self.t
                dest = pc + 4 + signed(op & 255, 8)*2 if taken else pc + (
                    4 if high in (0x8d, 0x8f) else 2)
                if high in (0x8d, 0x8f):
                    self.plain(pc + 2)
                pc = dest
            elif op >> 12 in (10, 11):
                dest = pc + 4 + signed(op & 4095, 12)*2
                self.plain(pc + 2)
                pc = dest
            elif op & 0xf0ff == 0x400b:
                dest = self.r[(op >> 8) & 15]
                self.pr = pc + 4
                self.plain(pc + 2)
                packet = bytes(self.read(self.r[4] + i, 1) for i in range(4)) if dest == 0x002087aa else None
                arg = self.r[4] if dest in (0x00204d18, 0x00204cd8) else 0
                self.calls.append((dest, arg, packet))
                self.r[0] = responses.get(dest, 0)
                pc += 4
            elif op == 0x000b:
                dest = self.pr
                self.plain(pc + 2)
                pc = dest
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR prepare budget exceeded")

    def reset_work_area(self):
        self.pr = 0xffffffff
        pc = 0x00208598
        for _ in range(1024):
            if pc == 0xffffffff:
                return
            op = self.read(pc, 2)
            high = op >> 8
            if high in (0x89, 0x8b, 0x8d, 0x8f):
                taken = self.t if high in (0x89, 0x8d) else not self.t
                dest = pc + 4 + signed(op & 255, 8)*2 if taken else pc + (
                    4 if high in (0x8d, 0x8f) else 2)
                if high in (0x8d, 0x8f):
                    self.plain(pc + 2)
                pc = dest
            elif op == 0x000b:
                dest = self.pr
                self.plain(pc + 2)
                pc = dest
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR reset budget exceeded")

    def tick_expire(self, execute_reset=False, prepare_responses=None):
        self.pr = 0xffffffff
        pc = 0x00207a5c
        for _ in range(128):
            if pc == 0xffffffff:
                return self.r[0]
            op = self.read(pc, 2)
            high = op >> 8
            if high in (0x89, 0x8b, 0x8d, 0x8f):
                taken = self.t if high in (0x89, 0x8d) else not self.t
                dest = pc + 4 + signed(op & 255, 8)*2 if taken else pc + (
                    4 if high in (0x8d, 0x8f) else 2)
                if high in (0x8d, 0x8f):
                    self.plain(pc + 2)
                pc = dest
            elif op >> 12 in (10, 11):
                dest = pc + 4 + signed(op & 4095, 12)*2
                if op >> 12 == 11:
                    self.pr = pc + 4
                self.plain(pc + 2)
                if dest == 0x0020763e and prepare_responses is not None:
                    saved_pr = self.pr
                    self.r[0] = self.prepare_service(self.r[4], prepare_responses)
                    self.pr = saved_pr
                    pc += 4
                elif dest == 0x00208598:
                    self.calls.append(dest)
                    if execute_reset:
                        saved_pr = self.pr
                        self.reset_work_area()
                        self.pr = saved_pr
                    else:
                        self.r[0] = 0x1234
                    pc += 4
                else:
                    pc = dest
            elif op == 0x000b:
                dest = self.pr
                self.plain(pc + 2)
                pc = dest
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR expiry budget exceeded")

    def flush_service(self, responses, execute_expiry=False):
        self.pr = 0xffffffff
        pc = 0x00207c06
        remaining = iter(responses)
        for _ in range(256):
            if pc == 0xffffffff:
                return self.r[0]
            op = self.read(pc, 2)
            if op >> 8 in (0x8d, 0x8f):
                taken = self.t if op >> 8 == 0x8d else not self.t
                self.plain(pc + 2)
                pc = pc + 4 + signed(op & 255, 8)*2 if taken else pc + 4
            elif op >> 12 in (10, 11):
                dest = pc + 4 + signed(op & 4095, 12)*2
                if op >> 12 == 11:
                    self.pr = pc + 4
                self.plain(pc + 2)
                if dest == 0x00207a5c:
                    self.calls.append(dest)
                    if execute_expiry:
                        address = self.read(0x00209640, 4)
                        if self.read(address + 60, 4) == 1:
                            saved_pr = self.pr
                            self.r[0] = self.tick_expire(execute_reset=True)
                            self.pr = saved_pr
                        else:
                            self.write(address + 60, 4, 1)
                            self.r[0] = 1
                    else:
                        self.r[0] = next(remaining)
                    pc += 4
                else:
                    pc = dest
            elif op == 0x000b:
                dest = self.pr
                self.plain(pc + 2)
                pc = dest
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR flush budget exceeded")

    def object_service(self, destination, responses):
        self.r[4], self.pr = destination, 0xffffffff
        pc = 0x002069e0
        for _ in range(1024):
            if pc == 0xffffffff:
                return self.r[0]
            op = self.read(pc, 2)
            high = op >> 8
            if high in (0x89, 0x8b, 0x8d, 0x8f):
                taken = self.t if high in (0x89, 0x8d) else not self.t
                dest = pc + 4 + signed(op & 255, 8)*2 if taken else pc + (
                    4 if high in (0x8d, 0x8f) else 2)
                if high in (0x8d, 0x8f):
                    self.plain(pc + 2)
                pc = dest
            elif op >> 12 in (10, 11):
                dest = pc + 4 + signed(op & 4095, 12)*2
                if op >> 12 == 11:
                    self.pr = pc + 4
                self.plain(pc + 2)
                if op >> 12 == 11 and dest in responses:
                    self.calls.append((dest, (self.r[4], 0, 0), None))
                    self.r[0] = responses[dest]
                    pc += 4
                else:
                    pc = dest
            elif op & 0xf0ff == 0x400b:
                dest = self.r[(op >> 8) & 15]
                self.pr = pc + 4
                self.plain(pc + 2)
                if dest == 0x00200418:
                    data = [self.read(self.r[2] + i, 1) for i in range(self.r[0])]
                    for i, value in enumerate(data):
                        self.write(self.r[1] + i, 1, value)
                elif dest in responses:
                    packet = bytes(self.read(self.r[6] + i, 1) for i in range(6)) if dest == 0x00207320 else None
                    args = tuple(self.r[4:7]) if dest == 0x00207866 else (
                        self.r[4], self.r[5] if dest == 0x00207320 else 0, 0)
                    self.calls.append((dest, args, packet))
                    self.r[0] = responses[dest]
                else:
                    pc = dest
                    continue
                pc += 4
            elif op == 0x000b:
                dest = self.pr
                self.plain(pc + 2)
                pc = dest
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR object service budget exceeded")

    def plain(self, pc):
        op = self.read(pc, 2)
        n, m = (op >> 8) & 15, (op >> 4) & 15
        if op & 0xf00f == 0x600f:  # EXTS.W
            self.r[n] = signed(self.r[m] & 65535, 16) & 0xffffffff
            return
        if op & 0xf00f == 0x200b:  # OR Rm,Rn
            self.r[n] |= self.r[m]
            return
        if op & 0xf00f == 0x000d:  # MOV.W @(R0,Rm),Rn
            self.r[n] = signed(self.read((self.r[0] + self.r[m]) & 0xffffffff, 2), 16) & 0xffffffff
            return
        if op & 0xf00f == 0x000e:  # MOV.L @(R0,Rm),Rn
            n, m = (op >> 8) & 15, (op >> 4) & 15
            self.r[n] = self.read((self.r[0] + self.r[m]) & 0xffffffff, 4)
            return
        if op & 0xf00f == 0x3007:  # CMP/GT Rm,Rn
            self.t = signed(self.r[(op >> 8) & 15], 32) > signed(self.r[(op >> 4) & 15], 32)
            return
        if op >> 8 == 0xc9:  # AND #imm,R0
            self.r[0] &= op & 255
            return
        if op & 0xf0ff == 0x4011:  # CMP/PZ Rn
            self.t = signed(self.r[(op >> 8) & 15], 32) >= 0
            return
        if op & 0xf0ff == 0x4015:  # CMP/PL Rn
            self.t = signed(self.r[(op >> 8) & 15], 32) > 0
            return
        op = self.read(pc, 2)
        if op >> 8 == 0x88:
            self.t = self.r[0] == (signed(op & 255, 8) & 0xffffffff)
            return
        op = self.read(pc, 2)
        if op >> 8 == 0x84:
            self.r[0] = signed(self.read(self.r[(op >> 4) & 15] + (op & 15), 1), 8) & 0xffffffff
        elif op >> 8 == 0x80:
            self.write(self.r[(op >> 4) & 15] + (op & 15), 1, self.r[0] & 255)
        elif op & 0xf00f == 0x600c:
            self.r[(op >> 8) & 15] = self.r[(op >> 4) & 15] & 255
        elif op >> 8 == 0xc8:
            self.t = (self.r[0] & (op & 255)) == 0
        elif op & 0xf0ff == 0x4019:
            n = (op >> 8) & 15
            self.r[n] >>= 8
        elif op & 0xf0ff == 0x4009:
            n = (op >> 8) & 15
            self.r[n] >>= 2
        elif op & 0xf0ff == 0x4001:
            n = (op >> 8) & 15
            self.r[n] >>= 1
        elif op & 0xf00f == 0x3008:
            n, m = (op >> 8) & 15, (op >> 4) & 15
            self.r[n] = (self.r[n] - self.r[m]) & 0xffffffff
        elif op & 0xf00f == 0x0006:
            n, m = (op >> 8) & 15, (op >> 4) & 15
            self.write((self.r[0] + self.r[n]) & 0xffffffff, 4, self.r[m])
        elif op & 0xf00f == 0x000c:
            n, m = (op >> 8) & 15, (op >> 4) & 15
            self.r[n] = signed(self.read((self.r[0] + self.r[m]) & 0xffffffff, 1), 8) & 0xffffffff
        elif op & 0xf00f == 0x0004:
            n, m = (op >> 8) & 15, (op >> 4) & 15
            self.write((self.r[0] + self.r[n]) & 0xffffffff, 1, self.r[m] & 255)
        elif op & 0xf00f == 0x3003:
            self.t = signed(self.r[(op >> 8) & 15], 32) >= signed(self.r[(op >> 4) & 15], 32)
        elif op & 0xf00f == 0x0007:
            self.macl = (self.r[(op >> 8) & 15] * self.r[(op >> 4) & 15]) & 0xffffffff
        elif op & 0xf0ff == 0x001a:
            self.r[(op >> 8) & 15] = self.macl
        else:
            super().plain(pc)

    def finish_record(self, record, service):
        self.r[14], self.r[0] = record, service
        pc = 0x002047a2
        for _ in range(32):
            if pc in (0x002047aa, 0x002047ba):
                return self.r[0]
            op = self.read(pc, 2)
            if op >> 8 in (0x89, 0x8b):
                taken = self.t if op >> 8 == 0x89 else not self.t
                pc = pc + 4 + signed(op & 255, 8)*2 if taken else pc + 2
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("SWTCHR record return budget exceeded")


class SystemCall(ctypes.Structure):
    _fields_ = [(name, ctypes.c_uint32) for name in ("service", "r4", "r5")] + [
        ("arguments", ctypes.c_uint)]


class SystemState(ctypes.Structure):
    _fields_ = [("handlers", ctypes.c_uint32 * 128), ("scu_mask", ctypes.c_uint32)]


class LowDispatchCall(ctypes.Structure):
    _fields_ = [("target", ctypes.c_uint32), ("argument", ctypes.c_uint32)]


class LowServiceCall(ctypes.Structure):
    _fields_ = [(name, ctypes.c_uint32) for name in ("target", "r4", "r5")]


class SwtchrCall(ctypes.Structure):
    _fields_ = [(name, ctypes.c_uint32) for name in ("target", "r4", "r5", "r6")]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("low", type=Path)
    parser.add_argument("high", type=Path)
    parser.add_argument("--scratch", type=Path, required=True)
    parser.add_argument("--slev00", type=Path, help="Authentic SLEV00.BIN for low RAM installation")
    parser.add_argument("--boot", type=Path, help="Authentic 0DMSTRT.BIN for boot header verification")
    parser.add_argument("--swtchr", type=Path, help="Authentic SWTCHR.BIN for cold-start installation")
    args = parser.parse_args()
    dm, low, high = args.dm.read_bytes(), args.low.read_bytes(), args.high.read_bytes()
    if (hashlib.sha256(dm).hexdigest() != DM_SHA or len(low) != 0x100000 or
            hashlib.sha256(low).hexdigest() != LOW_SHA or len(high) != 0x100000 or
            hashlib.sha256(high).hexdigest() != HIGH_SHA):
        raise ValueError("Source identity differs")
    root = Path(__file__).resolve().parents[1]
    with tempfile.TemporaryDirectory(prefix="nexus-loader-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "native.c").write_text(
            '#include "nexus_v1_title_initial_angle.h"\n'
            '__attribute__((visibility("default"))) int run(const uint8_t *d,size_t n,'
            'uint8_t *r,size_t z,uint32_t m) {'
            'return nexus_v1_title_outer_loader_copy(d,n,r,z,m); }\n'
            '__attribute__((visibility("default"))) int prepare(const uint8_t *d,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t m,'
            'Nexus_V1_TitleLoaderCall cb,void *ctx,uint32_t *target) {'
            'return nexus_v1_title_outer_loader_prepare(d,n,h,hs,l,ls,m,cb,ctx,target); }\n'
            '__attribute__((visibility("default"))) int system_calls(const uint8_t *d,size_t n,'
            'const uint8_t *h,size_t hs,Nexus_V1_TitleSystemCall *out) {'
            'return nexus_v1_title_outer_loader_system_calls(d,n,h,hs,out); }\n'
            '__attribute__((visibility("default"))) int prepare_system(const uint8_t *d,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t m,Nexus_V1_TitleLoaderCall err,'
            'Nexus_V1_TitleSystemApplyCall cb,void *ctx,uint32_t *target) {'
            'return nexus_v1_title_outer_loader_prepare_system(d,n,h,hs,l,ls,m,err,cb,ctx,target); }\n'
            '__attribute__((visibility("default"))) int apply_system(void *ctx,'
            'const Nexus_V1_TitleSystemCall *event,uint8_t *h,uint8_t *l) {'
            'return nexus_v1_title_system_apply(ctx,event,h,l); }\n'
            '__attribute__((visibility("default"))) int prepare_state(const uint8_t *d,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t m,Nexus_V1_TitleLoaderCall err,'
            'void *ctx,Nexus_V1_TitleSystemState *state,uint32_t *target) {'
            'return nexus_v1_title_outer_loader_prepare_with_state(d,n,h,hs,l,ls,m,err,ctx,state,target); }\n'
            '__attribute__((visibility("default"))) int reset_header(const uint8_t *d,size_t n,'
            'const uint8_t *h,size_t hs,uint8_t *l,size_t ls) {'
            'return nexus_v1_title_outer_loader_reset_header(d,n,h,hs,l,ls); }\n'
            '__attribute__((visibility("default"))) int low_dispatch(uint8_t *l,size_t n,'
            'uint32_t i,uint32_t a,Nexus_V1_LowDispatchCall *out) {'
            'return nexus_v1_title_low_dispatch(l,n,i,a,out); }\n'
            '__attribute__((visibility("default"))) int low_mode3(uint8_t *l,size_t n,'
            'Nexus_V1_LowServiceCall *out) {return nexus_v1_title_low_mode3_prepare(l,n,out); }\n'
            '__attribute__((visibility("default"))) int low_sound(const uint8_t *d,size_t n,'
            'uint8_t *h,size_t hs,const uint8_t *l,size_t ls,int *slot) {'
            'return nexus_v1_title_low_mode3_sound(d,n,h,hs,l,ls,slot); }\n'
            '__attribute__((visibility("default"))) int mode1(uint8_t *l,size_t n,unsigned phase,'
            'Nexus_V1_LowServiceCall *out) {return nexus_v1_title_low_mode1_prepare(l,n,phase,out); }\n'
            '__attribute__((visibility("default"))) int sound1(const uint8_t *d,size_t n,'
            'uint8_t *h,size_t hs,const uint8_t *l,size_t ls,int *slot) {'
            'return nexus_v1_title_low_mode1_sound(d,n,h,hs,l,ls,slot); }\n'
            '__attribute__((visibility("default"))) int execute1(const uint8_t *d,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,Nexus_V1_LowErrorCall cb,void *ctx) {'
            'return nexus_v1_title_low_mode1_execute(d,n,h,hs,l,ls,cb,ctx); }\n'
            '__attribute__((visibility("default"))) int execute3(const uint8_t *d,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,Nexus_V1_LowErrorCall cb,void *ctx) {'
            'return nexus_v1_title_low_mode3_execute(d,n,h,hs,l,ls,cb,ctx); }\n'
            '__attribute__((visibility("default"))) int execute_low(const uint8_t *d,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t i,uint32_t a,'
            'Nexus_V1_LowErrorCall cb,void *ctx,uint32_t *r) {'
            'return nexus_v1_title_low_execute(d,n,h,hs,l,ls,i,a,cb,ctx,r); }\n'
            '__attribute__((visibility("default"))) int execute_outer(const uint8_t *d,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t m,uint32_t a,'
            'Nexus_V1_TitleLoaderCall err,Nexus_V1_LowErrorCall cb,void *ctx,'
            'Nexus_V1_TitleSystemState *s,uint32_t *r) {'
            'return nexus_v1_title_outer_execute(d,n,h,hs,l,ls,m,a,err,cb,ctx,s,r); }\n'
            '__attribute__((visibility("default"))) int load_slev(const uint8_t *s,size_t n,'
            'uint8_t *l,size_t z) { return nexus_v1_title_low_load_slev00(s,n,l,z); }\n'
            '__attribute__((visibility("default"))) int load_swtchr(const uint8_t *s,size_t n,'
            'uint8_t *l,size_t z) { return nexus_v1_title_low_load_swtchr(s,n,l,z); }\n'
            '__attribute__((visibility("default"))) int swtchr_entry(const uint8_t *s,size_t n,'
            'const uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t m,uint8_t d,'
            'Nexus_V1_SwtchrInvoke cb,void *ctx,Nexus_V1_SwtchrCall *next) {'
            'return nexus_v1_title_swtchr_entry(s,n,h,hs,l,ls,m,d,cb,ctx,next); }\n'
            '__attribute__((visibility("default"))) int swtchr_resume(uint32_t m,uint32_t d,'
            'const uint8_t *h,size_t hs,uint8_t *l,size_t ls,Nexus_V1_SwtchrInvoke cb,'
            'void *ctx,Nexus_V1_SwtchrCall *next) {'
            'return nexus_v1_title_swtchr_resume(m,d,h,hs,l,ls,cb,ctx,next); }\n'
            '__attribute__((visibility("default"))) int swtchr_irq(const uint8_t *s,size_t n,'
            'const uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint16_t w,'
            'Nexus_V1_SwtchrInvoke cb,void *ctx,uint32_t *r) {'
            'return nexus_v1_title_swtchr_irq_check(s,n,h,hs,l,ls,w,cb,ctx,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_begin(const uint8_t *s,size_t n,'
            'const uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t d,uint32_t o,uint16_t w,'
            'Nexus_V1_SwtchrInvoke cb,void *ctx,Nexus_V1_SwtchrCall *next) {'
            'return nexus_v1_title_swtchr_descriptor_begin(s,n,h,hs,l,ls,d,o,w,cb,ctx,next); }\n'
            '__attribute__((visibility("default"))) int swtchr_resolve(const uint8_t *s,size_t n,'
            'const uint8_t *h,size_t hs,const uint8_t *l,size_t ls,uint32_t a,Nexus_V1_SwtchrCall *next) {'
            'return nexus_v1_title_swtchr_descriptor_resolve(s,n,h,hs,l,ls,a,next); }\n'
            '__attribute__((visibility("default"))) int swtchr_descriptor_resume(const uint8_t *s,'
            'size_t n,uint32_t r,Nexus_V1_SwtchrCall *next) {'
            'return nexus_v1_title_swtchr_descriptor_resume(s,n,r,next); }\n'
            '__attribute__((visibility("default"))) int swtchr_status(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t r,Nexus_V1_SwtchrInvoke cb,'
            'void *ctx,uint32_t *out) {return nexus_v1_title_swtchr_status(s,n,h,hs,l,ls,r,cb,ctx,out); }\n'
            '__attribute__((visibility("default"))) int swtchr_finish(uint32_t s,uint32_t r,'
            'Nexus_V1_SwtchrCall *next) {return nexus_v1_title_swtchr_descriptor_finish(s,r,next); }\n'
            '__attribute__((visibility("default"))) int swtchr_record(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t a,Nexus_V1_SwtchrCall *next) {'
            'return nexus_v1_title_swtchr_record_prepare(s,n,h,hs,l,ls,a,next); }\n'
            '__attribute__((visibility("default"))) int swtchr_record_init(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t r,uint32_t o,uint32_t a,'
            'Nexus_V1_SwtchrCall *next) {return nexus_v1_title_swtchr_record_init(s,n,h,hs,l,ls,r,o,a,next); }\n'
            '__attribute__((visibility("default"))) int swtchr_record_finish(uint8_t *h,size_t hs,'
            'uint8_t *l,size_t ls,uint32_t r,uint32_t s,uint32_t *out) {'
            'return nexus_v1_title_swtchr_record_finish(h,hs,l,ls,r,s,out); }\n'
            '__attribute__((visibility("default"))) int swtchr_record_execute(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t a,Nexus_V1_SwtchrRamInvoke cb,'
            'void *ctx,Nexus_V1_SwtchrCall *next,uint32_t *r) {'
            'return nexus_v1_title_swtchr_record_execute(s,n,h,hs,l,ls,a,cb,ctx,next,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_service(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t d,uint32_t p,uint32_t id,'
            'Nexus_V1_SwtchrRamInvoke cb,void *ctx,uint32_t *r) {'
            'return nexus_v1_title_swtchr_service_execute(s,n,h,hs,l,ls,d,p,id,cb,ctx,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_native(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t a,Nexus_V1_SwtchrRamInvoke cb,'
            'void *ctx,Nexus_V1_SwtchrCall *next,uint32_t *r) {'
            'return nexus_v1_title_swtchr_record_execute_native(s,n,h,hs,l,ls,a,cb,ctx,next,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_command(const uint8_t *s,size_t n,'
            'uint8_t *l,size_t ls,uint32_t t,uint32_t a,uint32_t b,uint32_t c,uint32_t d,'
            'uint8_t *h,size_t hs,Nexus_V1_SwtchrTickInvoke cb,void *ctx,uint32_t *r) {'
            'return nexus_v1_title_swtchr_command_execute(s,n,l,ls,t,a,b,c,d,h,hs,cb,ctx,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_query(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t *values,Nexus_V1_SwtchrTickInvoke cb,'
            'void *ctx,uint32_t *r) {'
            'return nexus_v1_title_swtchr_query_execute(s,n,h,hs,l,ls,values,cb,ctx,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_slot_seven(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t *count,Nexus_V1_SwtchrTickInvoke cb,'
            'void *ctx,uint32_t *r) {'
            'return nexus_v1_title_swtchr_slot_seven(s,n,h,hs,l,ls,count,cb,ctx,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_slot_six(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t *count,Nexus_V1_SwtchrTickInvoke cb,'
            'void *ctx,uint32_t *r) {'
            'return nexus_v1_title_swtchr_slot_six(s,n,h,hs,l,ls,count,cb,ctx,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_slot_five(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t *count,Nexus_V1_SwtchrTickInvoke cb,'
            'void *ctx,uint32_t *r) {'
            'return nexus_v1_title_swtchr_slot_five(s,n,h,hs,l,ls,count,cb,ctx,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_slot_four(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t *count,Nexus_V1_SwtchrTickInvoke cb,'
            'void *ctx,uint32_t *r) {'
            'return nexus_v1_title_swtchr_slot_four(s,n,h,hs,l,ls,count,cb,ctx,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_slot_three(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t *count,Nexus_V1_SwtchrTickInvoke cb,'
            'void *ctx,uint32_t *r) {'
            'return nexus_v1_title_swtchr_slot_three(s,n,h,hs,l,ls,count,cb,ctx,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_slot_two(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t *count,Nexus_V1_SwtchrTickInvoke cb,'
            'void *ctx,uint32_t *r) {'
            'return nexus_v1_title_swtchr_slot_two(s,n,h,hs,l,ls,count,cb,ctx,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_tick_native(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,Nexus_V1_SwtchrTickInvoke cb,'
            'void *ctx,uint32_t *r) {'
            'return nexus_v1_title_swtchr_tick_execute_native(s,n,h,hs,l,ls,cb,ctx,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_slot(const uint8_t *s,size_t n,'
            'const uint8_t *h,size_t hs,const uint8_t *l,size_t ls,uint32_t i,uint32_t *r) {'
            'return nexus_v1_title_swtchr_slot_ready(s,n,h,hs,l,ls,i,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_tick(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,Nexus_V1_SwtchrTickInvoke cb,'
            'void *ctx,uint32_t *r) {'
            'return nexus_v1_title_swtchr_tick_execute(s,n,h,hs,l,ls,cb,ctx,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_tick_error(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,Nexus_V1_SwtchrPrepareInvoke cb,'
            'void *ctx,uint32_t *r) {'
            'return nexus_v1_title_swtchr_tick_error_native(s,n,h,hs,l,ls,cb,ctx,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_prepare(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t a,Nexus_V1_SwtchrPrepareInvoke cb,'
            'void *ctx,uint32_t *r) {'
            'return nexus_v1_title_swtchr_prepare_execute(s,n,h,hs,l,ls,a,cb,ctx,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_flush_native(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,unsigned budget,Nexus_V1_SwtchrObjectInvoke cb,'
            'void *ctx,uint32_t *r) {'
            'return nexus_v1_title_swtchr_flush_native(s,n,h,hs,l,ls,budget,cb,ctx,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_expire_native(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t *r) {'
            'return nexus_v1_title_swtchr_tick_expire_native(s,n,h,hs,l,ls,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_reset(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls) {'
            'return nexus_v1_title_swtchr_reset(s,n,h,hs,l,ls); }\n'
            '__attribute__((visibility("default"))) int swtchr_expire(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,Nexus_V1_SwtchrObjectInvoke cb,'
            'void *ctx,uint32_t *r) {'
            'return nexus_v1_title_swtchr_tick_expire(s,n,h,hs,l,ls,cb,ctx,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_flush(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,unsigned budget,Nexus_V1_SwtchrObjectInvoke cb,'
            'void *ctx,uint32_t *r) {'
            'return nexus_v1_title_swtchr_flush_execute(s,n,h,hs,l,ls,budget,cb,ctx,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_objects(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t a,Nexus_V1_SwtchrObjectInvoke cb,'
            'void *ctx,Nexus_V1_SwtchrCall *next,uint32_t *r) {'
            'return nexus_v1_title_swtchr_record_execute_objects(s,n,h,hs,l,ls,a,cb,ctx,next,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_object(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t d,Nexus_V1_SwtchrObjectInvoke cb,'
            'void *ctx,uint32_t *r) {return nexus_v1_title_swtchr_object_execute(s,n,h,hs,l,ls,d,cb,ctx,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_start(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t mode,uint8_t device,uint16_t status,uint16_t after,'
            'Nexus_V1_SwtchrObjectInvoke cb,void *ctx,Nexus_V1_SwtchrCall *next) {'
            'return nexus_v1_title_swtchr_start_execute(s,n,h,hs,l,ls,mode,device,status,after,cb,ctx,next); }\n'
            '__attribute__((visibility("default"))) int swtchr_null(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,Nexus_V1_SwtchrInvoke cb,void *ctx,uint32_t *r) {'
            'return nexus_v1_title_swtchr_null_initialize(s,n,h,hs,l,ls,cb,ctx,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_finish_start(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint8_t *frame,uint16_t status,'
            'Nexus_V1_SwtchrInvoke cb,void *ctx,uint32_t *r) {'
            'return nexus_v1_title_swtchr_start_finish(s,n,h,hs,l,ls,frame,status,cb,ctx,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_boot(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint8_t *frame,uint32_t mode,uint8_t device,'
            'const uint16_t *status,Nexus_V1_SwtchrObjectInvoke cb,void *ctx,Nexus_V1_SwtchrCall *next) {'
            'return nexus_v1_title_swtchr_start_boot(s,n,h,hs,l,ls,frame,mode,device,status,cb,ctx,next); }\n'
            '__attribute__((visibility("default"))) int swtchr_boot_native(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint8_t *frame,uint32_t mode,uint8_t device,'
            'const uint16_t *status,Nexus_V1_SwtchrObjectInvoke cb,void *ctx,Nexus_V1_SwtchrCall *next) {'
            'return nexus_v1_title_swtchr_start_boot_native(s,n,h,hs,l,ls,frame,mode,device,status,cb,ctx,next); }\n'
            '__attribute__((visibility("default"))) int swtchr_boot_probe(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint8_t *frame,uint32_t mode,uint8_t device,'
            'const uint16_t *status,uint32_t word,unsigned budget,Nexus_V1_SwtchrObjectInvoke cb,'
            'void *ctx,Nexus_V1_SwtchrCall *next) {'
            'return nexus_v1_title_swtchr_start_boot_with_probe(s,n,h,hs,l,ls,frame,mode,device,status,'
            'word,budget,cb,ctx,next); }\n'
            '__attribute__((visibility("default"))) int swtchr_work_init(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t count) {'
            'return nexus_v1_title_swtchr_work_initialize(s,n,h,hs,l,ls,count); }\n'
            '__attribute__((visibility("default"))) int swtchr_work_clear(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,Nexus_V1_SwtchrInvoke cb,void *ctx,uint32_t *r) {'
            'return nexus_v1_title_swtchr_work_clear(s,n,h,hs,l,ls,cb,ctx,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_work_bind(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t control,Nexus_V1_SwtchrInvoke cb,'
            'void *ctx,uint32_t *r) {'
            'return nexus_v1_title_swtchr_work_bind(s,n,h,hs,l,ls,control,cb,ctx,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_mark(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t marker) {'
            'return nexus_v1_title_swtchr_device_mark(s,n,h,hs,l,ls,marker); }\n'
            '__attribute__((visibility("default"))) int swtchr_close(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,unsigned budget,Nexus_V1_SwtchrObjectInvoke cb,'
            'void *ctx,uint32_t *r) {'
            'return nexus_v1_title_swtchr_device_close(s,n,h,hs,l,ls,budget,cb,ctx,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_probe(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t a,uint32_t word,unsigned budget,'
            'Nexus_V1_SwtchrObjectInvoke cb,void *ctx,uint32_t *r) {'
            'return nexus_v1_title_swtchr_device_probe(s,n,h,hs,l,ls,a,word,budget,cb,ctx,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_enable(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t mode,Nexus_V1_SwtchrRamInvoke cb,'
            'void *ctx,uint32_t *r) {'
            'return nexus_v1_title_swtchr_device_enable(s,n,h,hs,l,ls,mode,cb,ctx,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_open(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t count,uint32_t table,uint32_t control,'
            'Nexus_V1_SwtchrObjectInvoke cb,void *ctx,uint32_t *r) {'
            'return nexus_v1_title_swtchr_open(s,n,h,hs,l,ls,count,table,control,cb,ctx,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_open_native(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t count,uint32_t table,uint32_t control,'
            'Nexus_V1_SwtchrObjectInvoke cb,void *ctx,uint32_t *r) {'
            'return nexus_v1_title_swtchr_open_native(s,n,h,hs,l,ls,count,table,control,cb,ctx,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_open_probe(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t count,uint32_t table,uint32_t control,'
            'uint32_t word,unsigned budget,Nexus_V1_SwtchrObjectInvoke cb,void *ctx,uint32_t *r) {'
            'return nexus_v1_title_swtchr_open_with_probe(s,n,h,hs,l,ls,count,table,control,word,budget,cb,ctx,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_setup(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t control,Nexus_V1_SwtchrObjectInvoke cb,'
            'void *ctx,uint32_t *r) {'
            'return nexus_v1_title_swtchr_device_setup(s,n,h,hs,l,ls,control,cb,ctx,r); }\n'
            '__attribute__((visibility("default"))) int swtchr_setup_native(const uint8_t *s,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t control,uint32_t word,unsigned budget,'
            'Nexus_V1_SwtchrObjectInvoke cb,void *ctx,uint32_t *r) {'
            'return nexus_v1_title_swtchr_device_setup_native(s,n,h,hs,l,ls,control,word,budget,cb,ctx,r); }\n'
            '__attribute__((visibility("default"))) int boot_header(const uint8_t *s,size_t n,'
            'uint8_t *l,size_t z) { return nexus_v1_title_low_boot_header(s,n,l,z); }\n')
        subprocess.run(["cc", "-shared", "-fPIC", "-fvisibility=hidden",
                        "-ffunction-sections", "-Wl,--gc-sections", "-I", str(root / "include"),
                        str(work / "native.c"),
                        str(root / "src/nexus/nexus_v1_title_initial_angle.c"),
                        str(root / "src/nexus/nexus_v1_title_scene_initial.c"),
                        "-o", str(work / "native.so")], check=True)
        native = ctypes.CDLL(str(work / "native.so")).run
        native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
                           ctypes.c_size_t, ctypes.c_uint32]
        source = ctypes.create_string_buffer(dm)
        for length in (0, 1, 0x8005, 0x9000, 0xfffffffc, 0xffffffff):
            seed = bytearray(low)
            seed[0x4000:0x4004] = length.to_bytes(4, "big")
            m = CopyMachine(dm, seed)
            m.r[15] = LOW + 0xff000
            pc = m.run(0x0601f406, {0x0601f414})
            m.plain(pc+2)
            if (m.r[4], m.r[5], m.r[6]) != (LOW+0xc000, LOW+0x4000,
                                            (length+4) & 0xffffffff):
                raise ValueError("Copy arguments differ")
            destination, origin, count = m.r[4:7]
            m = CopyMachine(dm, seed)  # Exclude the caller's stack write.
            m.copy(destination, origin, count)
            result = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
            if not native(source, len(dm), result, len(seed), 2) or bytes(result) != m.low:
                raise ValueError(f"Copy mismatch at length {length:#x}")
        seed = (ctypes.c_ubyte * len(low)).from_buffer_copy(low)
        if not native(source, len(dm), seed, len(low), 1) or bytes(seed) != low:
            raise ValueError("Non-copy mode changed RAM")
        seed[0x4000:0x4004] = b"\xff\xff\xff\xf0"
        before = bytes(seed)
        if native(source, len(dm), seed, len(low), 2) or bytes(seed) != before:
            raise ValueError("Out-of-range copy changed RAM")
        print("PASS: outer loader copy, non-copy mode and bounds")
        callback_type = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_void_p, ctypes.c_uint32,
                                         ctypes.c_void_p, ctypes.c_void_p)
        prepare = ctypes.CDLL(str(work / "native.so")).prepare
        prepare.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                            ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32,
                            callback_type, ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32)]
        for mode in (1, 2, 3):
            low_input = bytearray(low)
            if mode == 2:
                # Exercise the copy before the header check with captured bytes.
                low_input[0x4000:0x4004] = (0x9000).to_bytes(4, "big")
                copier = CopyMachine(dm, low_input)
                copier.copy(LOW + 0xc000, LOW + 0x4000, 0x9004)
                after_copy = copier.low
            else:
                after_copy = low_input
            m = LoaderMachine(dm, after_copy, high)
            m.r[14] = mode
            m.r[15] = LOW + 0xff000
            pc = m.run(0x0601f418, {0x0601f42a, 0x0601f42e})
            invalid = pc == 0x0601f42a
            if invalid:
                # The error handler's final stores initialize the header.
                m.run(0x0601f53a, {0x0601f552})
            # The hardware initializer is an external call. Its no-change
            # outcome leaves the pointer and header available to the caller.
            m.run(0x0601f432, {0x0601f440})
            calls = []

            @callback_type
            def initialize(_ctx, address, _high, _low):
                calls.append(address)
                if address == 0x0601f50e:
                    ptr = int.from_bytes(ctypes.string_at(_high + 0x792ac, 4), "big")
                    offset = ptr - LOW
                    ctypes.memmove(_low + offset + 4, b"Ld", 2)
                    ctypes.memset(_low + offset, 0, 4)
                    ctypes.memset(_low + offset + 8, 0, 4)
                return 1

            h = (ctypes.c_ubyte * len(high)).from_buffer_copy(high)
            l = (ctypes.c_ubyte * len(low_input)).from_buffer_copy(low_input)
            target = ctypes.c_uint32()
            if (not prepare(source, len(dm), h, len(h), l, len(l), mode, initialize,
                            None, ctypes.byref(target)) or
                    calls != ([0x0601f50e] if invalid else []) + [0x0601f2d8] or
                    target.value != 0x00200010 or bytes(l) != m.low or bytes(h) != high):
                raise ValueError("Outer loader preparation differs")
        print("PASS: outer loader header and tail transfer")
        for fail in (True, False):
            h = (ctypes.c_ubyte * len(high)).from_buffer_copy(high)
            l = (ctypes.c_ubyte * len(low)).from_buffer_copy(low)
            target = ctypes.c_uint32(0xffffffff)

            @callback_type
            def rebind(_ctx, address, hp, _lp):
                if address == 0x0601f50e:
                    return 1
                if address != 0x0601f2d8:
                    return 0
                ctypes.memmove(hp + 0x792ac, (LOW + 0x100).to_bytes(4, "big"), 4)
                return int(not fail)

            ok = prepare(source, len(dm), h, len(h), l, len(l), 3, rebind, None,
                         ctypes.byref(target))
            if fail:
                if ok or bytes(h) != high or bytes(l) != low or target.value != 0xffffffff:
                    raise ValueError("Failed initialization published state")
            elif (not ok or target.value != 0x00200010 or
                  bytes(l)[0x108:0x10c] != (3).to_bytes(4, "big")):
                raise ValueError("Reloaded header pointer was not used")
        print("PASS: loader rollback and reloaded header pointer")
        system = ctypes.CDLL(str(work / "native.so")).system_calls
        system.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
                           ctypes.c_size_t, ctypes.POINTER(SystemCall)]
        events = (SystemCall * 28)()
        if not system(source, len(dm), high, len(high), events):
            raise ValueError("System call plan rejected")
        machine = SystemMachine(dm, low, high)
        machine.r[15] = LOW + 0xff000
        stop = {0x0601f3e8}
        for pc in range(0x0601f2d8, 0x0601f3e8, 2):
            if machine.read(pc, 2) & 0xf0ff == 0x400b:
                stop.add(pc)
        pc = 0x0601f2d8
        vectors = {int.from_bytes(high[o:o+4], "big"): 0x06000000 + o
                   for o in (0x310, 0x340, 0x344)}
        for event in events:
            pc = machine.run(pc, stop)
            if pc == 0x0601f3e8:
                raise ValueError("Source system calls ended early")
            reg = (machine.read(pc, 2) >> 8) & 15
            machine.plain(pc+2)
            if (vectors.get(machine.r[reg]) != event.service or machine.r[4] != event.r4 or
                    (event.arguments & 2 and machine.r[5] != event.r5)):
                raise ValueError(f"System call differs at {pc:08x} target={machine.r[reg]:08x} "
                                 f"r4={machine.r[4]:08x} r5={machine.r[5]:08x} "
                                 f"expected={event.service:08x},{event.r4:08x},{event.r5:08x}")
            # System calls may clobber the caller-saved registers.
            machine.r[:8] = [0xdead0000 + i for i in range(8)]
            pc += 4
        if machine.run(pc, stop) != 0x0601f3e8:
            raise ValueError("Unexpected additional system call")
        print("PASS: all 28 ordered loader system calls")
        prepare_system = ctypes.CDLL(str(work / "native.so")).prepare_system
        system_callback = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_void_p,
            ctypes.POINTER(SystemCall), ctypes.c_void_p, ctypes.c_void_p)
        prepare_system.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
            ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32,
            callback_type, system_callback, ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32)]
        for fail_at in (0, 1, 16, 28):
            h = (ctypes.c_ubyte * len(high)).from_buffer_copy(high)
            l = (ctypes.c_ubyte * len(low)).from_buffer_copy(low)
            target = ctypes.c_uint32(0xffffffff)
            seen = []

            @callback_type
            def error(_ctx, address, hp, lp):
                if address != 0x0601f50e:
                    return 0
                ptr = int.from_bytes(ctypes.string_at(hp + 0x792ac, 4), "big") - LOW
                ctypes.memmove(lp + ptr + 4, b"Ld", 2)
                return 1

            @system_callback
            def apply(_ctx, event, hp, _lp):
                item = event.contents
                seen.append((item.service, item.r4, item.r5, item.arguments))
                if len(seen) == 1:
                    # The next handler must be loaded after this service.
                    ctypes.memmove(hp + 0x7923c, (0x12345678).to_bytes(4, "big"), 4)
                return len(seen) != fail_at

            ok = prepare_system(source, len(dm), h, len(h), l, len(l), 1, error, apply,
                                None, ctypes.byref(target))
            if fail_at:
                if ok or len(seen) != fail_at or bytes(h) != high or bytes(l) != low or target.value != 0xffffffff:
                    raise ValueError("System service failure published state")
            elif (not ok or len(seen) != 28 or seen[1][2] != 0x12345678 or
                  target.value != 0x00200010):
                raise ValueError("System service execution differs")
        print("PASS: ordered system execution, live handlers and rollback")
        apply_system = ctypes.CDLL(str(work / "native.so")).apply_system
        apply_system.argtypes = [ctypes.POINTER(SystemState), ctypes.POINTER(SystemCall),
                                 ctypes.c_void_p, ctypes.c_void_p]
        state = SystemState()
        state.scu_mask = 0x12345678
        for event in events:
            if not apply_system(ctypes.byref(state), ctypes.byref(event), None, None):
                raise ValueError("Valid system service rejected")
        expected_handlers = [0] * 128
        for event in events:
            if event.service == 0x06000310:
                expected_handlers[event.r4] = event.r5
        if list(state.handlers) != expected_handlers or state.scu_mask != events[27].r4:
            raise ValueError("System registration state differs")
        change = SystemCall(0x06000344, 0x00ff00ff, 0x80000000, 3)
        old_mask = state.scu_mask
        if (not apply_system(ctypes.byref(state), ctypes.byref(change), None, None) or
                state.scu_mask != ((old_mask & change.r4) | change.r5)):
            raise ValueError("SCU mask change differs")
        snapshot = bytes(state)
        for invalid in (SystemCall(0x06000310, 128, 1, 3),
                        SystemCall(0x06000344, 0, 0, 1),
                        SystemCall(0, 0, 0, 0)):
            if apply_system(ctypes.byref(state), ctypes.byref(invalid), None, None) or bytes(state) != snapshot:
                raise ValueError("Invalid service modified system state")
        print("PASS: master vector registration and SCU mask state")
        prepare_state = ctypes.CDLL(str(work / "native.so")).prepare_state
        prepare_state.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
            ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32,
            callback_type, ctypes.c_void_p, ctypes.POINTER(SystemState), ctypes.POINTER(ctypes.c_uint32)]
        for reject in (False, True):
            h = (ctypes.c_ubyte * len(high)).from_buffer_copy(high)
            l = (ctypes.c_ubyte * len(low)).from_buffer_copy(low)
            ptr = int.from_bytes(bytes(h)[0x792ac:0x792b0], "big") - LOW
            l[ptr + 4] = l[ptr + 5] = 0
            original_low = bytes(l)
            state = SystemState()
            state.handlers[0] = 0xabcdef
            state.scu_mask = 0x12345678
            original_state = bytes(state)
            target = ctypes.c_uint32(0xffffffff)
            @callback_type
            def repair(_ctx, address, hp, lp):
                if address != 0x0601f50e:
                    return 0
                ctypes.memmove(lp + ptr + 4, b"Ld", 2)
                if reject:
                    ctypes.memmove(hp + 0x792ac, (0xffffffff).to_bytes(4, "big"), 4)
                return 1
            ok = prepare_state(source, len(dm), h, len(h), l, len(l), 1, repair, None,
                               ctypes.byref(state), ctypes.byref(target))
            if reject:
                if ok or bytes(state) != original_state or bytes(h) != high or bytes(l) != original_low or target.value != 0xffffffff:
                    raise ValueError("Failed preparation published system state")
            elif (not ok or target.value != 0x00200010 or state.handlers[0] != 0xabcdef or
                  state.scu_mask != events[27].r4 or
                  any(state.handlers[e.r4] != e.r5 for e in events if e.service == 0x06000310)):
                raise ValueError("Prepared system state differs")
        print("PASS: transactional loader system state")
        reset_header = ctypes.CDLL(str(work / "native.so")).reset_header
        reset_header.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
                                  ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t]
        for offset in (0x100, 0x4000, 0xffff4):
            high_seed = bytearray(high)
            high_seed[0x792ac:0x792b0] = (LOW + offset).to_bytes(4, "big")
            machine = LoaderMachine(dm, low, high_seed)
            if machine.run(0x0601f53a, {0x0601f552}) != 0x0601f552:
                raise ValueError("Header reset source did not finish")
            h = (ctypes.c_ubyte * len(high_seed)).from_buffer_copy(high_seed)
            l = (ctypes.c_ubyte * len(low)).from_buffer_copy(low)
            if not reset_header(source, len(dm), h, len(h), l, len(l)) or bytes(l) != machine.low:
                raise ValueError("Header reset differs from source")
        h[0x792ac:0x792b0] = (0xffffffff).to_bytes(4, "big")
        snapshot = bytes(l)
        if reset_header(source, len(dm), h, len(h), l, len(l)) or bytes(l) != snapshot:
            raise ValueError("Invalid reset pointer changed RAM")
        print("PASS: loader error header stores and live pointer bounds")
        dispatch = ctypes.CDLL(str(work / "native.so")).low_dispatch
        dispatch.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32,
                             ctypes.c_uint32, ctypes.POINTER(LowDispatchCall)]
        for index in (*range(28), 0x80000000, 0xffffffff):
            machine = LowDispatchMachine(dm, low, high)
            machine.r[4:6] = [index, 0x12345678]
            machine.r[15] = LOW + 0xff000
            pc = machine.run(0x00200010, {0x00200048, 0x0020002c, 0x00200042})
            l = (ctypes.c_ubyte * len(low)).from_buffer_copy(low)
            call = LowDispatchCall(0xffffffff, 0xffffffff)
            status = dispatch(l, len(l), index, 0x12345678, ctypes.byref(call))
            if bytes(l)[0x7f4:0x7f8] != machine.low[0x7f4:0x7f8]:
                raise ValueError("Low dispatcher index store differs")
            if pc == 0x00200048:
                if status != 2 or call.target != machine.r[14] or call.argument != machine.r[4]:
                    raise ValueError("Low dispatcher call differs")
            elif status != 1 or call.target != 0xffffffff:
                raise ValueError("Low dispatcher rejection differs")
        # The table is mutable work RAM. Exercise an entry empty in the capture.
        changed = bytearray(low)
        changed[0x8fc + 5 * 4:0x900 + 5 * 4] = (0x00200134).to_bytes(4, "big")
        machine = LowDispatchMachine(dm, changed, high)
        machine.r[4:6] = [5, 0x87654321]
        machine.r[15] = LOW + 0xff000
        if machine.run(0x00200010, {0x00200048, 0x0020002c, 0x00200042}) != 0x00200048:
            raise ValueError("Changed source table was not called")
        l = (ctypes.c_ubyte * len(changed)).from_buffer_copy(changed)
        call = LowDispatchCall()
        if (dispatch(l, len(l), 5, 0x87654321, ctypes.byref(call)) != 2 or
                call.target != machine.r[14] or call.argument != machine.r[4]):
            raise ValueError("Low dispatcher ignored the live table")
        l = (ctypes.c_ubyte * len(low)).from_buffer_copy(low)
        l[0x10] ^= 1
        before = bytes(l)
        call = LowDispatchCall()
        if dispatch(l, len(l), 0, 0, ctypes.byref(call)) or bytes(l) != before:
            raise ValueError("Changed dispatcher code was admitted")
        print("PASS: low RAM dispatcher calls, rejected indices and code identity")
        mode3 = ctypes.CDLL(str(work / "native.so")).low_mode3
        mode3.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(LowServiceCall)]
        machine = LowDispatchMachine(dm, low, high)
        machine.r[15] = LOW + 0xff000
        if machine.run(0x0020017e, {0x0020019a}) != 0x0020019a:
            raise ValueError("Mode-three source did not reach service")
        machine.plain(0x0020019c)  # JSR delay slot
        l = (ctypes.c_ubyte * len(low)).from_buffer_copy(low)
        service = LowServiceCall()
        if (not mode3(l, len(l), ctypes.byref(service)) or
                (service.target, service.r4, service.r5) !=
                (machine.r[2], machine.r[4], machine.r[5]) or
                bytes(l)[0x7f8:0x80c] != machine.low[0x7f8:0x80c]):
            raise ValueError("Mode-three initialization differs")
        l[0x17e] ^= 1
        before = bytes(l)
        if mode3(l, len(l), ctypes.byref(service)) or bytes(l) != before:
            raise ValueError("Modified mode-three code was admitted")
        print("PASS: low mode-three initialization and service arguments")
        sound = ctypes.CDLL(str(work / "native.so")).low_sound
        sound.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                          ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_int)]
        for full in (False, True):
            low_seed = bytearray(low)
            # Distinct signed bytes verify the source's byte truncation.
            low_seed[0x7f8:0x80c] = bytes.fromhex("000000010000001d0000002f00000080000000ff")
            high_seed = bytearray(high)
            high_seed[0x792ec:0x794ec] = (b"\x00" if full else b"\xff") * 512
            if not full:
                high_seed[0x792ec:0x792ee] = b"\x00\x01"
            machine = SoundPacketMachine(dm, low_seed, high_seed)
            machine.r[4] = LOW + 0x7f8
            machine.r[15] = LOW + 0xff000
            if machine.run(0x06020798, {0x060207bc}) != 0x060207bc:
                raise ValueError("Sound packet source did not reach enqueue")
            packet_offset = machine.r[15] - LOW
            packet = machine.low[packet_offset:packet_offset+8]
            h = (ctypes.c_ubyte * len(high_seed)).from_buffer_copy(high_seed)
            l = (ctypes.c_ubyte * len(low_seed)).from_buffer_copy(low_seed)
            slot = ctypes.c_int(-2)
            accepted = sound(source, len(dm), h, len(h), l, len(l), ctypes.byref(slot))
            if (not accepted or
                    slot.value != (-1 if full else 1) or
                    (not full and bytes(h)[0x792f4:0x792fc] != packet) or
                    (full and bytes(h) != high_seed)):
                raise ValueError(f"Mode-three sound queue differs accepted={accepted} slot={slot.value} "
                                 f"packet={packet.hex()} before={high_seed[0x792ec:0x792fc].hex()} "
                                 f"actual={bytes(h)[0x792ec:0x792fc].hex()}")
        print("PASS: low mode-three sound packet and queue insertion")
        mode1 = ctypes.CDLL(str(work / "native.so")).mode1
        mode1.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint,
                          ctypes.POINTER(LowServiceCall)]
        sound1 = ctypes.CDLL(str(work / "native.so")).sound1
        sound1.argtypes = sound.argtypes
        machine = SoundPacketMachine(dm, low, high)
        machine.r[15] = LOW + 0xff000
        l = (ctypes.c_ubyte * len(low)).from_buffer_copy(low)
        high_seed = bytearray(high)
        high_seed[0x792ec:0x794ec] = b"\xff" * 512
        h = (ctypes.c_ubyte * len(high_seed)).from_buffer_copy(high_seed)
        pc = 0x002000c2
        for phase, stop, resume in ((0, 0x002000e8, 0x002000ec),
                                    (1, 0x002000fc, 0x00200100)):
            if machine.run(pc, {stop}) != stop:
                raise ValueError("Mode-one source did not reach service")
            machine.plain(stop + 2)
            call = LowServiceCall()
            if (not mode1(l, len(l), phase, ctypes.byref(call)) or
                    (call.target, call.r4, call.r5) !=
                    (machine.r[2] if phase == 0 else machine.r[3], machine.r[4], machine.r[5]) or
                    bytes(l)[0x7f8:0x808] != machine.low[0x7f8:0x808]):
                raise ValueError(f"Mode-one descriptor differs phase={phase} "
                                 f"call={call.target:08x},{call.r4:08x},{call.r5:08x} "
                                 f"regs={machine.r[2]:08x},{machine.r[3]:08x},"
                                 f"{machine.r[4]:08x},{machine.r[5]:08x} "
                                 f"native={bytes(l)[0x7f8:0x808].hex()} "
                                 f"source={machine.low[0x7f8:0x808].hex()}")
            handler = SoundPacketMachine(dm, machine.low, high)
            handler.r[4] = LOW + 0x7f8
            handler.r[15] = LOW + 0xfe000
            if handler.run(0x060208b2, {0x060208da}) != 0x060208da:
                raise ValueError("Mode-one sound handler did not reach queue")
            handler.plain(0x060208dc)
            address = handler.r[4] - LOW
            packet = handler.low[address:address+8]
            slot = ctypes.c_int(-2)
            if (not sound1(source, len(dm), h, len(h), l, len(l), ctypes.byref(slot)) or
                    slot.value != phase or bytes(h)[0x792ec+8*phase:0x792f4+8*phase] != packet):
                raise ValueError("Mode-one sound queue differs")
            machine.r[:8] = [0xdead0000 + i for i in range(8)]
            pc = resume
        print("PASS: both mode-one descriptors, calls and sound packets")
        execute = ctypes.CDLL(str(work / "native.so")).execute1
        error_type = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_void_p,
            ctypes.POINTER(LowServiceCall), ctypes.c_void_p, ctypes.c_void_p)
        execute.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                            ctypes.c_void_p, ctypes.c_size_t, error_type, ctypes.c_void_p]
        for full, reject in ((False, False), (True, False), (True, True)):
            high_seed = bytearray(high)
            high_seed[0x792ec:0x794ec] = (b"\x00" if full else b"\xff") * 512
            h = (ctypes.c_ubyte * len(high_seed)).from_buffer_copy(high_seed)
            l = (ctypes.c_ubyte * len(low)).from_buffer_copy(low)
            seen = []
            @error_type
            def report(_ctx, event, hp, lp):
                e = event.contents
                seen.append((e.target, e.r4, e.r5, ctypes.string_at(lp + 0x7fc, 8)))
                ctypes.memmove(hp + 0x792ec, b"\xff\xff", 2)
                return int(not reject)
            ok = execute(source, len(dm), h, len(h), l, len(l), report, None)
            if reject:
                if ok or bytes(h) != high_seed or bytes(l) != low or len(seen) != 1:
                    raise ValueError("Rejected mode-one execution published state")
            elif not ok or len(seen) != int(full):
                raise ValueError("Mode-one execution failed")
            if full and (seen[0][:3] != (0x06024084, 0x06046a64, 0x132) or
                         seen[0][3] != bytes.fromhex("00000e05a01a0000")):
                raise ValueError("Mode-one error order or arguments differ")
            if ok and full and bytes(h)[0x792ec:0x792f4] != bytes.fromhex("000f100200000000"):
                raise ValueError("Mode-one did not resume after error")
        print("PASS: transactional mode-one execution and queue-full recovery")
        execute3 = ctypes.CDLL(str(work / "native.so")).execute3
        execute3.argtypes = execute.argtypes
        for full, enabled, reject in ((False, False, False), (True, True, False),
                                      (True, True, True), (False, True, True)):
            high_seed = bytearray(high)
            high_seed[0x792ec:0x794ec] = (b"\x00" if full else b"\xff") * 512
            high_seed[0x4be24:0x4be28] = int(enabled).to_bytes(4, "big")
            h = (ctypes.c_ubyte * len(high_seed)).from_buffer_copy(high_seed)
            l = (ctypes.c_ubyte * len(low)).from_buffer_copy(low)
            seen = []
            @error_type
            def report3(_ctx, event, hp, _lp):
                e = event.contents
                seen.append((e.target, e.r4, e.r5))
                if e.target == 0x06024084:
                    ctypes.memmove(hp + 0x792ec, b"\xff\xff", 2)
                return int(not reject)
            ok = execute3(source, len(dm), h, len(h), l, len(l), report3, None)
            if reject:
                if ok or bytes(h) != high_seed or bytes(l) != low:
                    raise ValueError("Rejected mode-three execution published state")
            elif not ok:
                raise ValueError("Mode-three execution failed")
            expected_calls = ([(0x06024084, 0x06046a64, 0xdf)] if full else [])
            if enabled and not (full and reject):
                expected_calls.append((0x06023cd8, 0, 0))
            if seen != expected_calls:
                raise ValueError("Mode-three service order differs")
            if ok:
                expected = bytes.fromhex("000004011d2f8000") if full else bytes.fromhex("003c0d011d2f8000000004011d2f8000")
                if bytes(h)[0x792ec:0x792ec+len(expected)] != expected:
                    raise ValueError("Mode-three second packet differs")
                if any(bytes(h)[i:i+4] != bytes(4) for i in (0x7983c, 0x79810, 0x79814)):
                    raise ValueError("Mode-three event queue was not reset")
        second = SoundPacketMachine(dm, low, high)
        second.r[15] = LOW + 0xff000
        offset = second.r[15] - LOW
        second.low[offset:offset+8] = bytes.fromhex("003c0d011d2f8000")
        if second.run(0x060207d0, {0x060207e2}) != 0x060207e2:
            raise ValueError("Second mode-three packet did not reach enqueue")
        if second.low[offset:offset+8] != bytes.fromhex("000004011d2f8000"):
            raise ValueError("Second mode-three packet differs from SH-2")
        print("PASS: mode-three second packet, reset and transactional recovery")
        execute_low = ctypes.CDLL(str(work / "native.so")).execute_low
        execute_low.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
            ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32,
            ctypes.c_uint32, error_type, ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32)]
        @error_type
        def unexpected(_ctx, _event, _hp, _lp):
            return 0
        for index, remap, expected in ((1, None, 2), (3, None, 2), (2, 0x20017e, 2),
                                       (4, None, 1), (0, None, 0)):
            high_seed = bytearray(high)
            high_seed[0x792ec:0x794ec] = b"\xff" * 512
            high_seed[0x4be24:0x4be28] = bytes(4)
            low_seed = bytearray(low)
            if remap is not None:
                low_seed[0x8fc+4*index:0x900+4*index] = remap.to_bytes(4, "big")
            h = (ctypes.c_ubyte * len(high_seed)).from_buffer_copy(high_seed)
            l = (ctypes.c_ubyte * len(low_seed)).from_buffer_copy(low_seed)
            result = ctypes.c_uint32(0xabcdef01)
            status = execute_low(source, len(dm), h, len(h), l, len(l), index,
                                 0x12345678, unexpected, None, ctypes.byref(result))
            if status != expected:
                raise ValueError(f"Low execution status differs for {index}")
            if status == 0:
                if bytes(h) != high_seed or bytes(l) != low_seed or result.value != 0xabcdef01:
                    raise ValueError("Unsupported target published state")
            elif (int.from_bytes(bytes(l)[0x7f4:0x7f8], "big") != index or
                  result.value != (0 if status == 2 else 0xffffffff)):
                raise ValueError("Low execution return or index differs")
            elif status == 2 and bytes(h)[0x792ec:0x792fc] == b"\xff" * 16:
                raise ValueError("Low execution did not queue sound")
        print("PASS: live low dispatch, remapping, rejection and execution")
        outer = ctypes.CDLL(str(work / "native.so")).execute_outer
        outer.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
            ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32,
            ctypes.c_uint32, callback_type, error_type, ctypes.c_void_p,
            ctypes.POINTER(SystemState), ctypes.POINTER(ctypes.c_uint32)]
        @callback_type
        def loader_error(_ctx, address, hp, lp):
            return int(address == 0x0601f50e and reset_header(source, len(dm),
                hp, 0x100000, lp, 0x100000))
        for mode, expected in ((1, 2), (3, 2), (0, 0)):
            high_seed = bytearray(high)
            high_seed[0x792ec:0x794ec] = b"\xff" * 512
            high_seed[0x4be24:0x4be28] = bytes(4)
            h = (ctypes.c_ubyte * len(high_seed)).from_buffer_copy(high_seed)
            l = (ctypes.c_ubyte * len(low)).from_buffer_copy(low)
            system = SystemState()
            system.handlers[0] = 0x1234
            initial_system = bytes(system)
            result = ctypes.c_uint32(0xabcdef01)
            status = outer(source, len(dm), h, len(h), l, len(l), mode, 0,
                           loader_error, unexpected, None, ctypes.byref(system), ctypes.byref(result))
            if status != expected:
                raise ValueError(f"Outer execution status differs for mode {mode}")
            if not status:
                if bytes(h) != high_seed or bytes(l) != low or bytes(system) != initial_system or result.value != 0xabcdef01:
                    raise ValueError("Unsupported outer execution published state")
            elif (result.value != 0 or system.handlers[0] != 0x1234 or
                  int.from_bytes(bytes(l)[0x7f4:0x7f8], "big") != mode or
                  bytes(h)[0x792ec:0x792fc] == b"\xff" * 16):
                raise ValueError("Outer execution did not publish loader and sound state")
        print("PASS: outer loader through live low dispatch and system state")
        if args.slev00:
            slev = args.slev00.read_bytes()
            if hashlib.sha256(slev).hexdigest() != "d0dca9cf9defcea4dda69653e4747ae196b13041f7a7d227a489f576d50142aa":
                raise ValueError("SLEV00 identity differs")
            # The captured image has runtime writes in the descriptor area.
            if (slev[:0x7dc] != low[0x10:0x7ec] or
                    slev[0x7f4:] != low[0x804:0x10+len(slev)]):
                raise ValueError("SLEV00 placement differs from captured code")
            load_slev = ctypes.CDLL(str(work / "native.so")).load_slev
            load_slev.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t]
            l = (ctypes.c_ubyte * len(low)).from_buffer_copy(low)
            ctypes.memset(ctypes.addressof(l) + 0x10, 0xa5, len(slev))
            before = bytes(l)
            if not load_slev(slev, len(slev), l, len(l)):
                raise ValueError("Authentic SLEV00 rejected")
            if bytes(l) != before[:0x10] + slev + before[0x10+len(slev):]:
                raise ValueError("SLEV00 installation overwrote unrelated RAM")
            changed = bytearray(slev)
            changed[0] ^= 1
            snapshot = bytes(l)
            if load_slev(bytes(changed), len(changed), l, len(l)) or bytes(l) != snapshot:
                raise ValueError("Modified SLEV00 was admitted")
            if load_slev(slev, len(slev)-1, l, len(l)) or bytes(l) != snapshot:
                raise ValueError("Truncated SLEV00 was admitted")
            print("PASS: authentic SLEV00 installation and captured code placement")
        if args.swtchr:
            swtchr = args.swtchr.read_bytes()
            if hashlib.sha256(swtchr).hexdigest() != "749b4fd6aeebb15e6891d7f52ebe03b65a234f231a7b8d428699680460a17300":
                raise ValueError("SWTCHR identity differs")
            load_swtchr = ctypes.CDLL(str(work / "native.so")).load_swtchr
            load_swtchr.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t]
            l = (ctypes.c_ubyte * len(low)).from_buffer_copy(low)
            before = bytes(l)
            if not load_swtchr(swtchr, len(swtchr), l, len(l)):
                raise ValueError("Authentic SWTCHR rejected")
            if bytes(l) != before[:0x10] + swtchr + before[0x10+len(swtchr):]:
                raise ValueError("SWTCHR installation overwrote unrelated RAM")
            changed = bytearray(swtchr)
            changed[0] ^= 1
            snapshot = bytes(l)
            if load_swtchr(bytes(changed), len(changed), l, len(l)) or bytes(l) != snapshot:
                raise ValueError("Modified SWTCHR was admitted")
            if load_swtchr(swtchr, len(swtchr)-1, l, len(l)) or bytes(l) != snapshot:
                raise ValueError("Truncated SWTCHR was admitted")
            print("PASS: authentic SWTCHR cold-start installation")
            entry = ctypes.CDLL(str(work / "native.so")).swtchr_entry
            invoke_type = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_void_p,
                ctypes.POINTER(SwtchrCall), ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32))
            entry.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32, ctypes.c_uint8,
                invoke_type, ctypes.c_void_p, ctypes.POINTER(SwtchrCall)]
            high_seed = bytearray(high)
            high_seed[0x26c:0x270] = (0x06001234).to_bytes(4, "big")
            h = (ctypes.c_ubyte * len(high_seed)).from_buffer_copy(high_seed)
            for mode in (0, 1, 3):
                for device in (0, 65, 90, 91, 255):
                    for service_result in (0, 1, 0xffffffff):
                        seed = bytearray(before)
                        seed[0x10:0x10+len(swtchr)] = swtchr
                        machine = SwtchrEntryMachine(seed, high_seed, device)
                        expected_next = machine.entry(mode, service_result)
                        calls = []
                        @invoke_type
                        def invoke_swtchr(_ctx, event, _low, result):
                            call = event.contents
                            calls.append(tuple(getattr(call, key) for key in ("target", "r4", "r5", "r6")))
                            result[0] = service_result if len(calls) == 1 else 0
                            return 1
                        ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                        next_call = SwtchrCall()
                        if not entry(swtchr, len(swtchr), h, len(h), ram, len(ram), mode,
                                     device, invoke_swtchr, None, ctypes.byref(next_call)):
                            raise ValueError("SWTCHR entry rejected")
                        if (bytes(ram) != machine.low or calls != machine.calls or
                            tuple(getattr(next_call, key) for key in ("target", "r4", "r5", "r6")) != expected_next):
                            offsets = [i for i, (a, b) in enumerate(zip(bytes(ram), machine.low)) if a != b][:12]
                            raise ValueError(f"SWTCHR entry differs for {mode}, {device}, {service_result}: "
                                f"offsets={offsets}, calls={calls}/{machine.calls}, "
                                f"next={tuple(getattr(next_call, key) for key in ('target', 'r4', 'r5', 'r6'))}/{expected_next}")
            print("PASS: SWTCHR entry and device selection against retail SH-2")
            resume = ctypes.CDLL(str(work / "native.so")).swtchr_resume
            resume.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, invoke_type, ctypes.c_void_p, ctypes.POINTER(SwtchrCall)]
            for mode in (0, 1, 3):
                for descriptor, descriptor_value in ((0x00280000, 0), (0x00280000, 1), (0x00200000, 0)):
                    seed = bytearray(before)
                    seed[0x10:0x10+len(swtchr)] = swtchr
                    seed[0x80000:0x80004] = descriptor_value.to_bytes(4, "big")
                    machine = SwtchrEntryMachine(seed, high_seed, 0)
                    machine.entry(mode, 1)
                    seed = bytearray(machine.low)
                    expected = machine.resume(mode, descriptor, 1)
                    calls = []
                    ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                    next_call = SwtchrCall()
                    if not resume(mode, descriptor, h, len(h), ram, len(ram),
                                  invoke_swtchr, None, ctypes.byref(next_call)):
                        raise ValueError("SWTCHR resume rejected")
                    if (bytes(ram) != machine.low or calls != machine.calls[1:] or
                        next_call.target != expected[0] or
                        (len(machine.calls) == 1 and next_call.r4 != expected[1])):
                        raise ValueError("SWTCHR resume differs from SH-2")
            print("PASS: SWTCHR descriptor return and boot handoff against retail SH-2")
            irq = ctypes.CDLL(str(work / "native.so")).swtchr_irq
            irq.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint16, invoke_type, ctypes.c_void_p,
                ctypes.POINTER(ctypes.c_uint32)]
            for status_word in (0, 0x20, 0x8000, 0xffff, 0x1234):
                seed = bytearray(before)
                seed[0x10:0x10+len(swtchr)] = swtchr
                machine = SwtchrIrqMachine(seed, high_seed, status_word)
                expected = machine.check(0xffffffff)
                calls = []
                @invoke_type
                def irq_call(_ctx, event, _low, result):
                    calls.append(event.contents.target)
                    result[0] = 0xffffffff
                    return 1
                ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                result = ctypes.c_uint32()
                if (not irq(swtchr, len(swtchr), h, len(h), ram, len(ram), status_word,
                            irq_call, None, ctypes.byref(result)) or
                    result.value != expected or calls != machine.calls or bytes(ram) != machine.low):
                    raise ValueError(f"SWTCHR IRQ differs for {status_word:04x}")
            print("PASS: SWTCHR interrupt check against retail SH-2")
            begin = ctypes.CDLL(str(work / "native.so")).swtchr_begin
            begin.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint16,
                invoke_type, ctypes.c_void_p, ctypes.POINTER(SwtchrCall)]
            for descriptor in (0x002005b0, 0x002005b8):
                for status_word in (0, 0x20, 0xffff):
                    seed = bytearray(before)
                    seed[0x10:0x10+len(swtchr)] = swtchr
                    machine = SwtchrDescriptorMachine(seed, high_seed, 0)
                    expected = machine.begin(descriptor, 0x06010000, status_word)
                    calls = []
                    ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                    next_call = SwtchrCall()
                    if (not begin(swtchr, len(swtchr), h, len(h), ram, len(ram), descriptor,
                                  0x06010000, status_word, irq_call, None, ctypes.byref(next_call)) or
                        bytes(ram) != machine.low or calls != machine.calls or
                        tuple(getattr(next_call, key) for key in ("target", "r4", "r5", "r6")) != expected):
                        raise ValueError("SWTCHR descriptor initialization differs from SH-2")
            print("PASS: SWTCHR descriptor initialization against retail SH-2")
            resolve = ctypes.CDLL(str(work / "native.so")).swtchr_resolve
            resolve.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32, ctypes.POINTER(SwtchrCall)]
            for table in (0x00280000, 0x06080000):
                for kind, callback in ((0, 0), (1, 0), (0, 0x00290000), (1, 0x00290000)):
                    seed = bytearray(before)
                    seed[0x10:0x10+len(swtchr)] = swtchr
                    seed[0x961c:0x9620] = table.to_bytes(4, "big")
                    high_case = bytearray(high_seed)
                    storage = seed if table < 0x06000000 else high_case
                    offset = (table & 0x0fffffff) + 0x98
                    offset -= 0x00200000 if table < 0x06000000 else 0x06000000
                    storage[offset:offset+12] = (kind.to_bytes(4, "big") +
                        (0x1234).to_bytes(4, "big") + callback.to_bytes(4, "big"))
                    machine = SwtchrDescriptorMachine(seed, high_case, 0)
                    expected = machine.resolve(0x002005b0)
                    ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                    hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                    next_call = SwtchrCall()
                    if (not resolve(swtchr, len(swtchr), hr, len(hr), ram, len(ram), 0x002005b0,
                                    ctypes.byref(next_call)) or
                        tuple(getattr(next_call, key) for key in ("target", "r4", "r5", "r6")) != expected):
                        raise ValueError("SWTCHR descriptor resolution differs from SH-2")
            print("PASS: SWTCHR live descriptor resolution against retail SH-2")
            descriptor_resume = ctypes.CDLL(str(work / "native.so")).swtchr_descriptor_resume
            descriptor_resume.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32,
                ctypes.POINTER(SwtchrCall)]
            for result in (0, 1, 0x7fffffff, 0x80000000, 0xffffffff):
                seed = bytearray(before)
                seed[0x10:0x10+len(swtchr)] = swtchr
                machine = SwtchrDescriptorMachine(seed, high_seed, 0)
                expected = machine.resume_descriptor(result)
                next_call = SwtchrCall()
                if (not descriptor_resume(swtchr, len(swtchr), result, ctypes.byref(next_call)) or
                    tuple(getattr(next_call, key) for key in ("target", "r4", "r5", "r6")) != expected):
                    raise ValueError("SWTCHR descriptor return differs from SH-2")
            print("PASS: SWTCHR descriptor service return against retail SH-2")
            status_fn = ctypes.CDLL(str(work / "native.so")).swtchr_status
            status_fn.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32, invoke_type, ctypes.c_void_p,
                ctypes.POINTER(ctypes.c_uint32)]
            for table in (0x00280000, 0x06080000):
                for state in (0, 0xfffffff0, 0xfffffff2, 0xfffffff3):
                    for requested in (0, 0xfffffff7, 0xfffffff8):
                        seed = bytearray(before)
                        seed[0x10:0x10+len(swtchr)] = swtchr
                        seed[0x961c:0x9620] = table.to_bytes(4, "big")
                        seed[0x963c:0x9640] = state.to_bytes(4, "big")
                        high_case = bytearray(high_seed)
                        storage = seed if table == 0x00280000 else high_case
                        storage[0x800b8:0x800c0] = (0x00290000).to_bytes(4, "big") + (0x1234).to_bytes(4, "big")
                        machine = SwtchrStatusMachine(seed, high_case)
                        expected = machine.check_status(requested)
                        ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                        hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                        calls = []
                        @invoke_type
                        def status_call(_ctx, event, _low, result):
                            call = event.contents
                            calls.append(tuple(getattr(call, key) for key in ("target", "r4", "r5", "r6")))
                            result[0] = 0
                            return 1
                        result = ctypes.c_uint32()
                        if (not status_fn(swtchr, len(swtchr), hr, len(hr), ram, len(ram), requested,
                                          status_call, None, ctypes.byref(result)) or
                            result.value != expected or bytes(ram) != machine.low or
                            bytes(hr) != machine.high or calls != machine.calls):
                            raise ValueError(f"SWTCHR status differs for {table:x}, {state:x}, {requested:x}")
            print("PASS: SWTCHR status and callback against retail SH-2")
            finish = ctypes.CDLL(str(work / "native.so")).swtchr_finish
            finish.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.POINTER(SwtchrCall)]
            for service in (0, 0x00280000, 0xfffffff7):
                for status in (0, 0xfffffff8, 0xfffffff7):
                    seed = bytearray(before)
                    seed[0x10:0x10+len(swtchr)] = swtchr
                    machine = SwtchrStatusMachine(seed, high_seed)
                    expected = machine.finish_descriptor(service, status)
                    next_call = SwtchrCall()
                    if (not finish(service, status, ctypes.byref(next_call)) or
                        tuple(getattr(next_call, key) for key in ("target", "r4", "r5", "r6")) != expected):
                        raise ValueError("SWTCHR descriptor finish differs from SH-2")
            print("PASS: SWTCHR descriptor finish against retail SH-2")
            record_fn = ctypes.CDLL(str(work / "native.so")).swtchr_record
            record_fn.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32, ctypes.POINTER(SwtchrCall)]
            for base in (0x00280000, 0x06080000):
                for kind, callback, count, occupied, argument in (
                    (0, 0x00290000, 2, 0, 0), (1, 0x00290000, 2, 1, 1),
                    (1, 0x00290000, 2, 2, 0), (0, 0, 2, 0, 0),
                    (0, 0x00290000, 2, 0, 2), (0, 0x00290000, 2, 0, 0xffffffff)):
                    seed = bytearray(before)
                    seed[0x10:0x10+len(swtchr)] = swtchr
                    seed[0x961c:0x9620] = base.to_bytes(4, "big")
                    high_case = bytearray(high_seed)
                    storage = seed if base == 0x00280000 else high_case
                    offset = 0x80000
                    def put(offset, value):
                        storage[offset:offset+4] = value.to_bytes(4, "big")
                    put(offset, count)
                    put(offset + 0x98, kind)
                    put(offset + 0xa0, callback)
                    put(offset + 0xa4, 2)
                    for i in range(count):
                        put(offset + 0xc60 + i*0xa8, int(i < occupied))
                    machine = SwtchrStatusMachine(seed, high_case)
                    expected = machine.prepare_record(argument)
                    ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                    hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                    next_call = SwtchrCall()
                    if (not record_fn(swtchr, len(swtchr), hr, len(hr), ram, len(ram), argument,
                                      ctypes.byref(next_call)) or bytes(ram) != machine.low or
                        bytes(hr) != machine.high or
                        tuple(getattr(next_call, key) for key in ("target", "r4", "r5", "r6")) != expected):
                        actual = tuple(getattr(next_call, key) for key in ("target", "r4", "r5", "r6"))
                        raise ValueError(f"SWTCHR record allocation differs for {base:x}, "
                            f"{kind}, {callback:x}, {count}, {occupied}, {argument:x}: {actual}/{expected}")
            print("PASS: SWTCHR record allocation against retail SH-2")
            lib = ctypes.CDLL(str(work / "native.so"))
            record_init, record_finish = lib.swtchr_record_init, lib.swtchr_record_finish
            record_init.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint32,
                ctypes.POINTER(SwtchrCall)]
            record_finish.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_uint32, ctypes.c_uint32, ctypes.POINTER(ctypes.c_uint32)]
            for record in (0x00280000, 0x06080000):
                for service in (0, 1, 0xffffffff):
                    seed = bytearray(before)
                    seed[0x10:0x10+len(swtchr)] = swtchr
                    high_case = bytearray(high_seed)
                    machine = SwtchrStatusMachine(seed, high_case)
                    if machine.initialize_record(record) != record:
                        raise ValueError("SWTCHR record initializer returned wrong address")
                    expected = machine.finish_record(record, service)
                    ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                    hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                    next_call, result = SwtchrCall(), ctypes.c_uint32()
                    if (not record_init(swtchr, len(swtchr), hr, len(hr), ram, len(ram), record,
                                        0x1234, 7, ctypes.byref(next_call)) or
                        tuple(getattr(next_call, key) for key in ("target", "r4", "r5", "r6")) !=
                            (0x0020621a, record + 12, 0x1234, 7) or
                        not record_finish(hr, len(hr), ram, len(ram), record, service, ctypes.byref(result)) or
                        result.value != expected or bytes(ram) != machine.low or bytes(hr) != machine.high):
                        diff = [i for i, (a, b) in enumerate(zip(bytes(ram), machine.low)) if a != b][:16]
                        hdiff = [i for i, (a, b) in enumerate(zip(bytes(hr), machine.high)) if a != b][:16]
                        raise ValueError(f"SWTCHR record initialization differs from SH-2: "
                            f"record={record:x} service={service:x} diff={diff}/{hdiff} "
                            f"result={result.value:x}/{expected:x}")
            print("PASS: SWTCHR record initialization and return against retail SH-2")
            execute = lib.swtchr_record_execute
            ram_invoke_type = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_void_p,
                ctypes.POINTER(SwtchrCall), ctypes.c_void_p, ctypes.c_void_p,
                ctypes.POINTER(ctypes.c_uint32))
            execute.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32, ram_invoke_type, ctypes.c_void_p,
                ctypes.POINTER(SwtchrCall), ctypes.POINTER(ctypes.c_uint32)]
            for occupied, service, accept in ((0, 1, True), (1, 0, True), (2, 1, True), (0, 1, False)):
                seed = bytearray(before)
                seed[0x10:0x10+len(swtchr)] = swtchr
                seed[0x961c:0x9620] = (0x00280000).to_bytes(4, "big")
                for off, value in ((0x80000, 2), (0x80098, 1), (0x800a0, 0x00290000),
                                   (0x800a4, 2), (0x80c60, int(occupied > 0)),
                                   (0x80d08, int(occupied > 1))):
                    seed[off:off+4] = value.to_bytes(4, "big")
                high_case = bytearray(high_seed)
                machine = SwtchrStatusMachine(seed, high_case)
                allocation = machine.prepare_record(1)
                expected_record = 0
                expected_calls = []
                if allocation[0] == 0x00204774:
                    record = allocation[1]
                    machine.initialize_record(record)
                    expected_calls.append((0x0020621a, record + 12, allocation[2], 1))
                    machine.write(0x06080000, 4, 0x12345678)
                    machine.write(0x002a0000, 4, 0x87654321)
                    expected_record = machine.finish_record(record, service)
                    expected_call = (0x00204660, 0 if expected_record else 0xfffffff6, 0, 0)
                else:
                    expected_call = allocation
                ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                calls = []
                @ram_invoke_type
                def execute_call(_ctx, event, hp, lp, result):
                    call = event.contents
                    calls.append(tuple(getattr(call, key) for key in ("target", "r4", "r5", "r6")))
                    ctypes.memmove(hp + 0x80000, bytes.fromhex("12345678"), 4)
                    ctypes.memmove(lp + 0xa0000, bytes.fromhex("87654321"), 4)
                    result[0] = service
                    return int(accept)
                next_call, result = SwtchrCall(), ctypes.c_uint32(0xabcdef01)
                ok = execute(swtchr, len(swtchr), hr, len(hr), ram, len(ram), 1, execute_call,
                             None, ctypes.byref(next_call), ctypes.byref(result))
                if calls != expected_calls:
                    raise ValueError("SWTCHR record service call differs")
                if not accept:
                    if ok or bytes(ram) != seed or bytes(hr) != high_case or result.value != 0xabcdef01:
                        raise ValueError("Rejected SWTCHR service published state")
                elif (not ok or result.value != expected_record or bytes(ram) != machine.low or
                      bytes(hr) != machine.high or
                      tuple(getattr(next_call, key) for key in ("target", "r4", "r5", "r6")) != expected_call):
                    raise ValueError("SWTCHR record execution differs from SH-2")
            print("PASS: SWTCHR record execution and rollback")
            service_fn = lib.swtchr_service
            service_fn.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint32,
                ram_invoke_type, ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32)]
            for destination, descriptor in ((0x00280000, 0x00290000), (0x06080000, 0x06090000)):
                for flags in (0, 8, 16, 24, 0x40, 0x80, 0xd8):
                    for first, second in ((0, 1), (0, 0)):
                        seed = bytearray(before)
                        seed[0x10:0x10+len(swtchr)] = swtchr
                        high_case = bytearray(high_seed)
                        storage = seed if descriptor < 0x06000000 else high_case
                        storage[0x90000:0x9000c] = ((0x1234).to_bytes(4, "big") +
                            (0x123456).to_bytes(4, "big") + bytes((1, 2, 3, flags)))
                        machine = SwtchrStatusMachine(seed, high_case)
                        expected = machine.service(destination, descriptor, 7, first, second)
                        ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                        hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                        calls = []
                        @ram_invoke_type
                        def service_call(_ctx, event, _hp, _lp, result):
                            call = event.contents
                            calls.append(tuple(getattr(call, key) for key in ("target", "r4", "r5", "r6")))
                            result[0] = second
                            return 1
                        result = ctypes.c_uint32()
                        if (not service_fn(swtchr, len(swtchr), hr, len(hr), ram, len(ram),
                                           destination, descriptor, 7, service_call, None, ctypes.byref(result)) or
                            result.value != expected or bytes(ram) != machine.low or
                            bytes(hr) != machine.high or calls != machine.calls):
                            diff = [(i, ram[i], machine.low[i]) for i in range(len(ram))
                                    if ram[i] != machine.low[i]][:20]
                            hdiff = [(i, hr[i], machine.high[i]) for i in range(len(hr))
                                     if hr[i] != machine.high[i]][:20]
                            raise ValueError(f"SWTCHR service differs for {destination:x}, {flags:x}, "
                                f"{first}, {second}: {result.value}/{expected} {calls}/{machine.calls} "
                                f"{diff}/{hdiff}")
            print("PASS: SWTCHR service descriptor stores and failure paths against retail SH-2")
            native = lib.swtchr_native
            native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32, ram_invoke_type, ctypes.c_void_p,
                ctypes.POINTER(SwtchrCall), ctypes.POINTER(ctypes.c_uint32)]
            for service, accept in ((1, True), (0, True), (1, False)):
                seed = bytearray(before)
                seed[0x10:0x10+len(swtchr)] = swtchr
                seed[0x961c:0x9620] = (0x00280000).to_bytes(4, "big")
                for off, value in ((0x80000, 2), (0x80098, 1), (0x800a0, 0x00290000),
                                   (0x800a4, 2), (0x90000, 0x1234), (0x90004, 0x123456),
                                   (0x90008, 0x01020300), (0x80c60, 0), (0x80d08, 0)):
                    seed[off:off+4] = value.to_bytes(4, "big")
                high_case = bytearray(high_seed)
                machine = SwtchrStatusMachine(seed, high_case)
                allocation = machine.prepare_record(0)
                record = allocation[1]
                machine.initialize_record(record)
                response = machine.service(record + 12, allocation[2], 0, 0, service)
                expected_record = machine.finish_record(record, response)
                ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                calls = []
                @ram_invoke_type
                def native_call(_ctx, event, _hp, _lp, result):
                    call = event.contents
                    calls.append(tuple(getattr(call, key) for key in ("target", "r4", "r5", "r6")))
                    result[0] = service
                    return int(accept)
                next_call, result = SwtchrCall(), ctypes.c_uint32(0xabcdef01)
                ok = native(swtchr, len(swtchr), hr, len(hr), ram, len(ram), 0, native_call,
                            None, ctypes.byref(next_call), ctypes.byref(result))
                if calls != machine.calls:
                    raise ValueError("Native SWTCHR service calls differ")
                if not accept:
                    if ok or bytes(ram) != seed or bytes(hr) != high_case or result.value != 0xabcdef01:
                        raise ValueError("Native SWTCHR rejection published state")
                elif (not ok or result.value != expected_record or bytes(ram) != machine.low or
                      bytes(hr) != machine.high or next_call.target != 0x00204660 or
                      next_call.r4 != (0 if expected_record else 0xfffffff6)):
                    raise ValueError("Native SWTCHR record sequence differs")
            print("PASS: native SWTCHR record and service composition")
            object_fn = lib.swtchr_object
            object_invoke_type = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_void_p,
                ctypes.POINTER(SwtchrCall), ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p,
                ctypes.POINTER(ctypes.c_uint32))
            object_fn.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32, object_invoke_type,
                ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32)]
            for pool_address in (0x00280000, 0x06080000):
                for first_full, second_full, fail_at in ((False, False, 0), (True, False, 0),
                    (False, True, 0), (False, False, 1), (False, False, 2),
                    (False, False, 3), (False, False, 4)):
                    seed = bytearray(before)
                    seed[0x10:0x10+len(swtchr)] = swtchr
                    seed[0x9640:0x9644] = pool_address.to_bytes(4, "big")
                    high_case = bytearray(high_seed)
                    storage = seed if pool_address < 0x06000000 else high_case
                    storage[0x80000:0x80030] = bytes([int(first_full)]) * 24 + bytes([int(second_full)]) * 24
                    seed[0xa0000:0xa0060] = bytes(range(96))
                    responses = {target: int(fail_at == i) for i, target in enumerate(
                        (0x00207320, 0x00207866, 0x00207c06, 0x00206bcc), 1)}
                    responses[0x0020720a] = 0
                    machine = SwtchrStatusMachine(seed, high_case)
                    try:
                        expected = machine.object_service(0x002a0000, responses)
                    except ValueError as exc:
                        raise ValueError(f"Object SH-2 fixture {pool_address:x}, {first_full}, "
                            f"{second_full}, {fail_at}, calls={machine.calls}: {exc}") from exc
                    ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                    hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                    calls = []
                    @object_invoke_type
                    def object_call(_ctx, event, packet, _hp, _lp, result):
                        call = event.contents
                        calls.append((call.target, (call.r4, call.r5, call.r6),
                                      ctypes.string_at(packet, 6) if packet else None))
                        result[0] = responses[call.target]
                        return 1
                    result = ctypes.c_uint32()
                    if (not object_fn(swtchr, len(swtchr), hr, len(hr), ram, len(ram), 0x002a0000,
                                      object_call, None, ctypes.byref(result)) or
                        result.value != expected or bytes(ram) != machine.low or
                        bytes(hr) != machine.high or calls != machine.calls):
                        raise ValueError(f"SWTCHR object service differs: {pool_address:x}, "
                            f"{first_full}, {second_full}, {fail_at}: {calls}/{machine.calls}; "
                            f"result={result.value}/{expected}; low="
                            f"{[(i, a, b) for i, (a, b) in enumerate(zip(ram, machine.low)) if a != b][:30]}; high="
                            f"{[(i, a, b) for i, (a, b) in enumerate(zip(hr, machine.high)) if a != b][:30]}")
            print("PASS: SWTCHR object pools and service routing against retail SH-2")
            tick = lib.swtchr_tick
            tick_invoke_type = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_void_p,
                ctypes.POINTER(SwtchrCall), ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32),
                ctypes.c_void_p, ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32))
            tick.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, tick_invoke_type, ctypes.c_void_p,
                ctypes.POINTER(ctypes.c_uint32)]
            for timer in (0, 1, 2):
                for mode in range(5):
                    seed = bytearray(before)
                    seed[0x10:0x10+len(swtchr)] = swtchr
                    for off, value in ((0x9640, 0x00280000), (0x9644, 0), (0x963c, 0),
                        (0x8003c, timer), (0x8004c, 0x00201234), (0x80050, 0x1234)):
                        seed[off:off+4] = value.to_bytes(4, "big")
                    seed[0x80040] = 0
                    high_case = bytearray(high_seed)
                    prep = {0x00204d18: 0, 0x002032ea: 32 if mode == 4 else 0}
                    if mode == 4:
                        seed[0x80040] = 6
                    def respond(target, arg, count):
                        if target == 0x00208572:
                            return 1, count
                        if target == 0x00207b28:
                            return int(mode == 1 or (mode == 3 and arg % 2 == 0)), count
                        if target == 0x00207ba0:
                            return (0xffffffff if mode == 2 else 1), (31 if mode == 3 else count + 1)
                        return 0, count
                    machine = SwtchrStatusMachine(seed, high_case)
                    expected = machine.tick_full(respond, prep)
                    ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                    hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                    calls = []
                    @tick_invoke_type
                    def full_call(_ctx, event, packet, count, _hp, _lp, result):
                        call = event.contents
                        old_count = count[0] if count else None
                        pkt = ctypes.string_at(packet, 4) if packet else None
                        calls.append((call.target, call.r4, old_count, pkt))
                        value, new_count = respond(call.target, call.r4, old_count)
                        result[0] = prep.get(call.target, value)
                        if count:
                            count[0] = new_count
                        return 1
                    result = ctypes.c_uint32()
                    ok = tick(swtchr, len(swtchr), hr, len(hr), ram, len(ram), full_call,
                              None, ctypes.byref(result))
                    normalized = []
                    for entry in machine.calls:
                        if isinstance(entry, tuple) and len(entry) == 4:
                            normalized.append(entry)
                        elif isinstance(entry, tuple):
                            target, arg, packet = entry
                            normalized.append((target, arg, None, packet))
                        else:
                            raise ValueError(f"Unexpected tick call {entry}")
                    if (not ok or result.value != expected or bytes(ram) != machine.low or
                        bytes(hr) != machine.high or calls != normalized):
                        raise ValueError(f"SWTCHR full tick differs: {timer, mode} "
                            f"{result.value}/{expected} calls_diff={[(a,b) for a,b in zip(calls, normalized) if a != b][:5]} lengths={len(calls)}/{len(normalized)} "
                            f"low={[(i, ram[i], machine.low[i]) for i in range(len(ram)) if ram[i] != machine.low[i]][:20]} "
                            f"high={[(i, hr[i], machine.high[i]) for i in range(len(hr)) if hr[i] != machine.high[i]][:20]}")
            query = lib.swtchr_query
            query.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_uint32), tick_invoke_type,
                ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32)]
            for raw_status in (0, 0xfffffff9):
                for status in (0, 1, 0xfffffffc):
                    for word0, word1 in ((0, 0), (0x1234abcd, 0x1256789a), (0xffffffff, 0xffffffff)):
                        seed = bytearray(before)
                        seed[0x10:0x10+len(swtchr)] = swtchr
                        machine = SwtchrStatusMachine(seed, high_seed)
                        def respond_query(target, arg, count):
                            if target == 0x00203392:
                                return raw_status, (word0, word1)
                            return status, count
                        for ptr in (0x00290020, 0x00290024, 0x00290028):
                            machine.write(ptr, 4, 0)
                        seed = bytearray(machine.low)
                        expected = machine.query_helper([0x00290020, 0x00290024, 0x00290028], respond_query)
                        expected_values = [machine.read(ptr, 4) for ptr in (0x00290020, 0x00290024, 0x00290028)]
                        for ptr in (0x00290020, 0x00290024, 0x00290028):
                            machine.write(ptr, 4, 0)
                        ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                        hr = (ctypes.c_ubyte * len(high_seed)).from_buffer_copy(high_seed)
                        calls = []
                        @tick_invoke_type
                        def query_call(_ctx, event, packet, output, hp, lp, result):
                            call = event.contents
                            if call.target == 0x00203392:
                                calls.append((call.target, call.r4, None, ctypes.string_at(packet, 8)))
                                output[0], output[1] = word0, word1
                                result[0] = raw_status
                            else:
                                calls.append((call.target, call.r4, call.r5, None))
                                result[0] = status
                            return 1
                        values = (ctypes.c_uint32 * 3)()
                        result = ctypes.c_uint32()
                        ok = query(swtchr, len(swtchr), hr, len(hr), ram, len(ram), values,
                                   query_call, None, ctypes.byref(result))
                        if (not ok or result.value != expected or list(values) != expected_values or
                            calls != machine.calls or bytes(ram) != machine.low or bytes(hr) != machine.high):
                            raise ValueError(f"SWTCHR query differs: {raw_status,status,word0,word1} "
                                f"{result.value}/{expected} {list(values)}/{expected_values} {calls}/{machine.calls}")
            print("PASS: SWTCHR query decoding against retail SH-2")
            slot_seven = lib.swtchr_slot_seven
            slot_seven.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_uint32), tick_invoke_type,
                ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32)]
            for state in range(6):
                for value in (0, 1, 5, 10, 11, 12, 0xffff, 0x8000):
                    for mode in range(5):
                        seed = bytearray(before)
                        seed[0x10:0x10+len(swtchr)] = swtchr
                        for off, v in ((0x9640, 0x00280000), (0x80360, state),
                                       (0x80368, 0x00290010), (0x963c, 0)):
                            seed[off:off+4] = v.to_bytes(4, "big")
                        seed[0x80364:0x80368] = value.to_bytes(2, "big") + bytes.fromhex("8123")
                        high_case = bytearray(high_seed)
                        def respond_seven(target, arg, count):
                            if target == 0x0020763e and mode == 4:
                                machine.write(0x0020963c, 4, 0xfffffff7)
                            if target == 0x00208ec0:
                                return int(mode == 1), (10, 2, 0x123456)
                            if target == 0x002032ea:
                                return (0 if mode == 2 else 512), count
                            if target == 0x00208fcc:
                                return int(mode == 3), count
                            return 0x12 if target == 0x00204d12 else 0, count
                        machine = SwtchrStatusMachine(seed, high_case)
                        machine.write(0x00290000, 4, 0)
                        machine.write(0x00290010, 4, 0)
                        seed = bytearray(machine.low)
                        expected = machine.slot_seven_service(0x00290000, respond_seven)
                        expected_count = machine.read(0x00290000, 4)
                        machine.write(0x00290000, 4, 0)
                        ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                        hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                        calls = []
                        @tick_invoke_type
                        def seven_call(_ctx, event, packet, output, hp, lp, result):
                            call = event.contents
                            if call.target == 0x00208ec0:
                                calls.append((call.target, 0, None, None))
                                status, values = respond_seven(call.target, 0, None)
                                for j, v in enumerate(values):
                                    output[j] = v
                                result[0] = status
                            elif call.target == 0x00208fcc:
                                calls.append((call.target, call.r4, None, ctypes.string_at(packet, 8)))
                                result[0] = respond_seven(call.target, 0, None)[0]
                            elif call.target == 0x00208610:
                                calls.append((0x00204d12, 0, None, None))
                                ctypes.memmove(lp + 0x80040, bytes([0x12]), 1)
                                result[0] = 0
                            elif call.target == 0x00208572:
                                calls.append((0x00208572, call.r4, None, None))
                                result[0] = int(bool(respond_seven(0x002032ea, call.r4, None)[0] & call.r4))
                            else:
                                calls.append((call.target, 0, None, None))
                                if call.target == 0x0020763e and mode == 4:
                                    ctypes.memmove(lp + 0x963c, bytes.fromhex("fffffff7"), 4)
                                result[0] = 0
                            return 1
                        count, result = ctypes.c_uint32(), ctypes.c_uint32()
                        ok = slot_seven(swtchr, len(swtchr), hr, len(hr), ram, len(ram),
                            ctypes.byref(count), seven_call, None, ctypes.byref(result))
                        normalized = [(c[0], c[1], None, c[2]) if len(c) == 3 else
                                      (0x00208572, *c[1:]) if c[0] == 0x002032ea else c
                                      for c in machine.calls]
                        if (not ok or result.value != expected or count.value != expected_count or
                            bytes(ram) != machine.low or bytes(hr) != machine.high or calls != normalized):
                            raise ValueError(f"SWTCHR slot seven differs: {state,value,mode} "
                                f"{result.value:x}/{expected:x} {count.value}/{expected_count} "
                                f"{calls}/{normalized} "
                                f"low={[(i,ram[i],machine.low[i]) for i in range(len(ram)) if ram[i] != machine.low[i]][:12]}")
            print("PASS: SWTCHR slot-seven state transitions against retail SH-2")
            slot_six = lib.swtchr_slot_six
            slot_six.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_uint32), tick_invoke_type,
                ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32)]
            for length in (0, 1, 3, 5):
                for failure in range(length + 1):
                    seed = bytearray(before)
                    seed[0x10:0x10+len(swtchr)] = swtchr
                    for off, value in ((0x9640, 0x00280000), (0x801dc, length), (0x801e0, 1)):
                        seed[off:off+4] = value.to_bytes(4, "big")
                    for i in range(length):
                        values = (0x1200+i, 0xfffffffe if i % 2 else 0x3400+i,
                                  0xfffffffe if i % 3 else 0x5600+i)
                        for j, value in enumerate(values):
                            off = 0x801e4 + 12*i + 4*j
                            seed[off:off+4] = value.to_bytes(4, "big")
                    high_case = bytearray(high_seed)
                    def respond_six(target, arg, count):
                        if target == 0x00208fcc:
                            return int(sum(1 for c in machine.calls if c[0] == target) == failure), count
                        if target == 0x002032ea:
                            return 64, count
                        return 0x12, count
                    machine = SwtchrStatusMachine(seed, high_case)
                    machine.write(0x00290000, 4, 0)
                    seed = bytearray(machine.low)
                    expected = machine.slot_six_service(0x00290000, respond_six)
                    expected_count = machine.read(0x00290000, 4)
                    machine.write(0x00290000, 4, 0)
                    ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                    hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                    calls = []
                    @tick_invoke_type
                    def six_call(_ctx, event, packet, count, hp, lp, result):
                        call = event.contents
                        if call.target == 0x00208fcc:
                            calls.append((call.target, call.r4, ctypes.string_at(packet, 5)))
                            result[0] = int(sum(1 for c in calls if c[0] == call.target) - 1 == failure)
                        elif call.target == 0x00208610:
                            calls.append((0x00204d12, 0, None, None))
                            ctypes.memmove(lp + 0x80040, bytes([0x12]), 1)
                            result[0] = 0
                        else:
                            calls.append((call.target, call.r4, None, None))
                            result[0] = 1 if call.target == 0x00208572 else 64
                        return 1
                    count, result = ctypes.c_uint32(), ctypes.c_uint32()
                    ok = slot_six(swtchr, len(swtchr), hr, len(hr), ram, len(ram),
                        ctypes.byref(count), six_call, None, ctypes.byref(result))
                    normalized = [(c[0] if c[0] != 0x002032ea else 0x00208572, *c[1:])
                                  for c in machine.calls]
                    if (not ok or result.value != expected or count.value != expected_count or
                        bytes(ram) != machine.low or bytes(hr) != machine.high or calls != normalized):
                        raise ValueError(f"SWTCHR slot six differs: {length,failure} "
                            f"{result.value}/{expected} {count.value}/{expected_count} "
                            f"calls={calls}/{normalized} "
                            f"low={[(i,ram[i],machine.low[i]) for i in range(len(ram)) if ram[i] != machine.low[i]][:12]}")
            print("PASS: SWTCHR slot-six queue against retail SH-2")
            command = lib.swtchr_command
            command.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                *([ctypes.c_uint32] * 5), ctypes.c_void_p, ctypes.c_size_t, tick_invoke_type,
                ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32)]
            for target in (0x00208a28, 0x00208aaa, 0x00208e70, 0x00208e98):
                for command_args in ((0, 0, 0, 0), (0x1234, 0x5678, 0x9abc, 0xdef0),
                             (0xffffffff, 0x80000000, 0x12345678, 0xabcdef01)):
                    machine = SwtchrStatusMachine(before, high_seed)
                    machine.low[0x10:0x10+len(swtchr)] = swtchr
                    seed = bytearray(machine.low)
                    expected = machine.command_packet(target, list(command_args), 0x12345678)
                    ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                    hr = (ctypes.c_ubyte * len(high_seed)).from_buffer_copy(high_seed)
                    calls = []
                    @tick_invoke_type
                    def command_call(_ctx, event, packet, count, _hp, _lp, result):
                        call = event.contents
                        size = 5 if target == 0x00208a28 else 8
                        calls.append((call.target, call.r4, ctypes.string_at(packet, size)))
                        result[0] = 0x12345678
                        return 1
                    result = ctypes.c_uint32()
                    ok = command(swtchr, len(swtchr), ram, len(ram), target, *command_args,
                                 hr, len(hr), command_call, None, ctypes.byref(result))
                    if (not ok or result.value != expected or calls != machine.calls or
                        bytes(ram) != seed or bytes(hr) != high_seed):
                        raise ValueError(f"SWTCHR command differs: {target:x} {command_args} {calls}/{machine.calls}")
            print("PASS: SWTCHR command packets against retail SH-2")
            slot_five = lib.swtchr_slot_five
            slot_five.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_uint32), tick_invoke_type,
                ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32)]
            for state in range(7):
                for mode in range(3):
                    seed = bytearray(before)
                    seed[0x10:0x10+len(swtchr)] = swtchr
                    for off, value in ((0x9640, 0x00280000), (0x80348, state), (0x8034c, 0x1234),
                        (0x80350, 0x5678), (0x80354, 0x9abc)):
                        seed[off:off+4] = value.to_bytes(4, "big")
                    high_case = bytearray(high_seed)
                    def respond_five(target, args, unused=None):
                        return int((mode == 1 and target in (0x002089ba, 0x00208df6)) or
                                   (mode == 2 and target == 0x00208572)), None
                    machine = SwtchrStatusMachine(seed, high_case)
                    machine.write(0x00290000, 4, 0)
                    seed = bytearray(machine.low)
                    expected = machine.slot_five_service(0x00290000, respond_five)
                    expected_count = machine.read(0x00290000, 4)
                    machine.write(0x00290000, 4, 0)
                    ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                    hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                    calls = []
                    @tick_invoke_type
                    def five_call(_ctx, event, packet, output, _hp, _lp, result):
                        call = event.contents
                        if call.target == 0x00208610:
                            calls.append((0x00204d12, 0, None, None))
                            ctypes.memmove(_lp + 0x80040, bytes([0]), 1)
                            result[0] = 0
                        else:
                            args = (call.r4, call.r5, call.r6)
                            calls.append((call.target, args))
                            result[0] = respond_five(call.target, args)[0]
                        return 1
                    count, result = ctypes.c_uint32(), ctypes.c_uint32()
                    ok = slot_five(swtchr, len(swtchr), hr, len(hr), ram, len(ram),
                        ctypes.byref(count), five_call, None, ctypes.byref(result))
                    if (not ok or result.value != expected or count.value != expected_count or
                        bytes(ram) != machine.low or bytes(hr) != machine.high or calls != machine.calls):
                        raise ValueError(f"SWTCHR slot five differs: {state,mode} "
                            f"{result.value}/{expected} {count.value}/{expected_count} {calls}/{machine.calls} "
                            f"diff={[(i, ram[i], machine.low[i]) for i in range(len(ram)) if ram[i] != machine.low[i]][:20]} "
                            f"high={[(i, hr[i], machine.high[i]) for i in range(len(hr)) if hr[i] != machine.high[i]][:20]} "
                            f"calls_diff={[(a,b) for a,b in zip(calls,machine.calls) if a != b]} lengths={len(calls)}/{len(machine.calls)}")
            print("PASS: SWTCHR slot-five state transitions against retail SH-2")
            slot_four = lib.swtchr_slot_four
            slot_four.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_uint32), tick_invoke_type,
                ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32)]
            for state in (0, 1, 2, 3, 4):
                for a, b in ((0, 0xffffffff), (0, 0), (1, 1)):
                    for mode in range(3):
                        seed = bytearray(before)
                        seed[0x10:0x10+len(swtchr)] = swtchr
                        for off, value in ((0x9640, 0x00280000), (0x80338, state), (0x8033c, 0x1234),
                            (0x80340, a), (0x80344, b)):
                            seed[off:off+4] = value.to_bytes(4, "big")
                        high_case = bytearray(high_seed)
                        def respond_four(target, args, unused=None):
                            return int((mode == 1 and target in (0x00208aaa, 0x00208d3c)) or
                                       (mode == 2 and target == 0x00208572)), None
                        machine = SwtchrStatusMachine(seed, high_case)
                        machine.write(0x00290000, 4, 0)
                        seed = bytearray(machine.low)
                        expected = machine.slot_four_service(0x00290000, respond_four)
                        expected_count = machine.read(0x00290000, 4)
                        machine.write(0x00290000, 4, 0)
                        ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                        hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                        calls = []
                        @tick_invoke_type
                        def four_call(_ctx, event, packet, output, _hp, _lp, result):
                            call = event.contents
                            if call.target == 0x00208610:
                                calls.append((0x00204d12, 0, None, None))
                                ctypes.memmove(_lp + 0x80040, bytes([0]), 1)
                                result[0] = 0
                            else:
                                args = (call.r4, call.r5, call.r6)
                                calls.append((call.target, args))
                                result[0] = respond_four(call.target, args)[0]
                            return 1
                        count, result = ctypes.c_uint32(), ctypes.c_uint32()
                        ok = slot_four(swtchr, len(swtchr), hr, len(hr), ram, len(ram),
                            ctypes.byref(count), four_call, None, ctypes.byref(result))
                        if (not ok or result.value != expected or count.value != expected_count or
                            bytes(ram) != machine.low or bytes(hr) != machine.high or calls != machine.calls):
                            raise ValueError(f"SWTCHR slot four differs: {state,a,b,mode} "
                                f"{result.value}/{expected} {count.value}/{expected_count} {calls}/{machine.calls}")
            print("PASS: SWTCHR slot-four state transitions against retail SH-2")
            slot_three = lib.swtchr_slot_three
            slot_three.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_uint32), tick_invoke_type,
                ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32)]
            for state in (0, 1, 2, 3):
                for mode in range(3):
                    seed = bytearray(before)
                    seed[0x10:0x10+len(swtchr)] = swtchr
                    for off, value in ((0x9640, 0x00280000), (0x80328, state), (0x8032c, 0x1234),
                        (0x80330, 0x5678), (0x80334, 0x9abc)):
                        seed[off:off+4] = value.to_bytes(4, "big")
                    high_case = bytearray(high_seed)
                    def respond_three(target, args, unused=None):
                        return int((mode == 1 and target == 0x00208d0e) or
                                   (mode == 2 and target == 0x00204f70)), None
                    machine = SwtchrStatusMachine(seed, high_case)
                    machine.write(0x00290000, 4, 0)
                    seed = bytearray(machine.low)
                    expected = machine.slot_three_service(0x00290000, respond_three, full_args=True)
                    expected_count = machine.read(0x00290000, 4)
                    machine.write(0x00290000, 4, 0)
                    ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                    hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                    calls = []
                    @tick_invoke_type
                    def three_call(_ctx, event, packet, output, _hp, _lp, result):
                        call = event.contents
                        if call.target == 0x00208610:
                            calls.append((0x00204d12, 0, None, None))
                            ctypes.memmove(_lp + 0x80040, bytes([0]), 1)
                            result[0] = 0
                        else:
                            args = (call.r4, call.r5, call.r6)
                            calls.append((call.target, args))
                            result[0] = respond_three(call.target, args)[0]
                        return 1
                    count, result = ctypes.c_uint32(), ctypes.c_uint32()
                    ok = slot_three(swtchr, len(swtchr), hr, len(hr), ram, len(ram),
                        ctypes.byref(count), three_call, None, ctypes.byref(result))
                    if (not ok or result.value != expected or count.value != expected_count or
                        bytes(ram) != machine.low or bytes(hr) != machine.high or calls != machine.calls):
                        raise ValueError(f"SWTCHR slot three differs: {state, mode} "
                            f"{result.value}/{expected} {count.value}/{expected_count} {calls}/{machine.calls}")
            print("PASS: SWTCHR slot-three state transitions against retail SH-2")
            slot_two = lib.swtchr_slot_two
            slot_two.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_uint32), tick_invoke_type,
                ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32)]
            for state in (0, 1, 2, 3, 4):
                for mode in range(4):
                    seed = bytearray(before)
                    seed[0x10:0x10+len(swtchr)] = swtchr
                    for off, value in ((0x9640, 0x00280000), (0x8030c, state), (0x80310, 0x1234),
                        (0x80314, 5), (0x80318, 12), (0x80320, 0x00290100),
                        (0x80324, 0x00290104), (0x80034, 0xffffffff)):
                        seed[off:off+4] = value.to_bytes(4, "big")
                    high_case = bytearray(high_seed)
                    words = (3 if mode == 1 else 20, 7)
                    def respond_two(target, args, unused=None):
                        return (int(mode == 2 and target in (0x00208b72, 0x00208ba0)), words)
                    machine = SwtchrStatusMachine(seed, high_case)
                    machine.write(0x00290000, 4, 0)
                    seed = bytearray(machine.low)
                    expected = machine.slot_two_service(0x00290000, respond_two)
                    expected_count = machine.read(0x00290000, 4)
                    machine.write(0x00290000, 4, 0)
                    ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                    hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                    calls = []
                    @tick_invoke_type
                    def two_call(_ctx, event, packet, output, _hp, _lp, result):
                        call = event.contents
                        target = call.target
                        if target == 0x00208610:
                            calls.append((0x00204d12, 0, None, None))
                            ctypes.memmove(_lp + 0x80040, bytes([0]), 1)
                            result[0] = 0
                        else:
                            args = (call.r4, call.r5, call.r6)
                            calls.append((target, args))
                            value, data = respond_two(target, args)
                            if target == 0x00208b2e:
                                output[0], output[1] = data
                            elif target == 0x00208ba0:
                                output[0] = data[1]
                            result[0] = value
                        return 1
                    count, result = ctypes.c_uint32(), ctypes.c_uint32()
                    ok = slot_two(swtchr, len(swtchr), hr, len(hr), ram, len(ram),
                        ctypes.byref(count), two_call, None, ctypes.byref(result))
                    source_calls = [(entry[0], (entry[1], 0, 0)) if len(entry) == 4 else entry
                                    for entry in machine.calls]
                    calls = [(entry[0], (entry[1], 0, 0)) if len(entry) == 4 else entry for entry in calls]
                    if (not ok or result.value != expected or count.value != expected_count or
                        bytes(ram) != machine.low or bytes(hr) != machine.high or calls != source_calls):
                        diff = [(i, ram[i], machine.low[i]) for i in range(len(ram))
                                if ram[i] != machine.low[i]][:12]
                        raise ValueError(f"SWTCHR slot two differs: {state, mode} "
                            f"{result.value}/{expected} {count.value}/{expected_count} {calls}/{source_calls} {diff}")
            print("PASS: SWTCHR slot-two state transitions against retail SH-2")
            native_tick = lib.swtchr_tick_native
            native_tick.argtypes = tick.argtypes
            slot = lib.swtchr_slot
            slot.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32, ctypes.POINTER(ctypes.c_uint32)]
            for address in (0x00280000, 0x06080000):
                seed = bytearray(before)
                seed[0x10:0x10+len(swtchr)] = swtchr
                seed[0x9640:0x9644] = address.to_bytes(4, "big")
                high_case = bytearray(high_seed)
                storage = seed if address < 0x06000000 else high_case
                offsets = (88, 0x304, 0x30c, 0x328, 0x338, 0x348, 0x1e0, 0x360)
                for index, off in enumerate(offsets):
                    storage[0x80000+off:0x80004+off] = (index % 2).to_bytes(4, "big")
                storage[0x80368:0x8036c] = (0x00290010).to_bytes(4, "big")
                storage[0x80364:0x80368] = bytes(4)
                storage[0x8003c:0x80040] = bytes(4)
                storage[0x80040] = 0
                storage[0x8004c:0x80050] = (0x00201234).to_bytes(4, "big")
                storage[0x80050:0x80054] = (0x1234).to_bytes(4, "big")
                ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                def respond_native(target, arg, count):
                    if target == 0x00203392:
                        return 0, (0, 0x02123456)
                    if target == 0x0020333a:
                        return 0, count
                    if target == 0x002032ea:
                        return (arg if arg in (64, 0x400) and address < 0x06000000 else 0), count
                    if target == 0x00208fcc:
                        return int(address >= 0x06000000), count
                    if target == 0x00204d12:
                        return 0x7f if address < 0x06000000 else 0x12, count
                    if count is not None:
                        return 1, count + 1
                    return 0, count
                for index in range(10):
                    machine = SwtchrStatusMachine(seed, high_case)
                    expected = machine.small_tick_helper(0x00207b28, index, respond_native)
                    result = ctypes.c_uint32()
                    if not slot(swtchr, len(swtchr), hr, len(hr), ram, len(ram), index,
                                ctypes.byref(result)) or result.value != expected:
                        raise ValueError("SWTCHR slot check differs from retail SH-2")
                prep = {0x00204d18: 0, 0x002032ea: 0}
                machine = SwtchrStatusMachine(seed, high_case)
                expected = machine.tick_full(respond_native, prep, native_helpers=True)
                calls = []
                @tick_invoke_type
                def native_call(_ctx, event, packet, count, _hp, _lp, result):
                    call = event.contents
                    if call.target == 0x00203392:
                        calls.append((call.target, call.r4, None, ctypes.string_at(packet, 8)))
                        count[0], count[1] = 0, 0x02123456
                        result[0] = 0
                        return 1
                    if call.target == 0x0020333a:
                        calls.append((call.target, call.r4, call.r5, None))
                        result[0] = 0
                        return 1
                    old_count = count[0] if count else None
                    packet_size = 8 if call.target == 0x00208fcc else 4
                    calls.append((call.target, call.r4, old_count,
                                  ctypes.string_at(packet, packet_size) if packet else None))
                    value, new_count = respond_native(call.target, call.r4, old_count)
                    result[0] = prep.get(call.target, value) if call.r4 == 0 else value
                    if count:
                        count[0] = new_count
                    return 1
                result = ctypes.c_uint32()
                normalized = [(0x002032ea if entry[0] == 0x00208572 else entry[0],
                               entry[1][0], None, None) if len(entry) == 2 and isinstance(entry[1], tuple)
                              else (entry[0], entry[1], None, entry[2]) if len(entry) == 3 else entry
                              for entry in machine.calls]
                if (not native_tick(swtchr, len(swtchr), hr, len(hr), ram, len(ram), native_call,
                    None, ctypes.byref(result)) or result.value != expected or calls != normalized or
                    bytes(ram) != machine.low or bytes(hr) != machine.high):
                    raise ValueError(f"SWTCHR native tick helpers differ: {calls}/{normalized}; "
                        f"result={result.value}/{expected} "
                        f"low={[(i, ram[i], machine.low[i]) for i in range(len(ram)) if ram[i] != machine.low[i]][:20]} "
                        f"high={[(i, hr[i], machine.high[i]) for i in range(len(hr)) if hr[i] != machine.high[i]][:20]}")
            for address in (0x00280000, 0x06080000):
                seed = bytearray(before)
                seed[0x10:0x10+len(swtchr)] = swtchr
                high_case = bytearray(high_seed)
                seed[0x9640:0x9644] = address.to_bytes(4, "big")
                seed[0x9644:0x9648] = bytes(4)
                seed[0x963c:0x9640] = bytes(4)
                storage = seed if address < 0x06000000 else high_case
                storage[0x80000:0x8036c] = bytes(0x36c)
                for off, value in ((88, 1), (0x304, 3), (0x30c, 4), (0x328, 4),
                                   (0x338, 5), (0x348, 6), (0x1e0, 1), (0x360, 6)):
                    storage[0x80000+off:0x80004+off] = value.to_bytes(4, "big")
                def respond_all(target, arg, count):
                    return 0, count
                machine = SwtchrStatusMachine(seed, high_case)
                expected = machine.tick_full(respond_all, {0x00204d18: 0, 0x002032ea: 0},
                                             native_helpers=True)
                ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                calls = []
                @tick_invoke_type
                def all_call(_ctx, event, packet, count, hp, lp, result):
                    call = event.contents
                    calls.append((call.target, call.r4, count[0] if count else None,
                                  ctypes.string_at(packet, 8) if packet else None))
                    result[0] = 0
                    return 1
                result = ctypes.c_uint32()
                normalized = [(0x002032ea if c[0] == 0x00208572 else c[0], c[1], c[2], None)
                              if len(c) == 3 else
                              (0x002032ea if c[0] == 0x00208572 else c[0], *c[1:])
                              for c in machine.calls]
                if (not native_tick(swtchr, len(swtchr), hr, len(hr), ram, len(ram),
                                    all_call, None, ctypes.byref(result)) or
                    result.value != expected or calls != normalized or bytes(ram) != machine.low or
                    bytes(hr) != machine.high):
                    raise ValueError(f"SWTCHR all-slot tick differs: {result.value}/{expected} "
                                     f"{calls}/{normalized}")
            print("PASS: SWTCHR all-slot native tick against retail SH-2")
            print("PASS: SWTCHR native slot and status helpers against retail SH-2")
            print("PASS: SWTCHR full tick routing and loop against retail SH-2")
            tick_error = lib.swtchr_tick_error
            tick_error.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, object_invoke_type, ctypes.c_void_p,
                ctypes.POINTER(ctypes.c_uint32)]
            for timer in (0, 1, 2, 0x80000000):
                for kind in (6, 7, 10):
                    seed = bytearray(before)
                    seed[0x10:0x10+len(swtchr)] = swtchr
                    for off, value in ((0x9640, 0x00280000), (0x9644, 0), (0x963c, 0),
                                       (0x8003c, timer)):
                        seed[off:off+4] = value.to_bytes(4, "big")
                    seed[0x80040] = kind
                    high_case = bytearray(high_seed)
                    responses = {0x00204d18: 0, 0x002032ea: 0}
                    machine = SwtchrStatusMachine(seed, high_case)
                    expected = machine.tick_expire(execute_reset=True, prepare_responses=responses)
                    ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                    hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                    calls = []
                    @object_invoke_type
                    def tick_call(_ctx, event, packet, _hp, _lp, result):
                        call = event.contents
                        calls.append((call.target, call.r4, ctypes.string_at(packet, 4) if packet else None))
                        result[0] = responses.get(call.target, 0)
                        return 1
                    result = ctypes.c_uint32()
                    if (not tick_error(swtchr, len(swtchr), hr, len(hr), ram, len(ram), tick_call,
                        None, ctypes.byref(result)) or result.value != expected or bytes(ram) != machine.low or
                        bytes(hr) != machine.high or (timer == 1 and calls) or
                        (timer != 1 and calls != machine.calls)):
                        raise ValueError(f"SWTCHR tick error differs: {timer:x}, {kind}, "
                                         f"{result.value}/{expected} {calls}/{machine.calls}")
            seed = bytearray(before)
            seed[0x10:0x10+len(swtchr)] = swtchr
            for off, value in ((0x9640, 0x00280000), (0x9644, 0), (0x963c, 0), (0x8003c, 2)):
                seed[off:off+4] = value.to_bytes(4, "big")
            seed[0x80040] = 0
            high_case = bytearray(high_seed)
            ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
            hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
            @object_invoke_type
            def continuing_prepare(_ctx, event, packet, _hp, _lp, result):
                result[0] = 0
                return 1
            result = ctypes.c_uint32(0xabcdef01)
            if (tick_error(swtchr, len(swtchr), hr, len(hr), ram, len(ram), continuing_prepare,
                None, ctypes.byref(result)) or bytes(ram) != seed or bytes(hr) != high_case or
                result.value != 0xabcdef01):
                raise ValueError("SWTCHR continuing tick published unsupported state")
            print("PASS: SWTCHR native tick error and preparation against retail SH-2")
            prepare = lib.swtchr_prepare
            prepare.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32, object_invoke_type,
                ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32)]
            for flag in (0, 1):
                for kind in (0, 6, 7, 10):
                    for status in (0, 32):
                        for initial in (0, 1):
                            seed = bytearray(before)
                            seed[0x10:0x10+len(swtchr)] = swtchr
                            seed[0x9644:0x9648] = flag.to_bytes(4, "big")
                            seed[0x90000] = kind
                            high_case = bytearray(high_seed)
                            responses = {0x00204d18: initial, 0x002032ea: status}
                            machine = SwtchrStatusMachine(seed, high_case)
                            expected = machine.prepare_service(0x00290000, responses)
                            ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                            hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                            calls = []
                            @object_invoke_type
                            def prepare_call(_ctx, event, packet, _hp, _lp, result):
                                call = event.contents
                                calls.append((call.target, call.r4, ctypes.string_at(packet, 4) if packet else None))
                                result[0] = responses.get(call.target, 0)
                                return 1
                            result = ctypes.c_uint32()
                            if (not prepare(swtchr, len(swtchr), hr, len(hr), ram, len(ram), 0x00290000,
                                prepare_call, None, ctypes.byref(result)) or result.value != expected or
                                bytes(ram) != machine.low or bytes(hr) != machine.high or calls != machine.calls):
                                diff = [(i, ram[i], machine.low[i]) for i in range(len(ram))
                                        if ram[i] != machine.low[i]][:10]
                                raise ValueError(f"SWTCHR prepare differs: {flag, kind, status, initial} "
                                    f"{result.value}/{expected} {calls}/{machine.calls} {diff}")
            print("PASS: SWTCHR prepare service and error paths against retail SH-2")
            reset = lib.swtchr_reset
            reset.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                              ctypes.c_void_p, ctypes.c_size_t]
            for address in (0x00280000, 0x06080000):
                seed = bytearray(before)
                seed[0x10:0x10+len(swtchr)] = swtchr
                seed[0x9640:0x9644] = address.to_bytes(4, "big")
                high_case = bytearray(high_seed)
                machine = SwtchrStatusMachine(seed, high_case)
                machine.reset_work_area()
                ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                if (not reset(swtchr, len(swtchr), hr, len(hr), ram, len(ram)) or
                    bytes(ram) != machine.low or bytes(hr) != machine.high):
                    diff = [(i, ram[i], machine.low[i]) for i in range(len(ram))
                            if ram[i] != machine.low[i]][:20]
                    hdiff = [(i, hr[i], machine.high[i]) for i in range(len(hr))
                             if hr[i] != machine.high[i]][:20]
                    raise ValueError(f"SWTCHR reset differs from retail SH-2: {diff}/{hdiff}")
            print("PASS: SWTCHR work-area reset against retail SH-2")
            expire = lib.swtchr_expire
            expire.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, object_invoke_type, ctypes.c_void_p,
                ctypes.POINTER(ctypes.c_uint32)]
            for address in (0x00280000, 0x06080000):
                for timer in (0, 1, 2, 0x7fffffff, 0x80000000, 0xffffffff):
                    seed = bytearray(before)
                    seed[0x10:0x10+len(swtchr)] = swtchr
                    seed[0x9640:0x9644] = address.to_bytes(4, "big")
                    high_case = bytearray(high_seed)
                    storage = seed if address < 0x06000000 else high_case
                    storage[0x8003c:0x80040] = timer.to_bytes(4, "big")
                    ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                    hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                    calls = []
                    @object_invoke_type
                    def expire_call(_ctx, event, packet, _hp, _lp, result):
                        calls.append(event.contents.target)
                        result[0] = 0x1234
                        return 1
                    result = ctypes.c_uint32(0xabcdef01)
                    ok = expire(swtchr, len(swtchr), hr, len(hr), ram, len(ram),
                                expire_call, None, ctypes.byref(result))
                    if timer in (0, 2, 0x7fffffff, 0x80000000):
                        if ok or calls or bytes(ram) != seed or bytes(hr) != high_case:
                            raise ValueError("SWTCHR expiry accepted a continuing timer")
                        continue
                    machine = SwtchrStatusMachine(seed, high_case)
                    expected = machine.tick_expire()
                    if (not ok or result.value != expected or bytes(ram) != machine.low or
                        bytes(hr) != machine.high or calls != machine.calls):
                        raise ValueError("SWTCHR expiry differs from retail SH-2")
            native_expire = lib.swtchr_expire_native
            native_expire.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_uint32)]
            for address in (0x00280000, 0x06080000):
                seed = bytearray(before)
                seed[0x10:0x10+len(swtchr)] = swtchr
                seed[0x9640:0x9644] = address.to_bytes(4, "big")
                high_case = bytearray(high_seed)
                storage = seed if address < 0x06000000 else high_case
                storage[0x8003c:0x80040] = (1).to_bytes(4, "big")
                machine = SwtchrStatusMachine(seed, high_case)
                expected = machine.tick_expire(execute_reset=True)
                ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                result = ctypes.c_uint32()
                if (not native_expire(swtchr, len(swtchr), hr, len(hr), ram, len(ram), ctypes.byref(result)) or
                    result.value != expected or bytes(ram) != machine.low or bytes(hr) != machine.high):
                    raise ValueError("SWTCHR native expiry and reset differ from retail SH-2")
            print("PASS: SWTCHR native expiry and reset composition against retail SH-2")
            print("PASS: SWTCHR timer expiry against retail SH-2")
            flush = lib.swtchr_flush
            flush.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint, object_invoke_type,
                ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32)]
            for address in (0x00280000, 0x06080000):
                for responses in ((0,), (1, 1, 3), (0xffffffff,)):
                    seed = bytearray(before)
                    seed[0x10:0x10+len(swtchr)] = swtchr
                    seed[0x9640:0x9644] = address.to_bytes(4, "big")
                    high_case = bytearray(high_seed)
                    machine = SwtchrStatusMachine(seed, high_case)
                    expected = machine.flush_service(responses)
                    ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                    hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                    calls = []
                    @object_invoke_type
                    def flush_call(_ctx, event, packet, _hp, _lp, result):
                        calls.append(event.contents.target)
                        result[0] = responses[len(calls)-1]
                        return 1
                    result = ctypes.c_uint32(0xabcdef01)
                    ok = flush(swtchr, len(swtchr), hr, len(hr), ram, len(ram), len(responses),
                               flush_call, None, ctypes.byref(result))
                    if (not ok or result.value != expected or bytes(ram) != machine.low or
                        bytes(hr) != machine.high or calls != machine.calls):
                        raise ValueError("SWTCHR flush differs from retail SH-2")
                    if len(responses) > 1:
                        ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                        hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                        calls.clear()
                        result.value = 0xabcdef01
                        if (flush(swtchr, len(swtchr), hr, len(hr), ram, len(ram), 1, flush_call,
                                  None, ctypes.byref(result)) or bytes(ram) != seed or
                            bytes(hr) != high_case or result.value != 0xabcdef01):
                            raise ValueError("SWTCHR flush budget published state")
            native_flush = lib.swtchr_flush_native
            native_flush.argtypes = flush.argtypes
            for address in (0x00280000, 0x06080000):
                seed = bytearray(before)
                seed[0x10:0x10+len(swtchr)] = swtchr
                seed[0x9640:0x9644] = address.to_bytes(4, "big")
                high_case = bytearray(high_seed)
                storage = seed if address < 0x06000000 else high_case
                storage[0x8003c:0x80040] = (1).to_bytes(4, "big")
                machine = SwtchrStatusMachine(seed, high_case)
                expected = machine.flush_service((), execute_expiry=True)
                ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                calls = []
                @object_invoke_type
                def continuing_call(_ctx, event, packet, hp, lp, result):
                    calls.append(event.contents.target)
                    target_ram = hp if address >= 0x06000000 else lp
                    ctypes.memmove(target_ram + 0x8003c, (1).to_bytes(4, "big"), 4)
                    result[0] = 1
                    return 1
                result = ctypes.c_uint32()
                if (not native_flush(swtchr, len(swtchr), hr, len(hr), ram, len(ram), 2,
                    continuing_call, None, ctypes.byref(result)) or result.value != expected or
                    bytes(ram) != machine.low or bytes(hr) != machine.high or calls != [0x00207a5c]):
                    raise ValueError("SWTCHR native flush differs from retail SH-2")
            print("PASS: SWTCHR native flush, expiry and reset against retail SH-2")
            print("PASS: SWTCHR flush loop and bounded rollback against retail SH-2")
            objects = lib.swtchr_objects
            objects.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32, object_invoke_type,
                ctypes.c_void_p, ctypes.POINTER(SwtchrCall), ctypes.POINTER(ctypes.c_uint32)]
            for accept in (True, False):
                seed = bytearray(before)
                seed[0x10:0x10+len(swtchr)] = swtchr
                for off, value in ((0x961c, 0x00280000), (0x9640, 0x002a0000),
                    (0x80000, 2), (0x80098, 1), (0x800a0, 0x00290000),
                    (0x800a4, 2), (0x90000, 0x1234), (0x90004, 0x123456),
                    (0x90008, 0x01020300), (0x80c60, 0), (0x80d08, 0)):
                    seed[off:off+4] = value.to_bytes(4, "big")
                seed[0xa0000:0xa0030] = bytes(48)
                high_case = bytearray(high_seed)
                ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                calls = []
                @object_invoke_type
                def composed_call(_ctx, event, packet, _hp, _lp, result):
                    call = event.contents
                    calls.append((call.target, ctypes.string_at(packet, 6) if packet else None))
                    result[0] = 0
                    return int(accept)
                next_call, result = SwtchrCall(), ctypes.c_uint32(0xabcdef01)
                ok = objects(swtchr, len(swtchr), hr, len(hr), ram, len(ram), 0,
                    composed_call, None, ctypes.byref(next_call), ctypes.byref(result))
                if not accept:
                    if ok or bytes(ram) != seed or bytes(hr) != high_case or result.value != 0xabcdef01:
                        raise ValueError("SWTCHR object composition published rejected state")
                else:
                    if (not ok or not result.value or next_call.target != 0x00204660 or
                        [target for target, _ in calls] != [0x00207320, 0x00207866, 0x00207c06, 0x00206bcc]):
                        raise ValueError(f"SWTCHR object composition failed: {calls}")
            print("PASS: native SWTCHR record, descriptor and object composition")
            start = lib.swtchr_start
            start.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32, ctypes.c_uint8, ctypes.c_uint16, ctypes.c_uint16,
                object_invoke_type, ctypes.c_void_p, ctypes.POINTER(SwtchrCall)]
            for mode in (0, 1):
                seed = bytearray(before)
                seed[0x10:0x10+len(swtchr)] = swtchr
                setup = ((0x961c, 0x00280000), (0x963c, 0), (0x80098, 0),
                         (0x800a0, 0x00290000), (0x800b8, 0))
                reference = SwtchrDescriptorMachine(seed, high_seed, 0)
                entry_call = reference.entry(mode, 1)
                for off, value in setup:
                    reference.low[off:off+4] = value.to_bytes(4, "big")
                descriptor = reference.begin(entry_call[1], entry_call[2], 0)
                resolved = reference.resolve(descriptor[1])
                if resolved[0] != 0x00204660:
                    raise ValueError("Invalid descriptor did not take the source error path")
                status_machine = SwtchrStatusMachine(reference.low, reference.high)
                status = status_machine.check_status(resolved[1])
                finished = status_machine.finish_descriptor(resolved[1], status)
                allocation = status_machine.prepare_record(finished[1])
                if allocation[0] != 0x00204660:
                    raise ValueError("Invalid descriptor unexpectedly allocated a record")
                status_machine.check_status(allocation[1])
                status_machine.null_initialize()
                ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                hr = (ctypes.c_ubyte * len(high_seed)).from_buffer_copy(high_seed)
                calls = []
                @object_invoke_type
                def start_call(_ctx, event, packet, hp, lp, result):
                    calls.append(event.contents.target)
                    if hp or packet:
                        return 0
                    if event.contents.target == 0x00203504:
                        for off, value in setup:
                            ctypes.memmove(lp + off, value.to_bytes(4, "big"), 4)
                    result[0] = 1
                    return 1
                next_call = SwtchrCall()
                if (not start(swtchr, len(swtchr), hr, len(hr), ram, len(ram), mode, 0, 0, 0,
                              start_call, None, ctypes.byref(next_call)) or
                    bytes(ram) != status_machine.low or bytes(hr) != status_machine.high or
                    calls != [0x00203504] or next_call.target != 0x002001e6):
                    raise ValueError(f"SWTCHR cold error composition differs: {calls}")
                ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                @object_invoke_type
                def reject_start(*_args):
                    return 0
                next_call = SwtchrCall(0xabcdef01, 0, 0, 0)
                if (start(swtchr, len(swtchr), hr, len(hr), ram, len(ram), mode, 0, 0, 0,
                          reject_start, None, ctypes.byref(next_call)) or bytes(ram) != seed or
                    bytes(hr) != status_machine.high or next_call.target != 0xabcdef01):
                    raise ValueError("SWTCHR cold startup published rejected state")
                reference = SwtchrDescriptorMachine(seed, high_seed, 0)
                entry_call = reference.entry(mode, 1)
                for off, value in setup:
                    reference.low[off:off+4] = value.to_bytes(4, "big")
                descriptor = reference.begin(entry_call[1], entry_call[2], 0)
                resolved = reference.resolve(descriptor[1])
                status_machine = SwtchrStatusMachine(reference.low, reference.high)
                status = status_machine.check_status(resolved[1])
                status_machine.finish_descriptor(resolved[1], status)
                irq_machine = SwtchrIrqMachine(status_machine.low, status_machine.high, 1)
                if irq_machine.check(0xffffffff) != 1:
                    raise ValueError("Source interrupt sample differs")
                irq_machine.low[0x32d4:0x32d8] = (0xfffffffe).to_bytes(4, "big")
                resume_machine = SwtchrEntryMachine(irq_machine.low, irq_machine.high, 0)
                resume_machine.entry(mode, 1)
                resume_machine.low[:] = irq_machine.low
                handoff = resume_machine.resume(mode, 0x002032d4, 1)
                ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                calls.clear()
                next_call = SwtchrCall()
                if (not start(swtchr, len(swtchr), hr, len(hr), ram, len(ram), mode, 0, 0, 1,
                              start_call, None, ctypes.byref(next_call)) or bytes(ram) != resume_machine.low or
                    next_call.target != handoff[0] or
                    calls != [0x00203504, 0x06001234]):
                    diff = [(i, ram[i], resume_machine.low[i]) for i in range(len(ram))
                            if ram[i] != resume_machine.low[i]][:24]
                    raise ValueError(f"SWTCHR cold interrupt handoff differs: {calls} "
                        f"{next_call.target:x}/{next_call.r4:x} {handoff} {diff}")
            print("PASS: SWTCHR cold descriptor error composition against retail SH-2")
            seed = bytearray(before)
            seed[0x10:0x10+len(swtchr)] = swtchr
            setup = ((0x961c, 0x00280000), (0x963c, 0), (0x9640, 0x002a0000),
                (0x80000, 2), (0x80098, 1), (0x800a0, 0x00290000), (0x800a4, 2),
                (0x90000, 0x1234), (0x90004, 0x123456), (0x90008, 0x01020300),
                (0x80c60, 0), (0x80d08, 0), (0x800b8, 0))
            ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
            hr = (ctypes.c_ubyte * len(high_seed)).from_buffer_copy(high_seed)
            calls = []
            @object_invoke_type
            def start_success(_ctx, event, packet, hp, lp, result):
                calls.append(event.contents.target)
                if event.contents.target == 0x00203504:
                    for off, value in setup:
                        ctypes.memmove(lp + off, value.to_bytes(4, "big"), 4)
                    ctypes.memset(lp + 0xa0000, 0, 48)
                    result[0] = 1
                else:
                    result[0] = 0
                return 1
            next_call = SwtchrCall()
            if (not start(swtchr, len(swtchr), hr, len(hr), ram, len(ram), 1, 0, 0, 0,
                          start_success, None, ctypes.byref(next_call)) or
                next_call.target != 0x002001e6 or calls != [0x00203504, 0x00205076,
                    0x00207320, 0x00207866, 0x00207c06, 0x00206bcc]):
                raise ValueError(f"SWTCHR cold record composition failed: {calls}")
            print("PASS: SWTCHR cold record and object composition")
            null_init = lib.swtchr_null
            null_init.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, invoke_type, ctypes.c_void_p,
                ctypes.POINTER(ctypes.c_uint32)]
            for state in (0, 0xfffffff0, 0xfffffff2, 0xfffffff3):
                seed = bytearray(before)
                seed[0x10:0x10+len(swtchr)] = swtchr
                for off, value in ((0x961c, 0x00280000), (0x963c, state),
                                   (0x800b8, 0x00290000), (0x800bc, 0x1234)):
                    seed[off:off+4] = value.to_bytes(4, "big")
                machine = SwtchrStatusMachine(seed, high_seed)
                expected = machine.null_initialize()
                for accept in (True, False):
                    ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                    hr = (ctypes.c_ubyte * len(high_seed)).from_buffer_copy(high_seed)
                    calls = []
                    @invoke_type
                    def null_call(_ctx, event, _lp, result):
                        call = event.contents
                        calls.append((call.target, call.r4, call.r5, call.r6))
                        result[0] = 0
                        return int(accept)
                    result = ctypes.c_uint32(0xabcdef01)
                    ok = null_init(swtchr, len(swtchr), hr, len(hr), ram, len(ram), null_call,
                                   None, ctypes.byref(result))
                    if accept:
                        if (not ok or result.value != expected or bytes(ram) != machine.low or
                            bytes(hr) != machine.high or calls != machine.calls):
                            raise ValueError(f"SWTCHR null initialization differs: {state:x}")
                    elif ok or bytes(ram) != seed or bytes(hr) != high_seed or result.value != 0xabcdef01:
                        raise ValueError("SWTCHR null initialization published rejected state")
            print("PASS: SWTCHR null initialization against retail SH-2")
            finish_start = lib.swtchr_finish_start
            finish_start.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_uint16, invoke_type,
                ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32)]
            for state in (0, 0xfffffff0):
                for count, index in ((0, 1), (1, 1), (7, 1), (0, 0), (0, 2), (5, 2)):
                    seed = bytearray(before)
                    seed[0x10:0x10+len(swtchr)] = swtchr
                    for off, value in ((0x961c, 0x00280000), (0x963c, state), (0x800b8, 0)):
                        seed[off:off+4] = value.to_bytes(4, "big")
                    frame = count.to_bytes(4, "big") + index.to_bytes(4, "big")
                    machine = SwtchrStatusMachine(seed, high_seed)
                    expected_frame, address = machine.finish_start(frame, 0)
                    ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                    hr = (ctypes.c_ubyte * len(high_seed)).from_buffer_copy(high_seed)
                    fr = (ctypes.c_ubyte * 8).from_buffer_copy(frame)
                    calls = []
                    @invoke_type
                    def finish_call(_ctx, event, _lp, result):
                        calls.append(event.contents.target)
                        result[0] = 0
                        return 1
                    result = ctypes.c_uint32()
                    if (not finish_start(swtchr, len(swtchr), hr, len(hr), ram, len(ram), fr, 0,
                            finish_call, None, ctypes.byref(result)) or result.value != address or
                        bytes(fr) != expected_frame or bytes(ram) != machine.low or
                        bytes(hr) != machine.high or calls):
                        raise ValueError(f"SWTCHR start continuation differs: {state:x}, {count}, {index}")
            print("PASS: SWTCHR start continuation stack and error paths against retail SH-2")
            boot_start = lib.swtchr_boot
            boot_start.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint8,
                ctypes.POINTER(ctypes.c_uint16), object_invoke_type, ctypes.c_void_p,
                ctypes.POINTER(SwtchrCall)]
            for mode in (0, 1):
                for index in (1, 2):
                    seed = bytearray(before)
                    seed[0x10:0x10+len(swtchr)] = swtchr
                    setup = ((0x961c, 0x00280000), (0x963c, 0), (0x80098, 0),
                             (0x800a0, 0x00290000), (0x800b8, 0))
                    ref = SwtchrDescriptorMachine(seed, high_seed, 0)
                    entry_call = ref.entry(mode, 1)
                    for off, value in setup:
                        ref.low[off:off+4] = value.to_bytes(4, "big")
                    desc = ref.begin(entry_call[1], entry_call[2], 0)
                    resolved = ref.resolve(desc[1])
                    tail = SwtchrStatusMachine(ref.low, ref.high)
                    status = tail.check_status(resolved[1])
                    finished = tail.finish_descriptor(resolved[1], status)
                    allocation = tail.prepare_record(finished[1])
                    tail.check_status(allocation[1])
                    tail.null_initialize()
                    frame = bytes(4) + index.to_bytes(4, "big")
                    expected_frame, address = tail.finish_start(frame, 0)
                    resume = SwtchrEntryMachine(tail.low, tail.high, 0)
                    resume.entry(mode, 1)
                    resume.low[:] = tail.low
                    handoff = resume.resume(mode, address, 1)
                    ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                    hr = (ctypes.c_ubyte * len(high_seed)).from_buffer_copy(high_seed)
                    fr = (ctypes.c_ubyte * 8).from_buffer_copy(frame)
                    samples = (ctypes.c_uint16 * 4)(0, 0, 0, 0)
                    calls = []
                    @object_invoke_type
                    def boot_call(_ctx, event, packet, hp, lp, result):
                        calls.append(event.contents.target)
                        if event.contents.target == 0x00203504:
                            for off, value in setup:
                                ctypes.memmove(lp + off, value.to_bytes(4, "big"), 4)
                        result[0] = 1
                        return 1
                    next_call = SwtchrCall()
                    if (not boot_start(swtchr, len(swtchr), hr, len(hr), ram, len(ram), fr, mode, 0,
                            samples, boot_call, None, ctypes.byref(next_call)) or
                        next_call.target != handoff[0] or bytes(fr) != expected_frame or
                        bytes(ram) != resume.low or bytes(hr) != resume.high or
                        calls != ([0x00203504] if index == 1 else [0x00203504, 0x06001234])):
                        diff = [(i, ram[i], resume.low[i]) for i in range(len(ram))
                                if ram[i] != resume.low[i]][:24]
                        raise ValueError(f"SWTCHR boot handoff differs: {mode}, {index}, {calls} "
                            f"{next_call.target:x}/{handoff} {bytes(fr).hex()}/{expected_frame.hex()} {diff}")
            print("PASS: SWTCHR composed cold boot handoff against retail SH-2")
            work_init = lib.swtchr_work_init
            work_init.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32]
            for base in (0x002005c0, 0x00280000, 0x06080000):
                for count in (0, 1, 2, 24, 0xffffffff):
                    seed = bytearray(before)
                    seed[0x10:0x10+len(swtchr)] = swtchr
                    seed[0x961c:0x9620] = base.to_bytes(4, "big")
                    machine = SwtchrStatusMachine(seed, high_seed)
                    machine.initialize_work(count)
                    ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                    hr = (ctypes.c_ubyte * len(high_seed)).from_buffer_copy(high_seed)
                    if (not work_init(swtchr, len(swtchr), hr, len(hr), ram, len(ram), count) or
                        bytes(ram) != machine.low or bytes(hr) != machine.high):
                        raise ValueError(f"SWTCHR work initialization differs: {base:x}, {count:x}")
            print("PASS: SWTCHR work-table initialization against retail SH-2")
            work_clear = lib.swtchr_work_clear
            work_clear.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, invoke_type, ctypes.c_void_p,
                ctypes.POINTER(ctypes.c_uint32)]
            for base in (0x002005c0, 0x00280000, 0x06080000):
                for callback in (0, 0x00290000):
                    seed, high_case = bytearray(before), bytearray(high_seed)
                    seed[0x10:0x10+len(swtchr)] = swtchr
                    seed[0x961c:0x9620] = base.to_bytes(4, "big")
                    storage = seed if base < 0x06000000 else high_case
                    offset = base - (0x00200000 if base < 0x06000000 else 0x06000000)
                    storage[offset+0xa0:offset+0xa8] = callback.to_bytes(4, "big") + (2).to_bytes(4, "big")
                    storage[offset+0xb8:offset+0xbc] = bytes(4)
                    machine = SwtchrStatusMachine(seed, high_case)
                    expected = machine.clear_work()
                    ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                    hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                    calls = []
                    @invoke_type
                    def clear_call(_ctx, event, _lp, result):
                        calls.append(event.contents.target)
                        result[0] = 0
                        return 1
                    result = ctypes.c_uint32()
                    if (not work_clear(swtchr, len(swtchr), hr, len(hr), ram, len(ram), clear_call,
                            None, ctypes.byref(result)) or result.value != expected or
                        bytes(ram) != machine.low or bytes(hr) != machine.high or calls):
                        diff = [(i, ram[i], machine.low[i]) for i in range(len(ram))
                                if ram[i] != machine.low[i]][:24]
                        raise ValueError(f"SWTCHR work clear differs: {base:x}, {callback:x} "
                                         f"{result.value:x}/{expected:x} {diff} {calls}")
            print("PASS: SWTCHR null work clear against retail SH-2")
            work_bind = lib.swtchr_work_bind
            work_bind.argtypes = work_clear.argtypes[:-3] + [ctypes.c_uint32, invoke_type,
                ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32)]
            for base in (0x00280000, 0x06080000):
                for control in (0x002a0000, 0x060a0000):
                    for kind, count, marked in ((0, 0, -1), (0, 3, 1), (1, 3, -1),
                                                 (1, 3, 0), (1, 0xffffffff, -1)):
                        seed, high_case = bytearray(before), bytearray(high_seed)
                        seed[0x10:0x10+len(swtchr)] = swtchr
                        seed[0x961c:0x9620] = base.to_bytes(4, "big")
                        seed[0x963c:0x9640] = bytes(4)
                        storage = seed if base < 0x06000000 else high_case
                        offset = base - (0x00200000 if base < 0x06000000 else 0x06000000)
                        storage[offset+0xb8:offset+0xbc] = bytes(4)
                        cs = seed if control < 0x06000000 else high_case
                        co = control - (0x00200000 if control < 0x06000000 else 0x06000000)
                        pointer = control + 0x100
                        cs[co:co+12] = b"".join(v.to_bytes(4, "big") for v in (kind, count, pointer))
                        cs[co+0x100:co+0x150] = bytes(0x50)
                        if marked >= 0:
                            cs[co+0x100+marked*(24 if kind else 12)+11] = 1
                        machine = SwtchrStatusMachine(seed, high_case)
                        expected = machine.bind_work(control)
                        ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                        hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                        calls = []
                        @invoke_type
                        def bind_call(_ctx, event, _lp, result):
                            calls.append(event.contents.target)
                            result[0] = 0
                            return 1
                        result = ctypes.c_uint32()
                        if (not work_bind(swtchr, len(swtchr), hr, len(hr), ram, len(ram), control,
                                bind_call, None, ctypes.byref(result)) or result.value != expected or
                            bytes(ram) != machine.low or bytes(hr) != machine.high or calls):
                            diff = [(i, ram[i], machine.low[i]) for i in range(len(ram))
                                    if ram[i] != machine.low[i]][:24]
                            raise ValueError(f"SWTCHR work bind differs: {base:x}, {control:x}, "
                                f"{kind}, {count:x}, {marked}: {result.value:x}/{expected:x} "
                                f"{diff} high={bytes(hr) == machine.high} calls={calls}/{machine.calls}")
            print("PASS: SWTCHR descriptor binding and record scan against retail SH-2")
            mark = lib.swtchr_mark
            mark.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                             ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32]
            for address in (0x00280000, 0x06080000, 0x002fff80, 0x060fff80):
                for marker in (0, 0x30000, 0xffffffff):
                    seed, high_case = bytearray(before), bytearray(high_seed)
                    seed[0x10:0x10+len(swtchr)] = swtchr
                    seed[0x9640:0x9644] = address.to_bytes(4, "big")
                    machine = SwtchrStatusMachine(seed, high_case)
                    machine.r[4] = marker
                    machine.plain(0x00207bfe)
                    machine.plain(0x00207c00)
                    if machine.read(0x00207c02, 2) != 0x000b:
                        raise ValueError("SWTCHR marker return changed")
                    op = machine.read(0x00207c04, 2)
                    if op >> 12 != 1:
                        raise ValueError("SWTCHR marker delay store changed")
                    machine.write(machine.r[(op >> 8) & 15] + (op & 15)*4, 4,
                                  machine.r[(op >> 4) & 15])
                    ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                    hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                    if (not mark(swtchr, len(swtchr), hr, len(hr), ram, len(ram), marker) or
                            bytes(ram) != machine.low or bytes(hr) != machine.high):
                        raise ValueError(f"SWTCHR marker differs: {address:x}, {marker:x}")
            print("PASS: SWTCHR device marker against retail SH-2")
            close = lib.swtchr_close
            close.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint, object_invoke_type,
                ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32)]
            for address in (0x00280000, 0x06080000):
                for replies in ((0,), (0xffffffff,), (1, 0), (1, 1, 2)):
                    seed, high_case = bytearray(before), bytearray(high_seed)
                    seed[0x10:0x10+len(swtchr)] = swtchr
                    seed[0x9640:0x9644] = address.to_bytes(4, "big")
                    machine = SwtchrStatusMachine(seed, high_case)
                    expected = machine.close_device(replies)
                    ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                    hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                    calls = []
                    @object_invoke_type
                    def close_call(_ctx, event, _packet, _hp, _lp, result):
                        calls.append(event.contents.target)
                        result[0] = replies[len(calls)-1]
                        return 1
                    result = ctypes.c_uint32()
                    if (not close(swtchr, len(swtchr), hr, len(hr), ram, len(ram), len(replies),
                            close_call, None, ctypes.byref(result)) or result.value != expected or
                        bytes(ram) != machine.low or bytes(hr) != machine.high or calls != machine.calls):
                        raise ValueError("SWTCHR device close differs")
                ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                @object_invoke_type
                def busy_close(_ctx, _event, _packet, _hp, _lp, result):
                    result[0] = 1
                    return 1
                result = ctypes.c_uint32(0x1234)
                if (close(swtchr, len(swtchr), hr, len(hr), ram, len(ram), 2, busy_close,
                        None, ctypes.byref(result)) or bytes(ram) != seed or
                        bytes(hr) != high_case or result.value != 0x1234):
                    raise ValueError("SWTCHR device close published a busy state")
            print("PASS: SWTCHR device close and bounded rollback against retail SH-2")
            probe_fn = lib.swtchr_probe
            probe_fn.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint,
                object_invoke_type, ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32)]
            submit, tick = 0x002077e6, 0x00207a5c
            cases = (((submit, 0xfffffffb),),
                     ((submit, 0), (tick, 0xfffffff4)),
                     ((submit, 0), (tick, 0xfffffff0)),
                     ((submit, 1), (tick, 1), (submit, 0), (tick, 0), (tick, 1), (tick, 0)),
                     ((submit, 0), (tick, 0), (tick, 0xfffffff0)),
                     ((submit, 0), (tick, 0), (tick, 2)))
            for address in (0x00280000, 0x06080000):
                for replies in cases:
                    seed, high_case = bytearray(before), bytearray(high_seed)
                    seed[0x10:0x10+len(swtchr)] = swtchr
                    seed[0x9640:0x9644] = address.to_bytes(4, "big")
                    machine = SwtchrStatusMachine(seed, high_case)
                    try:
                        expected = machine.probe_device(0x12345678, 0x89abcdef, replies)
                    except ValueError as error:
                        raise ValueError(f"{replies}: {error}") from error
                    ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                    hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                    calls = []
                    @object_invoke_type
                    def probe_call(_ctx, event, packet, _hp, _lp, result):
                        call = event.contents
                        calls.append((call.target, call.r4 if packet else None,
                            call.r5 if packet else None, ctypes.string_at(packet, 8) if packet else None))
                        target, response = replies[len(calls)-1]
                        if call.target != target:
                            return 0
                        result[0] = response
                        return 1
                    result = ctypes.c_uint32()
                    if (not probe_fn(swtchr, len(swtchr), hr, len(hr), ram, len(ram),
                            0x12345678, 0x89abcdef, 4, probe_call, None, ctypes.byref(result)) or
                        result.value != expected or bytes(ram) != machine.low or
                        bytes(hr) != machine.high or calls != machine.calls):
                        raise ValueError(f"SWTCHR device probe differs: {replies} "
                            f"{result.value:x}/{expected:x} {calls}/{machine.calls}")
            print("PASS: SWTCHR device probe routing against retail SH-2")
            ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
            hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
            @object_invoke_type
            def busy_probe(_ctx, event, _packet, _hp, _lp, result):
                result[0] = 1 if event.contents.target == tick else 0
                return 1
            result = ctypes.c_uint32(0x1234)
            if (probe_fn(swtchr, len(swtchr), hr, len(hr), ram, len(ram), 7, 8, 2,
                    busy_probe, None, ctypes.byref(result)) or bytes(ram) != seed or
                bytes(hr) != high_case or result.value != 0x1234):
                raise ValueError("SWTCHR device probe published a busy state")
            print("PASS: SWTCHR device probe bounded rollback")
            enable = lib.swtchr_enable
            enable.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32, ram_invoke_type, ctypes.c_void_p,
                ctypes.POINTER(ctypes.c_uint32)]
            for base in (0x002005c0, 0x00280000, 0x06080000):
                for response in (0, 0xfffffff0, 0xfffffff1, 0xfffffff2, 0xfffffff3, 1):
                    seed, high_case = bytearray(before), bytearray(high_seed)
                    seed[0x10:0x10+len(swtchr)] = swtchr
                    seed[0x961c:0x9620] = base.to_bytes(4, "big")
                    storage = seed if base < 0x06000000 else high_case
                    offset = base - (0x00200000 if base < 0x06000000 else 0x06000000)
                    storage[offset+0xc4:offset+0xc8] = (0x12345679).to_bytes(4, "big")
                    machine = SwtchrStatusMachine(seed, high_case)
                    expected = machine.enable_device(1, response)
                    ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                    hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                    calls = []
                    @ram_invoke_type
                    def enable_call(_ctx, event, _hp, _lp, result):
                        call = event.contents
                        calls.append((call.target, call.r4, call.r5, call.r6))
                        result[0] = response
                        return 1
                    result = ctypes.c_uint32()
                    if (not enable(swtchr, len(swtchr), hr, len(hr), ram, len(ram), 1,
                            enable_call, None, ctypes.byref(result)) or result.value != expected or
                        bytes(ram) != machine.low or bytes(hr) != machine.high or calls != machine.calls):
                        raise ValueError(f"SWTCHR device enable differs: {base:x}, {response:x} "
                                         f"{result.value:x}/{expected:x} {calls}/{machine.calls}")
            print("PASS: SWTCHR device enable against retail SH-2")
            open_fn = lib.swtchr_open
            open_fn.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint32,
                object_invoke_type, ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32)]
            for count, table, control, transfer, setup in (
                (1, 0x002005c0, 0x002012c8, 0, 0), (1, 0x002005c0, 0x002012c8, 0, 1),
                (2, 0x06080000, 0, 0, 0xfffffff8), (1, 0x00280000, 0, 0xfffffff0, 0),
                (0, 0x002005c0, 0, 0, 0), (25, 0x002005c0, 0, 0, 0),
                (1, 0x002005c1, 0, 0, 0)):
                seed, high_case = bytearray(before), bytearray(high_seed)
                seed[0x10:0x10+len(swtchr)] = swtchr
                seed[0x12c8:0x12d4] = bytes.fromhex("0000000100000100002012d4")
                high_case[0x344:0x348] = (0x060007c0).to_bytes(4, "big")
                machine = SwtchrStatusMachine(seed, high_case)
                expected = machine.open_device(count, table, control, transfer, setup)
                ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                calls = []
                @object_invoke_type
                def open_call(_ctx, event, _packet, _hp, _lp, result):
                    call = event.contents
                    calls.append((call.target, call.r4, call.r5))
                    result[0] = transfer if call.target == 0x00206f68 else setup if call.target == 0x002043e0 else 0
                    return 1
                result = ctypes.c_uint32()
                if (not open_fn(swtchr, len(swtchr), hr, len(hr), ram, len(ram), count, table,
                        control, open_call, None, ctypes.byref(result)) or result.value != expected or
                    bytes(ram) != machine.low or bytes(hr) != machine.high or calls != machine.calls):
                    raise ValueError(f"SWTCHR open differs: {count}, {table:x}, {control:x}, "
                                     f"{result.value:x}/{expected:x} {calls}/{machine.calls}")
            print("PASS: SWTCHR open and device setup against retail SH-2")
            native_boot = lib.swtchr_boot_native
            native_boot.argtypes = boot_start.argtypes
            boot_probe = lib.swtchr_boot_probe
            boot_probe.argtypes = native_boot.argtypes[:-3] + [ctypes.c_uint32, ctypes.c_uint,
                object_invoke_type, ctypes.c_void_p, ctypes.POINTER(SwtchrCall)]
            for mode in (0, 1):
                seed, high_case = bytearray(before), bytearray(high_seed)
                seed[0x10:0x10+len(swtchr)] = swtchr
                high_case[0x344:0x348] = (0x060007c0).to_bytes(4, "big")
                high_case[0xccc] = 1
                def run_boot_probe(composed):
                    ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                    hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                    frame = (ctypes.c_ubyte * 8).from_buffer_copy(bytes(4) + (1).to_bytes(4, "big"))
                    samples = (ctypes.c_uint16 * 4)(0, 0, 0, 0)
                    calls = []
                    @object_invoke_type
                    def boot_call(_ctx, event, packet, hp, lp, result):
                        target = event.contents.target
                        if target == 0x0020510e:
                            return probe_fn(swtchr, len(swtchr), hp, 0x100000, lp, 0x100000,
                                0xffffffff, 0, 4, boot_call, None, result)
                        calls.append((target, ctypes.string_at(packet, 8) if packet else None))
                        if target == 0x00206f68:
                            ctypes.memmove(lp + 0x9640, (0x002a0000).to_bytes(4, "big"), 4)
                        if target in (0x00204914, 0x002035ec):
                            descriptor = b"".join(v.to_bytes(4, "big") for v in (0, 0, 0x00290000))
                            ctypes.memmove(lp + 0x12c8, descriptor, len(descriptor))
                        result[0] = int(target in (0x00204914, 0x002035ec))
                        return 1
                    next_call = SwtchrCall()
                    fn, extra = (boot_probe, (0, 4)) if composed else (native_boot, ())
                    ok = fn(swtchr, len(swtchr), hr, len(hr), ram, len(ram), frame, mode, 0,
                        samples, *extra, boot_call, None, ctypes.byref(next_call))
                    return ok, bytes(ram), bytes(hr), bytes(frame), bytes(next_call), calls
                actual, expected = run_boot_probe(True), run_boot_probe(False)
                if not actual[0] or actual != expected:
                    raise ValueError(f"SWTCHR boot with probe differs: {mode} "
                                     f"{actual[0]}/{expected[0]} {actual[-1]}/{expected[-1]}")
            print("PASS: SWTCHR cold boot with native probe composition")
            native_open = lib.swtchr_open_native
            native_open.argtypes = open_fn.argtypes
            open_probe = lib.swtchr_open_probe
            open_probe.argtypes = open_fn.argtypes[:-3] + [ctypes.c_uint32, ctypes.c_uint,
                object_invoke_type, ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32)]
            for submit_result in (0, 0xfffffffb):
                seed, high_case = bytearray(before), bytearray(high_seed)
                seed[0x10:0x10+len(swtchr)] = swtchr
                seed[0x9640:0x9644] = (0x002a0000).to_bytes(4, "big")
                high_case[0x344:0x348] = (0x060007c0).to_bytes(4, "big")
                high_case[0xccc] = 0
                def run_open_probe(composed):
                    ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                    hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                    calls = []
                    @object_invoke_type
                    def probe_open_call(_ctx, event, packet, hp, lp, result):
                        target = event.contents.target
                        if target == 0x0020510e:
                            return probe_fn(swtchr, len(swtchr), hp, 0x100000, lp, 0x100000,
                                0xffffffff, 0, 4, probe_open_call, None, result)
                        calls.append((target, ctypes.string_at(packet, 8) if packet else None))
                        result[0] = submit_result if target == submit else 0
                        return 1
                    result = ctypes.c_uint32()
                    fn = open_probe if composed else native_open
                    extra = (0, 4) if composed else ()
                    ok = fn(swtchr, len(swtchr), hr, len(hr), ram, len(ram), 1, 0x00280000,
                        0, *extra, probe_open_call, None, ctypes.byref(result))
                    return ok, result.value, bytes(ram), bytes(hr), calls
                actual, expected = run_open_probe(True), run_open_probe(False)
                if not actual[0] or actual != expected:
                    raise ValueError(f"SWTCHR open with probe differs: {submit_result:x} "
                                     f"{actual[:2]}/{expected[:2]} {actual[-1]}/{expected[-1]}")
            print("PASS: SWTCHR open with native probe composition")
            for mode, flag in ((0, 0), (1, 0), (0, 1), (1, 1)):
                seed, high_case = bytearray(before), bytearray(high_seed)
                seed[0x10:0x10+len(swtchr)] = swtchr
                high_case[0x344:0x348] = (0x060007c0).to_bytes(4, "big")
                high_case[0xccc] = flag
                samples = (ctypes.c_uint16 * 4)(0, 0, 0, 0)
                frame = bytes(4) + (1).to_bytes(4, "big")
                def run_boot(native, reject):
                    ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                    hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                    open_high = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                    fr = (ctypes.c_ubyte * 8).from_buffer_copy(frame)
                    calls = []
                    @object_invoke_type
                    def device_call(_ctx, event, _packet, _hp, lp, result):
                        call = event.contents
                        calls.append((call.target, call.r4, call.r5))
                        if call.target in (0x00204914, 0x002035ec):
                            descriptor = b"".join(v.to_bytes(4, "big") for v in (0, 0, 0x00290000))
                            ctypes.memmove(lp + 0x12c8, descriptor, len(descriptor))
                        result[0] = 1 if call.target in (0x00204914, 0x002035ec) else 0
                        return int(not (reject and call.target == 0x00206f68))
                    @object_invoke_type
                    def delegated(_ctx, event, packet, hp, lp, result):
                        call = event.contents
                        if call.target == 0x00203504:
                            return native_open(swtchr, len(swtchr), open_high, len(open_high), lp, len(seed),
                                call.r4, call.r5, call.r6, device_call, None, result)
                        return device_call(_ctx, event, packet, hp, lp, result)
                    next_call = SwtchrCall(0xabcdef01, 0, 0, 0)
                    ok = (native_boot if native else boot_start)(swtchr, len(swtchr), hr, len(hr), ram,
                        len(ram), fr, mode, 0, samples, device_call if native else delegated,
                        None, ctypes.byref(next_call))
                    return ok, bytes(ram), bytes(hr), bytes(fr), bytes(next_call), calls
                actual, expected = run_boot(True, False), run_boot(False, False)
                if actual != expected or not actual[0] or [c[0] for c in actual[-1]][:3] != [
                        0x060007c0, 0x00206f68, 0x00206f40 if flag else 0x00204914]:
                    diff = [(i, a, b) for i, (a, b) in enumerate(zip(actual[1], expected[1])) if a != b][:24]
                    raise ValueError(f"SWTCHR native cold boot differs: {mode}, {actual[0]}/{expected[0]} "
                        f"{actual[4]}/{expected[4]} {diff} frame {actual[3].hex()}/{expected[3].hex()} "
                        f"next {actual[4]}/{expected[4]} high_equal={actual[2] == expected[2]} "
                        f"{actual[-1]}/{expected[-1]}")
                rejected = run_boot(True, True)
                if rejected[0] or rejected[1:4] != (bytes(seed), bytes(high_case), frame):
                    raise ValueError("SWTCHR native boot published rejected state")
            print("PASS: SWTCHR native cold open composition and rollback")
            setup_fn = lib.swtchr_setup
            setup_fn.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32, object_invoke_type, ctypes.c_void_p,
                ctypes.POINTER(ctypes.c_uint32)]
            for flag in (0, 1, 2):
                for control in (0, 0x002012c8):
                    for probe, check, initialized in ((0, 1, 1), (0xfffffff8, 0, 0), (1, 0, 0xfffffff9)):
                        seed, high_case = bytearray(before), bytearray(high_seed)
                        seed[0x10:0x10+len(swtchr)] = swtchr
                        seed[0x961c:0x9620] = (0x00280000).to_bytes(4, "big")
                        seed[0x963c:0x9640] = bytes(4)
                        seed[0x12c8:0x12d4] = b"".join(v.to_bytes(4, "big")
                            for v in (1, 0, 0x00290000))
                        seed[0x800b8:0x800bc] = bytes(4)
                        high_case[0xccc] = flag
                        high_case[0xcce:0xcd0] = bytes.fromhex("1234")
                        machine = SwtchrStatusMachine(seed, high_case)
                        expected = machine.setup_device(control, probe, check, initialized)
                        ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                        hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                        calls = []
                        @object_invoke_type
                        def setup_call(_ctx, event, _packet, _hp, _lp, result):
                            call = event.contents
                            calls.append((call.target, call.r4, call.r5 if call.target == 0x002035ec else 0))
                            result[0] = (probe if call.target == 0x0020510e else check if call.target == 0x00204914
                                         else initialized if call.target == 0x002035ec else 0)
                            return 1
                        result = ctypes.c_uint32()
                        if (not setup_fn(swtchr, len(swtchr), hr, len(hr), ram, len(ram), control,
                                setup_call, None, ctypes.byref(result)) or result.value != expected or
                            bytes(ram) != machine.low or bytes(hr) != machine.high or calls != machine.calls):
                            raise ValueError(f"SWTCHR setup differs: {flag}, {control:x}, {probe:x} "
                                f"{result.value:x}/{expected:x} {calls}/{machine.calls}")
            print("PASS: SWTCHR device setup routing against retail SH-2")
            setup_native = lib.swtchr_setup_native
            setup_native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint,
                object_invoke_type, ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32)]
            for flag, control in ((0, 0), (1, 0), (1, 0x002012c8)):
                for word, replies in ((0, ((submit, 0), (tick, 0), (tick, 0))),
                                      (1, ((submit, 0), (tick, 0), (tick, 0))),
                                      (0, ((submit, 0xfffffffb),))):
                    seed, high_case = bytearray(before), bytearray(high_seed)
                    seed[0x10:0x10+len(swtchr)] = swtchr
                    seed[0x961c:0x9620] = (0x00280000).to_bytes(4, "big")
                    seed[0x963c:0x9640] = bytes(4)
                    seed[0x9640:0x9644] = (0x002a0000).to_bytes(4, "big")
                    seed[0x800b8:0x800bc] = bytes(4)
                    seed[0x12c8:0x12d4] = b"".join(v.to_bytes(4, "big")
                        for v in (1, 0, 0x00290000))
                    high_case[0xccc] = flag
                    machine = SwtchrStatusMachine(seed, high_case)
                    expected = machine.setup_device(control, 0, 1, 1, (word, replies))
                    ram = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
                    hr = (ctypes.c_ubyte * len(high_case)).from_buffer_copy(high_case)
                    calls, responses = [], iter(replies)
                    @object_invoke_type
                    def native_setup_call(_ctx, event, packet, _hp, _lp, result):
                        target = event.contents.target
                        calls.append(target)
                        if target in (submit, tick):
                            wanted, response = next(responses)
                            if target != wanted:
                                return 0
                            if target == submit and ctypes.string_at(packet, 8) != (
                                    word.to_bytes(4, "big") + bytes.fromhex("ffffffff")):
                                return 0
                            result[0] = response
                        else:
                            result[0] = int(target in (0x00204914, 0x002035ec))
                        return 1
                    result = ctypes.c_uint32()
                    if (not setup_native(swtchr, len(swtchr), hr, len(hr), ram, len(ram), control,
                            word, 4, native_setup_call, None, ctypes.byref(result)) or
                        result.value != expected or bytes(ram) != machine.low or
                        bytes(hr) != machine.high or calls != [entry[0] for entry in machine.calls]):
                        raise ValueError(f"SWTCHR native setup differs: {flag}, {control:x}, "
                            f"{word}: {result.value:x}/{expected:x} {calls}/{machine.calls}")
            print("PASS: SWTCHR native setup and probe against retail SH-2")
        if args.boot:
            boot = args.boot.read_bytes()
            if hashlib.sha256(boot).hexdigest() != "8a026f155af27cfd43a33b29f7da5b75ee7b09b2c4f016fc3be1ebb4787d20b6":
                raise ValueError("0DMSTRT identity differs")
            if boot[0x89c:0x8a7] != b"SWTCHR.BIN\0":
                raise ValueError("Boot overlay filename differs")
            boot_header = ctypes.CDLL(str(work / "native.so")).boot_header
            boot_header.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t]
            machine = BootHeaderMachine(bytearray(boot), low, high)
            if machine.run(0x060100a2, {0x060100be}) != 0x060100be:
                raise ValueError("Boot header source did not finish")
            l = (ctypes.c_ubyte * len(low)).from_buffer_copy(low)
            if not boot_header(boot, len(boot), l, len(l)) or bytes(l) != machine.low:
                raise ValueError("Boot header differs from SH-2")
            if machine.dm[0x35bc:0x35c0] != (0x00200000).to_bytes(4, "big"):
                raise ValueError("Boot source header pointer store differs")
            changed = bytearray(boot)
            changed[0] ^= 1
            snapshot = bytes(l)
            if boot_header(bytes(changed), len(changed), l, len(l)) or bytes(l) != snapshot:
                raise ValueError("Modified boot source was admitted")
            print("PASS: authentic 0DMSTRT boot header stores")


if __name__ == "__main__":
    main()
