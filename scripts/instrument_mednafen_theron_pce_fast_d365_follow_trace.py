#!/usr/bin/env python3
"""Install an opt-in, source-checked observer for the JP D365 comparison."""

from pathlib import Path
import sys


MARKER = "FIRESTAFF_THERON_PCE_FAST_D365_FOLLOW_TRACE_V1"
FETCH = "\t  b1 = RdAtPC();\n"
DISPATCH = "\t  ADDCYC(CycTable[b1]);\n"
TRACE_BLOCK = r'''  /* FIRESTAFF_THERON_PCE_FAST_D365_FOLLOW_TRACE_V1 */
  {
   static FILE *trace = NULL;
   static bool initialized = false;
   static bool active = false;
   static bool complete = false;
   static unsigned stage = 0;
   static uint32 start_event = 0;
   static unsigned instruction_count = 0;
   if(!initialized)
   {
    const char *path = getenv("FIRESTAFF_THERON_D365_FOLLOW_TRACE");
    initialized = true;
    if(path && *path)
    {
     trace = fopen(path, "w");
     if(trace)
     {
      fputs("source=mednafen-pce-fast-d365-follow-v1 event_sequence_source=TheronTraceCDSharedEventSequence instrumentation=FIRESTAFF_THERON_PCE_FAST_D365_FOLLOW_TRACE_V1\n", trace);
      if(fflush(trace) != 0)
       fputs("FIRESTAFF_THERON_D365_FOLLOW_TRACE_ERROR error=header\n", stderr);
     }
     else
      fputs("FIRESTAFF_THERON_D365_FOLLOW_TRACE_ERROR error=open\n", stderr);
    }
   }
   if(trace && !complete)
   {
    const uint16 pc = TheronTraceInstructionPC;
    if(!active && pc == 0xD365 && b1 == 0xA5)
    {
     const unsigned page_slot = pc >> 13;
     const unsigned page_offset = pc & 0x1FFF;
     const unsigned page_bytes = 8192 - page_offset;
     const unsigned code_length = page_bytes < 8 ? page_bytes : 8;
     const uint8 *code = (const uint8 *)(HuCPU.FastPageR[page_slot] + pc);
     if(code_length == 8 && code[0] == 0xA5 && code[1] == 0xC9 &&
        code[2] == 0xC9 && code[3] == 0xFF && code[4] == 0xF0 &&
        code[5] == 0x51 && code[6] == 0xC9 && code[7] == 0x00)
     {
      start_event = TheronTraceCDSharedEventSequence++;
      active = true;
      stage = 1;
      fprintf(trace,
          "d365_follow_start event_sequence=%u logical_pc=%04x physical_pc=%06x code_bytes=a5c9c9fff051c900 mpr0=%02x mpr1=%02x mpr2=%02x mpr3=%02x mpr4=%02x mpr5=%02x mpr6=%02x mpr7=%02x\n",
          start_event, pc, TheronTraceInstructionPhysicalPC,
          HuCPU.MPR[0], HuCPU.MPR[1], HuCPU.MPR[2], HuCPU.MPR[3],
          HuCPU.MPR[4], HuCPU.MPR[5], HuCPU.MPR[6], HuCPU.MPR[7]);
     }
     else
     {
      fprintf(trace,
          "d365_follow_end status=source_window_mismatch logical_pc=%04x physical_pc=%06x opcode=%02x\n",
          pc, TheronTraceInstructionPhysicalPC, b1);
      complete = true;
     }
    }
    else if(active)
    {
     static const uint16 expected_pcs[] = {0xD367, 0xD369, 0};
     const unsigned expected_pc = expected_pcs[stage - 1];
     const unsigned page_slot = pc >> 13;
     const unsigned page_offset = pc & 0x1FFF;
     const unsigned page_bytes = 8192 - page_offset;
     const unsigned code_length = page_bytes < 4 ? page_bytes : 4;
     const uint8 *code = (const uint8 *)(HuCPU.FastPageR[page_slot] + pc);
     char code_bytes[9];
     for(unsigned i = 0; i < code_length; i++)
      snprintf(code_bytes + i * 2, 3, "%02x", code[i]);
     code_bytes[code_length * 2] = '\0';
     const uint32 event_sequence = TheronTraceCDSharedEventSequence++;
     bool source_match = pc == expected_pc;
     if(stage == 1)
      source_match = source_match && b1 == 0xC9 && code_length >= 2 &&
                     code[0] == 0xC9 && code[1] == 0xFF;
     else if(stage == 2)
      source_match = source_match && b1 == 0xF0 && code_length >= 2 &&
                     code[0] == 0xF0 && code[1] == 0x51;
     else
      source_match = source_match &&
                     (pc == 0xD36B || pc == 0xD3BC);
     if(stage < 3)
     {
      fprintf(trace,
          "d365_follow_step event_sequence=%u stage=%u logical_pc=%04x physical_pc=%06x opcode=%02x code_bytes=%s a=%02x x=%02x y=%02x p=%02x zn_flags=%08x operand_event_sequence=%u match=%u\n",
          event_sequence, stage, pc, TheronTraceInstructionPhysicalPC,
          b1, code_bytes, HuCPU.A, X_local, Y_local, P_local,
          (unsigned)HuCPU.ZNFlags, start_event + 1, source_match ? 1 : 0);
      if(!source_match)
      {
       fprintf(trace,
           "d365_follow_end status=unexpected_instruction expected_pc=%04x actual_pc=%04x\n",
           expected_pc, pc);
       complete = true;
      }
      else
       stage++;
     }
     else
     {
      const unsigned expected_by_flags =
          (HuCPU.ZNFlags & 0xFF) == 0 ? 0xD3BC : 0xD36B;
      const bool branch_match = pc == expected_by_flags;
      fprintf(trace,
          "d365_follow_successor event_sequence=%u logical_pc=%04x physical_pc=%06x opcode=%02x code_bytes=%s branch_taken=%u expected_pc=%04x match=%u\n",
          event_sequence, pc, TheronTraceInstructionPhysicalPC, b1,
          code_bytes, pc == 0xD3BC ? 1 : 0, expected_by_flags,
          branch_match ? 1 : 0);
      fprintf(trace,
          "d365_follow_end instructions=%u status=%s\n",
          instruction_count + 1, branch_match ? "complete" : "branch_mismatch");
      complete = true;
     }
     instruction_count++;
     if(fflush(trace) != 0)
      fputs("FIRESTAFF_THERON_D365_FOLLOW_TRACE_ERROR error=write\n", stderr);
    }
   }
  }
'''


