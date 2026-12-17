#!/usr/bin/env python3
"""Instrument an external Mednafen 1.32.1 source tree for the boot RBW capture.

Run on a disposable copy of upstream source, never on a runtime dependency.
Set THERON_BOOT_RBW_PREFIX when running pce_fast with authentic media.
The resulting .trace and .ram feed verify_direct_boot_ram_rbw.py. A .done
file is written when execution reaches $4511. No firmware or game bytes
are embedded in this tool.
"""
import argparse
import hashlib
from pathlib import Path

SOURCE_SHA = "362dbafa3b655c863f9948eef709b351ab9d8fda60c26da6749d002c2f9c7ab3"

HOOK = r'''
static bool boot_active;
static bool boot_written[8192], boot_read[8192];
static unsigned boot_pc, boot_physical;
static FILE *boot_trace;
static void BootWrite(unsigned offset)
{
 if(boot_active && offset<8192) boot_written[offset]=true;
}
static uint8 BootRead(unsigned offset,uint8 value)
{
 if(boot_active && offset<8192 && !boot_written[offset] && !boot_read[offset]) {
  boot_read[offset]=true;
  fprintf(boot_trace,"offset=%04x value=%02x pc=%04x physicalpc=%06x\n",
          offset,value,boot_pc,boot_physical);
 }
 return value;
}
static void BootZWrite(unsigned offset)
{
 if(HuCPU.MPR[1]>=0xf8 && HuCPU.MPR[1]<=0xfb) BootWrite(offset);
}
static uint8 BootZRead(unsigned offset,uint8 value)
{
 if(HuCPU.MPR[1]>=0xf8 && HuCPU.MPR[1]<=0xfb) return BootRead(offset,value);
 return value;
}
static void BootBoundary(unsigned pc,const uint8 *ram)
{
 boot_pc=pc;
 boot_physical=(HuCPU.MPR[pc>>13]<<13)|(pc&8191);
 const char *prefix=getenv("THERON_BOOT_RBW_PREFIX");
 if(!prefix) return;
 char path[4096];
 if(!boot_active && pc==0x4002 && HuCPU.MPR[2]==0x80 && !boot_trace) {
  if(snprintf(path,sizeof(path),"%s.trace",prefix)>=(int)sizeof(path)) return;
  boot_trace=fopen(path,"wx");
  if(!boot_trace) return;
  if(snprintf(path,sizeof(path),"%s.ram",prefix)>=(int)sizeof(path)) exit(1);
  FILE *f=fopen(path,"wbx");
  if(!f || fwrite(ram,1,8192,f)!=8192) exit(1);
  fclose(f);
  boot_active=true;
 } else if(boot_active && pc==0x4511 && HuCPU.MPR[2]==0x80) {
  boot_active=false;
  fclose(boot_trace);
  if(snprintf(path,sizeof(path),"%s.done",prefix)>=(int)sizeof(path)) return;
  FILE *f=fopen(path,"wx");
  if(f) {fputs("pc=4511\n",f);fclose(f);}
 }
}
'''

