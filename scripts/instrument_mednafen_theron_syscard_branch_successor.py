#!/usr/bin/env python3
"""Instrument executed System Card branch successors in PCE Fast."""

from __future__ import annotations

from pathlib import Path
import sys


ANCHOR = "#define BMT_PREHONK(pork) HuCPU.in_block_move = IBM_##pork;\n"
HELPER = r'''/* Reference-only receipt of the actual PC after selected System Card branches. */
static FILE *TheronSystemCardBranchSuccessorTraceFile;
static bool TheronSystemCardBranchSuccessorTraceAttempted;
static unsigned TheronSystemCardBranchSuccessorTraceRows;
static bool TheronSystemCardBranchSuccessorTraceTruncated;
static void TheronTraceSystemCardBranchSuccessor(uint16 from_pc, uint16 next_pc)
{
 if(from_pc != 0xE11D && from_pc != 0xE166 && from_pc != 0xE16B &&
    from_pc != 0xE1C4 && from_pc != 0xE1EA)
  return;
 if(!TheronSystemCardBranchSuccessorTraceAttempted)
 {
  const char *path = getenv("FIRESTAFF_THERON_SYSTEM_CARD_BRANCH_SUCCESSOR_TRACE");
  const char *capture_id = getenv("FIRESTAFF_THERON_CAPTURE_ID");
  TheronSystemCardBranchSuccessorTraceAttempted = true;
  if(path && *path && capture_id && *capture_id)
  {
   TheronSystemCardBranchSuccessorTraceFile = fopen(path, "w");
   if(TheronSystemCardBranchSuccessorTraceFile)
   {
    fprintf(TheronSystemCardBranchSuccessorTraceFile,
            "source=mednafen-pce-fast-system-card-branch-successor-v2 event_sequence_source=TheronTraceCDSharedEventSequence capture_id=%s targets=e11d,e166,e16b,e1c4,e1ea limit=8192\n",
            capture_id);
    fflush(TheronSystemCardBranchSuccessorTraceFile);
   }
  }
 }
 if(!TheronSystemCardBranchSuccessorTraceFile || TheronSystemCardBranchSuccessorTraceTruncated)
  return;
 if(TheronSystemCardBranchSuccessorTraceRows >= 8192)
 {
  fputs("branch_successor_truncated cap=8192\n", TheronSystemCardBranchSuccessorTraceFile);
  fflush(TheronSystemCardBranchSuccessorTraceFile);
  TheronSystemCardBranchSuccessorTraceTruncated = true;
  return;
 }
 extern uint32 TheronTraceCDSharedEventSequence;
 const uint32 event_sequence = TheronTraceCDSharedEventSequence++;
 fprintf(TheronSystemCardBranchSuccessorTraceFile,
         "branch_successor index=%u event_sequence=%u from_pc=%04x physical_pc=%06x next_pc=%04x mpr0=%02x mpr1=%02x mpr2=%02x mpr3=%02x mpr4=%02x mpr5=%02x mpr6=%02x mpr7=%02x\n",
         TheronSystemCardBranchSuccessorTraceRows++, event_sequence, from_pc,
         TheronTraceInstructionPhysicalPC, next_pc, HuCPU.MPR[0], HuCPU.MPR[1],
         HuCPU.MPR[2], HuCPU.MPR[3], HuCPU.MPR[4], HuCPU.MPR[5],
         HuCPU.MPR[6], HuCPU.MPR[7]);
 fflush(TheronSystemCardBranchSuccessorTraceFile);
}
'''


def patch_case(text: str, old: str, new: str, expected: int, label: str) -> str:
    count = text.count(old)
    if count == 0 and new in text:
        return text
    if count != expected:
        raise SystemExit(f"FAIL: expected {expected} original {label} handlers, found {count}")
    return text.replace(old, new)


def main() -> None:
    if len(sys.argv) != 2:
        raise SystemExit("usage: instrument_mednafen_theron_syscard_branch_successor.py SOURCE")
    root = Path(sys.argv[1])
    source = root / "src/pce_fast/huc6280.cpp"
    ops = root / "src/pce_fast/huc6280_ops.inc"
    if not source.is_file() or not ops.is_file():
        raise SystemExit("FAIL: PCE Fast HuC6280 source files are unavailable")
    source_text = source.read_text(encoding="utf-8")
    ops_text = ops.read_text(encoding="utf-8")
    if "TheronTraceSystemCardBranchSuccessor" in source_text or "TheronTraceSystemCardBranchSuccessor" in ops_text:
        raise SystemExit("FAIL: System Card branch-successor trace is already instrumented")
    if source_text.count(ANCHOR) != 1:
        raise SystemExit("FAIL: expected one PCE Fast BMT helper anchor")

    ops_text = patch_case(
        ops_text,
        "case 0xB0: JR(HU_P&C_FLAG); break;",
        "case 0xB0: { const uint16 branch_pc = TheronTraceInstructionPC; "
        "JR(HU_P&C_FLAG); TheronTraceSystemCardBranchSuccessor(branch_pc, "
        "(uint16)GetRealPC()); } break;",
        1,
        "BCS",
    )
    ops_text = patch_case(
        ops_text,
        "case 0x90: JR(!(HU_P&C_FLAG)); break;",
        "case 0x90: { const uint16 branch_pc = TheronTraceInstructionPC; "
        "JR(!(HU_P&C_FLAG)); TheronTraceSystemCardBranchSuccessor(branch_pc, "
        "(uint16)GetRealPC()); } break;",
        1,
        "BCC",
    )
    ops_text = patch_case(
        ops_text,
        "case 0xD0: JR((HU_ZNFlags & 0xFF)); break;",
        "case 0xD0: { const uint16 branch_pc = TheronTraceInstructionPC; "
        "JR((HU_ZNFlags & 0xFF)); TheronTraceSystemCardBranchSuccessor(branch_pc, "
        "(uint16)GetRealPC()); } break;",
        1,
        "lazy BNE",
    )
    ops_text = patch_case(
        ops_text,
        "case 0xD0: JR(!(HU_P&Z_FLAG)); break;",
        "case 0xD0: { const uint16 branch_pc = TheronTraceInstructionPC; "
        "JR(!(HU_P&Z_FLAG)); TheronTraceSystemCardBranchSuccessor(branch_pc, "
        "(uint16)GetRealPC()); } break;",
        1,
        "non-lazy BNE",
    )
    source.write_text(source_text.replace(ANCHOR, HELPER + ANCHOR, 1), encoding="utf-8")
    ops.write_text(ops_text, encoding="utf-8")


if __name__ == "__main__":
    main()
