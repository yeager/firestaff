#!/usr/bin/env python3
"""Install a bounded, opt-in PCE Fast instruction follow at the JP UP latch."""

from pathlib import Path
import sys


MARKER = "FIRESTAFF_THERON_PCE_FAST_D349_FOLLOW_TRACE_V1"
FETCH = "\t  b1 = RdAtPC();\n"
DISPATCH = "\t  ADDCYC(CycTable[b1]);\n"

TRACE_BLOCK = r'''  {
   static FILE *trace = NULL;
   static bool initialized = false;
   static bool started = false;
   static bool complete = false;
   static bool branch_seen = false;
   static unsigned row_count = 0;
   static unsigned row_limit = 0;
   static unsigned expected_successor = 0;
   if(!initialized)
   {
    const char *path = getenv("FIRESTAFF_THERON_D349_FOLLOW_TRACE");
    const char *limit_text = getenv("FIRESTAFF_THERON_D349_FOLLOW_LIMIT");
    char *limit_end = NULL;
    const unsigned long parsed = limit_text && *limit_text
     ? strtoul(limit_text, &limit_end, 10) : 0;
    initialized = true;
    if(limit_text && *limit_text && limit_end && !*limit_end &&
       parsed >= 1 && parsed <= 8192 && path && *path)
    {
     row_limit = (unsigned)parsed;
     trace = fopen(path, "w");
     if(trace)
     {
      const char *capture_id = getenv("FIRESTAFF_THERON_CAPTURE_ID");
      fprintf(trace,
          "FIRESTAFF_THERON_PCE_FAST_D349_FOLLOW_TRACE_V1\n"
          "source=mednafen-pce-fast-d349-follow capture_id=%s limit=%u trigger_pc=d349 trigger_a=10\n",
          capture_id && *capture_id ? capture_id : "missing", row_limit);
      fflush(trace);
     }
     else
      fputs("FIRESTAFF_THERON_D349_FOLLOW_TRACE_ERROR error=open\n", stderr);
    }
   }
   if(trace && !complete &&
      ((!started && TheronTraceInstructionPC == 0xD349 && HuCPU.A == 0x10) || started))
   {
    if(!started)
    {
     const uint32 event_sequence = TheronTraceCDSharedEventSequence++;
     started = true;
     fprintf(trace,
         "d349_follow_start event_sequence=%u logical_pc=%04x physical_pc=%06x a=%02x\n",
         event_sequence, TheronTraceInstructionPC,
         TheronTraceInstructionPhysicalPC, HuCPU.A);
    }
    if(row_count < row_limit)
    {
     const uint32 event_sequence = TheronTraceCDSharedEventSequence++;
     const unsigned page_slot = TheronTraceInstructionPC >> 13;
     const unsigned page_offset = TheronTraceInstructionPC & 0x1fff;
     const unsigned page_bytes = 8192 - page_offset;
     const unsigned code_length = page_bytes < 8 ? page_bytes : 8;
     const uint8 *code = (const uint8 *)(HuCPU.FastPageR[page_slot] +
                                         TheronTraceInstructionPC);
     char code_bytes[17];
     for(unsigned i = 0; i < code_length; i++)
      snprintf(code_bytes + i * 2, 3, "%02x", code[i]);
     code_bytes[code_length * 2] = '\0';
     const unsigned row = row_count++;
     fprintf(trace,
         "d349_follow_row row=%u event_sequence=%u logical_pc=%04x physical_pc=%06x opcode=%02x code_length=%u code_bytes=%s a=%02x x=%02x y=%02x p=%02x s=%02x mpr0=%02x mpr1=%02x mpr2=%02x mpr3=%02x mpr4=%02x mpr5=%02x mpr6=%02x mpr7=%02x\n",
         row, event_sequence, TheronTraceInstructionPC,
         TheronTraceInstructionPhysicalPC, b1, code_length, code_bytes,
         HuCPU.A, X_local, Y_local, P_local, HuCPU.S,
         HuCPU.MPR[0], HuCPU.MPR[1], HuCPU.MPR[2], HuCPU.MPR[3],
         HuCPU.MPR[4], HuCPU.MPR[5], HuCPU.MPR[6], HuCPU.MPR[7]);
     if(branch_seen)
     {
      if(TheronTraceInstructionPC == expected_successor)
       fprintf(trace,
           "d349_follow_target_successor row=%u event_sequence=%u logical_pc=%04x\n"
           "d349_follow_end rows=%u status=target_successor\n",
           row, event_sequence, TheronTraceInstructionPC, row_count);
      else
       fprintf(trace,
           "d349_follow_next_fetch row=%u event_sequence=%u expected_pc=%04x actual_pc=%04x opcode=%02x\n"
           "d349_follow_end rows=%u status=unexpected_successor\n",
           row, event_sequence, expected_successor,
           TheronTraceInstructionPC, b1, row_count);
      complete = true;
     }
     else if(TheronTraceInstructionPC == 0xD337)
     {
      /* Mednafen 1.32.1 PCE Fast BNE tests lazy ZNFlags in
       * src/pce_fast/huc6280_ops.inc (HuC6280_Run, BNE case), not P_local. */
      expected_successor = (HuCPU.ZNFlags & 0xFF) ? 0xD346 : 0xD339;
      if(b1 == 0xD0 && code_length >= 2 &&
         code[0] == 0xD0 && code[1] == 0x0D)
      {
       branch_seen = true;
       fprintf(trace,
           "d349_follow_branch_fetch row=%u event_sequence=%u expected_successor=%04x p=%02x zn_flags=%08x\n",
           row, event_sequence, expected_successor, P_local,
           (unsigned)HuCPU.ZNFlags);
      }
      else
      {
       fprintf(trace, "d349_follow_end rows=%u status=branch_mismatch\n", row_count);
       complete = true;
      }
     }
     if(!complete && row_count == row_limit)
     {
      fprintf(trace, "d349_follow_end rows=%u status=row_limit\n", row_count);
      complete = true;
     }
     if(fflush(trace) != 0)
      fputs("FIRESTAFF_THERON_D349_FOLLOW_TRACE_ERROR error=write\n", stderr);
    }
   }
  }
'''