def instrument(source):
    def replace(old, new, count=1):
        nonlocal source
        if source.count(old) != count:
            raise ValueError(f"source anchor mismatch: {old!r}")
        source = source.replace(old, new)
    replace('#include "vdc.h"', '#include "vdc.h"\n#include <cstdio>\n#include <cstdlib>\n#include <cstring>')
    replace("static INLINE uint8 RdMem(unsigned int A)", HOOK + "\nstatic INLINE uint8 RdMem(unsigned int A)")
    replace("return(HuCPU.PCERead[wmpr]((wmpr << 13) | (A & 0x1FFF)));",
            "uint8 v=HuCPU.PCERead[wmpr]((wmpr << 13) | (A & 0x1FFF));\n"
            " if(wmpr>=0xf8 && wmpr<=0xfb) BootRead(A&8191,v);\n return v;")
    replace("HuCPU.PCEWrite[wmpr]((wmpr << 13) | (A & 0x1FFF), V);",
            "if(wmpr>=0xf8 && wmpr<=0xfb) BootWrite(A&8191);\n"
            " HuCPU.PCEWrite[wmpr]((wmpr << 13) | (A & 0x1FFF), V);")
    replace(" HU_Page1[0x100 + HU_S] = V;",
            " BootZWrite(0x100+HU_S); \\\n HU_Page1[0x100 + HU_S] = V;")
    replace("#define POP() HU_Page1[0x100 + ++HU_S]",
            "#define POP() (++HU_S, BootZRead(0x100+HU_S,HU_Page1[0x100+HU_S]))")
    source = source.replace("HU_Page1[tmp]", "BootZRead(tmp,HU_Page1[tmp])")
    source = source.replace("x=HU_Page1[EA]", "x=BootZRead(EA,HU_Page1[EA])")
    source = source.replace("HU_Page1[EA] = x;", "BootZWrite(EA); HU_Page1[EA] = x;")
    source = source.replace("HU_Page1[EA] = r;", "BootZWrite(EA); HU_Page1[EA] = r;")
    replace("b1 = RdAtPC();", "BootBoundary(GetRealPC(),HU_Page1);\n\t  b1 = RdAtPC();")
    return source

def replay_input(data):
    expected = "ec8d3f5e8f8ddc7198c62f43df6c817e09cfdb7232e3852ccb848dcc608e3f09"
    if hashlib.sha256(data).hexdigest() != expected:
        raise ValueError("input source SHA-256 does not match Mednafen 1.32.1")
    text = data.decode("latin1")
    anchor = "void INPUT_Frame(void)\n{"
    if text.count(anchor) != 1:
        raise ValueError("input frame anchor mismatch")
    text = text.replace(anchor, anchor + "\n static unsigned frame; ++frame;")
    anchor = "   pce_jp_data[x] = new_data;"
    if text.count(anchor) != 1:
        raise ValueError("input data anchor mismatch")
    text = text.replace(anchor, """
   /* Reference input holds I at frames 600 and 1200, then RUN at 1800. */
   if(x==0 && ((frame>=600 && frame<900) || (frame>=1200 && frame<1500)))
    new_data |= 1;
   if(x==0 && frame>=1800 && frame<2100) new_data |= 8;
""" + anchor)
    return text.encode("latin1")

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-root", required=True, type=Path,
                        help="disposable mednafen-1.32.1 source directory")
    parser.add_argument("--replay-input", action="store_true",
                        help="also apply the reference I/I/RUN input plan")
    parser.add_argument("--through-first-irq", action="store_true",
                        help="capture through the first System Card $E8E2 RTI")
    args = parser.parse_args()
    file = args.source_root / "src/pce_fast/huc6280.cpp"
    data = file.read_bytes()
    if hashlib.sha256(data).hexdigest() != SOURCE_SHA:
        parser.exit(1, "source SHA-256 does not match unmodified Mednafen 1.32.1\n")
    try:
        result = instrument(data.decode("latin1"))
        if args.through_first_irq:
            replacements = [
                ("static bool boot_active;", "static bool boot_active, boot_irq_return;"),
                ("} else if(boot_active && pc==0x4511 && HuCPU.MPR[2]==0x80) {",
                 "} else if(boot_active && pc==0xe8e2 && HuCPU.MPR[7]==0) {\n"
                 "  boot_irq_return=true;\n"
                 " } else if(boot_active && boot_irq_return) {"),
                ('fputs("pc=4511\\n",f)', 'fputs("first_irq_return\\n",f)'),
            ]
            for old, new in replacements:
                if result.count(old) != 1:
                    raise ValueError("first IRQ instrumentation anchor mismatch: " + old)
                result = result.replace(old, new)
        input_file = args.source_root / "src/pce_fast/input.cpp"
        input_data = replay_input(input_file.read_bytes()) if args.replay_input else None
        file.write_bytes(result.encode("latin1"))
        if input_data is not None:
            input_file.write_bytes(input_data)
    except (ValueError, OSError) as error:
        parser.exit(1, str(error) + "\n")
    print("Instrumented", file)

if __name__ == "__main__":
    main()
