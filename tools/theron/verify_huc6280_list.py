#!/usr/bin/env python3
"""Compare bounded Theron list owners against a HuC6280 subset model.

Requires a user-supplied original Track 02 and Firestaff source. The flat bus
is a test shim, not a model of the machine. CPU/stack inputs are constructed
instruction-level test vectors, not captured gameplay state. No media is
extracted to disk. The temporary shared library is removed on exit.
"""
import argparse
import ctypes as C
import hashlib
import os
from pathlib import Path
import random
import re
import shlex
import subprocess
import sys
import tempfile

TRACK_SIZE = {"jp": 8102640, "us": 8104992}
TRACK_MD5 = {"jp": "b7afb338ad31be1025b53f9aff12d73a",
             "us": "f23601102138f87c33025877767ebf76"}
OPS = {0xc2: ("CLY", 1, 2), 0xd1: ("CMP (zp),Y", 2, 7),
       0xf0: ("BEQ", 2, 2), 0xc8: ("INY", 1, 2),
       0xc6: ("DEC zp", 2, 6), 0xd0: ("BNE", 2, 2),
       0x98: ("TYA", 1, 2), 0x18: ("CLC", 1, 2),
       0x65: ("ADC zp", 2, 4), 0x85: ("STA zp", 2, 4),
       0x62: ("CLA", 1, 2), 0x60: ("RTS", 1, 7),
       0x00: ("BRK", 1, 8), 0xa0: ("LDY #", 2, 2),
       0x82: ("CLX", 1, 2), 0xbd: ("LDA abs,X", 3, 5),
       0x9d: ("STA abs,X", 3, 5), 0xe8: ("INX", 1, 2),
       0x88: ("DEY", 1, 2), 0x9c: ("STZ abs", 3, 5),
       0xa9: ("LDA #", 2, 2), 0x8d: ("STA abs", 3, 5),
       0x20: ("JSR", 3, 7),
       0xad: ("LDA abs", 3, 5), 0x0a: ("ASL A", 1, 2),
       0xaa: ("TAX", 1, 2), 0xee: ("INC abs", 3, 7),
       0xda: ("PHX", 1, 3), 0x64: ("STZ zp", 2, 4),
       0xae: ("LDX abs", 3, 5), 0xa5: ("LDA zp", 2, 4),
       0x6d: ("ADC abs", 3, 5), 0x90: ("BCC", 2, 2),
       0xe6: ("INC zp", 2, 6), 0xca: ("DEX", 1, 2),
       0x06: ("ASL zp", 2, 6), 0x26: ("ROL zp", 2, 6),
       0xfa: ("PLX", 1, 4), 0x5a: ("PHY", 1, 3),
       0x7a: ("PLY", 1, 4), 0x44: ("BSR", 2, 8),
       0x80: ("BRA", 2, 4), 0xc9: ("CMP #", 2, 2),
       0xb1: ("LDA (zp),Y", 2, 7), 0x91: ("STA (zp),Y", 2, 7),
       0x0d: ("ORA abs", 3, 5), 0x2d: ("AND abs", 3, 5),
       0x3a: ("DEC A", 1, 2), 0x68: ("PLA", 1, 4), 0x48: ("PHA", 1, 3),
       0xce: ("DEC abs", 3, 7), 0xa8: ("TAY", 1, 2)}

class CPU(C.Structure):
    _fields_ = [("pc", C.c_uint16), ("a", C.c_uint8), ("x", C.c_uint8),
                ("y", C.c_uint8), ("p", C.c_uint8), ("sp", C.c_uint8)]

def state(c):
    return c.pc, c.a, c.x, c.y, c.p, c.sp

def nz(c, v):
    c.p = (c.p & ~0x82) | (v & 0x80) | (2 if v == 0 else 0)

def decode(mem, pc):
    op = mem[pc]
    if op not in OPS:
        raise ValueError(f"unsupported opcode {op:02x} at {pc:04x}")
    name, size, cycles = OPS[op]
    arg = mem[(pc + 1) & 65535] if size > 1 else 0
    if size == 3:
        arg |= mem[(pc + 2) & 65535] << 8
    target = None
    if op in (0xf0, 0xd0, 0x90, 0x80, 0x44):
        target = (pc + 2 + (arg if arg < 128 else arg - 256)) & 65535
    return op, name, size, cycles, arg, target

