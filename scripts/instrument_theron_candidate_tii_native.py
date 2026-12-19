#!/usr/bin/env python3
"""Generate a diagnostic-only copy of the native game-command translation unit."""
import argparse
from pathlib import Path
import hashlib

p = argparse.ArgumentParser(description=__doc__)
p.add_argument("source", type=Path)
p.add_argument("output", type=Path)
a = p.parse_args()
if a.source.resolve() == a.output.resolve():
    p.error("output must be a private copy")
s = a.source.read_text()
old = """        for (unsigned i=0;i<2u;++i)
            if (!rd(b,(uint16_t)(0x20b4u+i),&v) ||
                !wr(b,(uint16_t)(0x2040u+i),v)) return false;"""
new = """        for (unsigned i=0;i<2u;++i) {
            uint16_t src=(uint16_t)(0x20b4u+i), dst=(uint16_t)(0x2040u+i);
            if (!rd(b,src,&v) || !wr(b,dst,v)) return false;
            fprintf(stderr,"THERON_NATIVE_TII opcode_pc=%04x opcode_mpr=%02x "
                "opcode_physical_pc=%06x source_logical_address=%04x "
                "source_physical_address=%06x source_value=%02x logical_address=%04x "
                "physical_address=%06x value=%02x mpr1=%02x native_frame=%u\\n",
                c.pc,b->mpr[6],((unsigned)b->mpr[6]<<13)|(c.pc&0x1fffu),
                src,((unsigned)b->mpr[src>>13]<<13)|(src&0x1fffu),v,dst,
                ((unsigned)b->mpr[dst>>13]<<13)|(dst&0x1fffu),v,b->mpr[1],theron_debug_world_frame);
        }"""
if s.count(old) != 1:
    p.error("native source anchor missing or ambiguous")
s = "#include <stdio.h>\nextern unsigned theron_debug_world_frame;\n" + s.replace(old, new)
with a.output.open("x") as f:
    f.write(s)
print("generated", a.output, "sha256", hashlib.sha256(s.encode()).hexdigest())
