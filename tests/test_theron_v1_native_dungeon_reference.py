#!/usr/bin/env python3
"""Check a source-owned native helper against an authenticated gameplay state."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"tools"))
from inspect_theron_mednafen_pce_fast_state import read_state, _var_bytes, StateFormatError

STATE_SHA="d9f596eaeee63a88ec2b955b296b8358a08c9b96d310119c5fe48114415c3791"
JP_TRACK_MD5={"b7afb338ad31be1025b53f9aff12d73a",
              "62a39bbf43415c9739c41c2481080a49"}

def main():
    if len(sys.argv)!=2:
        return 2
    state=os.environ.get("FIRESTAFF_THERON_DUNGEON_STATE")
    track=os.environ.get("FIRESTAFF_THERON_TRACK02_JP_RAW") or \
        os.environ.get("FIRESTAFF_THERON_TRACK02_JP_ISO")
    if not state or not track:
        print("SKIP: private dungeon state and original JP track required")
        return 77
    try:
        path=Path(state)
        if hashlib.sha256(path.read_bytes()).hexdigest()!=STATE_SHA:
            raise ValueError("unexpected dungeon state")
        digest=hashlib.md5()
        with Path(track).open("rb") as stream:
            for chunk in iter(lambda:stream.read(1024*1024),b""):
                digest.update(chunk)
        md5=digest.hexdigest()
        if md5 not in JP_TRACK_MD5:
            raise ValueError("unexpected JP track")
        _,s=read_state(path,allow_empty_preview_diagnostic=True)
        if s.big_endian_variables or s.version!=0x00103201:
            raise ValueError("unsupported state encoding")
        def var(section,name,size):
            return _var_bytes(s,section,name,size)
        header=(var("CPU","PC",2)+b"".join(var("CPU",n,1) for n in ("A","X","Y","P","S")))
        payload=(header+var("CPU","MPR",8)+var("MAIN","BaseRAM",8192)+
                 var("HuC","ROMSpace + 0x68 * 8192",262144)+var("HuC","SaveRAM",2048))
        registers=("MAWR","MARR",None,None,None,"CR","RCR","BXR","BYR",
                   "MWR","HSR","HDR","VSR","VDR","VCR","DCR","SOUR",
                   "DESR","LENR","SATB")
        payload+=var("VDC0","VRAM",65536)
        payload+=b"".join(var("VDC0",name,2) if name else bytes(2)
                          for name in registers)
        payload+=bytes(2*(32-len(registers)))
        payload+=(var("VDC0","select",1)+var("VDC0","write_latch",1)+
                  var("VDC0","read_buffer",2)+var("VDC0","status",1))
        return subprocess.run([sys.argv[1],track,md5],input=payload,timeout=30).returncode
    except (OSError,ValueError,StateFormatError,subprocess.SubprocessError) as exc:
        print(f"FAIL: {exc}",file=sys.stderr)
        return 1

if __name__=="__main__":
    sys.exit(main())
