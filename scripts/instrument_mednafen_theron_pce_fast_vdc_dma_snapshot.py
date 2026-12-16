#!/usr/bin/env python3
"""Add a bounded VDC-internal VRAM DMA write observer to isolated PCE Fast.

Requires the production Theron PCE Fast source with exact-frame snapshot
instrumentation. The observer stops at the snapshot's shared event boundary.
"""
from pathlib import Path
import sys

HELPER = r'''
// Observe actual VRAM-to-VRAM DMA writes. SAT DMA is outside this stream.
extern unsigned TheronPCEFastScriptFrame;
extern uint32 TheronTraceCDSharedEventSequence;
static FILE *TheronFastVdcDmaFile;
static unsigned TheronFastVdcDmaStart;
static unsigned TheronFastVdcDmaCount;
static bool TheronFastVdcDmaInitialized;
static bool TheronFastVdcDmaFailed;
static bool TheronFastVdcDmaClosed;
static bool TheronFastVdcDmaHaveSource;
static uint16 TheronFastVdcDmaSource;

static void TheronFastVdcDmaInit(void)
{
 if(TheronFastVdcDmaInitialized) return;
 TheronFastVdcDmaInitialized = true;
 const char *path = getenv("FIRESTAFF_THERON_PCE_FAST_VDC_DMA_WRITE_TRACE");
 const char *start = getenv("FIRESTAFF_THERON_PCE_FAST_VDC_DMA_WRITE_START_FRAME");
 char *end = NULL;
 unsigned long frame = start ? strtoul(start, &end, 10) : 0;
 if(!path || !*path || !start || end == start || *end || !frame ||
    frame > 10000000UL) return;
 TheronFastVdcDmaStart = (unsigned)frame;
 TheronFastVdcDmaFile = fopen(path, "wx");
 if(!TheronFastVdcDmaFile) return;
 if(fputs("FIRESTAFF_THERON_PCE_FAST_VDC_DMA_WRITE_TRACE_V1\n"
          "source=mednafen-1.32.1-pce-fast-vdc-dma-write\n",
          TheronFastVdcDmaFile) < 0)
  TheronFastVdcDmaFailed = true;
}

static void TheronFastVdcDmaRead(vdc_t *vdc)
{
 TheronFastVdcDmaSource = vdc->SOUR;
 TheronFastVdcDmaHaveSource = true;
}

static void TheronFastVdcDmaWrite(vdc_t *vdc)
{
 const bool have_source = TheronFastVdcDmaHaveSource;
 TheronFastVdcDmaHaveSource = false;
 if(TheronFastVdcDmaClosed) return;
 TheronFastVdcDmaInit();
 if(!TheronFastVdcDmaFile || TheronFastVdcDmaFailed ||
    TheronPCEFastScriptFrame < TheronFastVdcDmaStart) return;
 if(VDC_TotalChips != 1 || vdc != &vdc_chips[0] ||
    !have_source || TheronFastVdcDmaCount >= 2097152)
 {
  TheronFastVdcDmaFailed = true;
  return;
 }
 const uint32 event = TheronTraceCDSharedEventSequence++;
 if(fprintf(TheronFastVdcDmaFile,
            "vdc_dma_write sequence=%u event_sequence=%u address=%04x value=%04x source_address=%04x\n",
            TheronFastVdcDmaCount++, event, (unsigned)vdc->DESR,
            (unsigned)vdc->DMAReadBuffer, (unsigned)TheronFastVdcDmaSource) < 0)
  TheronFastVdcDmaFailed = true;
}

void TheronFastVdcDmaBoundary(void)
{
 TheronFastVdcDmaClosed = true;
 TheronFastVdcDmaInit();
 if(!TheronFastVdcDmaFile) return;
 if(!TheronFastVdcDmaFailed && VDC_TotalChips == 1 &&
    TheronPCEFastScriptFrame >= TheronFastVdcDmaStart)
  fprintf(TheronFastVdcDmaFile, "vdc_dma_boundary sequence=%u next_event_sequence=%u\n",
          TheronFastVdcDmaCount, TheronTraceCDSharedEventSequence);
 fclose(TheronFastVdcDmaFile);
 TheronFastVdcDmaFile = NULL;
}
'''


def replace_once(text, anchor, replacement):
    if text.count(anchor) != 1:
        raise ValueError(f"expected one anchor: {anchor[:70]}")
    return text.replace(anchor, replacement, 1)


def main():
    if len(sys.argv) != 2:
        raise SystemExit("usage: instrument_mednafen_theron_pce_fast_vdc_dma_snapshot.py SOURCE")
    root = Path(sys.argv[1]) / "src/pce_fast"
    pce_path, vdc_path = root / "pce.cpp", root / "vdc.cpp"
    try:
        pce, vdc = pce_path.read_text(encoding="utf-8"), vdc_path.read_text(encoding="utf-8")
        if HELPER in vdc:
            if "if(complete) { extern void TheronFastVdcDmaBoundary(void); TheronFastVdcDmaBoundary(); }" not in pce or \
               "TheronFastVdcDmaWrite(vdc);" not in vdc or \
               "TheronFastVdcDmaRead(vdc);" not in vdc:
                raise ValueError("incomplete previous instrumentation")
            return
        anchor = "static void DoDMA(vdc_t *vdc)"
        vdc = replace_once(vdc, anchor, HELPER + "\n" + anchor)
        anchor = "       vdc->DMAReadBuffer = vdc->VRAM[vdc->SOUR];"
        vdc = replace_once(vdc, anchor, anchor + "\n       TheronFastVdcDmaRead(vdc);")
        anchor = "        vdc->VRAM[vdc->DESR] = vdc->DMAReadBuffer;"
        vdc = replace_once(vdc, anchor, anchor + "\n        TheronFastVdcDmaWrite(vdc);")
        anchor = ' if(complete)\n {\n  FILE *receipt = fopen(receipt_path, "wx");'
        pce = replace_once(pce, anchor, " if(complete) { extern void TheronFastVdcDmaBoundary(void); TheronFastVdcDmaBoundary(); }\n" + anchor)
        pce_path.write_text(pce, encoding="utf-8")
        vdc_path.write_text(vdc, encoding="utf-8")
    except (OSError, ValueError) as exc:
        raise SystemExit(f"FAIL: {exc}") from exc


if __name__ == "__main__":
    main()