def reference(mem, c):
    op, _, size, cycles, arg, target = decode(mem, c.pc)
    c.pc = (c.pc + size) & 65535
    zp = lambda z: 0x2000 | (z & 255)
    if op == 0xc2:
        c.y = 0
    elif op == 0xd1:
        ptr = mem[zp(arg)] | (mem[zp(arg + 1)] << 8)
        v = mem[(ptr + c.y) & 65535]
        c.p = (c.p & ~1) | int(c.a >= v)
        nz(c, (c.a - v) & 255)
    elif op in (0xf0, 0xd0, 0x90, 0x80):
        take = (True if op == 0x80 else not (c.p & 1) if op == 0x90
                else bool(c.p & 2) == (op == 0xf0))
        if take:
            c.pc = target
            if op != 0x80:
                cycles += 2
    elif op == 0xc8:
        c.y = (c.y + 1) & 255
        nz(c, c.y)
    elif op == 0xc6:
        v = (mem[zp(arg)] - 1) & 255
        mem[zp(arg)] = v
        nz(c, v)
    elif op == 0x98:
        c.a = c.y
        nz(c, c.a)
    elif op == 0x18:
        c.p &= ~1
    elif op in (0x65, 0x6d):
        v, a = mem[zp(arg) if op == 0x65 else arg], c.a
        total = a + v + (c.p & 1)
        result = total & 255
        c.p = ((c.p & ~0x41) | int(total > 255) |
               (0x40 if (~(a ^ v) & (a ^ result) & 128) else 0))
        c.a = result
        nz(c, c.a)
    elif op == 0x85:
        mem[zp(arg)] = c.a
    elif op == 0x62:
        c.a = 0
    elif op == 0x60:
        c.sp = (c.sp + 1) & 255
        lo = mem[0x2100 | c.sp]
        c.sp = (c.sp + 1) & 255
        hi = mem[0x2100 | c.sp]
        c.pc = ((lo | (hi << 8)) + 1) & 65535
    elif op == 0xa0:
        c.y = arg
        nz(c, c.y)
    elif op == 0x82:
        c.x = 0
    elif op == 0xbd:
        c.a = mem[(arg + c.x) & 65535]
        nz(c, c.a)
    elif op == 0x9d:
        mem[(arg + c.x) & 65535] = c.a
    elif op == 0xe8:
        c.x = (c.x + 1) & 255
        nz(c, c.x)
    elif op == 0x88:
        c.y = (c.y - 1) & 255
        nz(c, c.y)
    elif op == 0x44:
        ret = (c.pc - 1) & 65535
        mem[0x2100 | c.sp] = ret >> 8
        c.sp = (c.sp - 1) & 255
        mem[0x2100 | c.sp] = ret & 255
        c.sp = (c.sp - 1) & 255
        c.pc = target
    elif op == 0x5a:
        mem[0x2100 | c.sp] = c.y
        c.sp = (c.sp - 1) & 255
    elif op == 0xce:
        mem[arg] = (mem[arg] - 1) & 255
        nz(c, mem[arg])
    elif op == 0xa8:
        c.y = c.a
        nz(c, c.y)
    elif op == 0x48:
        mem[0x2100 | c.sp] = c.a
        c.sp = (c.sp - 1) & 255
    elif op == 0x68:
        c.sp = (c.sp + 1) & 255
        c.a = mem[0x2100 | c.sp]
        nz(c, c.a)
    elif op == 0x7a:
        c.sp = (c.sp + 1) & 255
        c.y = mem[0x2100 | c.sp]
        nz(c, c.y)
    elif op == 0xc9:
        c.p = (c.p & ~1) | int(c.a >= arg)
        nz(c, (c.a - arg) & 255)
    elif op in (0xb1, 0x91):
        ptr = mem[zp(arg)] | (mem[zp(arg + 1)] << 8)
        addr = (ptr + c.y) & 65535
        if op == 0xb1:
            c.a = mem[addr]
            nz(c, c.a)
        else:
            mem[addr] = c.a
    elif op in (0x0d, 0x2d):
        c.a = (c.a | mem[arg]) if op == 0x0d else (c.a & mem[arg])
        nz(c, c.a)
    elif op == 0x3a:
        c.a = (c.a - 1) & 255
        nz(c, c.a)
    elif op in (0xad, 0xa5):
        c.a = mem[arg if op == 0xad else zp(arg)]
        nz(c, c.a)
    elif op == 0x0a:
        c.p = (c.p & ~1) | (c.a >> 7)
        c.a = (c.a << 1) & 255
        nz(c, c.a)
    elif op == 0xaa:
        c.x = c.a
        nz(c, c.x)
    elif op in (0xee, 0xe6):
        addr = arg if op == 0xee else zp(arg)
        mem[addr] = (mem[addr] + 1) & 255
        nz(c, mem[addr])
    elif op == 0xda:
        mem[0x2100 | c.sp] = c.x
        c.sp = (c.sp - 1) & 255
    elif op == 0x64:
        mem[zp(arg)] = 0
    elif op == 0xae:
        c.x = mem[arg]
        nz(c, c.x)
    elif op == 0xca:
        c.x = (c.x - 1) & 255
        nz(c, c.x)
    elif op in (0x06, 0x26):
        addr = zp(arg)
        v = mem[addr]
        carry = c.p & 1
        c.p = (c.p & ~1) | (v >> 7)
        mem[addr] = ((v << 1) | (carry if op == 0x26 else 0)) & 255
        nz(c, mem[addr])
    elif op == 0xfa:
        c.sp = (c.sp + 1) & 255
        c.x = mem[0x2100 | c.sp]
        nz(c, c.x)
    elif op == 0xa9:
        c.a = arg
        nz(c, c.a)
    elif op == 0x8d:
        mem[arg] = c.a
        if arg in (2, 3):
            cycles += 1  # VDC register writes incur the I/O wait.
    elif op == 0x20:
        ret = (c.pc - 1) & 65535
        mem[0x2100 | c.sp] = ret >> 8
        c.sp = (c.sp - 1) & 255
        mem[0x2100 | c.sp] = ret & 255
        c.sp = (c.sp - 1) & 255
        c.pc = arg
    elif op == 0x9c:
        mem[arg] = 0
    else:
        raise ValueError("BRK is not a supported step")
    return cycles

