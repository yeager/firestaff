#!/usr/bin/env python3
"""Instrument an isolated PCE Fast source for bounded VDC I/O snapshot replay.

Requires the production Theron PCE Fast trace build's patched source, including
instruction-PC and exact-frame snapshot hooks. Capture stops at the snapshot.
"""
from pathlib import Path
import sys

HELPER = r'''
// Optional CPU-port observations. This excludes VDC-internal DMA writes.
static FILE *TheronFastVdcIoFile;
static unsigned TheronFastVdcIoCount;
static unsigned TheronFastVdcIoStart;
static bool TheronFastVdcIoInit;
static bool TheronFastVdcIoFailed;
static bool TheronFastVdcIoClosed;
extern unsigned TheronPCEFastScriptFrame;

void TheronFastVdcIoWrite(uint32 logical, uint32 physical, uint8 value)
{
 if(TheronFastVdcIoClosed) return;
 if(!TheronFastVdcIoInit)
 {
  TheronFastVdcIoInit = true;
  const char *path = getenv("FIRESTAFF_THERON_FAST_VDC_IO_TRACE");
  const char *start = getenv("FIRESTAFF_THERON_FAST_VDC_IO_START_FRAME");
  char *end = NULL;
  unsigned long frame = start ? strtoul(start, &end, 10) : 0;
  if(!path || !*path || !start || end == start || *end || !frame ||
     frame > 10000000UL) return;
  TheronFastVdcIoStart = (unsigned)frame;
  TheronFastVdcIoFile = fopen(path, "wx");
  if(TheronFastVdcIoFile)
   fputs("FIRESTAFF_THERON_VDC_IO_TRACE_V1\nsource=mednafen-pce-fast-instrumented-vdc-io\n", TheronFastVdcIoFile);
 }
 if(!TheronFastVdcIoFile || TheronFastVdcIoFailed ||
    TheronPCEFastScriptFrame < TheronFastVdcIoStart) return;
 if(TheronFastVdcIoCount >= 2097152) { TheronFastVdcIoFailed = true; return; }
 if(fprintf(TheronFastVdcIoFile,
   "vdc_io_write sequence=%u timestamp=%u logical_address=%04x physical_address=%06x value=%02x writer_pc=%04x writer_physical_pc=%06x a=%02x x=%02x y=%02x\n",
   TheronFastVdcIoCount++, HuCPU.timestamp, logical, physical, value,
   TheronTraceInstructionPC, TheronTraceInstructionPhysicalPC, HuCPU.A, HuCPU.X, HuCPU.Y) < 0)
  TheronFastVdcIoFailed = true;
}

static void TheronFastVdcIoBoundary(void)
{
 TheronFastVdcIoClosed = true;
 if(!TheronFastVdcIoFile) return;
 if(!TheronFastVdcIoFailed && TheronFastVdcIoCount)
  fprintf(TheronFastVdcIoFile, "vdc_snapshot_boundary sequence=%u timestamp=%u\n",
          TheronFastVdcIoCount, HuCPU.timestamp);
 fclose(TheronFastVdcIoFile);
 TheronFastVdcIoFile = NULL;
}
'''


def replace_once(text, anchor, replacement):
    if text.count(anchor) != 1:
        raise ValueError(f"expected one anchor: {anchor[:70]}")
    return text.replace(anchor, replacement, 1)


def main():
    if len(sys.argv) != 2:
        raise SystemExit("usage: instrument_mednafen_theron_pce_fast_vdc_io_snapshot.py SOURCE")
    root = Path(sys.argv[1]) / "src/pce_fast"
    paths = [root / n for n in ("pce.cpp", "huc6280.cpp", "vdc.cpp")]
    try:
        pce, huc, vdc = [p.read_text(encoding="utf-8") for p in paths]
        if HELPER in pce:
            if "TheronFastVdcIoWrite(A & 0xffff, physical, V);" not in huc or \
               "TheronFastVdcIoWrite(A, 0x80000000u | A, V);" not in vdc:
                raise ValueError("incomplete previous instrumentation")
            return
        anchor = "static void TheronPCEFastMaybeWriteFrameSnapshot(EmulateSpecStruct *espec)"
        pce = replace_once(pce, anchor, HELPER + "\n" + anchor)
        anchor = ' if(complete)\n {\n  FILE *receipt = fopen(receipt_path, "wx");'
        pce = replace_once(pce, anchor, " if(complete) TheronFastVdcIoBoundary();\n" + anchor)
        anchor = "static INLINE void WrMem(unsigned int A, uint8 V)\n{"
        huc = replace_once(huc, anchor, "extern void TheronFastVdcIoWrite(uint32, uint32, uint8);\n" + anchor)
        anchor = " uint32 physical = (wmpr << 13) | (A & 0x1FFF);"
        huc = replace_once(huc, anchor, anchor + "\n if(physical >= 0x1fe000 && physical < 0x1fe400) TheronFastVdcIoWrite(A & 0xffff, physical, V);")
        anchor = "DECLFW(VDC_Write_ST)\n{"
        vdc = replace_once(vdc, anchor, "extern void TheronFastVdcIoWrite(uint32, uint32, uint8);\n" + anchor +
                           "\n TheronFastVdcIoWrite(A, 0x80000000u | A, V);")
        for path, content in zip(paths, (pce, huc, vdc)):
            path.write_text(content, encoding="utf-8")
    except (OSError, ValueError) as exc:
        raise SystemExit(f"FAIL: {exc}") from exc


if __name__ == "__main__":
    main()
