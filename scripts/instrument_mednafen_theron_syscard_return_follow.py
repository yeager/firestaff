#!/usr/bin/env python3
"""Install a bounded trace from the System Card helper return to its caller."""

from pathlib import Path
import sys


MARKER = "TheronPCEFastDratorMenuRouteStep(TheronTraceInstructionPC);"
TRACE_BLOCK = r'''{
 static FILE *system_card_return_trace = NULL;
 static bool system_card_return_attempted = false;
 static bool system_card_return_armed = false;
 static bool system_card_return_active = false;
 static bool system_card_return_complete = false;
 static bool system_card_return_target_pending = false;
 static uint16 system_card_return_expected_target = 0;
 static bool system_card_return_e11d_pending = false;
 static unsigned system_card_return_rows = 0;
 if(!system_card_return_attempted)
 {
  const char *path = getenv("FIRESTAFF_THERON_SYSTEM_CARD_RETURN_TRACE");
  system_card_return_attempted = true;
  if(path && *path)
  {
   system_card_return_trace = fopen(path, "w");
   if(system_card_return_trace)
   {
    fputs("source=mednafen-pce-fast-theron-syscard-return-follow-v2 event_sequence_source=TheronTraceCDSharedEventSequence arm_pc=e206 start_pc=ec05 limit=2048 tracks=2cca,2ccc,2cce,2cd0,2cd1,2cd4,ec05,ec49,ec4e,ec51,ec55,ec58,ec5c,ec5f,ec62,ec64,ec66,ec69,ec6b,ec6c,ec72,ec73,ec76,e900,e9c5,e20b,e209,e20a,e11d,e12c,e130\n",
          system_card_return_trace);
    fflush(system_card_return_trace);
   }
  }
 }
 if(system_card_return_trace && !system_card_return_complete)
 {
  extern uint32 TheronTraceCDSharedEventSequence;
  const unsigned int pc = TheronTraceInstructionPC;
  if(!system_card_return_armed && !system_card_return_active && pc == 0xE206)
  {
   fprintf(system_card_return_trace,
           "return_trace_arm event_sequence=%u pc=e206\n",
           TheronTraceCDSharedEventSequence++);
   fflush(system_card_return_trace);
   system_card_return_armed = true;
  }
  else
  {
   if(system_card_return_armed && pc == 0xEC05)
   {
    system_card_return_armed = false;
    fprintf(system_card_return_trace,
            "return_trace_start event_sequence=%u pc=ec05\n",
            TheronTraceCDSharedEventSequence++);
    fflush(system_card_return_trace);
    system_card_return_active = true;
   }
   if(system_card_return_active)
   {
    if(system_card_return_target_pending)
    {
     fprintf(system_card_return_trace,
             "return_trace_target event_sequence=%u from_pc=2cd1 pc=%04x expected_pc=%04x match=%u\n",
             TheronTraceCDSharedEventSequence++, pc,
             system_card_return_expected_target,
             pc == system_card_return_expected_target ? 1 : 0);
     fflush(system_card_return_trace);
     system_card_return_target_pending = false;
     if(pc == system_card_return_expected_target)
     {
      fprintf(system_card_return_trace,
              "return_trace_terminal event_sequence=%u reason=indirect-target rows=%u\n",
              TheronTraceCDSharedEventSequence++, system_card_return_rows);
      fflush(system_card_return_trace);
      system_card_return_complete = true;
     }
    }
    if(system_card_return_e11d_pending)
    {
     fprintf(system_card_return_trace,
             "return_trace_branch event_sequence=%u from_pc=e11d next_pc=%04x\n",
             TheronTraceCDSharedEventSequence++, pc);
     fflush(system_card_return_trace);
     fprintf(system_card_return_trace,
             "return_trace_terminal event_sequence=%u reason=e11d-branch rows=%u\n",
             TheronTraceCDSharedEventSequence++, system_card_return_rows);
     fflush(system_card_return_trace);
     system_card_return_e11d_pending = false;
     system_card_return_complete = true;
    }
    const bool tracked_pc =
        (pc >= 0x2CCA && pc <= 0x2CD4) ||
        (pc >= 0xEC05 && pc <= 0xEC76) ||
        pc == 0xE900 || pc == 0xE9C5 || pc == 0xE20B ||
        pc == 0xE209 || pc == 0xE20A || pc == 0xE11D ||
        pc == 0xE12C || pc == 0xE130;
    if(tracked_pc && system_card_return_rows < 2048)
    {
     uint8 opcode_bytes[4] = {0, 0, 0, 0};
     uint32 physical_bytes[4] = {0, 0, 0, 0};
     unsigned int valid_mask = 0;
     unsigned int i;
     for(i = 0; i < 4; i++)
     {
      const uint16 logical = (uint16)(pc + i);
      const unsigned int slot = (logical >> 13) & 7;
      const uintptr_t mapping = HuCPU.FastPageR[slot];
      if(mapping)
      {
       opcode_bytes[i] = *(const uint8 *)(mapping + logical);
       physical_bytes[i] = ((uint32)HuCPU.MPR[slot] << 13) | (logical & 0x1FFF);
       valid_mask |= 1U << i;
      }
     }
     uint16 indirect_target = 0;
     uint32 indirect_pointer_physical = 0;
     uint32 indirect_target_physical = 0;
     unsigned int indirect_valid = 0;
     if(pc == 0x2CD1)
     {
      const unsigned int pointer_slot = 0x2007 >> 13;
      const uintptr_t pointer_mapping = HuCPU.FastPageR[pointer_slot];
      if(pointer_mapping)
      {
       const uint8 lo = *(const uint8 *)(pointer_mapping + 0x2007);
       const uint8 hi = *(const uint8 *)(pointer_mapping + 0x2008);
       indirect_target = (uint16)(lo | (hi << 8));
       indirect_pointer_physical = ((uint32)HuCPU.MPR[pointer_slot] << 13) | 0x0007;
       indirect_valid = 1;
       const unsigned int target_slot = indirect_target >> 13;
       if(HuCPU.FastPageR[target_slot])
       {
        indirect_target_physical = ((uint32)HuCPU.MPR[target_slot] << 13) |
                                   (indirect_target & 0x1FFF);
        indirect_valid |= 2;
       }
      }
     }
     const uint32 event = TheronTraceCDSharedEventSequence++;
     fprintf(system_card_return_trace,
             "return_follow index=%u event_sequence=%u logical_pc=%04x physical_pc=%06x bytes=%02x%02x%02x%02x physical_bytes=%06x,%06x,%06x,%06x valid_mask=%x a=%02x x=%02x y=%02x sp=%02x p=%02x mpr0=%02x mpr1=%02x mpr2=%02x mpr3=%02x mpr4=%02x mpr5=%02x mpr6=%02x mpr7=%02x indirect_valid=%x indirect_pointer=2007 indirect_pointer_physical=%06x indirect_target=%04x indirect_target_physical=%06x\n",
             system_card_return_rows, event, pc,
             TheronTraceInstructionPhysicalPC,
             opcode_bytes[0], opcode_bytes[1], opcode_bytes[2], opcode_bytes[3],
             physical_bytes[0], physical_bytes[1], physical_bytes[2], physical_bytes[3],
             valid_mask, HU_A, HU_X, HU_Y, HuCPU.S, HU_P,
             HuCPU.MPR[0], HuCPU.MPR[1], HuCPU.MPR[2], HuCPU.MPR[3],
             HuCPU.MPR[4], HuCPU.MPR[5], HuCPU.MPR[6], HuCPU.MPR[7],
             indirect_valid, indirect_pointer_physical, indirect_target,
             indirect_target_physical);
     fflush(system_card_return_trace);
     system_card_return_rows++;
     if(pc == 0x2CD1)
     {
      system_card_return_expected_target = indirect_target;
      system_card_return_target_pending = true;
     }
     if(pc == 0xE11D)
      system_card_return_e11d_pending = true;
     if(system_card_return_rows == 2048)
     {
      fprintf(system_card_return_trace,
              "return_trace_terminal event_sequence=%u reason=row-limit rows=%u\n",
              TheronTraceCDSharedEventSequence++, system_card_return_rows);
      fflush(system_card_return_trace);
      system_card_return_complete = true;
     }
    }
   }
  }
 }
}'''


def main() -> None:
    if len(sys.argv) != 2:
        raise SystemExit(
            "usage: instrument_mednafen_theron_syscard_return_follow.py SOURCE"
        )
    source = Path(sys.argv[1]) / "src/pce_fast/huc6280.cpp"
    if not source.is_file():
        raise SystemExit("FAIL: HuC6280 source is unavailable")
    text = source.read_text(encoding="utf-8")
    if text.count(MARKER) != 1:
        raise SystemExit("FAIL: expected one PCE Fast instruction trace marker")
    if "FIRESTAFF_THERON_SYSTEM_CARD_RETURN_TRACE" in text:
        raise SystemExit("FAIL: System Card return-follow trace already installed")
    line_start = text.rfind("\n", 0, text.index(MARKER)) + 1
    indent = text[line_start:text.index(MARKER)]
    block = "\n".join(
        indent + line if line else "" for line in TRACE_BLOCK.rstrip().splitlines()
    )
    source.write_text(text[:line_start] + block + "\n" + text[line_start:], encoding="utf-8")


if __name__ == "__main__":
    main()