SHIM = r"""
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
typedef struct { uint16_t pc; uint8_t a,x,y,p,sp; } TheronV1ColdCpu;
typedef struct { uint8_t mem[65536]; uint8_t mpr[8]; } TheronV1SceneColdMappedBus;
typedef int TheronV1LoadedEntryResult;
enum { THERON_LOADED_ENTRY_INVALID=-1, THERON_LOADED_ENTRY_STEP=1 };
static bool theron_v1_scene_cold_bus_read(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v) { *v=b->mem[a]; return true; }
static unsigned write_count;
static uint16_t write_address;
static uint8_t write_value;
unsigned last_write(uint16_t *address,uint8_t *value) {
*address=write_address; *value=write_value; return write_count;
}
static bool theron_v1_scene_cold_bus_write(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v) {
++write_count; write_address=a; write_value=v; b->mem[a]=v; return true;
}
static bool loaded_loop_mapping(TheronV1SceneColdMappedBus *b) { return b!=0; }
static bool loaded_cd_code_matches(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *p,unsigned n) { return !memcmp(b->mem+a,p,n); }
static bool dir_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t ret) {
return b->mem[0x2100u|(uint8_t)(sp+off+1)]==(uint8_t)ret && b->mem[0x2100u|(uint8_t)(sp+off+2)]==(uint8_t)(ret>>8);
}
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v) {
if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c->sp),v)) return false;
--c->sp; return true;
}
static bool loaded_loop_outer(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t base) {
(void)base; return dir_frame(b,sp,off,0x7777);
}
"""

def extract(src, name):
    m = re.search(r"static (?:void|bool|TheronV1LoadedEntryResult) " + name + r"\([^;{}]*\)\s*\{", src)
    if not m:
        raise ValueError(f"missing C function {name}")
    start = src.index("{", m.start())
    depth, end = 1, start + 1
    while depth and end < len(src):
        depth += (src[end] == "{") - (src[end] == "}")
        end += 1
    if depth:
        raise ValueError(f"unterminated function {name}")
    return src[m.start():end]

def compile_owner(source, work, cc):
    names = ("nz", "compare", "adc", "dir_pop", "loaded_loop_list_scan",
             "loaded_loop_list_copy_fields", "loaded_loop_list_service_call",
             "loaded_item_list_frame", "loaded_item_service_prefix", "loaded_item_service_loop",
             "loaded_item_return", "loaded_loop_list_stream_call", "loaded_loop_list_stream",
             )
    if "static TheronV1LoadedEntryResult loaded_loop_list_graphics_call(" in source:
        names += ("loaded_loop_list_graphics_call",)
    else:
        names += ()
    if "static TheronV1LoadedEntryResult loaded_loop_list_graphics_record(" in source:
        names += ("loaded_loop_list_graphics_record",)
    if "static TheronV1LoadedEntryResult loaded_loop_list_graphics_delay_call(" in source:
        names += ("loaded_item_graphics_frame", "loaded_loop_list_graphics_delay_call")
    if "static TheronV1LoadedEntryResult loaded_loop_list_graphics_upload(" in source:
        names += ("loaded_loop_list_graphics_upload",)
    if "static TheronV1LoadedEntryResult loaded_loop_list_graphics_row(" in source:
        names += ("loaded_loop_list_graphics_row", "loaded_loop_list_graphics_row_call")
    code = SHIM + "\n".join(extract(source, n) for n in names)
    code += """
int step(uint8_t *mem,TheronV1ColdCpu *cpu,unsigned *cycles,int jp,int owner) {
write_count=0; write_address=0; write_value=0;
TheronV1SceneColdMappedBus bus;
memcpy(bus.mem,mem,65536);
uint8_t mpr[8]={0xff,0xf8,0x80,0x68,0x84,0x85,0x86,0};
memcpy(bus.mpr,mpr,8);
TheronV1SceneColdMappedBus *b=&bus;
int result;
if (owner == 13) result=GRAPHICS_UPLOAD;
else if (owner == 11) result=GRAPHICS_ROW;
else if (owner == 12) result=GRAPHICS_ROW_CALL;
else if (owner == 9) result=GRAPHICS_RECORD;
else if (owner == 10) result=GRAPHICS_DELAY;
else if (owner == 8) result=GRAPHICS_CALL;
else if (owner == 5) result=loaded_item_return(b,cpu,cycles);
else if (owner == 6) result=loaded_loop_list_stream_call(b,cpu,cycles,jp!=0);
else if (owner == 7) result=loaded_loop_list_stream(b,cpu,cycles,jp!=0);
else if (owner == 3) result=loaded_item_service_prefix(b,cpu,cycles);
else if (owner == 4) result=loaded_item_service_loop(b,cpu,cycles);
else if (owner == 2) result=loaded_loop_list_service_call(b,cpu,cycles,jp!=0);
else if (owner == 1) result=loaded_loop_list_copy_fields(b,cpu,cycles,jp!=0);
else result=loaded_loop_list_scan(b,cpu,cycles,jp!=0);
memcpy(mem,bus.mem,65536);
return result;

}
"""
    code = code.replace("GRAPHICS_UPLOAD", "loaded_loop_list_graphics_upload(b,cpu,cycles,jp!=0)"
                        if "loaded_loop_list_graphics_upload" in names else "-1")
    code = code.replace("GRAPHICS_ROW_CALL", "loaded_loop_list_graphics_row_call(b,cpu,cycles,jp!=0)"
                        if "loaded_loop_list_graphics_row_call" in names else "-1")
    code = code.replace("GRAPHICS_ROW", "loaded_loop_list_graphics_row(b,cpu,cycles,jp!=0)"
                        if "loaded_loop_list_graphics_row" in names else "-1")
    code = code.replace("GRAPHICS_RECORD", "loaded_loop_list_graphics_record(b,cpu,cycles,jp!=0)"
                        if "loaded_loop_list_graphics_record" in names else "-1")
    code = code.replace("GRAPHICS_DELAY", "loaded_loop_list_graphics_delay_call(b,cpu,cycles,jp!=0)"
                        if "loaded_loop_list_graphics_delay_call" in names else "-1")
    code = code.replace("GRAPHICS_CALL", "loaded_loop_list_graphics_call(b,cpu,cycles,jp!=0)"
                        if "loaded_loop_list_graphics_call" in names else "-1")
    if sys.platform == "darwin":
        flags, ext = ["-dynamiclib"], ".dylib"
    elif sys.platform.startswith("linux"):
        flags, ext = ["-shared", "-fPIC"], ".so"
    else:
        raise ValueError("supported compiler platforms are Linux and macOS")
    lib = Path(work) / ("owner" + ext)
    command = shlex.split(cc) + ["-O2", "-x", "c", "-"] + flags + ["-o", str(lib)]
    env = os.environ.copy()
    env["TMPDIR"] = str(work)
    subprocess.run(command, input=code, text=True, env=env, check=True)
    dll = C.CDLL(str(lib))
    dll.step.argtypes = [C.POINTER(C.c_uint8), C.POINTER(CPU),
                         C.POINTER(C.c_uint), C.c_int, C.c_int]
    dll.step.restype = C.c_int
    dll.last_write.argtypes = [C.POINTER(C.c_uint16), C.POINTER(C.c_uint8)]
    dll.last_write.restype = C.c_uint
    return dll

