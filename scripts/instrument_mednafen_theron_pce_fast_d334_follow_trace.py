#!/usr/bin/env python3
"""Install a bounded, D349-armed observer for the JP D334 input consumer."""

from pathlib import Path
import sys


MARKER = "FIRESTAFF_THERON_PCE_FAST_D334_FOLLOW_TRACE_V2"
FETCH = "\t  b1 = RdAtPC();\n"
DISPATCH = "\t  ADDCYC(CycTable[b1]);\n"
BNE_HANDLER = "case 0xD0: JR((HU_ZNFlags & 0xFF)); break;"
BCS_HANDLER = "case 0xB0: JR(HU_P&C_FLAG); break;"

TRACE_BLOCK = r'''  {
   static FILE *trace = NULL;
   static bool initialized = false;
   static bool armed = false;
   static bool reader_seen = false;
   static bool candidate_logged = false;
   static bool branch_seen = false;
   static unsigned continuation_state = 0;
   static unsigned threshold_successor = 0;
   static bool complete = false;
   static unsigned instruction_count = 0;
   static unsigned instruction_limit = 0;
   static unsigned expected_successor = 0;
   if(!initialized)
   {
    const char *path = getenv("FIRESTAFF_THERON_D334_FOLLOW_TRACE");
    const char *limit_text = getenv("FIRESTAFF_THERON_D334_FOLLOW_LIMIT");
    char *limit_end = NULL;
    const unsigned long parsed = limit_text && *limit_text
     ? strtoul(limit_text, &limit_end, 10) : 0;
    initialized = true;
    if(limit_text && *limit_text && limit_end && !*limit_end &&
       parsed >= 1 && parsed <= 1000000 && path && *path)
    {
     instruction_limit = (unsigned)parsed;
     trace = fopen(path, "w");
     if(trace)
     {
      const char *capture_id = getenv("FIRESTAFF_THERON_CAPTURE_ID");
      fprintf(trace,
          "FIRESTAFF_THERON_PCE_FAST_D334_FOLLOW_TRACE_V2\n"
          "source=mednafen-pce-fast-d334-follow-v2 capture_id=%s limit=%u arm_pc=d349 arm_a=10 reader_pc=d334 reader_bytes=cd1229d00dee2029 continuation=d339-d341-d346-or-d3bc-call\n",
          capture_id && *capture_id ? capture_id : "missing", instruction_limit);
      if(fflush(trace) != 0)
       fputs("FIRESTAFF_THERON_D334_FOLLOW_TRACE_ERROR error=write\n", stderr);
     }
     else
      fputs("FIRESTAFF_THERON_D334_FOLLOW_TRACE_ERROR error=open\n", stderr);
    }
   }
   if(trace && !complete)
   {
    bool armed_now = false;
    if(!armed && TheronTraceInstructionPC == 0xD349 &&
       HuCPU.A == 0x10 && b1 == 0x8D)
    {
     const unsigned page_slot = TheronTraceInstructionPC >> 13;
     const unsigned page_offset = TheronTraceInstructionPC & 0x1fff;
     const unsigned page_bytes = 8192 - page_offset;
     const unsigned code_length = page_bytes < 3 ? page_bytes : 3;
     const uint8 *code = (const uint8 *)(HuCPU.FastPageR[page_slot] +
                                         TheronTraceInstructionPC);
     if(code_length == 3 && code[0] == 0x8D &&
        code[1] == 0x12 && code[2] == 0x29)
     {
      const uint32 event_sequence = TheronTraceCDSharedEventSequence++;
      armed = true;
      armed_now = true;
      fprintf(trace,
          "d334_follow_arm event_sequence=%u logical_pc=%04x physical_pc=%06x opcode=%02x code_bytes=%02x%02x%02x a=%02x\n",
          event_sequence, TheronTraceInstructionPC,
          TheronTraceInstructionPhysicalPC, b1, code[0], code[1], code[2], HuCPU.A);
      if(fflush(trace) != 0)
       fputs("FIRESTAFF_THERON_D334_FOLLOW_TRACE_ERROR error=write\n", stderr);
     }
    }
    if(armed && !armed_now)
    {
     if(instruction_count >= instruction_limit)
     {
      fprintf(trace,
          "d334_follow_end instructions=%u status=instruction_limit\n",
          instruction_count);
      if(fflush(trace) != 0)
       fputs("FIRESTAFF_THERON_D334_FOLLOW_TRACE_ERROR error=write\n", stderr);
      complete = true;
     }
     else
     {
      instruction_count++;
      if(!reader_seen && TheronTraceInstructionPC == 0xD334 && b1 == 0xCD)
      {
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
       const bool source_match = code_length == 8 &&
           code[0] == 0xCD && code[1] == 0x12 && code[2] == 0x29 &&
           code[3] == 0xD0 && code[4] == 0x0D && code[5] == 0xEE &&
           code[6] == 0x20 && code[7] == 0x29;
       if(source_match)
       {
        const uint32 event_sequence = TheronTraceCDSharedEventSequence++;
        reader_seen = true;
        fprintf(trace,
            "d334_follow_reader event_sequence=%u logical_pc=%04x physical_pc=%06x opcode=%02x code_bytes=%s a=%02x x=%02x y=%02x p=%02x mpr0=%02x mpr1=%02x mpr2=%02x mpr3=%02x mpr4=%02x mpr5=%02x mpr6=%02x mpr7=%02x\n",
            event_sequence, TheronTraceInstructionPC,
            TheronTraceInstructionPhysicalPC, b1, code_bytes,
            HuCPU.A, X_local, Y_local, P_local,
            HuCPU.MPR[0], HuCPU.MPR[1], HuCPU.MPR[2], HuCPU.MPR[3],
            HuCPU.MPR[4], HuCPU.MPR[5], HuCPU.MPR[6], HuCPU.MPR[7]);
        if(fflush(trace) != 0)
         fputs("FIRESTAFF_THERON_D334_FOLLOW_TRACE_ERROR error=write\n", stderr);
       }
       else if(!candidate_logged)
       {
        fprintf(trace,
            "d334_follow_candidate_rejected instruction=%u logical_pc=%04x physical_pc=%06x opcode=%02x code_length=%u code_bytes=%s\n",
            instruction_count, TheronTraceInstructionPC,
            TheronTraceInstructionPhysicalPC, b1, code_length, code_bytes);
        if(fflush(trace) != 0)
         fputs("FIRESTAFF_THERON_D334_FOLLOW_TRACE_ERROR error=write\n", stderr);
        candidate_logged = true;
       }
      }
      else if(reader_seen && !branch_seen &&
              TheronTraceInstructionPC == 0xD337)
      {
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
       const uint32 event_sequence = TheronTraceCDSharedEventSequence++;
       /* Mednafen 1.32.1 PCE Fast BNE tests lazy ZNFlags in
        * src/pce_fast/huc6280_ops.inc (HuC6280_Run, BNE case), not P_local. */
       expected_successor = (HuCPU.ZNFlags & 0xFF) ? 0xD346 : 0xD339;
       fprintf(trace,
           "d334_follow_branch_fetch event_sequence=%u logical_pc=%04x physical_pc=%06x opcode=%02x code_bytes=%s a=%02x p=%02x zn_flags=%08x expected_successor=%04x\n",
           event_sequence, TheronTraceInstructionPC,
           TheronTraceInstructionPhysicalPC, b1, code_bytes, HuCPU.A, P_local,
           (unsigned)HuCPU.ZNFlags, expected_successor);
       if(fflush(trace) != 0)
        fputs("FIRESTAFF_THERON_D334_FOLLOW_TRACE_ERROR error=write\n", stderr);
       if(b1 == 0xD0 && code_length >= 2 &&
          code[0] == 0xD0 && code[1] == 0x0D)
        branch_seen = true;
       else
       {
        fprintf(trace, "d334_follow_end instructions=%u status=branch_mismatch\n",
                instruction_count);
        if(fflush(trace) != 0)
         fputs("FIRESTAFF_THERON_D334_FOLLOW_TRACE_ERROR error=write\n", stderr);
        complete = true;
       }
      }
      else if(branch_seen && continuation_state == 0)
      {
       const uint32 event_sequence = TheronTraceCDSharedEventSequence++;
       if(TheronTraceInstructionPC == expected_successor)
       {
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
        fprintf(trace,
            "d334_follow_successor event_sequence=%u logical_pc=%04x physical_pc=%06x opcode=%02x code_bytes=%s\n",
            event_sequence, TheronTraceInstructionPC,
            TheronTraceInstructionPhysicalPC, b1, code_bytes);
        if(fflush(trace) != 0)
         fputs("FIRESTAFF_THERON_D334_FOLLOW_TRACE_ERROR error=write\n", stderr);
        if(expected_successor == 0xD339)
        {
         if(b1 == 0xEE && code_length >= 3 && code[0] == 0xEE &&
            code[1] == 0x20 && code[2] == 0x29)
          continuation_state = 1;
         else
         {
          fprintf(trace,
              "d334_follow_end instructions=%u status=continuation_mismatch expected_pc=d339 actual_pc=%04x\n",
              instruction_count, TheronTraceInstructionPC);
          complete = true;
         }
        }
        else
        {
         fprintf(trace,
             "d334_follow_end instructions=%u status=target_successor\n",
             instruction_count);
         if(fflush(trace) != 0)
          fputs("FIRESTAFF_THERON_D334_FOLLOW_TRACE_ERROR error=write\n", stderr);
         complete = true;
        }
       }
       else
       {
        fprintf(trace,
            "d334_follow_next_fetch event_sequence=%u expected_pc=%04x actual_pc=%04x opcode=%02x\n"
            "d334_follow_end instructions=%u status=unexpected_successor\n",
            event_sequence, expected_successor, TheronTraceInstructionPC, b1,
            instruction_count);
        if(fflush(trace) != 0)
         fputs("FIRESTAFF_THERON_D334_FOLLOW_TRACE_ERROR error=write\n", stderr);
        complete = true;
       }
      }
      else if(branch_seen && continuation_state > 0)
      {
       static const uint16 expected_pcs[] = {
        0xD33C, 0xD33F, 0xD341, 0, 0xD3BC, 0xD4EC
       };
       static const uint8 expected_opcodes[] = {
        0xAE, 0xE0, 0xB0, 0, 0x20, 0
       };
       static const uint8 signatures[][3] = {
        {0xAE, 0x20, 0x29}, {0xE0, 0x0C, 0x00},
        {0xB0, 0x03, 0x00}, {0x00, 0x00, 0x00},
        {0x20, 0xEC, 0xD4}, {0x00, 0x00, 0x00}
       };
       static const unsigned signature_lengths[] = {3, 2, 2, 0, 3, 0};
       const unsigned state_index = continuation_state - 1;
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
       const unsigned required_pc = state_index == 3
           ? threshold_successor : expected_pcs[state_index];
       uint8 dynamic_signature[3] = {0, 0, 0};
       const uint8 *expected_signature = signatures[state_index];
       unsigned signature_length = signature_lengths[state_index];
       unsigned expected_opcode = expected_opcodes[state_index];
       if(state_index == 3)
       {
        signature_length = 3;
        if(threshold_successor == 0xD343)
        {
         expected_opcode = 0x4C;
         dynamic_signature[0] = 0x4C;
         dynamic_signature[1] = 0xBC;
         dynamic_signature[2] = 0xD3;
        }
        else
        {
         expected_opcode = 0x9C;
         dynamic_signature[0] = 0x9C;
         dynamic_signature[1] = 0x20;
         dynamic_signature[2] = 0x29;
        }
        expected_signature = dynamic_signature;
       }
       bool code_match = code_length >= signature_length;
       for(unsigned i = 0; i < signature_length; i++)
        if(code[i] != expected_signature[i])
         code_match = false;
       const bool opcode_match = !expected_opcode || b1 == expected_opcode;
       const bool pc_match = TheronTraceInstructionPC == required_pc;
       const uint32 event_sequence = TheronTraceCDSharedEventSequence++;
       fprintf(trace,
           "d334_follow_continuation event_sequence=%u step=%u logical_pc=%04x physical_pc=%06x opcode=%02x code_bytes=%s a=%02x x=%02x y=%02x p=%02x zn_flags=%08x match=%u\n",
           event_sequence, continuation_state, TheronTraceInstructionPC,
           TheronTraceInstructionPhysicalPC, b1, code_bytes, HuCPU.A,
           X_local, Y_local, P_local, (unsigned)HuCPU.ZNFlags,
           pc_match && opcode_match && code_match ? 1 : 0);
       if(!pc_match || !opcode_match || !code_match)
       {
        fprintf(trace,
            "d334_follow_end instructions=%u status=continuation_mismatch expected_pc=%04x actual_pc=%04x\n",
            instruction_count, required_pc, TheronTraceInstructionPC);
        if(fflush(trace) != 0)
         fputs("FIRESTAFF_THERON_D334_FOLLOW_TRACE_ERROR error=write\n", stderr);
        complete = true;
       }
       else if(continuation_state == 1)
        continuation_state = 2;
       else if(continuation_state == 2)
        continuation_state = 3;
       else if(continuation_state == 3)
       {
        if((P_local & 0x01) != 0)
         threshold_successor = 0xD346;
        else
         threshold_successor = 0xD343;
        fprintf(trace,
            "d334_follow_threshold_branch event_sequence=%u logical_pc=%04x p=%02x expected_successor=%04x\n",
            TheronTraceCDSharedEventSequence++, TheronTraceInstructionPC,
            P_local, threshold_successor);
        continuation_state = 4;
       }
       else if(continuation_state == 4)
       {
        if(threshold_successor == 0xD343)
         continuation_state = 5;
        else
        {
         fprintf(trace,
             "d334_follow_end instructions=%u status=threshold_taken\n",
             instruction_count);
         complete = true;
        }
       }
       else if(continuation_state == 5)
        continuation_state = 6;
       else
       {
        fprintf(trace,
            "d334_follow_call_entry event_sequence=%u logical_pc=%04x\n"
            "d334_follow_end instructions=%u status=call_entry\n",
            TheronTraceCDSharedEventSequence++, TheronTraceInstructionPC,
            instruction_count);
        complete = true;
       }
       if(fflush(trace) != 0)
        fputs("FIRESTAFF_THERON_D334_FOLLOW_TRACE_ERROR error=write\n", stderr);
      }
     }
    }
   }
  }
'''


