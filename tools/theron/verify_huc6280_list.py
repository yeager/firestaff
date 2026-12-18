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
OPS = {0x03: ("ST0 #", 2, 4), 0xc2: ("CLY", 1, 2), 0xd1: ("CMP (zp),Y", 2, 7),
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
       0xce: ("DEC abs", 3, 7), 0xa8: ("TAY", 1, 2), 0x49: ("EOR #", 2, 2),
       0x29: ("AND #", 2, 2), 0x4c: ("JMP abs", 3, 4),
       0x69: ("ADC #", 2, 2), 0x7d: ("ADC abs,X", 3, 5), 0xac: ("LDY abs", 3, 5),
       0xef: ("BBS6", 3, 6), 0xcf: ("BBS4", 3, 6), 0x84: ("STY zp", 2, 4), 0x1a: ("INA", 1, 2), 0x22: ("SAX", 1, 3),
       0xa6: ("LDX zp", 2, 4), 0xb2: ("LDA (zp)", 2, 7),
       0x11: ("ORA (zp),Y", 2, 7), 0x8a: ("TXA", 1, 2),
       0x7c: ("JMP (abs,X)", 3, 7), 0x86: ("STX zp", 2, 4),
       0x73: ("TII", 7, 17), 0x92: ("STA (zp)", 2, 7), 0xc5: ("CMP zp", 2, 4),
       0x38: ("SEC", 1, 2), 0xe9: ("SBC #", 2, 2), 0xe0: ("CPX #", 2, 2),
       0xa2: ("LDX #", 2, 2)}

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
    if size == 3 and op not in (0xef, 0xcf):
        arg |= mem[(pc + 2) & 65535] << 8
    target = None
    if op in (0xf0, 0xd0, 0x90, 0x80, 0x44):
        target = (pc + 2 + (arg if arg < 128 else arg - 256)) & 65535
    if op in (0xef, 0xcf):
        rel = mem[(pc + 2) & 65535]
        target = (pc + 3 + (rel if rel < 128 else rel - 256)) & 65535
    return op, name, size, cycles, arg, target

