#!/usr/bin/env python3
"""Install a bounded TII candidate observer; it does not trace the JP $3809 TAI window."""

from pathlib import Path
import sys


OLD_TII = (
    "#define BMT_TII BMT_PREHONK(TII); do { ADDCYC(6); "
    "WrMem(HuCPU.bmt_dest, RdMem(HuCPU.bmt_src)); HuCPU.bmt_src++; "
    "HuCPU.bmt_dest++; BMT_HONKHONK(TII); HuCPU.bmt_length--; } "
    "while(HuCPU.bmt_length);"
)

HELPERS = r'''static FILE *TheronSourceWindowTITraceFile;
static unsigned TheronSourceWindowTITraceRows;
static unsigned TheronSourceWindowTITraceMove;
static unsigned TheronTIICandidateStartCount;
static bool TheronSourceWindowTITraceAttempted;
static bool TheronSourceWindowTITraceTruncated;
static bool TheronTIICandidateTruncated;
static FILE *TheronSourceWindowTITraceOpen(void)
{
 if(!TheronSourceWindowTITraceAttempted)
 {
  const char *path = getenv("FIRESTAFF_THERON_TII_SOURCE_WINDOW_TRACE");
  TheronSourceWindowTITraceAttempted = true;
  if(path && *path)
  {
   TheronSourceWindowTITraceFile = fopen(path, "w");
   if(TheronSourceWindowTITraceFile)
   {
    fputs("source=mednafen-pce-fast-theron-tii-source-window-v1 event_sequence_source=TheronTraceCDSharedEventSequence\n",
          TheronSourceWindowTITraceFile);
    fflush(TheronSourceWindowTITraceFile);
   }
  }
 }
 return TheronSourceWindowTITraceFile;
}
static bool TheronSourceWindowTII(unsigned int pc)
{
 if((pc != 0x3809 && pc != 0x3810) || HuCPU.MPR[1] != 0xF8 ||
    (pc & 0x1FFF) > 0x1FF9)
  return false;
 const uint8 *code = (const uint8 *)(HuCPU.FastPageR[pc >> 13] + pc);
 const uint16 source = code[1] | ((uint16)code[2] << 8);
 const uint16 destination = code[3] | ((uint16)code[4] << 8);
 const uint16 length = code[5] | ((uint16)code[6] << 8);
 return code[0] == 0x73 &&
        ((pc == 0x3809 && source == 0x3985 && destination == 0x2000 &&
          length == 0x00DC) ||
         (pc == 0x3810 && source == 0x3985 && destination == 0x2702 &&
          length == 0x10FE));
}
static void TheronTIICandidateStart(unsigned int pc)
{
 FILE *trace = TheronSourceWindowTITraceOpen();
 if(!trace)
  return;
 if(TheronTIICandidateStartCount >= 4096)
 {
  if(!TheronTIICandidateTruncated)
  {
   fputs("tii_candidate_starts_truncated after_rows=4096 limit=4096\n", trace);
   fflush(trace);
   TheronTIICandidateTruncated = true;
  }
  return;
 }
 const bool code_valid = (pc & 0x1FFF) <= 0x1FF9;
 const uint8 *code = (const uint8 *)(HuCPU.FastPageR[pc >> 13] + pc);
 const uint32 event_sequence = TheronTraceCDSharedEventSequence++;
 fprintf(trace,
         "tii_candidate_start event_sequence=%u index=%u instruction_pc=%04x instruction_physical_pc=%06x source=%04x destination=%04x length=%04x source_mpr=%02x destination_mpr=%02x code_valid=%u code_bytes=",
         event_sequence, TheronTIICandidateStartCount++, pc,
         TheronTraceInstructionPhysicalPC, HuCPU.bmt_src, HuCPU.bmt_dest,
         HuCPU.bmt_length, HuCPU.MPR[HuCPU.bmt_src >> 13],
         HuCPU.MPR[HuCPU.bmt_dest >> 13], code_valid ? 1 : 0);
 if(code_valid)
  for(unsigned int i = 0; i < 7; i++)
   fprintf(trace, "%02x", code[i]);
 else
  fputs("unavailable", trace);
 fputc('\n', trace);
 fflush(trace);
}
static void TheronSourceWindowTIIStart(void)
{
 FILE *trace = TheronSourceWindowTITraceOpen();
 if(!trace)
  return;
 const uint8 *code = (const uint8 *)(HuCPU.FastPageR[
  TheronTraceInstructionPC >> 13] + TheronTraceInstructionPC);
 const uint32 event_sequence = TheronTraceCDSharedEventSequence++;
 fprintf(trace,
         "tii_start event_sequence=%u move=%u instruction_pc=%04x instruction_physical_pc=%06x source=%04x destination=%04x length=%04x source_mpr=%02x destination_mpr=%02x code_bytes=%02x%02x%02x%02x%02x%02x%02x\n",
         event_sequence, ++TheronSourceWindowTITraceMove,
         TheronTraceInstructionPC, TheronTraceInstructionPhysicalPC,
         HuCPU.bmt_src, HuCPU.bmt_dest, HuCPU.bmt_length,
         HuCPU.MPR[HuCPU.bmt_src >> 13], HuCPU.MPR[HuCPU.bmt_dest >> 13],
         code[0], code[1], code[2], code[3], code[4], code[5], code[6]);
 fflush(trace);
}
static void TheronSourceWindowTIIByte(unsigned int source,
                                      unsigned int destination,
                                      uint8 value)
{
 FILE *trace = TheronSourceWindowTITraceOpen();
 if(!trace)
  return;
 if(TheronSourceWindowTITraceRows >= 16384)
 {
  if(!TheronSourceWindowTITraceTruncated)
  {
   fprintf(trace, "tii_truncated after_rows=%u limit=16384\n",
           TheronSourceWindowTITraceRows);
   fflush(trace);
   TheronSourceWindowTITraceTruncated = true;
  }
  return;
 }
 const unsigned int source_slot = source >> 13;
 const unsigned int destination_slot = destination >> 13;
 const uint32 source_physical = ((uint32)HuCPU.MPR[source_slot] << 13) |
                                (source & 0x1FFF);
 const uint32 destination_physical =
  ((uint32)HuCPU.MPR[destination_slot] << 13) | (destination & 0x1FFF);
 const uint32 event_sequence = TheronTraceCDSharedEventSequence++;
 fprintf(trace,
         "tii_byte event_sequence=%u move=%u row=%u instruction_pc=%04x source=%04x source_physical=%06x destination=%04x destination_physical=%06x value=%02x remaining_length=%04x\n",
         event_sequence, TheronSourceWindowTITraceMove,
         TheronSourceWindowTITraceRows++, TheronTraceInstructionPC,
         source, source_physical, destination, destination_physical,
         value, HuCPU.bmt_length);
 fflush(trace);
}
'''