def main() -> None:
    if len(sys.argv) != 2:
        raise SystemExit(
            "usage: instrument_mednafen_theron_pce_fast_d334_follow_trace.py SOURCE"
        )

    source = Path(sys.argv[1]) / "src/pce_fast/huc6280.cpp"
    ops = Path(sys.argv[1]) / "src/pce_fast/huc6280_ops.inc"
    if not source.is_file() or not ops.is_file():
        raise SystemExit("FAIL: isolated Mednafen PCE Fast source is unavailable")

    text = source.read_text(encoding="utf-8")
    ops_text = ops.read_text(encoding="utf-8")
    if ops_text.count(BNE_HANDLER) != 1 or ops_text.count(BCS_HANDLER) != 1:
        raise SystemExit("FAIL: expected unique lazy BNE and carry BCS source handlers")
    if MARKER in text:
        if text.count(MARKER) != 1:
            raise SystemExit("FAIL: D334 follow marker is ambiguous")
        return

    if text.count(FETCH) != 1 or text.count(DISPATCH) != 1:
        raise SystemExit("FAIL: expected unique PCE Fast opcode-fetch and dispatch anchors")
    fetch_offset = text.index(FETCH)
    dispatch_offset = text.index(DISPATCH)
    if fetch_offset >= dispatch_offset:
        raise SystemExit("FAIL: PCE Fast opcode fetch must precede cycle dispatch")
    if "TheronTraceInstructionPC = GetRealPC();" not in text[:fetch_offset]:
        raise SystemExit("FAIL: instruction PC must be captured before the D334 trace")
    if "extern uint32 TheronTraceCDSharedEventSequence;" not in text:
        raise SystemExit("FAIL: shared capture event sequence is unavailable")

    text = text.replace(DISPATCH, TRACE_BLOCK + DISPATCH, 1)
    text = text.replace(
        '"FIRESTAFF_THERON_PCE_FAST_D334_FOLLOW_TRACE_V2\\n"',
        f'"{MARKER}\\n"',
        1,
    )
    source.write_text(text, encoding="utf-8")


if __name__ == "__main__":
    main()
