#!/usr/bin/env python3
"""Compare the title sound packet with the retail dispatch handler."""
import argparse
import ctypes
from pathlib import Path
import shutil
import subprocess
import tempfile

from verify_nexus_title_event_queue_reset_sh2 import ASSEMBLY
from verify_nexus_title_vdp2_init_sh2 import LINKER, DM_HASH, digest


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("--scratch", type=Path, required=True)
    parser.add_argument("--qemu", default="qemu-sh4eb")
    args = parser.parse_args()
    dm = args.dm.resolve(strict=True)
    data = dm.read_bytes()
    if digest(data) != DM_HASH:
        raise ValueError("Retail source identity differs")
    tools = [shutil.which(x) for x in (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld", "cc")]
    if not all(tools):
        raise FileNotFoundError("QEMU, SH-4 binutils and a C compiler are required")
    root = Path(__file__).resolve().parents[1]
    with tempfile.TemporaryDirectory(prefix="nexus-sound-packet-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "dm.bin").symlink_to(dm)
        (work / "link.ld").write_text(LINKER)
        (work / "native.c").write_text(
            '#include "nexus_v1_title_scene_initial.h"\n'
            '__attribute__((visibility("default"))) int run(const uint8_t *d, size_t n, '
            'uint8_t *r, size_t s, uint8_t *p) { return nexus_v1_title_initial_sound_packet(d,n,r,s,1,p,8); }\n'
            '__attribute__((visibility("default"))) int enqueue(const uint8_t *d, size_t n, '
            'uint8_t *r, size_t s, int *slot) { return nexus_v1_title_initial_sound_enqueue(d,n,r,s,1,slot); }\n')
        subprocess.run([tools[3], "-shared", "-fPIC", "-fvisibility=hidden",
                        "-ffunction-sections", "-Wl,--gc-sections", "-I", str(root / "include"),
                        str(work / "native.c"), str(root / "src/nexus/nexus_v1_title_scene_initial.c"),
                        "-o", str(work / "native.so")], check=True)
        native = ctypes.CDLL(str(work / "native.so")).run
        native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
                           ctypes.c_size_t, ctypes.c_void_p]
        native.restype = ctypes.c_int
        asm = ASSEMBLY.replace("@PENDING@", "0").replace("0x06023cd8", "0x0601fb3a")
        asm = asm.replace("0x000b0009", "0x000be000")
        asm = asm.replace("entry: .long 0x06024248", "entry: .long 0x06020c78")
        record = bytes.fromhex("0000002000000027ffffffffffffffff0000000000000000")
        setup = "    mov.l record_addr,r1\n"
        for i in range(6):
            setup += f"    mov.l record_{i},r0\n    mov.l r0,@r1\n    add #4,r1\n"
        asm = asm.replace("    mov #4,r3", setup + "    mov #4,r3", 1)
        literals = "    .align 2\nrecord_addr: .long 0x06082d3c\n"
        for i in range(6):
            literals += f"record_{i}: .long {int.from_bytes(record[i*4:i*4+4], 'big'):#x}\n"
        asm = asm.replace(".section .ram", literals + ".section .ram", 1)
        asm = asm.replace("    mov.l entry,r1\n    jsr @r1",
                          "    mov.l record_addr,r4\n    mov.l entry,r1\n    jsr @r1")
        (work / "h.s").write_text(asm)
        subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True)
        subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"],
                       cwd=work, check=True, stderr=subprocess.DEVNULL)
        raw = subprocess.run([tools[0], "./h"], cwd=work, capture_output=True,
                             check=True, timeout=15).stdout
        if len(raw) != 0x200000:
            raise ValueError("Unexpected RAM dump size")
        before, after = raw[:0x100000], raw[0x100000:]
        # 06020C78 saves R14, R13 and PR before allocating eight bytes.
        expected = after[0xfefec:0xfeff4]
        ram = (ctypes.c_ubyte * len(before)).from_buffer_copy(before)
        packet = (ctypes.c_ubyte * 8)()
        if not native(data, len(data), ram, len(before), packet) or bytes(packet) != expected:
            raise ValueError(f"Packet differs from retail SH: {bytes(packet).hex()} vs {expected.hex()}")
        ram[0x82d3c] ^= 1
        if native(data, len(data), ram, len(before), packet) or bytes(packet) != expected:
            raise ValueError("Invalid record changed the packet")
        enqueue = ctypes.CDLL(str(work / "native.so")).enqueue
        enqueue.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
                            ctypes.c_size_t, ctypes.POINTER(ctypes.c_int)]
        for free_slot in (0, 17, 63, -1):
            # Run the retail transport with a controlled queue and retain the
            # original packet construction and queue implementation.
            queue_asm = asm.replace("external: .long 0x0601fb3a", "external: .long 0x06023cd8")
            # The full-queue diagnostic is an external logging call.
            setup = "    mov.l error_addr,r1\n    mov.l return_pair,r0\n    mov.l r0,@r1\n"
            setup += "    mov.l queue_base,r1\n    mov #0,r0\n    mov #64,r2\n"
            setup += "clear_queue:\n    mov.l r0,@r1\n    add #4,r1\n    mov.l r0,@r1\n    add #4,r1\n    dt r2\n    bf clear_queue\n"
            if free_slot >= 0:
                setup += "    mov.l queue_free,r1\n    mov #-1,r0\n    mov.w r0,@r1\n"
            queue_asm = queue_asm.replace("    mov #4,r3", setup + "    mov #4,r3", 1)
            queue_asm = queue_asm.replace(".section .ram", ".align 2\nerror_addr: .long 0x06024084\n"
                "queue_base: .long 0x060792ec\n"
                f"queue_free: .long {0x060792ec + max(free_slot, 0)*8:#x}\n.section .ram", 1)
            (work / "h.s").write_text(queue_asm)
            subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"],
                           cwd=work, check=True, stderr=subprocess.DEVNULL)
            raw = subprocess.run([tools[0], "./h"], cwd=work, capture_output=True,
                                 check=True, timeout=15).stdout
            if len(raw) != 0x200000:
                raise ValueError("Unexpected queue RAM dump size")
            before, after = raw[:0x100000], raw[0x100000:]
            ram = ctypes.create_string_buffer(before, len(before))
            slot = ctypes.c_int(-2)
            if not enqueue(data, len(data), ram, len(before), ctypes.byref(slot)) or (
                slot.value != free_slot or ram.raw[0x792ec:0x794ec] != after[0x792ec:0x794ec]
            ):
                raise ValueError(f"Queue differs from retail SH-2 for slot {free_slot}")
            ram[0x82d3c] = bytes([ram[0x82d3c][0] ^ 1])
            unchanged, slot = ram.raw, ctypes.c_int(-2)
            if enqueue(data, len(data), ram, len(before), ctypes.byref(slot)) or (
                ram.raw != unchanged or slot.value != -2
            ):
                raise ValueError("Invalid record changed the transport queue")
        print("PASS: title sound transport queue matches retail SH-2")
        print("PASS: title sound packet matches retail SH-2")


if __name__ == "__main__":
    main()