NEW_TII = (
    "#define BMT_TII BMT_PREHONK(TII); "
    "TheronTIICandidateStart(TheronTraceInstructionPC); "
    "if(TheronSourceWindowTII(TheronTraceInstructionPC)) "
    "TheronSourceWindowTIIStart(); "
    "do { ADDCYC(6); "
    "if(TheronSourceWindowTII(TheronTraceInstructionPC)) { "
    "const uint8 value = RdMem(HuCPU.bmt_src); "
    "TheronSourceWindowTIIByte(HuCPU.bmt_src, HuCPU.bmt_dest, value); "
    "WrMem(HuCPU.bmt_dest, value); "
    "} else WrMem(HuCPU.bmt_dest, RdMem(HuCPU.bmt_src)); "
    "HuCPU.bmt_src++; HuCPU.bmt_dest++; BMT_HONKHONK(TII); "
    "HuCPU.bmt_length--; } while(HuCPU.bmt_length);"
)


def main() -> None:
    if len(sys.argv) != 2:
        raise SystemExit(
            "usage: instrument_mednafen_theron_pce_fast_tii_source_window.py SOURCE_ROOT"
        )
    source = Path(sys.argv[1]) / "src/pce_fast/huc6280.cpp"
    if not source.is_file():
        raise SystemExit("FAIL: PCE Fast HuC6280 source is unavailable")
    text = source.read_text(encoding="utf-8")
    if "TheronSourceWindowTIIByte" in text:
        if NEW_TII in text and HELPERS in text:
            print("PASS: TII source-window observer already installed")
            return
        raise SystemExit("FAIL: partial TII source-window observer installation")
    if text.count(OLD_TII) != 1:
        raise SystemExit("FAIL: expected one canonical PCE Fast TII macro")
    anchor = "#define BMT_PREHONK(pork) HuCPU.in_block_move = IBM_##pork;\n"
    if text.count(anchor) != 1:
        raise SystemExit("FAIL: expected one PCE Fast block-transfer helper anchor")
    text = text.replace(anchor, HELPERS + "\n" + anchor, 1)
    text = text.replace(OLD_TII, NEW_TII, 1)
    source.write_text(text, encoding="utf-8")
    print("PASS: installed bounded TII candidate observer (TAI is not instrumented)")


if __name__ == "__main__":
    main()
