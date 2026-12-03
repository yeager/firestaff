#!/usr/bin/env python3
"""Install a bounded observer for the authenticated JP $3809/$3810 TAI pair."""

from pathlib import Path
import sys


OLD_TAI = (
    "#define BMT_TAI BMT_PREHONK(TAI); {HuCPU.bmt_alternate = 0; "
    "do { ADDCYC(6); WrMem(HuCPU.bmt_dest, "
    "RdMem(HuCPU.bmt_src + HuCPU.bmt_alternate)); HuCPU.bmt_dest++; "
    "HuCPU.bmt_alternate ^= 1; BMT_HONKHONK(TAI); HuCPU.bmt_length--; } "
    "while(HuCPU.bmt_length); }"
)

HELPERS = r'''static FILE *TheronSourceWindowTAITraceFile;
static bool TheronSourceWindowTAITraceAttempted;
static bool TheronSourceWindowTAIActive;
static FILE *TheronSourceWindowTAITraceOpen(void)
{
 if(!TheronSourceWindowTAITraceAttempted)
 {
  const char *path = getenv("FIRESTAFF_THERON_TAI_SOURCE_WINDOW_TRACE");
  TheronSourceWindowTAITraceAttempted = true;
  if(path && *path)
  {
   TheronSourceWindowTAITraceFile = fopen(path, "w");
   if(TheronSourceWindowTAITraceFile)
   {
    const char *capture_id = getenv("FIRESTAFF_THERON_CAPTURE_ID");
    fprintf(TheronSourceWindowTAITraceFile,
            "source=mednafen-pce-fast-theron-tai-source-window-v1 event_sequence_source=TheronTraceCDSharedEventSequence instrumentation=FIRESTAFF_THERON_TAI_SOURCE_WINDOW_TRACE_V1 capture_id=%s\n",
            capture_id ? capture_id : "unavailable");
    fflush(TheronSourceWindowTAITraceFile);
   }
  }
 }
 return TheronSourceWindowTAITraceFile;
}
static bool TheronSourceWindowTAI(unsigned int pc)
{
 if((pc != 0x3809 && pc != 0x3810) || HuCPU.MPR[1] != 0xF8 ||
    (pc & 0x1FFF) > 0x1FF9)
  return false;
 const uint8 *code = (const uint8 *)(HuCPU.FastPageR[pc >> 13] + pc);
 const uint16 source = code[1] | ((uint16)code[2] << 8);
 const uint16 destination = code[3] | ((uint16)code[4] << 8);
 const uint16 length = code[5] | ((uint16)code[6] << 8);
 return code[0] == 0xF3 &&
        ((pc == 0x3809 && source == 0x3985 && destination == 0x2000 &&
          length == 0x00DC) ||
         (pc == 0x3810 && source == 0x3985 && destination == 0x2702 &&
          length == 0x10FE));
}
static bool TheronSourceWindowTAIStart(unsigned int pc)
{
 if(pc != 0x3809 && pc != 0x3810)
  return false;
 FILE *trace = TheronSourceWindowTAITraceOpen();
 if(!trace)
  return false;
 const uint8 *code = (const uint8 *)(HuCPU.FastPageR[pc >> 13] + pc);
 const bool valid = TheronSourceWindowTAI(pc);
 const uint32 event_sequence = TheronTraceCDSharedEventSequence++;
 fprintf(trace,
         "tai_start event_sequence=%u instruction_pc=%04x instruction_physical_pc=%06x source=%04x destination=%04x length=%04x source_mpr=%02x destination_mpr=%02x code_valid=%u code_bytes=%02x%02x%02x%02x%02x%02x%02x\n",
         event_sequence, pc, TheronTraceInstructionPhysicalPC,
         HuCPU.bmt_src, HuCPU.bmt_dest, HuCPU.bmt_length,
         HuCPU.MPR[HuCPU.bmt_src >> 13], HuCPU.MPR[HuCPU.bmt_dest >> 13],
         valid ? 1 : 0, code[0], code[1], code[2], code[3], code[4],
         code[5], code[6]);
 fflush(trace);
 return valid;
}
static void TheronSourceWindowTAIByte(unsigned int source,
                                      unsigned int destination,
                                      unsigned int alternating_bit,
                                      uint8 value)
{
 FILE *trace = TheronSourceWindowTAITraceOpen();
 if(!trace)
  return;
 const unsigned int source_slot = source >> 13;
 const unsigned int destination_slot = destination >> 13;
 const uint32 source_physical = ((uint32)HuCPU.MPR[source_slot] << 13) |
                                (source & 0x1FFF);
 const uint32 destination_physical =
  ((uint32)HuCPU.MPR[destination_slot] << 13) | (destination & 0x1FFF);
 const uint32 event_sequence = TheronTraceCDSharedEventSequence++;
 fprintf(trace,
         "tai_byte event_sequence=%u instruction_pc=%04x row_source=%04x source_physical=%06x destination=%04x destination_physical=%06x alternating_bit=%u value=%02x remaining_length=%04x\n",
         event_sequence, TheronTraceInstructionPC, source, source_physical,
         destination, destination_physical, alternating_bit, value,
         HuCPU.bmt_length);
 fflush(trace);
}
'''

