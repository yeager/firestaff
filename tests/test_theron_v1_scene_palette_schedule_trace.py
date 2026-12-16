#!/usr/bin/env python3
"""Verify the bounded cold palette call handoff from a private trace."""
import hashlib
import os
from pathlib import Path
import sys

SHA256 = "0b848c951b34d3fa81681b61834b66091ffcf2e8f5316846c49428dad470fd5c"

def main():
    name = os.environ.get("FIRESTAFF_THERON_PALETTE_CALL_TRACE")
    if not name:
        print("SKIP: private palette call trace not staged")
        return 77
    try:
        raw = Path(name).read_bytes()
        if hashlib.sha256(raw).hexdigest() != SHA256:
            raise ValueError("unexpected capture hash")
        lines = raw.decode("ascii").splitlines()
        if lines[0] != "FIRESTAFF_THERON_COLD_PALETTE_CALL_TRACE_V1" or lines[-1] != "end complete=1":
            raise ValueError("incomplete trace")
        rows = [dict(x.split("=",1) for x in line.split()) for line in lines[1:-1]]
        if [int(r["seq"]) for r in rows] != list(range(51)):
            raise ValueError("invalid event sequence")
        expected = [(43,"d64c","60"),(44,"4629","60"),(45,"41e3","20"),
                    (46,"4221","60"),(47,"41e6","20"),(48,"4159","20"),
                    (49,"461f","20"),(50,"d9b5","64")]
        for i,pc,op in expected:
            r=rows[i]
            if (r["frame"],r["pc"],r["op"],r["queue"],r["redraw"]) != (
                    "4229",pc,op,"28bc,0120,00","01"):
                raise ValueError(f"unexpected handoff at {i}")
        for i,frame,queue in ((4,"4228","28bc,0100,20"),(25,"4229","28bc,0120,10")):
            r=rows[i]
            if (r["frame"],r["pc"],r["queue"]) != (frame,"435d",queue):
                raise ValueError(f"unexpected IRQ flush at {i}")
    except (OSError,ValueError,KeyError,IndexError) as error:
        print(f"FAIL: {error}",file=sys.stderr)
        return 1
    print("PASS: authenticated cold palette handoff")
    return 0

if __name__ == "__main__":
    sys.exit(main())
