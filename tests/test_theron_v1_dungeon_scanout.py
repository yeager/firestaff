#!/usr/bin/env python3
"""Compare a pinned private Mednafen snapshot with a pinned dungeon screenshot."""
import hashlib
import io
import os
from pathlib import Path
import subprocess
import sys

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"tools"))
from inspect_theron_mednafen_pce_fast_state import read_state, _var_bytes, StateFormatError

STATE_SHA="d9f596eaeee63a88ec2b955b296b8358a08c9b96d310119c5fe48114415c3791"
SCREEN_SHA="ff932c1fbbc6985c845a7b3ca206f46b52d0de4b35df61d0c97f495ba7f6586d"

def main():
    if len(sys.argv)!=2:
        return 2
    state_path=os.environ.get("FIRESTAFF_THERON_DUNGEON_STATE")
    screen_path=os.environ.get("FIRESTAFF_THERON_DUNGEON_SCREEN")
    if not state_path and not screen_path:
        print("SKIP: private dungeon state and screenshot not supplied")
        return 77
    if not state_path or not screen_path:
        print("FAIL: both private reference paths are required",file=sys.stderr)
        return 1
    try:
        from PIL import Image
    except ImportError:
        print("SKIP: Pillow is required for the private screenshot",file=sys.stderr)
        return 77
    try:
        sp=Path(state_path)
        screen=Path(screen_path).read_bytes()
        if hashlib.sha256(sp.read_bytes()).hexdigest()!=STATE_SHA or \
                hashlib.sha256(screen).hexdigest()!=SCREEN_SHA:
            raise ValueError("reference hash mismatch")
        _,state=read_state(sp,allow_empty_preview_diagnostic=True)
        if state.big_endian_variables or state.version!=0x00103201:
            raise ValueError("unsupported state encoding")
        def var(section,name,size):
            return _var_bytes(state,section,name,size)
        def reg(name,size=2):
            return int.from_bytes(var("VDC0",name,size),"little")
        if (reg("HDR")&0x7f)!=39 or (reg("VDR")&0x1ff)!=199:
            raise ValueError("unsupported active raster")
        payload=(var("VDC0","VRAM",65536)+var("VDC0","SAT",512)+
                 var("VCE","color_table",1024)+
                 b"".join(var("VDC0",n,2) for n in ("CR","BXR","BYR","MWR")))
        result=subprocess.run([sys.argv[1]],input=payload,stdout=subprocess.PIPE,
                              check=True,timeout=30).stdout
        if len(result)!=320*200*3:
            raise ValueError("invalid native raster length")
        with Image.open(io.BytesIO(screen)) as image:
            if image.size!=(864,696):
                raise ValueError("unsupported screenshot dimensions")
            observed=image.convert("RGB").load()
            mismatches=0
            for y in range(200):
                for x in range(320):
                    i=(y*320+x)*3
                    # Pixel-center samples of the captured SDL window. This
                    # mapping is specific to the pinned 864x696 screenshot.
                    expected=observed[round(26+2.53*(x+.5)),round(56+3*(y+.5))]
                    mismatches+=tuple(result[i:i+3])!=expected
        print(f"Native static dungeon scanout: {mismatches}/64000 mismatches")
        return int(mismatches!=0)
    except (OSError,ValueError,StateFormatError,subprocess.SubprocessError) as exc:
        print(f"FAIL: {exc}",file=sys.stderr)
        return 1

if __name__=="__main__":
    sys.exit(main())