def transform(source: str) -> str:
    if MARKER in source:
        if source.count(MARKER) != 1:
            raise ValueError("D365 follow marker is ambiguous")
        return source
    if source.count(FETCH) != 1 or source.count(DISPATCH) != 1:
        raise ValueError("expected unique PCE Fast fetch and dispatch anchors")
    fetch_offset = source.index(FETCH)
    dispatch_offset = source.index(DISPATCH)
    if fetch_offset >= dispatch_offset:
        raise ValueError("PCE Fast fetch must precede opcode dispatch")
    if "TheronTraceInstructionPC = GetRealPC();" not in source[:fetch_offset]:
        raise ValueError("instruction PC must be captured before the D365 observer")
    if "extern uint32 TheronTraceCDSharedEventSequence;" not in source:
        raise ValueError("shared trace event sequence is unavailable")
    return source.replace(DISPATCH, TRACE_BLOCK + DISPATCH, 1)


def main() -> None:
    if len(sys.argv) != 2:
        raise SystemExit(
            "usage: instrument_mednafen_theron_pce_fast_d365_follow_trace.py SOURCE"
        )
    source = Path(sys.argv[1]) / "src/pce_fast/huc6280.cpp"
    if not source.is_file():
        raise SystemExit("FAIL: isolated Mednafen PCE Fast source is unavailable")
    try:
        original = source.read_text(encoding="utf-8")
        transformed = transform(original)
    except (OSError, ValueError) as exc:
        raise SystemExit(f"FAIL: could not instrument D365 follow trace: {exc}") from exc
    if transformed != original:
        source.write_text(transformed, encoding="utf-8")


if __name__ == "__main__":
    main()