def frame(mem, sp, off, value):
    mem[0x2100 | ((sp + off + 1) & 255)] = value & 255
    mem[0x2100 | ((sp + off + 2) & 255)] = value >> 8

def verify(dll, track, edition, owners, steps):
    jp = edition == "jp"
    # This bank is read directly from the authenticated raw sectors into RAM.
    start = 0x1f3800 + (224 if jp else 225) * 2048
    bank = bytes(track[(u // 2048) * 2352 + 16 + u % 2048]
                 for u in range(start, start + 8192))
    image = bytearray(65536)
    image[0x4000:0x6000] = bank
    rng = random.Random(0x6280)
    for owner in owners:
        if owner == "scan":
            base = 0x5df3 if jp else 0x5d71
            spans = [(base - 12, base + 14)]
        elif owner == "copy-fields":
            base = 0x5c77 if jp else 0x5bf5
            spans = [(base, base + 17)]
        elif owner == "service-call":
            base = 0x5cae if jp else 0x5c2c
            spans = [(base, base + 8)]
        elif owner == "item-prefix":
            base = 0x53e8 if jp else 0x536e
            spans = [(base, base + 29)]
        elif owner == "item-loop":
            base = 0x5405 if jp else 0x538b
            spans = [(base, base + 20)]
        elif owner == "item-return":
            base = 0x5471 if jp else 0x53f7
            spans = [(base, base + 11)]
        elif owner == "stream-call":
            base = 0x5cd1 if jp else 0x5c4f
            spans = [(base, base + 9)]
        elif owner == "graphics-record":
            base = 0x54b3 if jp else 0x5439
            spans = [(base, base + 60)]
        elif owner == "graphics-row":
            base = 0x54f4 if jp else 0x547a
            spans = [(base, base + 8)]
        elif owner == "graphics-row-call":
            base = 0x54fc if jp else 0x5482
            spans = [(base, base + 10)]
        elif owner == "graphics-upload":
            base = 0x53d8 if jp else 0x535e
            spans = [(base, base + 16)]
        elif owner == "graphics-delay":
            base = 0x54ef if jp else 0x5475
            spans = [(base, base + 5)]
        elif owner == "graphics-call":
            base = 0x5cda if jp else 0x5c58
            spans = [(base, base + 17)]
        else:
            base = 0x5ceb if jp else 0x5c69
            spans = [(base, base + 35)]
        owner_id = {"scan": 0, "copy-fields": 1, "service-call": 2,
                    "item-prefix": 3, "item-loop": 4, "item-return": 5,
                    "stream-call": 6, "stream": 7, "graphics-call": 8,
                    "graphics-record": 9, "graphics-delay": 10,
                    "graphics-row": 11, "graphics-row-call": 12, "graphics-upload": 13}[owner]
        pcs = []
        for begin, end in spans:
            pc = begin
            while pc < end:
                op, _, size, _, _, target = decode(image, pc)
                if (target is not None and not (op == 0x44 and
                        ((owner == "stream-call" and target == base + 26) or
                         (owner == "graphics-record" and target == base - 12) or
                         (owner == "graphics-row" and target == base + 8))) and not
                    (owner == "graphics-row" and op == 0xd0 and target == base - 5) and
                    not any(a <= target < b for a,b in spans)):
                    raise ValueError(f"branch outside checked region: {target:04x}")
                if op != 0:
                    pcs.append(pc)
                pc += size
            if pc != end:
                raise ValueError("instruction crosses checked region")
        for i in range(steps):
            # Vary architectural inputs, not game data. For scan, the pointer
            # selects bytes within the authenticated bank.
            mem = image.copy()
            sp = rng.randrange(256)
            pc = pcs[i % len(pcs)]
            if owner == "scan":
                frame(mem, sp, 0, 0x5c67 if jp else 0x5be5)
                frame(mem, sp, 5, 0x59e2 if jp else 0x5960)
                frame(mem, sp, 7, 0x578a if jp else 0x5710)
                frame(mem, sp, 13, 0x7777)
                ptr = base - 12
                mem[0x201a], mem[0x201b] = ptr & 255, ptr >> 8
                mem[0x2009] = (1, 2, 255, 0)[i % 4]
            elif owner == "item-return":
                frame(mem, sp, 0, 0x5cb5 if jp else 0x5c33)
                frame(mem, sp, 2, 0x5c56 if jp else 0x5bd4)
                frame(mem, sp, 5, 0x59e2 if jp else 0x5960)
                frame(mem, sp, 7, 0x578a if jp else 0x5710)
                frame(mem, sp, 13, 0x7777)
                mem[0x2004], mem[0x2005] = rng.randrange(256), rng.randrange(256)
            elif owner == "graphics-upload":
                frame(mem, sp, 0, 0x5505 if jp else 0x548b)
                frame(mem, sp, 3, 0x54f5 if jp else 0x547b)
                frame(mem, sp, 7, 0x5ce5 if jp else 0x5c63)
                frame(mem, sp, 10, 0x5c56 if jp else 0x5bd4)
                frame(mem, sp, 13, 0x59e2 if jp else 0x5960)
                frame(mem, sp, 15, 0x578a if jp else 0x5710)
                frame(mem, sp, 21, 0x7777)
                ptr = 0x60f0 if i % 2 else 0x7000
                mem[0x2004], mem[0x2005] = ptr & 255, ptr >> 8
                for addr in range(ptr, ptr+256):
                    mem[addr] = rng.randrange(256)
                mem[2], mem[3] = rng.randrange(256), rng.randrange(256)
            elif owner in ("graphics-row", "graphics-row-call"):
                off = pc - base
                if owner == "graphics-row":
                    depth = 2 if off in (0, 2) else 1 if off == 3 else 0
                    frame(mem, sp, depth, 0x5ce5 if jp else 0x5c63)
                    start_depth = depth+3
                else:
                    depth = 0 if off == 0 else 1
                    frame(mem, sp, depth, 0x54f5 if jp else 0x547b)
                    frame(mem, sp, depth+4, 0x5ce5 if jp else 0x5c63)
                    start_depth = depth+7
                frame(mem, sp, start_depth, 0x5c56 if jp else 0x5bd4)
                frame(mem, sp, start_depth+3, 0x59e2 if jp else 0x5960)
                frame(mem, sp, start_depth+5, 0x578a if jp else 0x5710)
                frame(mem, sp, start_depth+11, 0x7777)
                for j in range(depth):
                    mem[0x2100 | ((sp+j+1) & 255)] = rng.randrange(256)
                mem[0x205a] = rng.randrange(256)
            elif owner in ("graphics-record", "graphics-delay", "graphics-row", "graphics-row-call"):
                off = pc - base
                depth = (0 if owner == "graphics-record" or off == 0 else
                         1 if off == 1 else 2)
                frame(mem, sp, depth, 0x5ce5 if jp else 0x5c63)
                start_depth = depth + 3
                frame(mem, sp, start_depth, 0x5c56 if jp else 0x5bd4)
                frame(mem, sp, start_depth+3, 0x59e2 if jp else 0x5960)
                frame(mem, sp, start_depth+5, 0x578a if jp else 0x5710)
                frame(mem, sp, start_depth+11, 0x7777)
                for j in range(depth):
                    mem[0x2100 | ((sp+j+1) & 255)] = rng.randrange(256)
                mem[0x4fb8] = rng.randrange(256)
                for addr in range(0x4fb9, 0x50b9):
                    mem[addr] = 0 if i % 4 == 0 else rng.randrange(256)
                ptr = 0x60f0 if i % 2 else 0x7000
                mem[0x2004], mem[0x2005] = ptr & 255, ptr >> 8
                for addr in range(ptr, ptr+256):
                    mem[addr] = rng.randrange(256)
            elif owner == "graphics-call":
                depth = 1 if 4 <= pc-base <= 12 else 0
                frame(mem, sp, depth, 0x5c56 if jp else 0x5bd4)
                frame(mem, sp, depth+3, 0x59e2 if jp else 0x5960)
                frame(mem, sp, depth+5, 0x578a if jp else 0x5710)
                frame(mem, sp, depth+11, 0x7777)
                if depth:
                    mem[0x2100 | ((sp+1) & 255)] = rng.randrange(256)
                mem[0x4fd4] = rng.randrange(256)
            elif owner in ("stream-call", "stream"):
                off = pc - base
                if owner == "stream-call":
                    depth = 1 if off in (1, 5) else 2 if off in (2, 4) else 0
                    frame(mem, sp, depth, 0x5c56 if jp else 0x5bd4)
                    frame(mem, sp, depth+3, 0x59e2 if jp else 0x5960)
                    frame(mem, sp, depth+5, 0x578a if jp else 0x5710)
                    frame(mem, sp, depth+11, 0x7777)
                else:
                    depth = 1 if 16 < off <= 30 else 0
                    frame(mem, sp, depth, 0x5cd4 if jp else 0x5c52)
                    frame(mem, sp, depth+4, 0x5c56 if jp else 0x5bd4)
                    frame(mem, sp, depth+7, 0x59e2 if jp else 0x5960)
                    frame(mem, sp, depth+9, 0x578a if jp else 0x5710)
                    frame(mem, sp, depth+15, 0x7777)
                    mem[base+21] = (0x0d, 0x2d)[i % 2]
                # A non-code test buffer exercises indirect addressing and page crossings.
                ptr = 0x60f0 if i % 2 else 0x7000
                mem[0x2004], mem[0x2005] = ptr & 255, ptr >> 8
                for addr in range(ptr, ptr+256):
                    mem[addr] = rng.randrange(256)
                mem[0x5ca6 if jp else 0x5c24] = rng.randrange(256)
                if depth:
                    mem[0x2100 | ((sp+1) & 255)] = rng.randrange(256)
            elif owner in ("item-prefix", "item-loop"):
                depth = (1 if pc >= base + 22 else 0) if owner == "item-prefix" else 1
                frame(mem, sp, depth, 0x5cb5 if jp else 0x5c33)
                frame(mem, sp, depth+2, 0x5c56 if jp else 0x5bd4)
                frame(mem, sp, depth+5, 0x59e2 if jp else 0x5960)
                frame(mem, sp, depth+7, 0x578a if jp else 0x5710)
                frame(mem, sp, depth+13, 0x7777)
                if depth:
                    mem[0x2100 | ((sp+1) & 255)] = rng.randrange(256)
                # Vary source operands, without changing code or caller frames.
                for addr in (0x200e, 0x200f, 0x4fb8, 0x4fd5, 0x4fd6, 0x4f8d, 0x4f8e):
                    mem[addr] = rng.randrange(256)
            else:
                frame(mem, sp, 0, (0x5c56 if jp else 0x5bd4) if owner == "service-call"
                      else (0x5c53 if jp else 0x5bd1))
                frame(mem, sp, 3, 0x59e2 if jp else 0x5960)
                frame(mem, sp, 5, 0x578a if jp else 0x5710)
                frame(mem, sp, 11, 0x7777)
            expected = mem.copy()
            a = (image[(base - 12 + i % 26) & 65535]
                 if owner == "scan" and i % 2 == 0 else rng.randrange(256))
            cpu = CPU(pc, a, rng.randrange(256), rng.randrange(256),
                      rng.randrange(256) & ~0x28, sp)
            ref = CPU.from_buffer_copy(cpu)
            cycles = C.c_uint(999)
            wanted = reference(expected, ref)
            buf = (C.c_uint8 * 65536).from_buffer(mem)
            result = dll.step(buf, C.byref(cpu), C.byref(cycles), jp, owner_id)
            if owner == "graphics-upload":
                addr, value = C.c_uint16(), C.c_uint8()
                count = dll.last_write(C.byref(addr), C.byref(value))
                op, _, _, _, arg, _ = decode(image, pc)
                if op == 0x8d:
                    if (count, addr.value, value.value) != (1, arg, cpu.a):
                        raise AssertionError(f"{edition}/{owner}: incorrect VDC write at {pc:04x}")
                elif count:
                    raise AssertionError(f"{edition}/{owner}: unexpected write at {pc:04x}")
            if result != 1 or state(cpu) != state(ref) or cycles.value != wanted or mem != expected:
                raise AssertionError(f"{edition}/{owner} step {i} at {pc:04x}: "
                                     f"{state(cpu)} vs {state(ref)}, cycles {cycles.value}/{wanted}, result {result}")
        # A corrupt source byte or return frame must fail without changing
        # architectural state, memory, or the cycle output.
        sp = 0xe0
        guarded = image.copy()
        if owner == "scan":
            frames = [(0, 0x5c67 if jp else 0x5be5),
                      (5, 0x59e2 if jp else 0x5960),
                      (7, 0x578a if jp else 0x5710), (13, 0x7777)]
        elif owner == "item-return":
            frames = [(0, 0x5cb5 if jp else 0x5c33), (2, 0x5c56 if jp else 0x5bd4),
                      (5, 0x59e2 if jp else 0x5960), (7, 0x578a if jp else 0x5710), (13, 0x7777)]
        elif owner == "graphics-upload":
            frames = [(0, 0x5505 if jp else 0x548b), (3, 0x54f5 if jp else 0x547b),
                      (7, 0x5ce5 if jp else 0x5c63), (10, 0x5c56 if jp else 0x5bd4),
                      (13, 0x59e2 if jp else 0x5960), (15, 0x578a if jp else 0x5710), (21, 0x7777)]
        elif owner == "graphics-row":
            frames = [(0, 0x5ce5 if jp else 0x5c63), (3, 0x5c56 if jp else 0x5bd4),
                      (6, 0x59e2 if jp else 0x5960), (8, 0x578a if jp else 0x5710), (14, 0x7777)]
        elif owner == "graphics-row-call":
            frames = [(0, 0x54f5 if jp else 0x547b), (4, 0x5ce5 if jp else 0x5c63),
                      (7, 0x5c56 if jp else 0x5bd4), (10, 0x59e2 if jp else 0x5960),
                      (12, 0x578a if jp else 0x5710), (18, 0x7777)]
        elif owner == "graphics-record":
            frames = [(0, 0x5ce5 if jp else 0x5c63), (3, 0x5c56 if jp else 0x5bd4),
                      (6, 0x59e2 if jp else 0x5960), (8, 0x578a if jp else 0x5710), (14, 0x7777)]
        elif owner == "graphics-delay":
            frames = [(0, 0x5ce5 if jp else 0x5c63), (3, 0x5c56 if jp else 0x5bd4),
                      (6, 0x59e2 if jp else 0x5960), (8, 0x578a if jp else 0x5710), (14, 0x7777)]
        elif owner == "graphics-call":
            frames = [(0, 0x5c56 if jp else 0x5bd4), (3, 0x59e2 if jp else 0x5960),
                      (5, 0x578a if jp else 0x5710), (11, 0x7777)]
        elif owner == "stream-call":
            frames = [(0, 0x5c56 if jp else 0x5bd4), (3, 0x59e2 if jp else 0x5960),
                      (5, 0x578a if jp else 0x5710), (11, 0x7777)]
        elif owner == "stream":
            frames = [(0, 0x5cd4 if jp else 0x5c52), (4, 0x5c56 if jp else 0x5bd4),
                      (7, 0x59e2 if jp else 0x5960), (9, 0x578a if jp else 0x5710), (15, 0x7777)]
        elif owner in ("item-prefix", "item-loop"):
            depth = 0 if owner == "item-prefix" else 1
            frames = [(depth, 0x5cb5 if jp else 0x5c33),
                      (depth+2, 0x5c56 if jp else 0x5bd4),
                      (depth+5, 0x59e2 if jp else 0x5960),
                      (depth+7, 0x578a if jp else 0x5710), (depth+13, 0x7777)]
        else:
            frames = [(0, (0x5c56 if jp else 0x5bd4) if owner == "service-call"
                       else (0x5c53 if jp else 0x5bd1)),
                      (3, 0x59e2 if jp else 0x5960),
                      (5, 0x578a if jp else 0x5710), (11, 0x7777)]
        for off, value in frames:
            frame(guarded, sp, off, value)
        addresses = [a for begin, end in spans for a in range(begin, end)]
        addresses += [0x2100 | ((sp + off + delta) & 255)
                      for off, _ in frames for delta in (1, 2)]
        for address in addresses:
            mem = guarded.copy()
            mem[address] ^= 1
            before = mem.copy()
            cpu = CPU(base, 1, 2, 3, 0, sp)
            original = state(cpu)
            cycles = C.c_uint(999)
            result = dll.step((C.c_uint8 * 65536).from_buffer(mem), C.byref(cpu),
                              C.byref(cycles), jp, owner_id)
            if result != -1 or state(cpu) != original or cycles.value != 999 or mem != before:
                raise AssertionError(f"{edition}/{owner}: failed to reject corruption at {address:04x}")
        for flag in (0x08, 0x20):
            mem = guarded.copy()
            cpu = CPU(base, 1, 2, 3, flag, sp)
            original = state(cpu)
            cycles = C.c_uint(999)
            result = dll.step((C.c_uint8 * 65536).from_buffer(mem), C.byref(cpu),
                              C.byref(cycles), jp, owner_id)
            if result != -1 or state(cpu) != original or cycles.value != 999 or mem != guarded:
                raise AssertionError(f"{edition}/{owner}: failed to reject P={flag:02x}")
        # Check the changing saved-register depth on every unwind instruction.
        unwind_checks = 0
        if owner in ("stream-call", "stream", "graphics-call", "graphics-record", "graphics-delay", "graphics-row", "graphics-row-call", "graphics-upload"):
            for pc in pcs:
                off = pc - base
                if owner == "stream-call":
                    depth = 1 if off in (1, 5) else 2 if off in (2, 4) else 0
                    chain = [(depth, 0x5c56 if jp else 0x5bd4),
                             (depth+3, 0x59e2 if jp else 0x5960),
                             (depth+5, 0x578a if jp else 0x5710), (depth+11, 0x7777)]
                elif owner == "graphics-upload":
                    chain = [(0, 0x5505 if jp else 0x548b), (3, 0x54f5 if jp else 0x547b),
                             (7, 0x5ce5 if jp else 0x5c63), (10, 0x5c56 if jp else 0x5bd4),
                             (13, 0x59e2 if jp else 0x5960), (15, 0x578a if jp else 0x5710), (21, 0x7777)]
                elif owner in ("graphics-row", "graphics-row-call"):
                    if owner == "graphics-row":
                        depth = 2 if off in (0, 2) else 1 if off == 3 else 0
                        chain = [(depth, 0x5ce5 if jp else 0x5c63)]
                        d = depth+3
                    else:
                        depth = 0 if off == 0 else 1
                        chain = [(depth, 0x54f5 if jp else 0x547b),
                                 (depth+4, 0x5ce5 if jp else 0x5c63)]
                        d = depth+7
                    chain += [(d, 0x5c56 if jp else 0x5bd4), (d+3, 0x59e2 if jp else 0x5960),
                              (d+5, 0x578a if jp else 0x5710), (d+11, 0x7777)]
                elif owner == "graphics-record":
                    chain = [(0, 0x5ce5 if jp else 0x5c63), (3, 0x5c56 if jp else 0x5bd4),
                             (6, 0x59e2 if jp else 0x5960), (8, 0x578a if jp else 0x5710), (14, 0x7777)]
                elif owner == "graphics-delay":
                    depth = 0 if off == 0 else 1 if off == 1 else 2
                    chain = [(depth, 0x5ce5 if jp else 0x5c63), (depth+3, 0x5c56 if jp else 0x5bd4),
                             (depth+6, 0x59e2 if jp else 0x5960), (depth+8, 0x578a if jp else 0x5710),
                             (depth+14, 0x7777)]
                elif owner == "graphics-call":
                    depth = 1 if 4 <= off <= 12 else 0
                    chain = [(depth, 0x5c56 if jp else 0x5bd4),
                             (depth+3, 0x59e2 if jp else 0x5960),
                             (depth+5, 0x578a if jp else 0x5710), (depth+11, 0x7777)]
                else:
                    depth = 1 if 16 < off <= 30 else 0
                    chain = [(depth, 0x5cd4 if jp else 0x5c52),
                             (depth+4, 0x5c56 if jp else 0x5bd4),
                             (depth+7, 0x59e2 if jp else 0x5960),
                             (depth+9, 0x578a if jp else 0x5710), (depth+15, 0x7777)]
                for off_frame, _ in chain:
                    mem = image.copy()
                    for off_chain, value in chain:
                        frame(mem, sp, off_chain, value)
                    mem[0x2100 | ((sp + off_frame + 1) & 255)] ^= 1
                    before = mem.copy()
                    cpu = CPU(pc, 1, 2, 3, 0, sp)
                    original = state(cpu)
                    cycles = C.c_uint(999)
                    result = dll.step((C.c_uint8 * 65536).from_buffer(mem), C.byref(cpu),
                                      C.byref(cycles), jp, owner_id)
                    if result != -1 or state(cpu) != original or cycles.value != 999 or mem != before:
                        raise AssertionError(f"{edition}/{owner}: failed to reject frame at {pc:04x}")
                    unwind_checks += 1
        if owner == "graphics-upload":
            # Follow two iterations using bytes from the authenticated bank.
            mem = image.copy()
            sp = 0xe0
            for off, value in [(0, 0x5505 if jp else 0x548b), (3, 0x54f5 if jp else 0x547b),
                               (7, 0x5ce5 if jp else 0x5c63), (10, 0x5c56 if jp else 0x5bd4),
                               (13, 0x59e2 if jp else 0x5960), (15, 0x578a if jp else 0x5710), (21, 0x7777)]:
                frame(mem, sp, off, value)
            mem[0x2004], mem[0x2005] = 0, 0x40
            expected = mem.copy()
            cpu = CPU(base, 0, 2, 0, 0, sp)
            ref = CPU.from_buffer_copy(cpu)
            writes = []
            for _ in range(17):
                wanted = reference(expected, ref)
                cycles = C.c_uint(999)
                result = dll.step((C.c_uint8 * 65536).from_buffer(mem), C.byref(cpu),
                                  C.byref(cycles), jp, owner_id)
                addr, value = C.c_uint16(), C.c_uint8()
                count = dll.last_write(C.byref(addr), C.byref(value))
                if count:
                    writes.append((addr.value, value.value))
                if result != 1 or state(cpu) != state(ref) or cycles.value != wanted or mem != expected:
                    raise AssertionError(f"{edition}/{owner}: sequential comparison failed")
            wanted_writes = [(2 + (i & 1), image[0x4000+i]) for i in range(4)]
            if writes != wanted_writes or cpu.pc != (0x5506 if jp else 0x548c):
                raise AssertionError(f"{edition}/{owner}: incorrect ordered VDC stream")
        print(f"{edition}/{owner}: {steps} instruction comparisons and "
              f"{len(addresses) + 2 + unwind_checks} rejection checks passed")

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--track", type=Path, required=True, help="original raw Track 02 BIN")
    parser.add_argument("--edition", choices=TRACK_MD5, required=True)
    parser.add_argument("--source", type=Path,
                        default=Path(__file__).resolve().parents[2] / "src/theron/theron_v1_native_loaded_entry.c")
    parser.add_argument("--owner", choices=("all", "scan", "copy-fields", "service-call", "item-prefix", "item-loop", "item-return", "stream-call", "stream", "graphics-call", "graphics-record", "graphics-delay", "graphics-row", "graphics-row-call", "graphics-upload"), default="all")
    parser.add_argument("--cc", default=os.environ.get("CC", "cc"))
    parser.add_argument("--build-root", type=Path, help="existing parent for a private temporary directory")
    parser.add_argument("--steps", type=int, default=20000)
    args = parser.parse_args()
    if args.steps < 1:
        parser.error("--steps must be positive")
    try:
        if args.track.stat().st_size != TRACK_SIZE[args.edition]:
            parser.error("Track 02 size does not match the pinned original edition")
        track = args.track.read_bytes()
    except OSError as exc:
        parser.error(f"Cannot read Track 02: {exc}")
    if hashlib.md5(track).hexdigest() != TRACK_MD5[args.edition]:
        parser.error("Track 02 does not match the pinned original edition")
    source = args.source.read_text()
    owners = ("scan", "copy-fields", "service-call", "item-prefix", "item-loop", "item-return", "stream-call", "stream", "graphics-call", "graphics-record", "graphics-delay", "graphics-row", "graphics-row-call", "graphics-upload") if args.owner == "all" else (args.owner,)
    with tempfile.TemporaryDirectory(prefix="theron-huc6280-", dir=args.build_root or Path.cwd()) as work:
        dll = compile_owner(source, work, args.cc)
        verify(dll, track, args.edition, owners, args.steps)

if __name__ == "__main__":
    main()