def reference(mem, c):
    op, _, size, cycles, arg, target = decode(mem, c.pc)
    c.pc = (c.pc + size) & 65535
    zp = lambda z: 0x2000 | (z & 255)
    if op == 0x86:
        mem[zp(arg)] = c.x
    elif op == 0x22:
        c.a, c.x = c.x, c.a
    elif op == 0xa6:
        c.x = mem[zp(arg)]
        nz(c, c.x)
    elif op in (0xb2, 0x11):
        ptr = mem[zp(arg)] | (mem[zp(arg+1)] << 8)
        v = mem[(ptr + (c.y if op == 0x11 else 0)) & 65535]
        c.a = (c.a | v) if op == 0x11 else v
        nz(c, c.a)
    elif op == 0x8a:
        c.a = c.x
        nz(c, c.a)
    elif op == 0x7c:
        addr = (arg + c.x) & 65535
        c.pc = mem[addr] | (mem[(addr+1) & 65535] << 8)
    elif op == 0x84:
        mem[zp(arg)] = c.y
    elif op == 0x1a:
        c.a = (c.a + 1) & 255
        nz(c, c.a)
    elif op in (0xef, 0xcf):
        if mem[zp(arg)] & (1 << (6 if op == 0xef else 4)):
            c.pc = target
            cycles += 2
    elif op == 0x03:
        mem[0] = arg
    elif op == 0xc2:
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
    elif op in (0x65, 0x6d, 0x69, 0x7d):
        v = (mem[zp(arg)] if op == 0x65 else mem[arg] if op == 0x6d
             else arg if op == 0x69 else mem[(arg+c.x) & 65535])
        a = c.a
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
    elif op == 0x29:
        c.a &= arg
        nz(c, c.a)
    elif op == 0x4c:
        c.pc = arg
    elif op == 0x49:
        c.a ^= arg
        nz(c, c.a)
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
    elif op == 0xac:
        c.y = mem[arg]
        nz(c, c.y)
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
    elif op == 0xa2:
        c.x=arg; nz(c,c.x)
    elif op in (0xc5,0xe0):
        a,v=(c.a,mem[zp(arg)]) if op==0xc5 else (c.x,arg)
        c.p=(c.p&~1)|int(a>=v); nz(c,(a-v)&255)
    elif op == 0x38:
        c.p |= 1
    elif op == 0xe9:
        a=c.a; total=a+(arg^255)+(c.p&1); result=total&255
        c.p=(c.p&~0x41)|int(total>255)|(0x40 if ((a^arg)&(a^result)&128) else 0)
        c.a=result; nz(c,result)
    elif op == 0x92:
        ptr=mem[zp(arg)] | (mem[zp(arg+1)]<<8)
        mem[ptr]=c.a
    elif op == 0x73:
        at=(c.pc-7)&65535
        src=mem[at+1] | (mem[at+2]<<8)
        dst=mem[at+3] | (mem[at+4]<<8)
        count=mem[at+5] | (mem[at+6]<<8)
        count=count or 65536
        for i in range(count):
            mem[(dst+i)&65535]=mem[(src+i)&65535]
        cycles+=6*count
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
typedef struct { uint8_t mem[65536]; uint8_t mpr[8]; bool bound; } TheronV1SceneColdMappedBus;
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
static bool loaded_item_graphics_frame(TheronV1SceneColdMappedBus *,uint8_t,unsigned,bool);
static bool loaded_loop_mapping(TheronV1SceneColdMappedBus *b) { return b!=0; }
static bool loaded_cd_code_matches(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *p,unsigned n) { return !memcmp(b->mem+a,p,n); }
static bool dir_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t ret) {
return b->mem[0x2100u|(uint8_t)(sp+off+1)]==(uint8_t)ret && b->mem[0x2100u|(uint8_t)(sp+off+2)]==(uint8_t)(ret>>8);
}
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v) {
if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c->sp),v)) return false;
--c->sp; return true;
}
static bool theron_v1_native_stage_root_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off) {
while (off<240u) {
    if ((uint8_t)(sp+off)==0xffu || dir_frame(b,sp,off,0x401d)) return true;
    if (dir_frame(b,sp,off,0x42bc)) {
        if (!dir_frame(b,sp,off+2u,0x429c)) return false;
        off+=6u;
    } else if (dir_frame(b,sp,off,0x42c9)) off+=4u;
    else return false;
}
return false;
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
    if "static bool loaded_item_selected_service_frame(" in source:
        names = ("loaded_item_selected_service_frame",) + names
    if "static bool loaded_loop_list_parent(" in source:
        names += ("loaded_loop_list_parent",)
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
    if "static TheronV1LoadedEntryResult loaded_loop_list_toggle_call(" in source:
        names += ("loaded_loop_list_toggle_call", "loaded_loop_list_toggle")
    if "static TheronV1LoadedEntryResult loaded_loop_list_toggle_result(" in source:
        names += ("loaded_loop_list_toggle_result", "loaded_loop_list_toggle_wait")
    if "static TheronV1LoadedEntryResult loaded_loop_toggle_service(" in source:
        names += ("loaded_loop_toggle_service", "loaded_loop_list_dispatch_tail", "loaded_loop_list_service_resume")
    if "static TheronV1LoadedEntryResult loaded_loop_list_flag_test(" in source:
        names += ("loaded_loop_list_flag_test", "loaded_loop_list_choice")
    if "static TheronV1LoadedEntryResult loaded_loop_selected_dispatch(" in source:
        names += ("loaded_loop_selected_service_call", "loaded_loop_selected_dispatch",
                  "loaded_loop_selected_record_call", "loaded_loop_selected_record_read",
                  "loaded_loop_selected_result")
    if "static TheronV1LoadedEntryResult loaded_loop_list_resume(" in source:
        names += ("loaded_loop_list_resume", "loaded_loop_list_swap", "loaded_loop_list_word",
                  "loaded_loop_dispatch")
    if "static TheronV1LoadedEntryResult loaded_loop_resumed_handler(" in source:
        names += ("loaded_loop_resumed_handler",)
    if "static TheronV1LoadedEntryResult loaded_loop_resumed_pair(" in source:
        names += ("loaded_loop_resumed_pair",)
    if "static TheronV1LoadedEntryResult loaded_loop_resumed_gate(" in source:
        names += ("loaded_loop_resumed_gate",)
    if "static TheronV1LoadedEntryResult loaded_loop_nested_advance(" in source:
        names += ("loaded_loop_nested_advance",)
    if "static TheronV1LoadedEntryResult loaded_loop_resumed_index(" in source:
        names += ("loaded_loop_resumed_index",)
    if "static TheronV1LoadedEntryResult loaded_item_advance(" in source:
        names += ("loaded_item_advance",)
    if "static TheronV1LoadedEntryResult loaded_loop_resumed_callback(" in source:
        names += ("loaded_loop_resumed_callback",)
    for name in ("loaded_loop_resumed_delay", "loaded_loop_resumed_vdc", "loaded_loop_resumed_stream"):
        if f"static TheronV1LoadedEntryResult {name}(" in source:
            names += (name,)
    for name in ("loaded_loop_resumed_word_advance", "loaded_loop_resumed_scale"):
        if f"static TheronV1LoadedEntryResult {name}(" in source:
            names += (name,)
    if "static TheronV1LoadedEntryResult loaded_stage_backup_request(" in source:
        names += ("loaded_stage_backup_request",)
    for name in ("loaded_panel_root","loaded_panel_directory_caller"):
        if f"static bool {name}(" in source:
            names += (name,)
    if "static TheronV1LoadedEntryResult loaded_stage_panel_write(" in source:
        names += ("loaded_stage_panel_write",)
    if "static TheronV1LoadedEntryResult loaded_stage_panel_poll(" in source:
        names += ("loaded_stage_panel_poll",)
    if "static TheronV1LoadedEntryResult loaded_stage_panel_directory(" in source:
        names += ("loaded_stage_panel_directory",)
    if "static TheronV1LoadedEntryResult loaded_stage_panel_slots(" in source:
        names += ("loaded_stage_panel_slots",)
    for name in ("loaded_loop_list_choice_adjust","loaded_stage_panel_flags"):
        if f"static TheronV1LoadedEntryResult {name}(" in source:
            names += (name,)
    if "static TheronV1LoadedEntryResult loaded_stage_stream_49bb(" in source:
        names += ("loaded_stage_stream_49bb",)
    code = SHIM + "\n".join(extract(source, n) for n in names)
    if "cpu->pc==0x4316u" in source:
        begin = source.index("    if (b && b->bound && cpu && cycles && cpu->pc==0x4316u")
        end = source.index("\n    if (cpu && b && b->mpr[2]", begin)
        code += chr(10) + "static int stage_jump(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles) {" + chr(10) + source[begin:end] + chr(10) + "return -1;" + chr(10) + "}" + chr(10)
    code += """
int step(uint8_t *mem,TheronV1ColdCpu *cpu,unsigned *cycles,int jp,int owner) {
write_count=0; write_address=0; write_value=0;
TheronV1SceneColdMappedBus bus;
memcpy(bus.mem,mem,65536);
uint8_t mpr[8]={0xff,0xf8,0x80,0x68,0x69,0x6a,0x6b,0};
memcpy(bus.mpr,mpr,8);
if (owner==52 || owner==53 || owner==54) bus.mpr[3]=0x81;
if (owner==54 || owner==56 || owner==58 || owner==59 || owner==60) bus.mpr[4]=0x69;
if (owner==56 || owner==58 || owner==59 || owner==60) bus.mpr[3]=0x81;
bus.bound=true;
TheronV1SceneColdMappedBus *b=&bus;
int result;
if (owner == 60) result=STAGE_PANEL_WRITE;
else if (owner == 59) result=STAGE_STREAM_49BB;
else if (owner == 57) result=CHOICE_ADJUST;
else if (owner == 58) result=STAGE_FLAGS;
else if (owner == 56) result=STAGE_SLOTS;
else if (owner == 54) result=STAGE_DIRECTORY;
else if (owner == 55) result=loaded_loop_list_scan(b,cpu,cycles,jp!=0);
else if (owner == 53) result=STAGE_PANEL;
else if (owner == 52) result=STAGE_REQUEST;
else if (owner == 51) result=STAGE_JUMP;
else if (owner == 49) result=LOOP_WORD_ADVANCE;
else if (owner == 50) result=LOOP_SCALE;
else if (owner == 46) result=LOOP_DELAY;
else if (owner == 47) result=LOOP_VDC;
else if (owner == 48) result=LOOP_STREAM;
else if (owner == 45) result=LOOP_CALLBACK;
else if (owner == 44) result=ITEM_ADVANCE;
else if (owner == 43) result=LOOP_INDEX;
else if (owner == 39) result=LOOP_HANDLER;
else if (owner == 40) result=LOOP_PAIR;
else if (owner == 41) result=LOOP_GATE;
else if (owner == 42) result=LOOP_ADVANCE;
else if (owner == 30) result=LOOP_RESUME;
else if (owner == 31) result=LOOP_HANDLER;
else if (owner == 32) result=LOOP_PAIR;
else if (owner == 33 || owner == 34) result=LOOP_DISPATCH;
else if (owner == 35 || owner == 36) result=LOOP_SWAP;
else if (owner == 37 || owner == 38) result=LOOP_WORD;
else if (owner == 25) result=SELECTED_SERVICE;
else if (owner == 26) result=SELECTED_DISPATCH;
else if (owner == 27) result=SELECTED_CALL;
else if (owner == 28) result=SELECTED_READ;
else if (owner == 29) result=SELECTED_RESULT;
else if (owner == 23) result=LIST_CHOICE;
else if (owner == 24) result=LIST_FLAG_TEST;
else if (owner == 18) result=TOGGLE_SERVICE;
else if (owner == 19) result=DISPATCH_TAIL;
else if (owner == 20 || owner == 21) result=SERVICE_RESUME;
else if (owner == 14) result=TOGGLE_CALL;
else if (owner == 15) result=TOGGLE;
else if (owner == 16) result=TOGGLE_RESULT;
else if (owner == 17) result=TOGGLE_WAIT;
else if (owner == 13) result=GRAPHICS_UPLOAD;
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
    for key, name in (("LOOP_RESUME", "loaded_loop_list_resume"),
                      ("LOOP_HANDLER", "loaded_loop_resumed_handler"),
                      ("LOOP_PAIR", "loaded_loop_resumed_pair"),
                      ("LOOP_SWAP", "loaded_loop_list_swap"),
                      ("LOOP_DISPATCH", "loaded_loop_dispatch")):
        code = code.replace(key, f"{name}(b,cpu,cycles{'' if key=='LOOP_DISPATCH' else ',jp!=0'})" if name in names else "-1")
    for key, name in (("LOOP_INDEX", "loaded_loop_resumed_index"),
                      ("LOOP_GATE", "loaded_loop_resumed_gate"),
                      ("LOOP_ADVANCE", "loaded_loop_nested_advance")):
        code = code.replace(key, f"{name}(b,cpu,cycles,jp!=0)" if name in names else "-1")
    code = code.replace("STAGE_STREAM_49BB", "loaded_stage_stream_49bb(b,cpu,cycles)" if "loaded_stage_stream_49bb" in names else "-1")
    code = code.replace("CHOICE_ADJUST", "loaded_loop_list_choice_adjust(b,cpu,cycles,jp!=0)" if "loaded_loop_list_choice_adjust" in names else "-1")
    code = code.replace("STAGE_PANEL_WRITE", "loaded_stage_panel_write(b,cpu,cycles)" if "loaded_stage_panel_write" in names else "-1")
    code = code.replace("STAGE_FLAGS", "loaded_stage_panel_flags(b,cpu,cycles)" if "loaded_stage_panel_flags" in names else "-1")
    code = code.replace("STAGE_SLOTS", "loaded_stage_panel_slots(b,cpu,cycles)" if "loaded_stage_panel_slots" in names else "-1")
    code = code.replace("STAGE_DIRECTORY", "loaded_stage_panel_directory(b,cpu,cycles)" if "loaded_stage_panel_directory" in names else "-1")
    code = code.replace("STAGE_PANEL", "loaded_stage_panel_poll(b,cpu,cycles)" if "loaded_stage_panel_poll" in names else "-1")
    code = code.replace("STAGE_REQUEST", "loaded_stage_backup_request(b,cpu,cycles)" if "loaded_stage_backup_request" in names else "-1")
    code = code.replace("STAGE_JUMP", "stage_jump(b,cpu,cycles)" if "cpu->pc==0x4316u" in source else "-1")
    for key, name in (("LOOP_WORD_ADVANCE", "loaded_loop_resumed_word_advance"),
                      ("LOOP_SCALE", "loaded_loop_resumed_scale"),
                      ("LOOP_DELAY", "loaded_loop_resumed_delay"),
                      ("LOOP_VDC", "loaded_loop_resumed_vdc"),
                      ("LOOP_STREAM", "loaded_loop_resumed_stream")):
        code = code.replace(key, f"{name}(b,cpu,cycles,jp!=0)" if name in names else "-1")
    code = code.replace("LOOP_CALLBACK", "loaded_loop_resumed_callback(b,cpu,cycles,jp!=0)" if "loaded_loop_resumed_callback" in names else "-1")
    code = code.replace("ITEM_ADVANCE", "loaded_item_advance(b,cpu,cycles)" if "loaded_item_advance" in names else "-1")
    code = code.replace("LOOP_WORD", "loaded_loop_list_word(b,cpu,cycles,jp!=0,owner==38)" if "loaded_loop_list_word" in names else "-1")
    for key, name in (("SELECTED_SERVICE", "loaded_loop_selected_service_call"),
                      ("SELECTED_DISPATCH", "loaded_loop_selected_dispatch"),
                      ("SELECTED_CALL", "loaded_loop_selected_record_call"),
                      ("SELECTED_READ", "loaded_loop_selected_record_read"),
                      ("SELECTED_RESULT", "loaded_loop_selected_result")):
        code = code.replace(key, f"{name}(b,cpu,cycles,jp!=0)" if name in names else "-1")
    for key, name in (("LIST_CHOICE", "loaded_loop_list_choice"),
                      ("LIST_FLAG_TEST", "loaded_loop_list_flag_test")):
        code = code.replace(key, f"{name}(b,cpu,cycles,jp!=0)" if name in names else "-1")
    for key, name, args in (
            ("TOGGLE_SERVICE", "loaded_loop_toggle_service", "b,cpu,cycles,jp!=0"),
            ("DISPATCH_TAIL", "loaded_loop_list_dispatch_tail", "b,cpu,cycles,jp!=0"),
            ("SERVICE_RESUME", "loaded_loop_list_service_resume", "b,cpu,cycles,jp!=0")):
        code = code.replace(key, f"{name}({args})" if name in names else "-1")
    for key, name in (("TOGGLE_CALL", "loaded_loop_list_toggle_call"),
                      ("TOGGLE_RESULT", "loaded_loop_list_toggle_result"),
                      ("TOGGLE_WAIT", "loaded_loop_list_toggle_wait"),
                      ("TOGGLE", "loaded_loop_list_toggle")):
        code = code.replace(key, f"{name}(b,cpu,cycles,jp!=0)" if name in names else "-1")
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

def ef_frames(owner, jp, depth=0, f0=False):
    """The EF branch has a distinct saved return from the F0 branch."""
    if owner == "graphics-call":
        return [(depth, (0x5c9a if jp else 0x5c18) if f0 else (0x5c9f if jp else 0x5c1d)),
                (depth+2, 0x5d10 if jp else 0x5c8e),
                (depth+4, 0x59e5 if jp else 0x5963),
                (depth+6, 0x578a if jp else 0x5710), (depth+12, 0x7777)]
    if owner == "service-call":
        return [(0, 0x5c9f if jp else 0x5c1d), (2, 0x5d10 if jp else 0x5c8e),
                (4, 0x59e5 if jp else 0x5963), (6, 0x578a if jp else 0x5710), (12, 0x7777)]
    if owner == "service-resume":
        return ef_frames("service-call", jp)
    if owner in ("item-prefix", "item-loop", "item-return"):
        return [(depth, 0x5cb5 if jp else 0x5c33)] + [
            (depth+2+off, value) for off, value in ef_frames("service-call", jp)]
    raise ValueError(f"unsupported EF owner {owner}")

def selected_frames(owner, jp, off):
    """Raw saved return words and the outer sentinel for each selected owner."""
    outer = 0x578a if jp else 0x5710
    sentinel = 0x7777
    if owner in ("selected-service", "selected-dispatch"):
        return [(0, outer), (6, sentinel)]
    if owner == "selected-call":
        depth = 0 if off <= 2 else 1 if off <= 5 else 2 if off <= 16 else 1 if off <= 19 else 0
        return [(depth, 0x5a79 if jp else 0x59f7), (depth+2, outer), (depth+8, sentinel)]
    if owner == "selected-read":
        return [(0, 0x5a9d if jp else 0x5a1b), (4, 0x5a79 if jp else 0x59f7),
                (6, outer), (12, sentinel)]
    if owner == "selected-result":
        return [(0, 0x5aac if jp else 0x5a2a), (2, 0x5a79 if jp else 0x59f7),
                (4, outer), (10, sentinel)]
    raise ValueError(owner)

def panel_root_frames(off):
    # Saved stream pointers are data. The intervening JSR words are fixed.
    return [(off,0x432a),(off+2,0x746d),(off+4,0x42bc),
            (off+6,0x429c),(off+8,0x4d60),(off+10,0x401d)]

def resume_frames(owner, jp, off):
    root = 0x7777
    if owner == "loop-resume":
        depth = 4 if off <= 1 else 3 if off <= 4 else 2 if off <= 8 else 3 if off <= 18 else 2 if off <= 19 else 1 if off <= 22 else 0
        return [(depth, root)]
    if owner in ("loop-handler", "loop-handler-second"):
        return [(2, 0x579c if jp else 0x5722), (7, root)]
    if owner == "loop-pair-nested":
        return [(0, 0x5564 if jp else 0x54ea), (2, 0x590d if jp else 0x5893),
                (6, 0x579c if jp else 0x5722), (11, root)]
    if owner == "stage-stream-49bb":
        # Two saved stream-pointer bytes follow the stage call frames.
        return ([(0,0x49bc),(2,0x42bc),(4,0x429c),(8,0x401d)] if off>=0x26 else
                [(0,0x42bc),(2,0x429c),(6,0x401d)])
    if owner == "choice-adjust":
        return [(2,0x578a if jp else 0x5710),(8,0x7777)]
    if owner == "stage-panel-write":
        return panel_root_frames(0)
    if owner == "stage-flags":
        saved=0 if off in (0,7,21) else 1
        caller=(0x7c93 if jp else 0x7c91) if 7<=off<12 else (0x7cdc if jp else 0x7cda)
        return [(saved,caller)]+panel_root_frames(saved+2)
    if owner == "stage-slots":
        return [(0,0x7d51 if jp else 0x7d4f),(2,0x7cd9 if jp else 0x7cd7)]+panel_root_frames(4)
    if owner == "scan-choice":
        return [(0,0x5af0 if jp else 0x5a6e),(4,0x578a if jp else 0x5710),(10,0x7777)]
    if owner == "stage-directory":
        entry, sub = (0x7c80,0x7d21) if jp else (0x7c7e,0x7d1f)
        if entry+off >= sub:
            return [(0,entry+89)]+panel_root_frames(2)
        return panel_root_frames(0)
    if owner == "stage-panel":
        entry, wait = (0x755f,0x754b) if jp else (0x755d,0x7549)
        root = [(0,0x432a),(2,0x746d),(4,0x42bc),(6,0x429c),(8,0x4d60),(10,0x401d)]
        if entry+off < entry:
            return [(0,entry+7)]+[(off+2,value) for off,value in root]
        return root
    if owner == "stage-request":
        pc = (0x7e39 if jp else 0x7e37) + off
        entry, request, helper = (0x7e39,0x7ce3,0x7dbf) if jp else (0x7e37,0x7ce1,0x7dbd)
        if helper <= pc <= helper+25:
            return [(0,request+26),(2,entry+5),(4,0x432a),(6,0xba6c),
                    (8,0x42bc),(10,0x429c),(12,0x4d60)]
        if request <= pc < request+45 or pc in (request+60,request+61):
            return [(0,entry+5),(2,0x432a),(4,0xba6c),(6,0x42bc),(8,0x429c),(10,0x4d60)]
        return [(0,0x432a),(2,0xba6c),(4,0x42bc),(6,0x429c),(8,0x4d60)]
    if owner == "stage-jump":
        return [(0, 0x42bc), (2, 0x429c), (4, 0x4d60)]
    if owner == "loop-word-advance":
        return [(0, 0x550a if jp else 0x5490), (2, 0x54f5 if jp else 0x547b),
                (6, 0x5567 if jp else 0x54ed), (8, 0x590d if jp else 0x5893),
                (12, 0x579c if jp else 0x5722), (17, root)]
    if owner == "loop-scale":
        return [(0, 0x5518 if jp else 0x549e), (2, 0x550a if jp else 0x5490),
                (4, 0x54f5 if jp else 0x547b), (8, 0x5567 if jp else 0x54ed),
                (10, 0x590d if jp else 0x5893), (14, 0x579c if jp else 0x5722), (19, root)]
    if owner in ("loop-delay", "loop-vdc", "loop-stream"):
        if owner == "loop-delay":
            saved = 0 if off == 0 or off >= 13 else 1
            return [(saved, 0x54f5 if jp else 0x547b), (saved+4, 0x5567 if jp else 0x54ed),
                    (saved+6, 0x590d if jp else 0x5893), (saved+10, 0x579c if jp else 0x5722),
                    (saved+15, root)]
        return [(0, (0x5502 if jp else 0x5488) if owner == "loop-vdc" else (0x5505 if jp else 0x548b)),
                (3, 0x54f5 if jp else 0x547b), (7, 0x5567 if jp else 0x54ed),
                (9, 0x590d if jp else 0x5893), (13, 0x579c if jp else 0x5722), (18, root)]
    if owner == "loop-callback":
        saved = 0 if off == 0 or off >= 9 else 1 if off in (1, 8) else 2
        return [(saved, 0x5567 if jp else 0x54ed), (saved+2, 0x590d if jp else 0x5893),
                (saved+6, 0x579c if jp else 0x5722), (saved+11, root)]
    if owner == "item-advance-resumed":
        return [(0, 0x54ee if jp else 0x5474), (2, 0x5567 if jp else 0x54ed),
                (4, 0x590d if jp else 0x5893), (8, 0x579c if jp else 0x5722), (13, root)]
    if owner == "loop-index":
        return [(0, 0x5567 if jp else 0x54ed), (2, 0x590d if jp else 0x5893),
                (6, 0x579c if jp else 0x5722), (11, root)]
    if owner == "loop-gate":
        return [(0, 0x590d if jp else 0x5893), (4, 0x579c if jp else 0x5722), (9, root)]
    if owner == "loop-advance-resumed":
        depth = 2 if off == 0 else 1 if off <= 3 else 0
        return [(depth, 0x579c if jp else 0x5722), (depth+5, root)]
    if owner == "loop-pair":
        return [(0, 0x58de if jp else 0x5864), (4, 0x579c if jp else 0x5722), (9, root)]
    if owner in ("loop-dispatch", "loop-dispatch-resumed"):
        depth = 2 if off >= 0x15 else 1 if off >= 0x12 else 0
        return [(depth, 0x579c if jp else 0x5722), (depth+5, root)] if owner.endswith("resumed") else [
            (depth, 0x575a if jp else 0x56e0), (depth+4, root)]
    if owner in ("loop-swap", "loop-swap-resumed"):
        return [(0, 0x5799 if jp else 0x571f), (5, root)] if owner.endswith("resumed") else [
            (0, 0x5787 if jp else 0x570d), (6, root)]
    if owner in ("loop-word", "loop-word-nested"):
        depth = 2 if owner.endswith("nested") else 0
        frames = [(depth, 0x5795 if jp else 0x571b), (depth+5, root)]
        return ([(0, 0x57c3 if jp else 0x5749)] + frames) if depth else frames
    raise ValueError(owner)

RESUME_OWNERS = ("loop-resume", "loop-handler", "loop-pair", "loop-dispatch",
                 "loop-dispatch-resumed", "loop-swap", "loop-swap-resumed",
                 "loop-word", "loop-word-nested", "loop-handler-second", "loop-pair-nested",
                 "loop-gate", "loop-advance-resumed", "loop-index", "item-advance-resumed", "loop-callback", "loop-delay", "loop-vdc", "loop-stream", "loop-word-advance", "loop-scale", "stage-jump", "stage-request", "stage-panel", "stage-directory", "scan-choice", "stage-slots", "choice-adjust", "stage-flags", "stage-stream-49bb", "stage-panel-write")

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
        if owner in ("stage-request","stage-panel","stage-directory","stage-slots","stage-flags","stage-panel-write"):
            stage_start=start+8192
            image[0x6000:0x8000]=bytes(track[(u//2048)*2352+16+u%2048]
                for u in range(stage_start,stage_start+8192))
        else:
            image[0x6000:0x8000]=bytes(8192)
        label = owner
        f0 = owner.endswith("-f0")
        ef = owner.endswith("-ef") or f0
        if ef:
            owner = owner[:-3]
        if owner in ("scan", "scan-choice"):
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
        elif owner in RESUME_OWNERS:
            bases = {"stage-panel-write":(0x7de5,0x7de3), "stage-stream-49bb":(0x49bb,0x49bb), "choice-adjust":(0x5af6,0x5a74), "stage-flags":(0x75b2,0x75b0), "stage-slots":(0x7d76,0x7d74), "scan-choice":(0x5df3,0x5d71), "loop-resume": (0x578b,0x5711), "loop-handler": (0x58dc,0x5862),
                     "loop-pair": (0x553f,0x54c5), "loop-dispatch": (0x57f8,0x577e),
                     "loop-dispatch-resumed": (0x57f8,0x577e), "loop-swap": (0x57a6,0x572c),
                     "loop-swap-resumed": (0x57a6,0x572c), "loop-word": (0x57b9,0x573f),
                     "loop-word-nested": (0x57db,0x5761),
                     "loop-handler-second": (0x590b,0x5891), "loop-pair-nested": (0x553f,0x54c5),
                     "loop-gate": (0x555d,0x54e3), "loop-advance-resumed": (0x582c,0x57b2),
                     "loop-index": (0x54b3,0x5439), "item-advance-resumed": (0x54a7,0x542d), "loop-callback": (0x54ef,0x5475),
                     "loop-delay": (0x54fc,0x5482), "loop-vdc": (0x551a,0x54a0),
                     "loop-stream": (0x53d8,0x535e),
                     "loop-word-advance": (0x550c,0x5492), "loop-scale": (0x5251,0x5213), "stage-jump": (0x4316,0x4316), "stage-request": (0x7e39,0x7e37), "stage-panel":(0x755f,0x755d), "stage-directory":(0x7c80,0x7c7e)}
            base = bases[owner][0 if jp else 1]
            sizes = {"loop-resume":27, "loop-handler":10, "loop-pair":22,
                     "loop-dispatch":24, "loop-dispatch-resumed":24, "loop-swap":19,
                     "loop-swap-resumed":19, "loop-word":12, "loop-word-nested":29,
                     "loop-handler-second":10, "loop-pair-nested":22, "loop-gate":12,
                     "loop-advance-resumed":19, "loop-index":60, "item-advance-resumed":12, "loop-callback":13, "loop-delay":16, "loop-vdc":15, "loop-stream":16, "loop-word-advance":14, "loop-scale":12, "stage-jump":3, "stage-request":0,"stage-panel":0,"stage-directory":0, "stage-panel-write":42}
            if owner == "stage-stream-49bb":
                spans=[(base,base+22),(0x49e1,0x49e8)]
            elif owner == "choice-adjust":
                spans=[(base,base+78)]
            elif owner == "stage-flags":
                spans=[(base,base+22)]
            elif owner == "stage-slots":
                spans=[(base,base+73)]
            elif owner == "scan-choice":
                spans=[(base-12,base+14)]
            elif owner == "stage-directory":
                sub=0x7d21 if jp else 0x7d1f
                spans=[(base,base+5),(base+88,base+90),(sub,sub+46)]
            elif owner == "stage-panel":
                wait=0x754b if jp else 0x7549
                spans=[(wait,wait+9),(base,base+20),(base+20,base+35),
                       (base+35,base+50),(base+61,base+83)]
            elif owner == "stage-request":
                base=0x7e39 if jp else 0x7e37
                req=0x7ce3 if jp else 0x7ce1
                helper=0x7dbf if jp else 0x7dbd
                spans=[(base,base+18),(req,req+45),(req+60,req+62),(helper,helper+26)]
            else:
                spans = [(base, base+sizes[owner])]
        elif owner == "selected-service":
            base = 0x5a6a if jp else 0x59e8
            spans = [(base, base + 3)]
        elif owner == "selected-dispatch":
            base = 0x5a6d if jp else 0x59eb
            spans = [(base, base + 30)]
        elif owner == "selected-call":
            base = 0x5a95 if jp else 0x5a13
            spans = [(base, base + 25)]
        elif owner == "selected-read":
            base = 0x5aae if jp else 0x5a2c
            spans = [(base, base + 7)]
        elif owner == "selected-result":
            base = 0x5ab5 if jp else 0x5a33
            spans = [(base, base + 10)]
        elif owner == "list-choice":
            base = 0x5ad8 if jp else 0x5a56
            spans = [(base, base + 30)]
        elif owner == "list-flag-test":
            base = 0x5b9d if jp else 0x5b1b
            spans = [(base, base + 18)]
        elif owner == "toggle-service":
            base = 0x5ca7 if jp else 0x5c25
            spans = [(base, base + 15)]
        elif owner == "dispatch-tail":
            base = 0x59e6 if jp else 0x5964
            spans = [(base, base + 45)]
        elif owner in ("service-resume", "service-resume-toggle"):
            base = 0x5cb6 if jp else 0x5c34
            spans = [(base, base + 27)]
        elif owner == "toggle-call":
            base = 0x5d0e if jp else 0x5c8c
            spans = [(base, base + 3)]
        elif owner == "toggle":
            base = 0x5c88 if jp else 0x5c06
            spans = [(base, base + 26)]
        elif owner == "toggle-result":
            base = 0x5d0e if jp else 0x5c8c
            spans = [(base + 3, base + 19)]
        elif owner == "toggle-wait":
            base = 0x5d21 if jp else 0x5c9f
            spans = [(base, base + 17)]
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
                    "graphics-row": 11, "graphics-row-call": 12, "graphics-upload": 13,
                    "toggle-call": 14, "toggle": 15, "toggle-result": 16, "toggle-wait": 17,
                    "toggle-service": 18, "dispatch-tail": 19, "service-resume": 20,
                    "service-resume-toggle": 21, "list-choice": 23, "list-flag-test": 24,
                    "selected-service": 25, "selected-dispatch": 26, "selected-call": 27,
                    "selected-read": 28, "selected-result": 29}.get(owner, -1)
        if owner in RESUME_OWNERS:
            owner_id = {"loop-resume":30, "loop-handler":31, "loop-pair":32,
                        "loop-dispatch":33, "loop-dispatch-resumed":34, "loop-swap":35,
                        "loop-swap-resumed":36, "loop-word":37, "loop-word-nested":38,
                        "loop-handler-second":39, "loop-pair-nested":40, "loop-gate":41,
                        "loop-advance-resumed":42, "loop-index":43, "item-advance-resumed":44, "loop-callback":45,
                        "loop-delay":46, "loop-vdc":47, "loop-stream":48,
                        "loop-word-advance":49, "loop-scale":50, "stage-jump":51, "stage-request":52,"stage-panel":53,"stage-directory":54,"scan-choice":55,"stage-slots":56,"choice-adjust":57,"stage-flags":58,"stage-stream-49bb":59,"stage-panel-write":60}[owner]
        pcs = []
        for begin, end in spans:
            pc = begin
            while pc < end:
                op, _, size, _, _, target = decode(image, pc)
                if (target is not None and not (op == 0x44 and
                        ((owner == "stream-call" and target == base + 26) or
                         (owner == "graphics-record" and target == base - 12) or
                         (owner == "graphics-row" and target == base + 8) or
                         (owner == "graphics-row-call" and target == base + 16) or
                         (owner == "selected-call" and target == base + 32) or
                         (owner == "loop-resume" and target in (base+46, base+27)) or
                         (owner == "loop-word" and target == base+34))) and
                    not (owner == "loop-advance-resumed" and op == 0x80 and target == base-44) and
                    not (owner == "stage-jump" and op == 0x4c and target == 0x40f5) and
                    not (owner == "stage-stream-49bb" and op == 0x20 and target == 0x4f5e) and
                    not (owner == "choice-adjust" and target == base+78) and
                    not (owner == "stage-directory" and ((op == 0xf0 and target == base+88) or
                         (op == 0x44 and target == (0x7d21 if jp else 0x7d1f)) or
                         (op == 0x20 and target in (0xe04e,0xe054,0xe051,0x7d74,0x7d76)))) and
                    not (owner == "stage-panel-write" and op == 0x20 and target == 0xe051) and
                    not (owner == "stage-panel" and ((op == 0x20 and target == 0xe063) or
                         (op == 0xf0 and target == base+61))) and
                    not (owner == "stage-request" and op == 0x20 and target in (0xe04e,0xe054)) and
                    not (owner == "loop-delay" and op == 0x44 and target == base+16) and
                    not (owner == "loop-callback" and ((op == 0x20 and target == 0x4f7a) or
                         (op == 0x44 and target == base+13))) and
                    not (owner == "loop-index" and ((op == 0xd0 and target == base+28) or
                         (op == 0x44 and target == base-12))) and not
                    (owner == "graphics-row" and op == 0xd0 and target == base - 5) and
                    not (owner == "list-choice" and ((op == 0xd0 and target in (base+10,base+88)) or
                         (op == 0x4c and target == (0x59fa if jp else 0x5978)) or
                         (op == 0x20 and target in ((0x5b9d,0x5b74,0x5b86,0x5df3) if jp else
                                                      (0x5b1b,0x5af2,0x5b04,0x5d71))))) and
                    not (owner == "toggle-result" and op == 0xf0 and target == base) and
                    not (owner == "dispatch-tail" and
                         ((op == 0xf0 and target in (base-3, base+132)) or
                          (op == 0xd0 and target == base+45))) and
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
            elif owner == "stage-stream-49bb":
                frames=resume_frames(owner,jp,pc-base)
                for off,value in frames: frame(mem,sp,off,value)
                ptr=0x5000 if i%2 else 0x50f0
                mem[0x201c],mem[0x201d]=ptr&255,ptr>>8
                for a in range(ptr,ptr+256): mem[a]=rng.randrange(256)
            elif owner in ("choice-adjust","stage-flags"):
                frames=resume_frames(owner,jp,pc-base)
                for off,value in frames: frame(mem,sp,off,value)
                if owner=="choice-adjust":
                    mem[0x2018],mem[0x2019]=0x80,0x4f
                    mem[0x4f8f]=(0,1,2,127,255,rng.randrange(256))[i%6]
                    mem[0x2009]=(0,1,2,127,255,rng.randrange(256))[i%6]
                    mem[0x201a],mem[0x201b],mem[0x2000],mem[0x2001]=(rng.randrange(256) for _ in range(4))
                else:
                    if frames[0][0]: mem[0x2100|((sp+1)&255)]=rng.randrange(256)
                    mem[0x2781:0x2788]=bytes(rng.randrange(256) for _ in range(7))
            elif owner == "stage-slots":
                frames=resume_frames(owner,jp,pc-base)
                for off,value in frames: frame(mem,sp,off,value)
                src=0x7e4b if jp else 0x7e49
                mem[0x2000],mem[0x2001]=src&255,src>>8
                mem[0x278c]=(0,1,2,17)[i%4]
                mem[0x278d]=(0,1,255)[i%3]
                if pc==base+56:
                    mem[base+57:base+61]=bytes((src&255,src>>8,(src+1)&255,(src+1)>>8))
                for a in range(src,src+0x88):
                    mem[a]=rng.randrange(256)
            elif owner == "scan-choice":
                frames=resume_frames(owner,jp,pc-base)
                for off, value in frames: frame(mem,sp,off,value)
                ptr=base-12
                mem[0x201a],mem[0x201b]=ptr&255,ptr>>8
                mem[0x2009]=(1,2,255,0)[i%4]
            elif owner in RESUME_OWNERS:
                frames = resume_frames(owner,jp,pc-base)
                if owner=="stage-panel" and pc<base:
                    frames[0]=(0,base+7+15*(i%3))
                for off, value in frames:
                    frame(mem,sp,off,value)
                if owner in ("stage-panel","stage-directory","stage-slots","stage-flags","stage-panel-write"):
                    for saved,value in frames:
                        if value in (0x746d,0x4d60): frame(mem,sp,saved,rng.randrange(65536))
                if owner=="stage-panel":
                    saved=next(off for off,value in frames if value==0x746d)
                    frame(mem,sp,saved,rng.randrange(65536))
                for j in range(frames[0][0]):
                    mem[0x2100 | ((sp+j+1) & 255)] = rng.randrange(256)
                for addr in range(0x200a,0x201c):
                    mem[addr] = rng.randrange(256)
                mem[0x4f9f] = rng.randrange(256)
                for addr in range(0x4fd7,0x4fdb):
                    mem[addr] = rng.randrange(256)
                for addr in range(0x4fa0,0x50a0):
                    if not (0x4fd7 <= addr < 0x4fdb):
                        mem[addr] = rng.randrange(256)
                ptr = mem[0x200c] | (mem[0x200d]<<8)
                for addr in (ptr, (ptr+1)&65535):
                    if not 0x4000 <= addr < (0x8000 if owner in ("stage-request","stage-panel","stage-directory","stage-slots","stage-flags","stage-panel-write") else 0x6000) and not 0x2100 <= addr < 0x2200:
                        mem[addr] = rng.randrange(256)
            elif owner in ("selected-service", "selected-dispatch", "selected-call", "selected-read", "selected-result"):
                for off, value in selected_frames(owner, jp, pc-base):
                    frame(mem, sp, off, value)
                if owner == "selected-call":
                    depth = selected_frames(owner, jp, pc-base)[0][0]
                    for j in range(depth):
                        mem[0x2100 | ((sp+j+1) & 255)] = rng.randrange(256)
                ptr = 0x60f0 if i % 2 else 0x7000
                mem[0x2018], mem[0x2019] = ptr & 255, ptr >> 8
                for addr in range(ptr, ptr+256):
                    mem[addr] = rng.randrange(256)
                mem[0x200c], mem[0x200d] = ptr & 255, ptr >> 8
                mem[0x201a], mem[0x201b] = ptr & 255, ptr >> 8
            elif owner in ("list-choice", "list-flag-test"):
                off = pc-base
                if owner == "list-choice":
                    depth = 0 if off <= 12 else 1 if off <= 15 else 2
                    frame(mem, sp, depth, 0x578a if jp else 0x5710)
                    frame(mem, sp, depth+6, 0x7777)
                    for j in range(depth):
                        mem[0x2100 | ((sp+j+1) & 255)] = rng.randrange(256)
                else:
                    frame(mem, sp, 0, 0x5ada if jp else 0x5a58)
                    frame(mem, sp, 2, 0x578a if jp else 0x5710)
                    frame(mem, sp, 8, 0x7777)
                    mem[0x2008] = (0, 0x10, 0x40, 0x50, rng.randrange(256))[i % 5]
            elif owner in ("toggle-service", "dispatch-tail", "service-resume", "service-resume-toggle"):
                if owner == "toggle-service":
                    frames = [(0, 0x5c9a if jp else 0x5c18), (2, 0x5d10 if jp else 0x5c8e),
                              (4, 0x59e5 if jp else 0x5963), (6, 0x578a if jp else 0x5710), (12, 0x7777)]
                elif owner == "dispatch-tail":
                    frames = [(0, 0x578a if jp else 0x5710), (6, 0x7777)]
                    ptr = 0x60f0 if i % 2 else 0x7000
                    mem[0x2018], mem[0x2019] = ptr & 255, ptr >> 8
                    for addr in range(ptr, ptr+256):
                        mem[addr] = rng.randrange(256)
                    mem[0x2008] = rng.randrange(256)
                elif owner == "service-resume-toggle":
                    frames = [(0, 0x5c9a if jp else 0x5c18), (2, 0x5d10 if jp else 0x5c8e),
                              (4, 0x59e5 if jp else 0x5963), (6, 0x578a if jp else 0x5710), (12, 0x7777)]
                else:
                    frames = [(0, 0x5c56 if jp else 0x5bd4), (3, 0x59e2 if jp else 0x5960),
                              (5, 0x578a if jp else 0x5710), (11, 0x7777)]
                for off_frame, value in frames:
                    frame(mem, sp, off_frame, value)
                for addr in (0x2004, 0x2005, 0x4fb8, 0x4fd5, 0x4fd6, 0x4f8d, 0x4f8e):
                    mem[addr] = rng.randrange(256)
                for addr in range(0x4fb9, 0x50b9):
                    mem[addr] = rng.randrange(256)
            elif owner in ("toggle-call", "toggle", "toggle-result", "toggle-wait"):
                off = pc-base
                if owner == "toggle":
                    frame(mem, sp, 0, 0x5d10 if jp else 0x5c8e)
                    frame(mem, sp, 2, 0x59e5 if jp else 0x5963)
                    frame(mem, sp, 4, 0x578a if jp else 0x5710)
                    frame(mem, sp, 10, 0x7777)
                    mem[0x4fd1], mem[0x4fd2] = rng.randrange(256), rng.randrange(256)
                elif owner == "toggle-wait":
                    depth = 1 if 4 <= off <= 12 else 0
                    frame(mem, sp, depth, 0x5d15 if jp else 0x5c93)
                    frame(mem, sp, depth+2, 0x59e5 if jp else 0x5963)
                    frame(mem, sp, depth+4, 0x578a if jp else 0x5710)
                    frame(mem, sp, depth+10, 0x7777)
                    if depth:
                        mem[0x2100 | ((sp+1) & 255)] = rng.randrange(256)
                    mem[0x4fd4] = rng.randrange(256)
                else:
                    frame(mem, sp, 0, 0x59e5 if jp else 0x5963)
                    frame(mem, sp, 2, 0x578a if jp else 0x5710)
                    frame(mem, sp, 8, 0x7777)
                    mem[0x222d] = rng.randrange(256)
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
                    depth = 0 if off == 0 or off >= 13 else 1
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
                if owner == "item-advance-resumed":
                    mem[0x2004], mem[0x2005] = rng.randrange(256), rng.randrange(256)
                if owner == "stage-panel":
                    mem[0x3b33]=rng.randrange(256)
                    mem[0x222d]=(0,1,2,4,255,rng.randrange(256))[i%6]
                    mem[0x278d]=(0,1,2,3,255,rng.randrange(256))[i%6]
                if owner == "stage-request":
                    mem[0x278c] = rng.randrange(4)
                    mem[0x20fe],mem[0x20ff] = rng.randrange(256),rng.randrange(256)
                if owner in ("loop-word-advance", "loop-scale"):
                    for addr in range(0x2004,0x2010):
                        mem[addr] = rng.randrange(256)
                if owner in ("loop-delay", "loop-vdc", "loop-stream"):
                    mem[0x200e], mem[0x200f], mem[0x205a] = (rng.randrange(256) for _ in range(3))
                if owner == "loop-stream":
                    ptr = 0x60f0 if i % 2 else 0x7000
                    mem[0x2004], mem[0x2005] = ptr & 255, ptr >> 8
                    for addr in range(ptr, ptr+256):
                        mem[addr] = rng.randrange(256)
                mem[0x4fd4] = rng.randrange(256)
            elif owner in ("stream-call", "stream"):
                off = pc - base
                if owner in RESUME_OWNERS:
                    chain = resume_frames(owner,jp,off)
                elif owner in ("selected-service", "selected-dispatch", "selected-call", "selected-read", "selected-result"):
                    chain = selected_frames(owner, jp, off)
                elif owner in ("list-choice", "list-flag-test"):
                    if owner == "list-choice":
                        depth = 0 if off <= 12 else 1 if off <= 15 else 2
                        chain = [(depth, 0x578a if jp else 0x5710), (depth+6, 0x7777)]
                    else:
                        chain = [(0, 0x5ada if jp else 0x5a58), (2, 0x578a if jp else 0x5710), (8, 0x7777)]
                elif owner == "stream-call":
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
            if ef:
                mem = image.copy()
                depth = (1 if pc >= base+22 else 0) if owner == "item-prefix" else (1 if owner == "item-loop" else 0)
                if owner == "graphics-call":
                    depth = 1 if 4 <= pc-base <= 12 else 0
                for off, value in ef_frames(owner, jp, depth, f0):
                    frame(mem, sp, off, value)
                if owner in ("item-prefix", "item-loop", "graphics-call"):
                    if depth:
                        mem[0x2100 | ((sp+1) & 255)] = rng.randrange(256)
                    if owner == "graphics-call":
                        mem[0x4fd4] = rng.randrange(256)
                    else:
                        for addr in range(0x4fb8, 0x50b9):
                            mem[addr] = rng.randrange(256)
                    for addr in (0x200e, 0x200f):
                        mem[addr] = rng.randrange(256)
                if owner == "service-resume":
                    for addr in range(0x4fb8, 0x50b9):
                        mem[addr] = rng.randrange(256)
            expected = mem.copy()
            a = (image[(base - 12 + i % 26) & 65535]
                 if owner == "scan" and i % 2 == 0 else rng.randrange(256))
            if owner == "list-choice":
                mem[0x4fd3]=expected[0x4fd3]=(0,1,255,rng.randrange(256))[i%4]
            if owner == "selected-result":
                a = (0, 1, a)[i % 3]
            cpu = CPU(pc, a, rng.randrange(256), rng.randrange(256),
                      rng.randrange(256) & ~0x28, sp)
            if owner=="stage-flags" and pc in (base+12,base+15,base+16,base+18):
                cpu.x=1+i%7 if pc in (base+12,base+15) else 2+i%7
            ref = CPU.from_buffer_copy(cpu)
            cycles = C.c_uint(999)
            wanted = reference(expected, ref)
            buf = (C.c_uint8 * 65536).from_buffer(mem)
            result = dll.step(buf, C.byref(cpu), C.byref(cycles), jp, owner_id)
            if owner in ("loop-vdc", "loop-stream"):
                op, _, _, _, arg, _ = decode(image, pc)
                addr, value = C.c_uint16(), C.c_uint8()
                count = dll.last_write(C.byref(addr), C.byref(value))
                expected_address = 0 if op == 0x03 else arg if op == 0x8d else None
                if count != int(expected_address is not None) or (
                    expected_address is not None and
                    (addr.value != expected_address or value.value != expected[expected_address])):
                    raise AssertionError(f"{edition}/{owner}: VDC write mismatch at {pc:04x}")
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
        elif owner in RESUME_OWNERS:
            frames = resume_frames(owner,jp,0)
        elif owner in ("selected-service", "selected-dispatch", "selected-call", "selected-read", "selected-result"):
            frames = selected_frames(owner, jp, 0)
        elif owner in ("list-choice", "list-flag-test"):
            frames = ([(0, 0x578a if jp else 0x5710), (6, 0x7777)]
                      if owner == "list-choice" else
                      [(0, 0x5ada if jp else 0x5a58), (2, 0x578a if jp else 0x5710), (8, 0x7777)])
        elif owner == "item-return":
            frames = [(0, 0x5cb5 if jp else 0x5c33), (2, 0x5c56 if jp else 0x5bd4),
                      (5, 0x59e2 if jp else 0x5960), (7, 0x578a if jp else 0x5710), (13, 0x7777)]
        elif owner in ("toggle-service", "dispatch-tail", "service-resume", "service-resume-toggle"):
            if owner == "dispatch-tail":
                frames = [(0, 0x578a if jp else 0x5710), (6, 0x7777)]
            elif owner == "service-resume":
                frames = [(0, 0x5c56 if jp else 0x5bd4), (3, 0x59e2 if jp else 0x5960),
                          (5, 0x578a if jp else 0x5710), (11, 0x7777)]
            else:
                frames = [(0, 0x5c9a if jp else 0x5c18), (2, 0x5d10 if jp else 0x5c8e),
                          (4, 0x59e5 if jp else 0x5963), (6, 0x578a if jp else 0x5710), (12, 0x7777)]
        elif owner in ("toggle-call", "toggle", "toggle-result", "toggle-wait"):
            if owner == "toggle":
                frames = [(0, 0x5d10 if jp else 0x5c8e), (2, 0x59e5 if jp else 0x5963),
                          (4, 0x578a if jp else 0x5710), (10, 0x7777)]
            elif owner == "toggle-wait":
                frames = [(0, 0x5d15 if jp else 0x5c93), (2, 0x59e5 if jp else 0x5963),
                          (4, 0x578a if jp else 0x5710), (10, 0x7777)]
            else:
                frames = [(0, 0x59e5 if jp else 0x5963), (2, 0x578a if jp else 0x5710), (8, 0x7777)]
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
        if ef:
            frames = ef_frames(owner, jp, 1 if owner == "item-loop" else 0, f0)
        for off, value in frames:
            frame(guarded, sp, off, value)
        addresses = [a for begin, end in spans for a in range(begin, end)]
        if owner == "stage-directory":
            # Check the entry, BSR and setup source bytes.
            addresses = list(range(base,base+11)) + list(range(base+88,base+90)) + list(range(0x7d21 if jp else 0x7d1f,
                             (0x7d21 if jp else 0x7d1f)+85))
        if owner == "stage-slots":
            addresses=[a for a in addresses if not base+57<=a<=base+60]
        addresses += [0x2100 | ((sp + off + delta) & 255)
                      for off, value in frames for delta in (1, 2)
                      if not (owner in ("stage-panel","stage-directory","stage-slots","stage-flags","stage-panel-write") and value in (0x746d,0x4d60))]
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
        if owner in RESUME_OWNERS or owner in ("selected-service", "selected-dispatch", "selected-call", "selected-read", "selected-result",
                     "list-choice", "list-flag-test", "stream-call", "stream", "graphics-call", "graphics-record", "graphics-delay", "graphics-row", "graphics-row-call", "graphics-upload", "toggle-call", "toggle", "toggle-result", "toggle-wait", "toggle-service", "dispatch-tail", "service-resume", "service-resume-toggle"):
            for pc in pcs:
                off = pc - base
                if owner in ("stage-panel","stage-directory","scan-choice","stage-slots","choice-adjust","stage-flags","stage-stream-49bb","stage-panel-write"):
                    chain = resume_frames(owner,jp,off)
                elif owner == "list-choice":
                    depth=0 if off<=12 else 1 if off<=15 else 2
                    chain=[(depth,0x578a if jp else 0x5710),(depth+6,0x7777)]
                elif owner == "stream-call":
                    depth = 1 if off in (1, 5) else 2 if off in (2, 4) else 0
                    chain = [(depth, 0x5c56 if jp else 0x5bd4),
                             (depth+3, 0x59e2 if jp else 0x5960),
                             (depth+5, 0x578a if jp else 0x5710), (depth+11, 0x7777)]
                elif owner in ("toggle-service", "dispatch-tail", "service-resume", "service-resume-toggle"):
                    if owner == "dispatch-tail":
                        chain = [(0, 0x578a if jp else 0x5710), (6, 0x7777)]
                    elif owner == "service-resume":
                        chain = [(0, 0x5c56 if jp else 0x5bd4), (3, 0x59e2 if jp else 0x5960),
                                 (5, 0x578a if jp else 0x5710), (11, 0x7777)]
                    else:
                        chain = [(0, 0x5c9a if jp else 0x5c18), (2, 0x5d10 if jp else 0x5c8e),
                                 (4, 0x59e5 if jp else 0x5963), (6, 0x578a if jp else 0x5710), (12, 0x7777)]
                elif owner in ("toggle-call", "toggle", "toggle-result", "toggle-wait"):
                    if owner == "toggle":
                        chain = [(0, 0x5d10 if jp else 0x5c8e), (2, 0x59e5 if jp else 0x5963),
                                 (4, 0x578a if jp else 0x5710), (10, 0x7777)]
                    elif owner == "toggle-wait":
                        d = 1 if 4 <= off <= 12 else 0
                        chain = [(d, 0x5d15 if jp else 0x5c93), (d+2, 0x59e5 if jp else 0x5963),
                                 (d+4, 0x578a if jp else 0x5710), (d+10, 0x7777)]
                    else:
                        chain = [(0, 0x59e5 if jp else 0x5963), (2, 0x578a if jp else 0x5710), (8, 0x7777)]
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
                        depth = 0 if off == 0 or off >= 13 else 1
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
                for off_frame, value in chain:
                    if owner in ("stage-panel","stage-directory","stage-slots","stage-flags","stage-panel-write") and value in (0x746d,0x4d60):
                        continue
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
        if owner == "stage-stream-49bb":
            # Follow the real BSR reader and descriptor setup to the
            # external $4F5E call, retaining its source return frames.
            mem=image.copy()
            sp=0xe0
            for depth,ret in resume_frames(owner,jp,0): frame(mem,sp,depth,ret)
            mem[0x201c],mem[0x201d]=0xf0,0x50
            expected=mem.copy()
            cpu=CPU(base,0x33,0x44,0xfe,0,sp)
            ref=CPU.from_buffer_copy(cpu)
            for step_no in range(32):
                wanted=reference(expected,ref)
                cycles=C.c_uint(999)
                result=dll.step((C.c_uint8 * 65536).from_buffer(mem),C.byref(cpu),
                                C.byref(cycles),jp,owner_id)
                if result!=1 or state(cpu)!=state(ref) or cycles.value!=wanted or mem!=expected:
                    raise AssertionError(f"{edition}/{owner}: stream sequence at {cpu.pc:04x}")
                if cpu.pc==0x4f5e:
                    break
            else:
                raise AssertionError(f"{edition}/{owner}: stream did not reach service")
            assert mem[0x4ec2:0x4ec6]==bytes((mem[0x51ef],mem[0x50f0],mem[0x50f1],0))
            assert mem[0x2100|((cpu.sp+1)&255)]==0xd0
            assert mem[0x2100|((cpu.sp+2)&255)]==0x49
        if owner == "choice-adjust":
            # Pin the two carry-control regressions independently of the
            # random instruction sweep. Both BCC outcomes must be observed.
            assert image[base+62]==0x18 and image[base+69:base+71]==bytes((0x90,2))
            for off in (10,13,19,43,62,69):
                for carry in (0,1):
                    for value in (0,1,4,0x7f,0x80,0xff):
                        mem=image.copy()
                        sp=0xe0
                        for depth,ret in resume_frames(owner,jp,off):
                            frame(mem,sp,depth,ret)
                        expected=mem.copy()
                        cpu=CPU(base+off,value,0,0,carry,sp)
                        ref=CPU.from_buffer_copy(cpu)
                        wanted=reference(expected,ref)
                        cycles=C.c_uint(999)
                        result=dll.step((C.c_uint8 * 65536).from_buffer(mem),C.byref(cpu),
                                        C.byref(cycles),jp,owner_id)
                        if result!=1 or state(cpu)!=state(ref) or cycles.value!=wanted or mem!=expected:
                            raise AssertionError(f"{edition}/{owner}: carry regression at {base+off:04x}")
        if owner in ("stage-directory","stage-slots","stage-flags"):
            # Exercise the alternate caller below the panel poll as well as
            # the direct caller used in the ordinary instruction fixtures.
            mem=image.copy()
            sp=0xe0
            if owner=="stage-directory":
                frames=[(0,0x7598 if jp else 0x7596)]+panel_root_frames(2)
            elif owner=="stage-slots":
                frames=[(0,0x7d51 if jp else 0x7d4f),
                        (2,0x7cd9 if jp else 0x7cd7),
                        (4,0x7598 if jp else 0x7596)]+panel_root_frames(6)
            else:
                frames=[(0,0x759a if jp else 0x7598)]+panel_root_frames(2)
            for off,value in frames: frame(mem,sp,off,value)
            expected=mem.copy()
            pc=base+7 if owner=="stage-flags" else base
            cpu=CPU(pc,0x53,0x24,0x19,0,sp)
            ref=CPU.from_buffer_copy(cpu)
            wanted=reference(expected,ref)
            cycles=C.c_uint(999)
            result=dll.step((C.c_uint8 * 65536).from_buffer(mem),C.byref(cpu),
                            C.byref(cycles),jp,owner_id)
            if result!=1 or state(cpu)!=state(ref) or cycles.value!=wanted or mem!=expected:
                raise AssertionError(f"{edition}/{owner}: nested panel caller")
            # A source return word from a different caller must be rejected.
            mem=image.copy()
            for off,value in frames: frame(mem,sp,off,value)
            fixed=next(off for off,value in frames if value==0x42bc)
            mem[0x2100|((sp+fixed+1)&255)]^=1
            cpu=CPU(pc,0x53,0x24,0x19,0,sp)
            before=mem.copy(); cycles=C.c_uint(999)
            if dll.step((C.c_uint8 * 65536).from_buffer(mem),C.byref(cpu),
                        C.byref(cycles),jp,owner_id)!=-1 or mem!=before or cycles.value!=999:
                raise AssertionError(f"{edition}/{owner}: crossed nested panel caller")
        if owner == "stage-flags":
            # Follow the initializer's JSR, flag reset, and final RTS as
            # consecutive instructions with the actual saved-A stack byte.
            mem=image.copy()
            sp=0xe0
            entry=0x7c80 if jp else 0x7c7e
            for off,value in panel_root_frames(0):
                frame(mem,sp,off,value)
            mem[0x2781:0x2788]=bytes([0xff]*7)
            expected=mem.copy()
            cpu=CPU(entry+90,0xa5,0,0,0,sp)
            ref=CPU.from_buffer_copy(cpu)
            for step_no in range(60):
                owner_step=58 if base<=cpu.pc<=base+21 else 54
                wanted=reference(expected,ref)
                cycles=C.c_uint(999)
                result=dll.step((C.c_uint8 * 65536).from_buffer(mem),C.byref(cpu),
                                C.byref(cycles),jp,owner_step)
                if result!=1 or state(cpu)!=state(ref) or cycles.value!=wanted or mem!=expected:
                    raise AssertionError(f"{edition}/{owner}: caller/flags sequence at {cpu.pc:04x}")
                if cpu.pc==0x432b:
                    break
            else:
                raise AssertionError(f"{edition}/{owner}: caller/flags sequence did not return")
            assert mem[0x2781:0x2788]==bytes((1,0,0,0,0,0,0)) and cpu.a==1
        if owner == "stage-slots":
            # Run the source slot calculation and self-modifying TII through
            # its real RTS, including zero and nonzero selector counts.
            for slot in (0,1,2,17):
                mem=image.copy()
                sp=0xe0
                for off,value in resume_frames(owner,jp,0): frame(mem,sp,off,value)
                mem[0x278c],mem[0x278d]=slot,1
                expected=mem.copy()
                cpu=CPU(base,0,0,0,0,sp)
                ref=CPU.from_buffer_copy(cpu)
                for step_no in range(400):
                    wanted=reference(expected,ref)
                    cycles=C.c_uint(999)
                    result=dll.step((C.c_uint8 * 65536).from_buffer(mem),C.byref(cpu),
                                    C.byref(cycles),jp,owner_id)
                    if result!=1 or state(cpu)!=state(ref) or cycles.value!=wanted or mem!=expected:
                        raise AssertionError(f"{edition}/{owner}: slot {slot} sequence at {cpu.pc:04x}")
                    if cpu.pc==(0x7d52 if jp else 0x7d50):
                        break
                else:
                    raise AssertionError(f"{edition}/{owner}: slot sequence did not return")
        if owner == "list-choice":
            # Enter the real scan via its caller, including the two saved
            # cursor bytes and the JSR frame. Exercise a nonmatching item
            # followed by a match, then the live LDA/BNE continuation.
            mem = image.copy()
            sp = 0xe0
            frame(mem,sp,2,0x578a if jp else 0x5710)
            frame(mem,sp,8,0x7777)
            mem[0x21df],mem[0x21e0] = 0x12,0x34
            mem[0x201a],mem[0x201b] = 0,0x50
            mem[0x2009] = 2
            mem[0x5000:0x5008] = bytes((0,0,0,0,0xff,0,0,0))
            mem[0x4fd3] = 0
            expected = mem.copy()
            cpu = CPU(base+22,0xff,3,4,0,sp)
            ref = CPU.from_buffer_copy(cpu)
            seen = set()
            for step_no in range(40):
                owner_step = 23 if cpu.pc in (base+22,base+25,base+28) else 55
                seen.add(owner_step)
                wanted = reference(expected,ref)
                cycles=C.c_uint(999)
                result=dll.step((C.c_uint8 * 65536).from_buffer(mem),C.byref(cpu),
                                C.byref(cycles),jp,owner_step)
                if result != 1 or state(cpu)!=state(ref) or cycles.value!=wanted or mem!=expected:
                    raise AssertionError(f"{edition}/{owner}: scan handoff mismatch at step {step_no}")
                if cpu.pc == base+30:
                    break
            else:
                raise AssertionError(f"{edition}/{owner}: scan handoff did not return")
            if seen != {23,55}:
                raise AssertionError(f"{edition}/{owner}: scan handoff was not exercised")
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
        if ef:
            for pc in pcs:
                off = pc-base
                depth = ((1 if off >= 22 else 0) if owner == "item-prefix" else
                         (1 if 4 <= off <= 12 else 0) if owner == "graphics-call" else
                         (1 if owner == "item-loop" else 0))
                chain = ef_frames(owner, jp, depth, f0)
                for corrupt, _ in chain:
                    mem = image.copy()
                    for off_frame, value in chain:
                        frame(mem, sp, off_frame, value)
                    mem[0x2100 | ((sp+corrupt+1) & 255)] ^= 1
                    before = mem.copy()
                    cpu = CPU(pc, 1, 2, 3, 0, sp)
                    original = state(cpu)
                    cycles = C.c_uint(999)
                    result = dll.step((C.c_uint8 * 65536).from_buffer(mem), C.byref(cpu),
                                      C.byref(cycles), jp, owner_id)
                    if result != -1 or state(cpu) != original or cycles.value != 999 or mem != before:
                        raise AssertionError(f"{edition}/{label}: failed to reject frame at {pc:04x}")
                    unwind_checks += 1
        print(f"{edition}/{label}: {steps} instruction comparisons and "
              f"{len(addresses) + 2 + unwind_checks} rejection checks passed")

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--track", type=Path, required=True, help="original raw Track 02 BIN")
    parser.add_argument("--edition", choices=TRACK_MD5, required=True)
    parser.add_argument("--source", type=Path,
                        default=Path(__file__).resolve().parents[2] / "src/theron/theron_v1_native_loaded_entry.c")
    parser.add_argument("--owner", choices=("all", "scan", "copy-fields", "service-call", "item-prefix", "item-loop", "item-return", "stream-call", "stream", "graphics-call", "graphics-record", "graphics-delay", "graphics-row", "graphics-row-call", "graphics-upload", "toggle-call", "toggle", "toggle-result", "toggle-wait", "toggle-service", "dispatch-tail", "service-resume", "service-resume-toggle", "service-call-ef", "item-prefix-ef", "item-loop-ef", "item-return-ef", "service-resume-ef", "graphics-call-f0", "graphics-call-ef", "list-choice", "list-flag-test", "selected-service", "selected-dispatch", "selected-call", "selected-read", "selected-result", *RESUME_OWNERS), default="all")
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
    owners = ("scan", "copy-fields", "service-call", "item-prefix", "item-loop", "item-return", "stream-call", "stream", "graphics-call", "graphics-record", "graphics-delay", "graphics-row", "graphics-row-call", "graphics-upload", "toggle-call", "toggle", "toggle-result", "toggle-wait", "toggle-service", "dispatch-tail", "service-resume", "service-resume-toggle", "service-call-ef", "item-prefix-ef", "item-loop-ef", "item-return-ef", "service-resume-ef", "graphics-call-f0", "graphics-call-ef", "list-choice", "list-flag-test", "selected-service", "selected-dispatch", "selected-call", "selected-read", "selected-result") + RESUME_OWNERS if args.owner == "all" else (args.owner,)
    with tempfile.TemporaryDirectory(prefix="theron-huc6280-", dir=args.build_root or Path.cwd()) as work:
        dll = compile_owner(source, work, args.cc)
        verify(dll, track, args.edition, owners, args.steps)

if __name__ == "__main__":
    main()
