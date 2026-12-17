#!/usr/bin/env python3
"""Replay authentic SH-2 bucket links, using captured bucket addresses."""
import csv
import ctypes as c
import hashlib
import os
from pathlib import Path
import sys

bundle = os.environ.get("FIRESTAFF_NEXUS_FACE_SELECTION_BUNDLE")
if not bundle or len(sys.argv) != 2:
    print("Nexus face selection evidence not configured")
    sys.exit(77)
p = Path(bundle)
hashes = {
    "sh2-memory-read-register-snapshots.csv": "122a7f860cfea8eed9559cd18af09fd2d28358faad918bf1186b582e770c75d2",
    "sh2-memory-write-trace.csv": "8765ab57f6abbb045ec23592ff8ded4569c562bea19e3942c3a81e560e8adc09",
}
for name, expected in hashes.items():
    if hashlib.sha256((p / name).read_bytes()).hexdigest() != expected:
        raise ValueError(f"Unexpected SHA-256: {name}")
with (p/'sh2-memory-read-register-snapshots.csv').open() as f:
    snapshots=[r for r in csv.DictReader(f) if r['vdp1_frame']=='1605']
with (p/'sh2-memory-write-trace.csv').open() as f:
    writes=[r for r in csv.DictReader(f) if r['vdp1_frame']=='1605'
            and r['instruction_pc'] in ('0x608f34a','0x608f35c','0x608f35e')]
lib=c.CDLL(sys.argv[1])
fn=lib.nexus_v1_scene_bucket_append
fn.argtypes=[c.POINTER(c.c_int16),c.POINTER(c.c_int16),c.c_size_t,
             c.POINTER(c.c_int16),c.c_size_t,c.c_uint32,c.c_uint32]
records=[]
prior=None
for w in writes:
    pc=w['instruction_pc']
    if pc=='0x608f35e':
        assert prior is not None
        records.append((prior,w))
        prior=None
    else:
        assert prior is None
        prior=w
assert prior is None and len(records)==len(snapshots)==138
seeded=resets=0
previous_base=None
previous_index=-1
heads=tails=links=None
addresses={}
for snapshot,(pre,post) in zip(snapshots,records):
    address=int(post['address'],0)-2
    index=int(post['value'],0)
    packet=int(snapshot['r12'],0)
    assert int(snapshot['r3'],0)==address
    base=packet-index*32
    if base!=previous_base or index<=previous_index:
        heads=(c.c_int16*512)(*([-1]*512))
        tails=(c.c_int16*512)(*([-1]*512))
        links=(c.c_int16*32768)(*([-1]*32768))
        addresses={}
    if address not in addresses: addresses[address]=len(addresses)
    key=addresses[address]
    old=tails[key] if heads[key]!=-1 else -1
    # The trace window begins mid-batch. Seed an earlier tail when its
    # insertion precedes the captured window, and verify subsequent links.
    if old<0 and pre['instruction_pc']=='0x608f35c':
        previous_address=int(pre['address'],0)-base-2
        assert previous_address>=0 and previous_address%32==0
        seeded+=1
        old=previous_address//32
        assert old<index
        heads[key]=tails[key]=old
    if old>=0 and pre['instruction_pc']=='0x608f34a':
        resets+=1
        # A reset of this bucket is not reflected in the filtered writes.
        heads[key]=tails[key]=-1
        old=-1
    assert fn(heads,tails,512,links,32768,key,index)
    assert tails[key]==index
    if old<0:
        assert pre['instruction_pc']=='0x608f34a'
        assert int(pre['address'],0)==address and int(pre['value'],0)==index
        assert heads[key]==index
    else:
        assert pre['instruction_pc']=='0x608f35c'
        assert int(pre['address'],0)==base+old*32+2 and int(pre['value'],0)==index
        assert links[old]==index
    previous_base,previous_index=base,index
print(f'PASS: 138 captured bucket insertions and predecessor links match; {seeded} prior tails seeded, {resets} observed resets')
