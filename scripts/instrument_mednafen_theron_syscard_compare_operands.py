#!/usr/bin/env python3
"""Install a bounded reference trace for the Theron System Card byte compare."""

from pathlib import Path
import sys


MARKER = "TheronPCEFastDratorMenuRouteStep(TheronTraceInstructionPC);"
TRACE_BLOCK = r'''{
 static FILE *compare_operand_trace = NULL;
 static bool compare_operand_attempted = false;
 static bool compare_operand_armed = false;
 static bool compare_operand_active = false;
 static bool compare_operand_complete = false;
 static bool compare_branch_pending = false;
 static unsigned compare_operand_index = 0;
 static unsigned compare_pending_index = 0;
 static unsigned loop_branch_pending = 0;
 if(!compare_operand_attempted)
 {
  const char *path = getenv("FIRESTAFF_THERON_SYSTEM_CARD_COMPARE_TRACE");
  compare_operand_attempted = true;
  if(path && *path)
  {
   compare_operand_trace = fopen(path, "w");
   if(compare_operand_trace)
   {
    fputs("source=mednafen-pce-fast-theron-syscard-compare-v2 event_sequence_source=TheronTraceCDSharedEventSequence arm_pc=e206 compare_pc=2b3b expected_iterations=74 terminals=e209,ec05\n",
          compare_operand_trace);
    fflush(compare_operand_trace);
   }
  }
 }
 if(compare_operand_trace && !compare_operand_complete)
 {
  extern uint32 TheronTraceCDSharedEventSequence;
  const unsigned int pc = TheronTraceInstructionPC;
  if(!compare_operand_armed && !compare_operand_active && pc == 0xE206)
  {
   fprintf(compare_operand_trace, "compare_trace_arm event_sequence=%u pc=e206\n",
           TheronTraceCDSharedEventSequence++);
   fflush(compare_operand_trace);
   compare_operand_armed = true;
  }
  else
  {
   if(compare_operand_armed)
   {
    compare_operand_armed = false;
    compare_operand_active = true;
   }
   if(compare_operand_active)
   {
    if(compare_branch_pending && pc != 0x2B3D)
    {
     const char *outcome = pc == 0x2B40 ? "equal" :
                           pc == 0x2B3F ? "mismatch" : "unexpected-pc";
     fprintf(compare_operand_trace,
             "compare_result index=%u event_sequence=%u outcome=%s next_pc=%04x\n",
             compare_pending_index, TheronTraceCDSharedEventSequence++, outcome, pc);
     compare_branch_pending = false;
    }
    if(loop_branch_pending)
    {
     const char *outcome = pc == 0x2B39 ? "continue" :
                           pc == 0x2B44 ? "exit" : "unexpected-pc";
     fprintf(compare_operand_trace,
             "compare_loop_result index=%u event_sequence=%u outcome=%s next_pc=%04x\n",
             loop_branch_pending - 1, TheronTraceCDSharedEventSequence++, outcome, pc);
     loop_branch_pending = 0;
    }
    if(pc == 0x2B3B)
    {
     uint8 ptr_left_lo = 0, ptr_left_hi = 0, ptr_right_lo = 0, ptr_right_hi = 0;
     uint32 ptr_left_physical_lo = 0, ptr_left_physical_hi = 0;
     uint32 ptr_right_physical_lo = 0, ptr_right_physical_hi = 0;
     uint32 ptr_valid_mask = 0;
     const uintptr_t zp_mapping = (uintptr_t)HU_Page1;
     if(zp_mapping)
     {
      ptr_left_lo = *(const uint8 *)(zp_mapping + 0x00FA);
      ptr_left_hi = *(const uint8 *)(zp_mapping + 0x00FB);
      ptr_right_lo = *(const uint8 *)(zp_mapping + 0x00FC);
      ptr_right_hi = *(const uint8 *)(zp_mapping + 0x00FD);
      ptr_left_physical_lo = ((uint32)HuCPU.MPR[1] << 13) | 0x00FA;
      ptr_left_physical_hi = ((uint32)HuCPU.MPR[1] << 13) | 0x00FB;
      ptr_right_physical_lo = ((uint32)HuCPU.MPR[1] << 13) | 0x00FC;
      ptr_right_physical_hi = ((uint32)HuCPU.MPR[1] << 13) | 0x00FD;
      ptr_valid_mask = 0xF;
     }
     const uint16 left_pointer = (uint16)(ptr_left_lo | (ptr_left_hi << 8));
     const uint16 right_pointer = (uint16)(ptr_right_lo | (ptr_right_hi << 8));
     const uint16 left_logical = (uint16)(left_pointer + HU_Y);
     const uint16 right_logical = (uint16)(right_pointer + HU_Y);
     const unsigned int left_slot = (left_logical >> 13) & 7;
     const unsigned int right_slot = (right_logical >> 13) & 7;
     const uintptr_t left_mapping = HuCPU.FastPageR[left_slot];
     const uintptr_t right_mapping = HuCPU.FastPageR[right_slot];
     uint8 left_value = 0, right_value = 0;
     uint32 left_physical = 0, right_physical = 0;
     unsigned int operand_valid_mask = 0;
     if(left_mapping)
     {
      left_value = *(const uint8 *)(left_mapping + left_logical);
      left_physical = ((uint32)HuCPU.MPR[left_slot] << 13) | (left_logical & 0x1FFF);
      operand_valid_mask |= 1U;
     }
     if(right_mapping)
     {
      right_value = *(const uint8 *)(right_mapping + right_logical);
      right_physical = ((uint32)HuCPU.MPR[right_slot] << 13) | (right_logical & 0x1FFF);
      operand_valid_mask |= 2U;
     }
     const uint32 event = TheronTraceCDSharedEventSequence++;
     fprintf(compare_operand_trace,
             "compare_operand index=%u event_sequence=%u logical_pc=2b3b y=%02x x=%02x a=%02x ptr_valid_mask=%x pointer_mpr=%02x left_pointer=%04x left_pointer_bytes=%02x,%02x left_pointer_physical=%06x,%06x right_pointer=%04x right_pointer_bytes=%02x,%02x right_pointer_physical=%06x,%06x left_logical=%04x left_physical=%06x left_mpr=%02x left_value=%02x right_logical=%04x right_physical=%06x right_mpr=%02x right_value=%02x operand_valid_mask=%x\n",
             compare_operand_index, event, HU_Y, HU_X, HU_A, ptr_valid_mask, HuCPU.MPR[1],
             left_pointer, ptr_left_lo, ptr_left_hi, ptr_left_physical_lo, ptr_left_physical_hi,
             right_pointer, ptr_right_lo, ptr_right_hi, ptr_right_physical_lo, ptr_right_physical_hi,
             left_logical, left_physical, HuCPU.MPR[left_slot], left_value,
             right_logical, right_physical, HuCPU.MPR[right_slot], right_value,
             operand_valid_mask);
     fflush(compare_operand_trace);
     compare_pending_index = compare_operand_index++;
     compare_branch_pending = true;
    }
    if(pc == 0x2B42)
     loop_branch_pending = compare_operand_index;
    if(pc == 0xE209 || pc == 0xEC05)
    {
     fprintf(compare_operand_trace,
             "compare_trace_terminal event_sequence=%u pc=%04x compares=%u\n",
             TheronTraceCDSharedEventSequence++, pc, compare_operand_index);
     fflush(compare_operand_trace);
     compare_operand_active = false;
     compare_operand_complete = true;
    }
   }
  }
 }
}'''


def main() -> None:
    if len(sys.argv) != 2:
        raise SystemExit(
            "usage: instrument_mednafen_theron_syscard_compare_operands.py SOURCE"
        )
    source = Path(sys.argv[1]) / "src/pce_fast/huc6280.cpp"
    if not source.is_file():
        raise SystemExit("FAIL: HuC6280 source is unavailable")
    text = source.read_text(encoding="utf-8")
    if text.count(MARKER) != 1:
        raise SystemExit("FAIL: expected one System Card dispatch fetch hook")
    if "FIRESTAFF_THERON_SYSTEM_CARD_COMPARE_TRACE" in text:
        raise SystemExit("FAIL: System Card compare trace already installed")
    line_start = text.rfind("\n", 0, text.index(MARKER)) + 1
    indent = text[line_start:text.index(MARKER)]
    block = "\n".join(indent + line if line else "" for line in TRACE_BLOCK.rstrip().splitlines())
    source.write_text(text[:line_start] + block + "\n" + text[line_start:], encoding="utf-8")


if __name__ == "__main__":
    main()
