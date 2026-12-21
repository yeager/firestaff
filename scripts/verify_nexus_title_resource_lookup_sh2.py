#!/usr/bin/env python3
"""Compare the native title resource lookup with the captured SH-2 routine."""
import argparse
import ctypes
import hashlib
from pathlib import Path
import shutil
import subprocess
import tempfile

from verify_nexus_title_vdp2_init_sh2 import LINKER

RAM_HASH = "68a7162dc7befd35f67d9f9d7e8e929dadcd961a7e9c52fa4a9e618bbdeca702"
TITLE_HASH = "51f1f18b68acf5993b00ffcb458ef2a7372b21595656f3ed5b95520c9a305fc3"


def word(data, offset):
    return int.from_bytes(data[offset:offset + 4], "big")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("ram", type=Path)
    parser.add_argument("--title", type=Path, required=True)
    parser.add_argument("--scratch", type=Path, required=True)
    parser.add_argument("--qemu", default="qemu-sh4eb")
    args = parser.parse_args()
    ram = args.ram.resolve(strict=True)
    data = ram.read_bytes()
    if hashlib.sha256(data).hexdigest() != RAM_HASH:
        raise ValueError("Unexpected captured WRAM")
    title = args.title.read_bytes()
    if hashlib.sha256(title).hexdigest() != TITLE_HASH:
        raise ValueError("Unexpected retail TITLE.BIN")
    tools = [shutil.which(x) for x in (args.qemu, "sh4-linux-gnu-as", "sh4-linux-gnu-ld", "cc")]
    if not all(tools):
        raise FileNotFoundError("QEMU, SH binutils and a C compiler are required")
    root = Path(__file__).resolve().parents[1]
    with tempfile.TemporaryDirectory(prefix="nexus-resource-lookup-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "ram.bin").symlink_to(ram)
        (work / "link.ld").write_text(LINKER)
        (work / "native.c").write_text(
            '#include "nexus_v1_title_scene_initial.h"\n'
            '#include "nexus_v1_title_nbg0_source.h"\n'
            '__attribute__((visibility("default"))) int run(const uint8_t *r, size_t n, '
            'int v, uint32_t t, uint32_t i, uint32_t c, uint32_t *o) { '
            'return nexus_v1_title_resource_lookup(r,n,v,t,i,c,o); }\n'
            '__attribute__((visibility("default"))) int match(const uint8_t *t, size_t n, '
            'unsigned i, const uint8_t *r, size_t s) { '
            'return nexus_v1_title_nbg0_titl_record_matches(t,n,i,r,s); }\n')
        subprocess.run([tools[3], "-shared", "-fPIC", "-fvisibility=hidden",
                        "-ffunction-sections", "-Wl,--gc-sections", "-I", str(root / "include"),
                        str(work / "native.c"), str(root / "src/nexus/nexus_v1_title_scene_initial.c"),
                        str(root / "src/nexus/nexus_v1_title_nbg0_source.c"),
                        "-o", str(work / "native.so")], check=True)
        library = ctypes.CDLL(str(work / "native.so"))
        native = library.run
        native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int,
                           ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint32,
                           ctypes.POINTER(ctypes.c_uint32)]
        native.restype = ctypes.c_int
        match = library.match
        match.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint,
                          ctypes.c_void_p, ctypes.c_size_t]
        match.restype = ctypes.c_int
        ram_buffer = (ctypes.c_uint8 * len(data)).from_buffer_copy(data)
        cases = [(0x5449544c, i, 4) for i in range(5)]
        cases += [(0x50414c54, i, 2) for i in range(3)]
        cases += [(0x4e4f4e45, 0, 4)]
        for tag, index, category in cases:
            asm = f"""
.section .text
.global _start
_start:
    mov.l stack,r15
    mov.l entry,r1
    mov.l tag,r4
    mov.l index,r5
    mov #{category},r6
    jsr @r1
    nop
    mov.l result,r1
    mov.l r0,@r1
    mov #4,r3
    mov #1,r4
    mov r1,r5
    mov #4,r6
    trapa #0x13
    mov #1,r3
    mov #0,r4
    trapa #0x11
    .align 2
stack: .long 0x060fe000
entry: .long 0x060285dc
tag: .long {tag}
index: .long {index}
result: .long 0x060ff000
.section .ram,"awx"
.incbin "ram.bin"
.section .hardware,"aw",@nobits
.space 0x400000
.section .work,"aw",@nobits
.space 0x100000
"""
            (work / "h.s").write_text(asm)
            subprocess.run([tools[1], "-big", "-o", "h.o", "h.s"], cwd=work, check=True)
            subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "h", "h.o"],
                           cwd=work, check=True, stderr=subprocess.DEVNULL)
            raw = subprocess.run([tools[0], "./h"], cwd=work, check=True,
                                 capture_output=True, timeout=15).stdout
            if len(raw) != 4:
                raise ValueError("Unexpected SH result")
            expected = int.from_bytes(raw, "big")
            out = ctypes.c_uint32(0xdeadbeef)
            found = native(data, len(data), 1, tag, index, category, ctypes.byref(out))
            if (bool(found) != bool(expected) or
                    (out.value != expected if found else out.value != 0xdeadbeef)):
                raise ValueError(f"Mismatch for {tag:08x}, {index}, {category}: "
                                 f"SH={expected:08x}, native={found}:{out.value:08x}")
            if native(data, len(data), 0, tag, index, category, ctypes.byref(out)):
                raise ValueError("Unverified lookup succeeded")
            if tag == 0x5449544c and index < 4 and category == 4:
                entry = 12 + (22 + index) * 12
                start, end = word(title, entry + 8), word(title, entry + 20)
                base = word(data, 0x798c4 + 4 * category) - 0x06000000
                if expected != 0x06000000 + base + start + 8 or (
                        data[base + start + 8:base + end] != title[start + 8:end]):
                    raise ValueError(f"TITL {index} does not match the loaded resource")
                record = base + start
                ptr = ctypes.byref(ram_buffer, record)
                length = end - start
                if not match(title, len(title), index, ptr, length) or match(
                        title, len(title), index, ptr, length - 1):
                    raise ValueError(f"TITL {index} native record validation failed")
                ram_buffer[record + 526] ^= 1
                if match(title, len(title), index, ptr, length):
                    raise ValueError(f"TITL {index} accepted a changed pixel")
                ram_buffer[record + 526] ^= 1
            print(f"PASS: {tag:08x} index={index} category={category} result={expected:08x}")


if __name__ == "__main__":
    main()
