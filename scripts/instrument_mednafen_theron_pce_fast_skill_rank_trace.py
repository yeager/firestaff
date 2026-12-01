#!/usr/bin/env python3
"""Install an opt-in bounded Theron skill-rank instruction trace."""

from pathlib import Path
import sys


TRACE_DECLARATIONS = """static FILE *TheronSkillRankTrace;
static const char *TheronSkillRankTracePath;
static unsigned TheronSkillRankTraceWindows;
static unsigned TheronSkillRankTraceStepsRemaining;
static unsigned TheronSkillRankTraceRows;
static unsigned TheronSkillRankTraceWindow;
static bool TheronSkillRankTraceEnabled(void)
{
 static bool initialized;
 static bool enabled;
 if(!initialized)
 {
  const char *path = getenv("FIRESTAFF_THERON_SKILL_RANK_TRACE");
  enabled = path && *path;
  initialized = true;
 }
 return enabled;
}
static bool TheronSkillRankCandidateEntry(unsigned pc)
{
 return pc == 0x6EBA || pc == 0x66A7;
}
"""

TRACE_CONDITION = """     (TheronSkillRankTraceEnabled() &&
      (TheronSkillRankCandidateEntry(TheronTraceInstructionPC) ||
       TheronSkillRankTraceStepsRemaining)) ||
"""

TRACE_BODY = """   TheronSkillRankTracePath = getenv("FIRESTAFF_THERON_SKILL_RANK_TRACE");
   if(TheronSkillRankTracePath && *TheronSkillRankTracePath)
   {
    if(!TheronSkillRankTrace && TheronSkillRankTraceRows == 0)
    {
     TheronSkillRankTrace = fopen(TheronSkillRankTracePath, "w");
     if(TheronSkillRankTrace)
      fprintf(TheronSkillRankTrace,
          "source=mednafen-pce-fast-theron-skill-rank-v1 event_sequence_source=TheronTraceCDSharedEventSequence capture_id=%s window_steps=4096 window_limit=8\\n",
          getenv("FIRESTAFF_THERON_CAPTURE_ID") ? getenv("FIRESTAFF_THERON_CAPTURE_ID") : "missing");
    }
    if(TheronSkillRankTrace && !TheronSkillRankTraceStepsRemaining &&
       TheronSkillRankTraceWindows < 8 &&
       TheronSkillRankCandidateEntry(TheronTraceInstructionPC))
    {
     TheronSkillRankTraceWindow = TheronSkillRankTraceWindows++;
     TheronSkillRankTraceStepsRemaining = 4096;
     fprintf(TheronSkillRankTrace,
         "theron_skill_rank_window_begin window=%u entry_pc=%04x\\n",
         TheronSkillRankTraceWindow, TheronTraceInstructionPC);
    }
    if(TheronSkillRankTrace && TheronSkillRankTraceStepsRemaining &&
       TheronSkillRankTraceRows < 32768)
    {
     const unsigned logical = TheronTraceInstructionPC;
     const unsigned mpr = HuCPU.MPR[logical >> 13];
     const unsigned physical = (mpr << 13) | (logical & 0x1fff);
     const unsigned event_sequence = TheronTraceCDSharedEventSequence++;
     const unsigned return_low = RdMem(0x0100 + ((HU_S + 1) & 0xff));
     const unsigned return_high = RdMem(0x0100 + ((HU_S + 2) & 0xff));
     fprintf(TheronSkillRankTrace,
         "theron_skill_rank_instruction window=%u step=%u event_sequence=%u logical_pc=%04x physical_pc=%06x opcode=%02x operand1=%02x operand2=%02x a=%02x x=%02x y=%02x p=%02x s=%02x return_pc=%04x mpr0=%02x mpr1=%02x mpr2=%02x mpr3=%02x mpr4=%02x mpr5=%02x mpr6=%02x mpr7=%02x b1=%02x b2=%02x b3=%02x b4=%02x b5=%02x b6=%02x b7=%02x b8=%02x b9=%02x ba=%02x\\n",
         TheronSkillRankTraceWindow, 4096 - TheronSkillRankTraceStepsRemaining,
         event_sequence, logical, physical, RdOp(logical), RdOp(logical + 1),
         RdOp(logical + 2), HU_A, HU_X, HU_Y, HU_P, HU_S,
         (((return_high << 8) | return_low) + 1) & 0xffff,
         HuCPU.MPR[0], HuCPU.MPR[1], HuCPU.MPR[2], HuCPU.MPR[3],
         HuCPU.MPR[4], HuCPU.MPR[5], HuCPU.MPR[6], HuCPU.MPR[7],
         RdMem(0x00B1), RdMem(0x00B2), RdMem(0x00B3), RdMem(0x00B4),
         RdMem(0x00B5), RdMem(0x00B6), RdMem(0x00B7), RdMem(0x00B8),
         RdMem(0x00B9), RdMem(0x00BA));
     fflush(TheronSkillRankTrace);
     TheronSkillRankTraceRows++;
     if(--TheronSkillRankTraceStepsRemaining == 0)
     {
      fprintf(TheronSkillRankTrace,
          "theron_skill_rank_window_end window=%u rows=4096 status=complete\\n",
          TheronSkillRankTraceWindow);
      fflush(TheronSkillRankTrace);
     }
    }
    else if(TheronSkillRankTrace && TheronSkillRankTraceStepsRemaining &&
            TheronSkillRankTraceRows >= 32768)
    {
     fputs("theron_skill_rank_trace_end status=row-cap\\n", TheronSkillRankTrace);
     fflush(TheronSkillRankTrace);
     TheronSkillRankTraceStepsRemaining = 0;
    }
   }
"""


def insert_once(text: str, anchor: str, block: str, label: str) -> str:
    if block.strip() in text:
        return text
    if text.count(anchor) != 1:
        raise SystemExit(f"FAIL: expected one {label} anchor")
    return text.replace(anchor, block + anchor, 1)


def main() -> None:
    if len(sys.argv) != 2:
        raise SystemExit(
            "usage: instrument_mednafen_theron_pce_fast_skill_rank_trace.py SOURCE"
        )
    source = Path(sys.argv[1]) / "src/pce_fast/huc6280.cpp"
    if not source.is_file():
        raise SystemExit("FAIL: isolated Mednafen PCE Fast source is unavailable")
    text = source.read_text(encoding="utf-8")
    if "static FILE *TheronSkillRankTrace;" in text or \
       "TheronSkillRankTracePath = getenv(\"FIRESTAFF_THERON_SKILL_RANK_TRACE\")" in text:
        raise SystemExit(
            "FAIL: source already contains a skill-rank trace hook; rebuild from a clean source tree"
        )
    text = insert_once(
        text,
        "static char Theron3879FastRuntimeCodeWindow[27];",
        TRACE_DECLARATIONS,
        "PCE Fast trace declarations",
    )
    text = insert_once(
        text,
        "     TheronC852FastWindowStepsRemaining)\n  {\n",
        TRACE_CONDITION,
        "PCE Fast instruction filter",
    )
    text = insert_once(
        text,
        '   Theron3879FastTracePath = getenv("FIRESTAFF_THERON_3879_TRACE");\n',
        TRACE_BODY,
        "PCE Fast instruction trace body",
    )
    source.write_text(text, encoding="utf-8")


if __name__ == "__main__":
    main()