def main() -> None:
    if len(sys.argv) != 2:
        raise SystemExit(
            "usage: instrument_mednafen_theron_pce_fast_d349_follow_trace.py SOURCE"
        )

    source = Path(sys.argv[1]) / "src/pce_fast/huc6280.cpp"
    if not source.is_file():
        raise SystemExit("FAIL: isolated Mednafen PCE Fast source is unavailable")

    text = source.read_text(encoding="utf-8")
    if MARKER in text:
        if text.count(MARKER) != 1:
            raise SystemExit("FAIL: D349 follow marker is ambiguous")
        return

    if text.count(FETCH) != 1 or text.count(DISPATCH) != 1:
        raise SystemExit("FAIL: expected unique PCE Fast opcode-fetch and dispatch anchors")
    fetch_offset = text.index(FETCH)
    dispatch_offset = text.index(DISPATCH)
    if fetch_offset >= dispatch_offset:
        raise SystemExit("FAIL: PCE Fast opcode fetch must precede cycle dispatch")
    if "TheronTraceInstructionPC = GetRealPC();" not in text[:fetch_offset]:
        raise SystemExit("FAIL: instruction PC must be captured before the D349 trace")
    if "extern uint32 TheronTraceCDSharedEventSequence;" not in text:
        raise SystemExit("FAIL: shared capture event sequence is unavailable")

    text = text.replace(DISPATCH, TRACE_BLOCK + DISPATCH, 1)
    text = text.replace(
        '"FIRESTAFF_THERON_PCE_FAST_D349_FOLLOW_TRACE_V1\\n"',
        f'"{MARKER}\\n"',
        1,
    )
    source.write_text(text, encoding="utf-8")


if __name__ == "__main__":
    main()
