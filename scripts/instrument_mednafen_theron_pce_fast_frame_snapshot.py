#!/usr/bin/env python3
"""Add a one-shot, exact-frame PCE Fast VDC/VCE snapshot hook.

The hook samples VDC, VCE, SAT and VDC registers immediately after the chosen
rendered frame. It writes exclusive raw artifacts and creates a receipt last,
so incomplete bundles cannot be mistaken for an atomic capture. It observes
emulator state only; it assigns no Theron gameplay semantics.
"""

from pathlib import Path
import sys


HELPERS = r'''static unsigned TheronPCEFastRenderedFrame;
static bool TheronPCEFastFrameSnapshotDumped;
extern unsigned TheronPCEFastScriptFrame;
extern uint32 TheronTraceCDSharedEventSequence;

static bool TheronPCEFastWriteFrameLE16(const char *path,
                                        const uint16 *values,
                                        size_t count)
{
 if(!path || !*path || !values)
  return false;
 FILE *file = fopen(path, "wbx");
 if(!file)
  return false;
 bool complete = true;
 for(size_t i = 0; i < count; i++)
 {
  const uint8 bytes[2] = { (uint8)(values[i] & 0xFF),
                           (uint8)(values[i] >> 8) };
  if(fwrite(bytes, 1, sizeof(bytes), file) != sizeof(bytes))
  {
   complete = false;
   break;
  }
 }
 const bool closed = fclose(file) == 0;
 return complete && closed;
}

static bool TheronPCEFastWriteSurface(const char *path,
                                     const Mednafen::MDFN_Surface *surface)
{
 if(!path || !*path || !surface || surface->w <= 0 || surface->h <= 0 ||
    surface->pitchinpix < surface->w ||
    (surface->format.opp != 1 && surface->format.opp != 2 &&
     surface->format.opp != 4))
  return false;
 FILE *file = fopen(path, "wbx");
 if(!file)
  return false;
 const uint8 *pixels;
 if(surface->format.opp == 1)
  pixels = surface->pix<uint8>();
 else if(surface->format.opp == 2)
  pixels = (const uint8 *)surface->pix<uint16>();
 else
  pixels = (const uint8 *)surface->pix<uint32>();
 bool complete = pixels != NULL;
 for(int y = 0; y < surface->h && complete; y++)
  complete = fwrite(pixels + (size_t)y * (size_t)surface->pitchinpix *
                    surface->format.opp, 1,
                    (size_t)surface->w * surface->format.opp,
                    file) == (size_t)surface->w * surface->format.opp;
 const bool closed = fclose(file) == 0;
 return complete && closed;
}

static void TheronPCEFastMaybeWriteFrameSnapshot(EmulateSpecStruct *espec)
{
 static bool initialized;
 static unsigned target_frame = ~0U;
 if(!initialized)
 {
  const char *text = getenv("FIRESTAFF_THERON_PCE_FAST_FRAME_SNAPSHOT_FRAME");
  if(text && *text)
  {
   char *end = NULL;
   const unsigned long value = strtoul(text, &end, 10);
   if(end != text && end && !*end && value > 0 && value <= 10000000UL)
    target_frame = (unsigned)value;
  }
  initialized = true;
 }
 if(TheronPCEFastFrameSnapshotDumped ||
    target_frame == ~0U || TheronPCEFastRenderedFrame != target_frame ||
    IsSGX || VDC_TotalChips != 1)
  return;

 const char *prefix = getenv("FIRESTAFF_THERON_PCE_FAST_FRAME_SNAPSHOT_PREFIX");
 char vram_path[4096], sat_path[4096], vce_path[4096];
 char state_path[4096], surface_path[4096], receipt_path[4096];
 const vdc_t *vdc = &vdc_chips[0];
 if(!prefix || !*prefix ||
    snprintf(vram_path, sizeof(vram_path), "%s.vram", prefix) >= (int)sizeof(vram_path) ||
    snprintf(sat_path, sizeof(sat_path), "%s.sat", prefix) >= (int)sizeof(sat_path) ||
    snprintf(vce_path, sizeof(vce_path), "%s.vce", prefix) >= (int)sizeof(vce_path) ||
    snprintf(state_path, sizeof(state_path), "%s.vdc-state", prefix) >= (int)sizeof(state_path) ||
    snprintf(surface_path, sizeof(surface_path), "%s.surface", prefix) >= (int)sizeof(surface_path) ||
    snprintf(receipt_path, sizeof(receipt_path), "%s.receipt", prefix) >= (int)sizeof(receipt_path))
  return;

 bool complete = TheronPCEFastWriteFrameLE16(vram_path, vdc->VRAM, 0x8000) &&
                 TheronPCEFastWriteFrameLE16(sat_path, vdc->SAT, 0x100) &&
                 TheronPCEFastWriteFrameLE16(vce_path, vce.color_table, 0x200) &&
                 TheronPCEFastWriteSurface(surface_path, espec->surface);
 FILE *state = complete ? fopen(state_path, "wx") : NULL;
 if(!state)
  complete = false;
 if(state)
 {
  complete = fprintf(state,
      "FIRESTAFF_THERON_VDC_STATE_V1\n"
      "vdc=0 bxr=%04x byr=%04x mwr=%04x hsr=%04x hdr=%04x vsr=%04x vdr=%04x vcr=%04x cr=%04x\n",
      (unsigned)vdc->BXR, (unsigned)vdc->BYR, (unsigned)vdc->MWR,
      (unsigned)vdc->HSR, (unsigned)vdc->HDR, (unsigned)vdc->VSR,
      (unsigned)vdc->VDR, (unsigned)vdc->VCR, (unsigned)vdc->CR) > 0;
  if(fclose(state) != 0)
   complete = false;
 }
 if(complete)
 {
  FILE *receipt = fopen(receipt_path, "wx");
  if(receipt)
  {
   complete = fprintf(receipt,
       "FIRESTAFF_THERON_PCE_FAST_VDC_FRAME_RECEIPT_V1\n"
       "capture_boundary=after_VDC_RunFrame\n"
       "rendered_frame=%u\n"
       "input_script_frame=%u\n"
       "event_sequence=%u\n"
       "cpu_timestamp=%u\n"
       "vdc_chips=%d\n"
       "vce_cr=%02x\n"
       "dot_clock=%02x\n"
       "surface_width=%d\n"
       "surface_height=%d\n"
       "surface_pitchinpix=%d\n"
       "surface_opp=%u\n"
       "surface_format=%016llx\n"
       "display_rect=%d,%d,%d,%d\n"
       "vram_bytes=65536\n"
       "sat_bytes=512\n"
       "vce_bytes=1024\n",
       TheronPCEFastRenderedFrame, TheronPCEFastScriptFrame,
       TheronTraceCDSharedEventSequence++, HuCPU.timestamp,
       VDC_TotalChips, (unsigned)vce.CR, (unsigned)vce.dot_clock,
       espec->surface->w, espec->surface->h, espec->surface->pitchinpix,
       (unsigned)espec->surface->format.opp,
       (unsigned long long)espec->surface->format.tag,
       espec->DisplayRect.x, espec->DisplayRect.y,
       espec->DisplayRect.w, espec->DisplayRect.h) > 0;
   if(fclose(receipt) != 0)
    complete = false;
  }
  else
   complete = false;
 }
 MDFN_printf("Theron PCE Fast frame snapshot frame=%u %s\n",
             TheronPCEFastRenderedFrame,
             complete ? "written" : "incomplete");
 TheronPCEFastFrameSnapshotDumped = true;
}
'''


