#!/usr/bin/env python3
"""Check the cold sprite-palette queues against private captured port writes."""
import hashlib
import os
from pathlib import Path
import sys

HASHES = {
    "palette-ram": "2af1c595a5d209d5c688af41b9dde0049e15caacc7fbb9c01893a9189bcd8152",
    "vce-schedule": "e2689bb6001687ea75993f0523b87445a198336c550ff4140c2ed82c75319f75",
    "vdc.before.palette": "58c6fca4ca50d2433955453be234a40687de494d8ac8ac0b346e76e919c06e99",
}

def main():
    directory = os.environ.get("FIRESTAFF_THERON_SPRITE_PALETTE_CAPTURE")
    if not directory:
        print("SKIP: private cold palette capture not staged")
        return 77
    try:
        path = Path(directory)
        data = {n: (path / n).read_bytes() for n in HASHES}
        if any(hashlib.sha256(data[n]).hexdigest() != h for n,h in HASHES.items()):
            raise ValueError("unexpected capture hash")
        ram = [dict(x.split("=",1) for x in line.split())
               for line in data["palette-ram"].decode().splitlines()[1:]]
        vce_lines = data["vce-schedule"].decode().splitlines()
        initial = vce_lines[1].split()[0].split("=")[1]
        colors = [int(initial[i:i+3],16) for i in range(0,len(initial),3)]
        if len(colors) != 512:
            raise ValueError("invalid initial VCE table")
        source = [r for r in ram if r["pc"] == "d615" and r["frame"] == "4227"]
        clear = [r for r in ram if r["pc"] == "d637" and r["frame"] == "4228"]
        for rows in (source, clear):
            if [int(r["address"],16) for r in rows] != list(range(0x28bc,0x28dc)):
                raise ValueError("missing source transfer")
        first = bytearray(int(r["value"],16) for r in source)
        first[2:4] = b"\0\0"
        second = bytes(int(r["value"],16) for r in clear)
        expected = {}
        for start, data_bytes, frame in ((0x100,first,4228),(0x120,second,4229)):
            for i in range(0,len(data_bytes),2):
                expected[(frame,start+i//2)] = (data_bytes[i] | data_bytes[i+1]<<8) & 0x1ff
        observed = {}
        for line in vce_lines[2:]:
            r = dict(x.split("=",1) for x in line.split())
            frame = int(r["frame"])
            if frame > 4232:
                break
            reg, addr = int(r["reg"]), int(r["address"],16)
            value = int(r["value"],16)
            if reg in (4,5):
                if colors[addr] != int(r["old"],16):
                    raise ValueError("broken VCE history")
                colors[addr] = value
            if reg == 5 and (frame,addr) in expected:
                if r["pc"] != "4372" or r["phys"] != "0d0372":
                    raise ValueError("unexpected palette writer")
                if (frame,addr) in observed:
                    raise ValueError("duplicate palette write")
                observed[(frame,addr)] = value
        if observed != expected:
            raise ValueError("sprite palette transfer mismatch")
        if b"".join(c.to_bytes(2,"little") for c in colors) != data["vdc.before.palette"]:
            raise ValueError("cold palette snapshot mismatch")
    except (OSError, ValueError, KeyError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        return 1
    print("PASS: authenticated cold sprite palette transfers and VCE snapshot")
    return 0

if __name__ == "__main__":
    sys.exit(main())