NEW_TAI = (
    "#define BMT_TAI BMT_PREHONK(TAI); "
    "{ TheronSourceWindowTAIActive = "
    "TheronSourceWindowTAIStart(TheronTraceInstructionPC); "
    "HuCPU.bmt_alternate = 0; do { ADDCYC(6); "
    "if(TheronSourceWindowTAIActive) { "
    "const unsigned int source = HuCPU.bmt_src + HuCPU.bmt_alternate; "
    "const unsigned int destination = HuCPU.bmt_dest; "
    "const unsigned int alternating_bit = HuCPU.bmt_alternate; "
    "const uint8 value = RdMem(source); "
    "TheronSourceWindowTAIByte(source, destination, alternating_bit, value); "
    "WrMem(destination, value); "
    "} else WrMem(HuCPU.bmt_dest, "
    "RdMem(HuCPU.bmt_src + HuCPU.bmt_alternate)); HuCPU.bmt_dest++; "
    "HuCPU.bmt_alternate ^= 1; BMT_HONKHONK(TAI); HuCPU.bmt_length--; } "
    "while(HuCPU.bmt_length); TheronSourceWindowTAIActive = false; }"
)


def main() -> None:
    if len(sys.argv) != 2:
        raise SystemExit(
            "usage: instrument_mednafen_theron_pce_fast_tai_source_window.py SOURCE_ROOT"
        )
    source = Path(sys.argv[1]) / "src/pce_fast/huc6280.cpp"
    if not source.is_file():
        raise SystemExit("FAIL: PCE Fast HuC6280 source is unavailable")
    text = source.read_text(encoding="utf-8")
    if "TheronSourceWindowTAIByte" in text:
        if NEW_TAI in text and HELPERS in text:
            print("PASS: TAI source-window observer already installed")
            return
        raise SystemExit("FAIL: partial TAI source-window observer installation")
    if text.count(OLD_TAI) != 1:
        raise SystemExit("FAIL: expected one canonical PCE Fast TAI macro")
    anchor = "#define BMT_PREHONK(pork) HuCPU.in_block_move = IBM_##pork;\n"
    if text.count(anchor) != 1:
        raise SystemExit("FAIL: expected one PCE Fast block-transfer helper anchor")
    text = text.replace(anchor, HELPERS + "\n" + anchor, 1)
    text = text.replace(OLD_TAI, NEW_TAI, 1)
    source.write_text(text, encoding="utf-8")
    print("PASS: installed exact-PC TAI observer for JP $3809/$3810")


if __name__ == "__main__":
    main()