def main() -> None:
    if len(sys.argv) != 2:
        raise SystemExit(
            "usage: instrument_mednafen_theron_pce_fast_frame_snapshot.py SOURCE"
        )
    source = Path(sys.argv[1])
    pce = source / "src/pce_fast/pce.cpp"
    if not pce.is_file():
        raise SystemExit("FAIL: isolated Mednafen PCE Fast source is unavailable")
    text = pce.read_text(encoding="utf-8")
    shared_sequence_source = source / "src/pce_fast/pcecd.cpp"
    input_source = source / "src/pce_fast/input.cpp"
    if not shared_sequence_source.is_file() or "TheronTraceCDSharedEventSequence" not in shared_sequence_source.read_text(encoding="utf-8"):
        raise SystemExit("FAIL: PCE Fast shared event-sequence hook is required")
    if not input_source.is_file() or "TheronPCEFastScriptFrame" not in input_source.read_text(encoding="utf-8"):
        raise SystemExit("FAIL: PCE Fast scripted-input frame hook is required")
    marker = "TheronPCEFastMaybeWriteFrameSnapshot"
    if marker in text:
        print("OK: exact-frame PCE Fast snapshot hook already installed")
        return

    include_anchor = '#include "vdc.h"\n'
    if text.count(include_anchor) != 1:
        raise SystemExit("FAIL: expected one PCE Fast VDC include anchor")
    text = text.replace(
        include_anchor,
        include_anchor + "#include <stdio.h>\n#include <stdlib.h>\n",
        1,
    )

    helper_anchor = "int pce_overclocked;\n"
    if text.count(helper_anchor) != 1:
        raise SystemExit("FAIL: expected one PCE Fast helper insertion anchor")
    text = text.replace(helper_anchor, helper_anchor + "\n" + HELPERS, 1)

    frame_anchor = " VDC_RunFrame(espec, IsHES);\n"
    if text.count(frame_anchor) != 1:
        raise SystemExit("FAIL: expected one PCE Fast frame-render anchor")
    text = text.replace(
        frame_anchor,
        frame_anchor
        + " TheronPCEFastRenderedFrame++;\n"
        + " TheronPCEFastMaybeWriteFrameSnapshot(espec);\n",
        1,
    )
    pce.write_text(text, encoding="utf-8")
    print("OK: installed one-shot PCE Fast frame snapshot hook")


if __name__ == "__main__":
    main()
