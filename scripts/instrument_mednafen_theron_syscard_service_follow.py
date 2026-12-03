#!/usr/bin/env python3
"""Add an opt-in bounded instruction trace after the System Card $E206 call."""

from pathlib import Path
import sys


MARKER = "TheronPCEFastDratorMenuRouteStep(TheronTraceInstructionPC);"
TRACE_BLOCK = r'''{
 static FILE *service_follow_trace = NULL;
 static bool service_follow_attempted = false;
 static bool service_follow_armed = false;
 static bool service_follow_active = false;
 static bool service_follow_complete = false;
 static unsigned service_follow_count = 0;
 if(!service_follow_attempted)
 {
  const char *path = getenv("FIRESTAFF_THERON_SYSTEM_CARD_SERVICE_FOLLOW_TRACE");
  service_follow_attempted = true;
  if(path && *path)
  {
   service_follow_trace = fopen(path, "w");
   if(service_follow_trace)
   {
    fputs("source=mednafen-pce-fast-system-card-service-follow-v1 event_sequence_source=TheronTraceCDSharedEventSequence arm_pc=e206 expected_target=2b26 limit=512 terminals=e209,ec05\n",
          service_follow_trace);
    fflush(service_follow_trace);
   }
  }
 }
 if(service_follow_trace && !service_follow_complete)
 {
  extern uint32 TheronTraceCDSharedEventSequence;
  const unsigned int pc = TheronTraceInstructionPC;
  if(!service_follow_armed && !service_follow_active && pc == 0xE206)
  {
   const uint32 event = TheronTraceCDSharedEventSequence++;
   fprintf(service_follow_trace, "service_follow_arm event_sequence=%u logical_pc=%04x physical_pc=%06x\n",
           event, pc, TheronTraceInstructionPhysicalPC);
   fflush(service_follow_trace);
   service_follow_armed = true;
  }
  else
  {
   if(service_follow_armed)
   {
    service_follow_armed = false;
    service_follow_active = true;
   }
   if(service_follow_active)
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
    const uint32 event = TheronTraceCDSharedEventSequence++;
    fprintf(service_follow_trace,
            "service_follow index=%u event_sequence=%u logical_pc=%04x physical_pc=%06x bytes=%02x%02x%02x%02x physical_bytes=%06x,%06x,%06x,%06x valid_mask=%x a=%02x x=%02x y=%02x sp=%02x p=%02x mpr0=%02x mpr1=%02x mpr2=%02x mpr3=%02x mpr4=%02x mpr5=%02x mpr6=%02x mpr7=%02x\n",
            service_follow_count, event, pc, TheronTraceInstructionPhysicalPC,
            opcode_bytes[0], opcode_bytes[1], opcode_bytes[2], opcode_bytes[3],
            physical_bytes[0], physical_bytes[1], physical_bytes[2], physical_bytes[3], valid_mask,
            HU_A, HU_X, HU_Y, HuCPU.S, HU_P, HuCPU.MPR[0], HuCPU.MPR[1],
            HuCPU.MPR[2], HuCPU.MPR[3], HuCPU.MPR[4], HuCPU.MPR[5],
            HuCPU.MPR[6], HuCPU.MPR[7]);
    fflush(service_follow_trace);
    service_follow_count++;
    if(service_follow_count == 1 && pc != 0x2B26)
    {
     fprintf(service_follow_trace, "service_follow_terminal event_sequence=%u reason=unexpected-target expected_pc=2b26 actual_pc=%04x rows=%u\n",
             TheronTraceCDSharedEventSequence++, pc, service_follow_count);
     service_follow_active = false;
     service_follow_complete = true;
    }
    else if(pc == 0xE209 || pc == 0xEC05)
    {
     fprintf(service_follow_trace, "service_follow_terminal event_sequence=%u reason=terminal-pc pc=%04x rows=%u\n",
             TheronTraceCDSharedEventSequence++, pc, service_follow_count);
     service_follow_active = false;
     service_follow_complete = true;
    }
    else if(service_follow_count >= 512)
    {
     fprintf(service_follow_trace, "service_follow_terminal event_sequence=%u reason=row-limit pc=%04x rows=%u\n",
             TheronTraceCDSharedEventSequence++, pc, service_follow_count);
     service_follow_active = false;
     service_follow_complete = true;
    }
   }
  }
 }
}
'''


def main() -> None:
    if len(sys.argv) != 2:
        raise SystemExit("usage: instrument_mednafen_theron_syscard_service_follow.py SOURCE")
    source = Path(sys.argv[1]) / "src/pce_fast/huc6280.cpp"
    if not source.is_file():
        raise SystemExit("FAIL: HuC6280 source is unavailable")
    text = source.read_text(encoding="utf-8")
    if text.count(MARKER) != 1:
        raise SystemExit("FAIL: expected one System Card dispatch fetch hook")
    if "FIRESTAFF_THERON_SYSTEM_CARD_SERVICE_FOLLOW_TRACE" in text:
        raise SystemExit("FAIL: System Card service follow trace already installed")
    line_start = text.rfind("\n", 0, text.index(MARKER)) + 1
    indent = text[line_start:text.index(MARKER)]
    block = "\n".join(indent + line if line else "" for line in TRACE_BLOCK.rstrip().splitlines())
    source.write_text(text[:line_start] + block + "\n" + text[line_start:], encoding="utf-8")


if __name__ == "__main__":
    main()
