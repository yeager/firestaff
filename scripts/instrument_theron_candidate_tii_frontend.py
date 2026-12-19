#!/usr/bin/env python3
"""Generate a private diagnostic-only frontend test copy."""
import argparse
import hashlib
from pathlib import Path
p=argparse.ArgumentParser(description=__doc__)
p.add_argument("source",type=Path)
p.add_argument("output",type=Path)
a=p.parse_args()
if a.source.resolve()==a.output.resolve():
    p.error("output must be a private copy")
s=a.source.read_text()
anchors = {
    'typedef struct {\n    uint8_t (*original)(void *,uint8_t);':
        'unsigned theron_debug_world_frame;\ntypedef struct {\n    uint8_t (*original)(void *,uint8_t);',
    't->frame>=t->start && t->logged<256 &&':
        't->frame>=t->start &&',
    'trace.frame=frames; trace.valid=valid; trace.before=snap;':
        'theron_debug_world_frame=frames; trace.frame=frames; trace.valid=valid; trace.before=snap;',
}
for before,after in anchors.items():
    if s.count(before)!=1:
        p.error("frontend anchor missing or ambiguous: "+before)
    s=s.replace(before,after)
with a.output.open("x") as f:
    f.write(s)
print("generated",a.output,"sha256",hashlib.sha256(s.encode()).hexdigest())
