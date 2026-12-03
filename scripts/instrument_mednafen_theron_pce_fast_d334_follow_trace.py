#!/usr/bin/env python3
"""Install a bounded, D349-armed observer for the JP D334 input consumer."""

from pathlib import Path
import sys


MARKER = "FIRESTAFF_THERON_PCE_FAST_D334_FOLLOW_TRACE_V5"
FETCH = "\t  b1 = RdAtPC();\n"
DISPATCH = "\t  ADDCYC(CycTable[b1]);\n"
BEQ_HANDLER = "case 0xF0: JR(!(HU_ZNFlags & 0xFF)); break;"
BNE_HANDLER = "case 0xD0: JR((HU_ZNFlags & 0xFF)); break;"
BCC_HANDLER = "case 0x90: JR(!(HU_P&C_FLAG)); break;"
BCS_HANDLER = "case 0xB0: JR(HU_P&C_FLAG); break;"
BPL_HANDLER = "case 0x10: JR(!(HU_ZNFlags & 0x80000000)); break;"

TRACE_BLOCK = r'''  {
   static FILE *trace = NULL;
   static bool initialized = false;
   static bool armed = false;
   static bool reader_seen = false;
   static bool candidate_logged = false;
   static bool branch_seen = false;
   static unsigned continuation_state = 0;
   static unsigned threshold_successor = 0;
   static unsigned d4ec_state = 0;
   static unsigned d515_state = 0;
   static unsigned d515_route = 0;
   static unsigned d515_expected_pc = 0;
   bool d4ec_call_entry_now = false;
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
          "FIRESTAFF_THERON_PCE_FAST_D334_FOLLOW_TRACE_V5\n"
          "source=mednafen-pce-fast-d334-follow-v5 capture_id=%s limit=%u arm_pc=d349 arm_a=10 reader_pc=d334 reader_bytes=cd1229d00dee2029 continuation=d339-d341-d346-or-d3bc-call-d4ec-branch-d4fe-or-d515-callee-d534-store-dispatch\n",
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
        const unsigned page_slot = TheronTraceInstructionPC >> 13;
        const unsigned page_offset = TheronTraceInstructionPC & 0x1fff;
        const unsigned page_bytes = 8192 - page_offset;
        const unsigned code_length = page_bytes < 8 ? page_bytes : 8;
        const uint8 *code = (const uint8 *)(HuCPU.FastPageR[page_slot] +
                                            TheronTraceInstructionPC);
        const bool source_match = TheronTraceInstructionPC == 0xD4EC &&
            code_length == 8 && code[0] == 0xAD && code[1] == 0x0D &&
            code[2] == 0x29 && code[3] == 0xF0 && code[4] == 0x0D &&
            code[5] == 0xC9 && code[6] == 0x0D && code[7] == 0x90;
        fprintf(trace,
            "d334_follow_call_entry event_sequence=%u logical_pc=%04x physical_pc=%06x source_match=%u\n",
            TheronTraceCDSharedEventSequence++, TheronTraceInstructionPC,
            TheronTraceInstructionPhysicalPC, source_match ? 1 : 0);
        if(source_match)
        {
         d4ec_state = 1;
         d4ec_call_entry_now = true;
         branch_seen = false;
        }
        else
        {
         fprintf(trace,
             "d334_follow_end instructions=%u status=d4ec_source_or_pc_mismatch\n",
             instruction_count);
         complete = true;
        }
       }
       if(fflush(trace) != 0)
        fputs("FIRESTAFF_THERON_D334_FOLLOW_TRACE_ERROR error=write\n", stderr);
      }
     }
     if(d4ec_state && !d4ec_call_entry_now && !complete)
     {
      unsigned expected_pc = 0;
      unsigned expected_next_pc = 0;
      unsigned expected_opcode = 0;
      unsigned expected_length = 0;
      uint8 expected_bytes[2] = {0, 0};
      const unsigned d4ec_page_slot = TheronTraceInstructionPC >> 13;
      const unsigned d4ec_page_offset = TheronTraceInstructionPC & 0x1fff;
      const unsigned d4ec_page_bytes = 8192 - d4ec_page_offset;
      const unsigned d4ec_code_length = d4ec_page_bytes < 8 ? d4ec_page_bytes : 8;
      const uint8 *d4ec_code = (const uint8 *)(HuCPU.FastPageR[d4ec_page_slot] +
                                          TheronTraceInstructionPC);
      char code_bytes[17];
      for(unsigned i = 0; i < d4ec_code_length; i++)
       snprintf(code_bytes + i * 2, 3, "%02x", d4ec_code[i]);
      code_bytes[d4ec_code_length * 2] = '\0';
      bool source_match = false;
      const char *route = "pending";
      switch(d4ec_state)
      {
       case 1: // BEQ $D4FE
        expected_pc = 0xD4EF; expected_opcode = 0xF0;
        expected_bytes[0] = 0xF0; expected_bytes[1] = 0x0D; expected_length = 2;
        source_match = TheronTraceInstructionPC == expected_pc && b1 == expected_opcode &&
            d4ec_code_length >= 2 && d4ec_code[0] == 0xF0 && d4ec_code[1] == 0x0D;
        expected_next_pc = (HuCPU.ZNFlags & 0xFF) == 0 ? 0xD4FE : 0xD4F1;
        break;
       case 2: // immediate BEQ successor
        expected_pc = expected_successor;
        expected_opcode = expected_pc == 0xD4FE ? 0xA9 : 0xC9;
        expected_bytes[0] = expected_opcode;
        expected_bytes[1] = expected_pc == 0xD4FE ? 0x02 : 0x0D;
        expected_length = 2;
        source_match = TheronTraceInstructionPC == expected_pc && b1 == expected_opcode &&
            d4ec_code_length >= 2 && d4ec_code[0] == expected_bytes[0] && d4ec_code[1] == expected_bytes[1];
        if(expected_pc == 0xD4FE) route = "beq";
        break;
       case 3: // CMP #$0D
        expected_pc = 0xD4F1; expected_opcode = 0xC9;
        expected_bytes[0] = 0xC9; expected_bytes[1] = 0x0D; expected_length = 2;
        source_match = TheronTraceInstructionPC == expected_pc && b1 == expected_opcode &&
            d4ec_code_length >= 2 && d4ec_code[0] == 0xC9 && d4ec_code[1] == 0x0D;
        break;
       case 4: // BCC $D515
        expected_pc = 0xD4F3; expected_opcode = 0x90;
        expected_bytes[0] = 0x90; expected_bytes[1] = 0x20; expected_length = 2;
        source_match = TheronTraceInstructionPC == expected_pc && b1 == expected_opcode &&
            d4ec_code_length >= 2 && d4ec_code[0] == 0x90 && d4ec_code[1] == 0x20;
        expected_next_pc = (P_local & 0x01) == 0 ? 0xD515 : 0xD4F5;
        break;
       case 5: // BCC successor
        expected_pc = expected_successor;
        expected_opcode = expected_pc == 0xD515 ? 0x0A : 0xA6;
        expected_bytes[0] = expected_opcode;
        expected_bytes[1] = expected_pc == 0xD515 ? 0x00 : 0xDB;
        expected_length = expected_pc == 0xD515 ? 1 : 2;
        source_match = TheronTraceInstructionPC == expected_pc && b1 == expected_opcode &&
            d4ec_code_length >= expected_length && d4ec_code[0] == expected_bytes[0] &&
            (expected_length < 2 || d4ec_code[1] == expected_bytes[1]);
        if(expected_pc == 0xD515) route = "bcc";
        break;
       case 6: // LDX $DB
        expected_pc = 0xD4F5; expected_opcode = 0xA6;
        expected_bytes[0] = 0xA6; expected_bytes[1] = 0xDB; expected_length = 2;
        source_match = TheronTraceInstructionPC == expected_pc && b1 == expected_opcode &&
            d4ec_code_length >= 2 && d4ec_code[0] == 0xA6 && d4ec_code[1] == 0xDB;
        break;
       case 7: // BNE $D515; X was loaded from $DB by the prior instruction
        expected_pc = 0xD4F7; expected_opcode = 0xD0;
        expected_bytes[0] = 0xD0; expected_bytes[1] = 0x1C; expected_length = 2;
        source_match = TheronTraceInstructionPC == expected_pc && b1 == expected_opcode &&
            d4ec_code_length >= 2 && d4ec_code[0] == 0xD0 && d4ec_code[1] == 0x1C;
        expected_next_pc = (HuCPU.ZNFlags & 0xFF) != 0 ? 0xD515 : 0xD4F9;
        break;
       case 8: // BNE successor
        expected_pc = expected_successor;
        expected_opcode = expected_pc == 0xD515 ? 0x0A : 0xA9;
        expected_bytes[0] = expected_opcode;
        expected_bytes[1] = expected_pc == 0xD515 ? 0x00 : 0x00;
        expected_length = expected_pc == 0xD515 ? 1 : 2;
        source_match = TheronTraceInstructionPC == expected_pc && b1 == expected_opcode &&
            d4ec_code_length >= expected_length && d4ec_code[0] == expected_bytes[0] &&
            (expected_length < 2 || d4ec_code[1] == expected_bytes[1]);
        if(expected_pc == 0xD515) route = "bne";
        break;
       case 9: // LDA #$00
        expected_pc = 0xD4F9; expected_opcode = 0xA9;
        expected_bytes[0] = 0xA9; expected_bytes[1] = 0x00; expected_length = 2;
        source_match = TheronTraceInstructionPC == expected_pc && b1 == expected_opcode &&
            d4ec_code_length >= 2 && d4ec_code[0] == 0xA9 && d4ec_code[1] == 0x00;
        break;
       case 10: // STA $290D
        expected_pc = 0xD4FB; expected_opcode = 0x8D;
        expected_bytes[0] = 0x8D; expected_bytes[1] = 0x0D; expected_length = 2;
        source_match = TheronTraceInstructionPC == expected_pc && b1 == expected_opcode &&
            d4ec_code_length >= 3 && d4ec_code[0] == 0x8D && d4ec_code[1] == 0x0D && d4ec_code[2] == 0x29;
        expected_next_pc = 0xD4FE;
        break;
       default: // final successor after clearing $290D
        expected_pc = 0xD4FE; expected_opcode = 0xA9;
        expected_bytes[0] = 0xA9; expected_bytes[1] = 0x02; expected_length = 2;
        source_match = TheronTraceInstructionPC == expected_pc && b1 == expected_opcode &&
            d4ec_code_length >= 2 && d4ec_code[0] == 0xA9 && d4ec_code[1] == 0x02;
        route = "clear_290d";
        break;
      }
      const uint32 event_sequence = TheronTraceCDSharedEventSequence++;
      fprintf(trace,
          "d334_follow_d4ec_step event_sequence=%u step=%u logical_pc=%04x physical_pc=%06x opcode=%02x code_bytes=%s a=%02x x=%02x y=%02x p=%02x zn_flags=%08x expected_successor=%04x match=%u\n",
          event_sequence, d4ec_state, TheronTraceInstructionPC,
          TheronTraceInstructionPhysicalPC, b1, code_bytes, HuCPU.A,
          X_local, Y_local, P_local, (unsigned)HuCPU.ZNFlags,
          expected_next_pc, source_match ? 1 : 0);
      if(d4ec_state == 7)
       fprintf(trace,
           "d334_follow_d4ec_db_state event_sequence=%u branch_pc=%04x x_loaded_from_db=%02x zn_flags=%08x expected_successor=%04x\n",
           TheronTraceCDSharedEventSequence++, TheronTraceInstructionPC,
           X_local, (unsigned)HuCPU.ZNFlags, expected_next_pc);
      if(!source_match)
      {
       fprintf(trace,
           "d334_follow_end instructions=%u status=d4ec_source_or_pc_mismatch expected_pc=%04x actual_pc=%04x\n",
           instruction_count, expected_pc, TheronTraceInstructionPC);
       complete = true;
      }
      else if((d4ec_state == 2 && expected_successor == 0xD4FE) ||
              (d4ec_state == 5 && expected_successor == 0xD515) ||
              (d4ec_state == 8 && expected_successor == 0xD515) || d4ec_state == 11)
      {
       fprintf(trace,
           "d334_follow_d4ec_route instructions=%u status=d4ec_branch_%s route=%s x_at_successor=%02x\n",
           instruction_count, (d4ec_state == 5 || d4ec_state == 8) ? "d515" : "d4fe",
           route, X_local);
       if(d4ec_state == 5 || d4ec_state == 8)
       {
        d515_route = d4ec_state == 5 ? 1 : 2;
        d515_state = 1;
        d515_expected_pc = 0xD515;
        d4ec_state = 0;
       }
       else
        complete = true;
      }
      else
      {
       if(expected_next_pc) expected_successor = expected_next_pc;
       if(d4ec_state == 2 && expected_successor == 0xD4F1)
        d4ec_state = 4;
       else if(d4ec_state == 5 && expected_successor == 0xD4F5)
        d4ec_state = 7;
       else if(d4ec_state == 8 && expected_successor == 0xD4F9)
        d4ec_state = 10;
       else
        d4ec_state++;
      }
      if(fflush(trace) != 0)
       fputs("FIRESTAFF_THERON_D334_FOLLOW_TRACE_ERROR error=write\n", stderr);
     }
    }
    if(d515_state && !complete)
    {
     unsigned expected_pc = 0;
     unsigned next_pc = 0;
     unsigned expected_length = 0;
     const unsigned page_slot = TheronTraceInstructionPC >> 13;
     const unsigned page_offset = TheronTraceInstructionPC & 0x1fff;
     const unsigned page_bytes = 8192 - page_offset;
     const unsigned code_length = page_bytes < 8 ? page_bytes : 8;
     const uint8 *code = (const uint8 *)(HuCPU.FastPageR[page_slot] +
                                         TheronTraceInstructionPC);
     char code_bytes[17];
     const char *step = "unexpected";
     bool source_match = false;
     bool branch_step = false;
     if(d515_state == 103)
     {
      const unsigned successor_slot = 0xD536 >> 13;
      const uint8 *successor_code = (const uint8 *)(
          HuCPU.FastPageR[successor_slot] + 0xD536);
      source_match = TheronTraceInstructionPC == 0xD536 && b1 == 0xAE &&
                     d515_expected_pc == 0xD536 &&
                     successor_code[1] == 0x0E && successor_code[2] == 0x29;
      const unsigned event_sequence = TheronTraceCDSharedEventSequence++;
      fprintf(trace,
          "d334_follow_descriptor_store_dispatch event_sequence=%u logical_pc=%04x physical_pc=%06x opcode=%02x code_bytes=%02x%02x%02x a=%02x match=%u\n",
          event_sequence, TheronTraceInstructionPC,
          TheronTraceInstructionPhysicalPC, b1, successor_code[0],
          successor_code[1], successor_code[2], HuCPU.A,
          source_match ? 1 : 0);
      fprintf(trace,
          "d334_follow_end instructions=%u status=%s route=%s\n",
          instruction_count,
          source_match ? "d4ec_descriptor_d534_store_dispatched"
                       : "d534_store_successor_mismatch",
          d515_route == 1 ? "bcc_direct" : "bne_classifier_return");
      complete = true;
      if(fflush(trace) != 0)
       fputs("FIRESTAFF_THERON_D334_FOLLOW_TRACE_ERROR error=write\n", stderr);
     }
     else
     {
     for(unsigned i = 0; i < code_length; i++)
      snprintf(code_bytes + i * 2, 3, "%02x", code[i]);
     code_bytes[code_length * 2] = '\0';
     switch(TheronTraceInstructionPC)
     {
      case 0xD515: step="asl_a"; expected_pc=0xD515; next_pc=0xD516; expected_length=1; source_match=code[0]==0x0A; break;
      case 0xD516: step="tax"; expected_pc=0xD516; next_pc=0xD517; expected_length=1; source_match=code[0]==0xAA; break;
      case 0xD517: step="load_pointer_low"; expected_pc=0xD517; next_pc=0xD51A; expected_length=3; source_match=code[0]==0xBD&&code[1]==0xCE&&code[2]==0x77; break;
      case 0xD51A: step="store_pointer_low"; expected_pc=0xD51A; next_pc=0xD51C; expected_length=2; source_match=code[0]==0x85&&code[1]==0xC5; break;
      case 0xD51C: step="load_pointer_high"; expected_pc=0xD51C; next_pc=0xD51F; expected_length=3; source_match=code[0]==0xBD&&code[1]==0xCF&&code[2]==0x77; break;
      case 0xD51F: step="store_pointer_high"; expected_pc=0xD51F; next_pc=0xD521; expected_length=2; source_match=code[0]==0x85&&code[1]==0xC6; break;
      case 0xD521: step="ldy_one"; expected_pc=0xD521; next_pc=0xD523; expected_length=2; source_match=code[0]==0xA0&&code[1]==0x01; break;
      case 0xD523: step="load_indirect_y_first"; expected_pc=0xD523; next_pc=0xD525; expected_length=2; source_match=code[0]==0xB1&&code[1]==0xC5; break;
      case 0xD525: step="store_first_byte"; expected_pc=0xD525; next_pc=0xD527; expected_length=2; source_match=code[0]==0x85&&code[1]==0xC7; break;
      case 0xD527: step="iny"; expected_pc=0xD527; next_pc=0xD528; expected_length=1; source_match=code[0]==0xC8; break;
      case 0xD528: step="load_indirect_y_second"; expected_pc=0xD528; next_pc=0xD52A; expected_length=2; source_match=code[0]==0xB1&&code[1]==0xC5; break;
      case 0xD52A: step="compare_fe"; expected_pc=0xD52A; next_pc=0xD52C; expected_length=2; source_match=code[0]==0xC9&&code[1]==0xFE; break;
      case 0xD52C:
       step="branch_bne_d534"; expected_pc=0xD52C; expected_length=2;
       source_match=code[0]==0xD0&&code[1]==0x06;
       next_pc=(HuCPU.ZNFlags & 0xFF) ? 0xD534 : 0xD52E;
       branch_step=true; break;
      case 0xD52E: step="ldx_twelve"; expected_pc=0xD52E; next_pc=0xD530; expected_length=2; source_match=code[0]==0xA2&&code[1]==0x0C; break;
      case 0xD530: step="bsr_d588"; expected_pc=0xD530; next_pc=0xD588; expected_length=2; source_match=code[0]==0x44&&code[1]==0x56; break;
      case 0xD588: step="load_cursor"; expected_pc=0xD588; next_pc=0xD58B; expected_length=3; source_match=code[0]==0xAD&&code[1]==0x7A&&code[2]==0x2E; break;
      case 0xD58B: step="compare_ff"; expected_pc=0xD58B; next_pc=0xD58D; expected_length=2; source_match=code[0]==0xC9&&code[1]==0xFF; break;
      case 0xD58D:
       step="branch_beq_rts"; expected_pc=0xD58D; expected_length=2;
       source_match=code[0]==0xF0&&code[1]==0x17;
       next_pc=(HuCPU.ZNFlags & 0xFF)==0 ? 0xD5A6 : 0xD58F;
       branch_step=true; break;
      case 0xD58F: step="compare_cursor_table"; expected_pc=0xD58F; next_pc=0xD592; expected_length=3; source_match=code[0]==0xDD&&code[1]==0xA8&&code[2]==0xD5; break;
      case 0xD592:
       step="branch_bcc_table"; expected_pc=0xD592; expected_length=2;
       source_match=code[0]==0x90&&code[1]==0x04;
       next_pc=(P_local & 0x01)==0 ? 0xD598 : 0xD594;
       branch_step=true; break;
      case 0xD594: step="dex_one"; expected_pc=0xD594; next_pc=0xD595; expected_length=1; source_match=code[0]==0xCA; break;
      case 0xD595: step="dex_two"; expected_pc=0xD595; next_pc=0xD596; expected_length=1; source_match=code[0]==0xCA; break;
      case 0xD596: step="bra_compare"; expected_pc=0xD596; next_pc=0xD58F; expected_length=2; source_match=code[0]==0x80&&code[1]==0xF7; break;
      case 0xD598: step="load_result_table"; expected_pc=0xD598; next_pc=0xD59B; expected_length=3; source_match=code[0]==0xBD&&code[1]==0xA7&&code[2]==0xD5; break;
      case 0xD59B:
       step="branch_bpl_rts"; expected_pc=0xD59B; expected_length=2;
       source_match=code[0]==0x10&&code[1]==0x09;
       next_pc=(HuCPU.ZNFlags & 0x80000000u)==0 ? 0xD5A6 : 0xD59D;
       branch_step=true; break;
      case 0xD59D: step="and_7f"; expected_pc=0xD59D; next_pc=0xD59F; expected_length=2; source_match=code[0]==0x29&&code[1]==0x7F; break;
      case 0xD59F: step="load_mode"; expected_pc=0xD59F; next_pc=0xD5A2; expected_length=3; source_match=code[0]==0xAC&&code[1]==0x1C&&code[2]==0x2E; break;
      case 0xD5A2:
       step="branch_bne_rts"; expected_pc=0xD5A2; expected_length=2;
       source_match=code[0]==0xD0&&code[1]==0x02;
       next_pc=(HuCPU.ZNFlags & 0xFF) ? 0xD5A6 : 0xD5A4;
       branch_step=true; break;
      case 0xD5A4: step="lda_six"; expected_pc=0xD5A4; next_pc=0xD5A6; expected_length=2; source_match=code[0]==0xA9&&code[1]==0x06; break;
      case 0xD5A6: step="rts_to_d532"; expected_pc=0xD5A6; next_pc=0xD532; expected_length=1; source_match=code[0]==0x60; break;
      case 0xD532: step="ldy_two"; expected_pc=0xD532; next_pc=0xD534; expected_length=2; source_match=code[0]==0xA0&&code[1]==0x02; break;
      case 0xD534: step="store_descriptor_result"; expected_pc=0xD534; expected_length=2; source_match=code[0]==0x85&&code[1]==0xC8; break;
      default: source_match=false; break;
     }
     source_match = source_match && code_length >= expected_length &&
                    TheronTraceInstructionPC == expected_pc &&
                    TheronTraceInstructionPC == d515_expected_pc &&
                    b1 == code[0];
     const unsigned event_sequence = TheronTraceCDSharedEventSequence++;
     fprintf(trace,
         "d334_follow_d515_step event_sequence=%u route=%s step=%s logical_pc=%04x physical_pc=%06x opcode=%02x code_bytes=%s a=%02x x=%02x y=%02x p=%02x zn_flags=%08x expected_successor=%04x match=%u branch=%u\n",
         event_sequence, d515_route == 1 ? "bcc" : "bne", step,
         TheronTraceInstructionPC, TheronTraceInstructionPhysicalPC, b1,
         code_bytes, HuCPU.A, X_local, Y_local, P_local,
         (unsigned)HuCPU.ZNFlags, next_pc, source_match ? 1 : 0,
         branch_step ? 1 : 0);
     if(!source_match)
     {
      fprintf(trace,
          "d334_follow_end instructions=%u status=d515_source_or_pc_mismatch expected_pc=%04x actual_pc=%04x\n",
          instruction_count, expected_pc, TheronTraceInstructionPC);
      complete = true;
     }
     else if(TheronTraceInstructionPC == 0xD52C && next_pc == 0xD534)
     {
      d515_state = 100;
      d515_expected_pc = next_pc;
     }
     else if(TheronTraceInstructionPC == 0xD5A6)
     {
      d515_state = 101;
      d515_expected_pc = next_pc;
     }
     else if(TheronTraceInstructionPC == 0xD534)
     {
      d515_state = 103;
      d515_expected_pc = 0xD536;
     }
     else
     {
      d515_state++;
      d515_expected_pc = next_pc;
     }
     if(fflush(trace) != 0)
      fputs("FIRESTAFF_THERON_D334_FOLLOW_TRACE_ERROR error=write\n", stderr);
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
    if any(ops_text.count(anchor) != 1 for anchor in
           (BEQ_HANDLER, BNE_HANDLER, BCC_HANDLER, BCS_HANDLER, BPL_HANDLER)):
        raise SystemExit("FAIL: expected unique lazy BEQ/BNE/BPL and carry BCC/BCS source handlers")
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
        '"FIRESTAFF_THERON_PCE_FAST_D334_FOLLOW_TRACE_V4\\n"',
        f'"{MARKER}\\n"',
        1,
    )
    source.write_text(text, encoding="utf-8")


if __name__ == "__main__":
    main()
