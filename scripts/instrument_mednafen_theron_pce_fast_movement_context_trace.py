#!/usr/bin/env python3
"""Add a bounded PCE Fast movement-context trace to an isolated build.

This is an observation pass.  It deliberately does not reuse the PCE
interpreter's command-PC gate: PCE Fast RdOp() fetches directly from FastPageR,
while RdMem() is data-only. Authentic JP dungeon states must establish their
own PC/MPR context first. The observed latch and runtime-state writes are
opaque evidence only; they do not assign gameplay field semantics.
"""

from pathlib import Path
import sys


def replace_once(path: Path, old: str, new: str) -> None:
    """Replace one exact source anchor, rejecting missing or ambiguous copies."""
    text = path.read_text(encoding="utf-8")
    if text.count(new) == 1:
        return
    if text.count(old) != 1:
        raise SystemExit(f"FAIL: expected one PCE Fast movement-context anchor in {path}")
    path.write_text(text.replace(old, new), encoding="utf-8")


def insert_once(path: Path, anchor: str, addition: str, marker: str,
                *, before: bool = False) -> None:
    """Insert at one unique source anchor and allow a safe repeat invocation."""
    text = path.read_text(encoding="utf-8")
    if marker in text:
        return
    if text.count(anchor) != 1:
        raise SystemExit(f"FAIL: expected one count-checked source anchor in {path}")
    replacement = addition + anchor if before else anchor + addition
    path.write_text(text.replace(anchor, replacement, 1), encoding="utf-8")


def replace_macro_once(path: Path, name: str, old: str, new: str) -> None:
    """Update one post-patch macro definition without changing its neighbors."""
    lines = path.read_text(encoding="utf-8").splitlines(keepends=True)
    matches = [index for index, line in enumerate(lines) if line.startswith(f"#define {name}")]
    if len(matches) != 1:
        raise SystemExit(f"FAIL: expected one PCE Fast {name} macro anchor in {path}")
    if new in lines[matches[0]]:
        return
    if old not in lines[matches[0]]:
        raise SystemExit(f"FAIL: expected one PCE Fast {name} macro anchor in {path}")
    lines[matches[0]] = lines[matches[0]].replace(old, new, 1)
    path.write_text("".join(lines), encoding="utf-8")


def remove_duplicate_pose_return_field(path: Path) -> None:
    """Repair the duplicate return-candidate field from the earlier V5 hook."""
    text = path.read_text(encoding="utf-8")
    old_format = (
        'stack_high_physical=%06x stack_high=%02x '
        'stack_return_candidate_pc=%04x",'
    )
    new_format = 'stack_high_physical=%06x stack_high=%02x",'
    old_arguments = (
        "stack_high_physical,\n          stack_return_high, "
        "stack_return_candidate_pc);"
    )
    new_arguments = "stack_high_physical,\n          stack_return_high);"
    old_count = text.count(old_format)
    argument_count = text.count(old_arguments)
    if old_count == 0 and argument_count == 0:
        return
    if old_count != 1 or argument_count != 1:
        raise SystemExit("FAIL: ambiguous legacy V5 duplicate return-candidate field")
    text = text.replace(old_format, new_format, 1)
    text = text.replace(old_arguments, new_arguments, 1)
    path.write_text(text, encoding="utf-8")


def add_callee_stack_capture(path: Path) -> None:
    """Upgrade existing V5 map-index hooks to retain the $4FA7 entry stack."""
    text = path.read_text(encoding="utf-8")
    old = " if(pose_candidate_pc)\n {"
    new = " if(pose_candidate_pc || pc == 0x4FA7)\n {"
    old_count = text.count(old)
    new_count = text.count(new)
    if old_count == 0 and new_count == 2:
        return
    if old_count != 2 or new_count != 0:
        raise SystemExit("FAIL: ambiguous V5 $4FA7 stack-capture upgrade anchor")
    path.write_text(text.replace(old, new), encoding="utf-8")


def main() -> None:
    """Instrument the supplied isolated Mednafen PCE Fast source tree."""
    if len(sys.argv) != 2:
        raise SystemExit("usage: instrument_mednafen_theron_pce_fast_movement_context_trace.py SOURCE")
    huc = Path(sys.argv[1]) / "src/pce_fast/huc6280.cpp"
    if not huc.is_file():
        raise SystemExit("FAIL: isolated Mednafen PCE Fast source is unavailable")

    helpers = r'''extern unsigned TheronPCEFastScriptFrame;
extern uint32 TheronTraceCDSharedEventSequence;
static FILE *TheronPCEFastMovementContextTrace;
static unsigned TheronPCEFastMovementDataReadCount;
static unsigned TheronPCEFastMapArrayReadCount;
static bool TheronPCEFastMapArrayReadTruncated;
static unsigned TheronPCEFastMapLocatorListReadCount;
static bool TheronPCEFastMapLocatorListReadTruncated;
static unsigned TheronPCEFastMapReaderScratchCount;
static bool TheronPCEFastMapReaderScratchTruncated;
static unsigned TheronPCEFastMovementCommandWriteCount;
static unsigned TheronPCEFastInputLatchWriteCount;
static unsigned TheronPCEFastRuntimeStateWriteCount;
static unsigned TheronPCEFastMainRAMWriteCount;
static unsigned TheronPCEFastMovementStateWriteCount;
static unsigned TheronPCEFastTIICandidateStateTransferCount;
static unsigned TheronPCEFastMovementContextLimit(void)
{
 static unsigned limit;
 if(!limit)
 {
  const char *text = getenv("FIRESTAFF_THERON_PCE_FAST_MOVEMENT_CONTEXT_SAMPLE_LIMIT");
  const unsigned long parsed = text && *text ? strtoul(text, NULL, 10) : 128;
  limit = parsed >= 1 && parsed <= 4096 ? (unsigned)parsed : 128;
 }
 return limit;
}
static unsigned TheronPCEFastMovementContextStartFrame(void)
{
 static unsigned start_frame;
 static bool initialized;
 if(!initialized)
 {
  const char *text = getenv("FIRESTAFF_THERON_PCE_FAST_MOVEMENT_CONTEXT_START_FRAME");
  start_frame = text && *text ? strtoul(text, NULL, 10) : 0;
  initialized = true;
 }
 return start_frame;
}
static bool TheronPCEFastMovementContextMainRAMRangeContains(uint32 physical_address)
{
 static bool initialized;
 static bool enabled;
 static uint32 first;
 static uint32 last;
 if(!initialized)
 {
  const char *text = getenv("FIRESTAFF_THERON_PCE_FAST_MOVEMENT_CONTEXT_MAIN_RAM_RANGE");
  char *end = NULL;
  unsigned long parsed_first;
  unsigned long parsed_last;
  initialized = true;
  if(!text || !*text)
   return false;
  parsed_first = strtoul(text, &end, 16);
  if(end == text || !end || *end != '-')
   return false;
  parsed_last = strtoul(end + 1, &end, 16);
  if(!end || *end || parsed_first > parsed_last || parsed_last > 0x1fffff)
   return false;
  first = (uint32)parsed_first;
  last = (uint32)parsed_last;
  enabled = true;
 }
 return enabled && physical_address >= first && physical_address <= last;
}
static unsigned TheronPCEFastMapReaderScratchLimit(void)
{
 static unsigned limit;
 if(!limit)
 {
  const char *text = getenv("FIRESTAFF_THERON_PCE_FAST_MAP_READER_SCRATCH_SAMPLE_LIMIT");
  const unsigned long parsed = text && *text ? strtoul(text, NULL, 10) : 2048;
  limit = parsed >= 1 && parsed <= 65536 ? (unsigned)parsed : 2048;
 }
 return limit;
}
static void TheronPCEFastMapReaderScratchAccess(
    const char *kind, unsigned int logical_address,
    unsigned int physical_address, uint8 value)
{
 if(TheronPCEFastScriptFrame < TheronPCEFastMovementContextStartFrame())
  return;
 if(TheronPCEFastMapReaderScratchCount >= TheronPCEFastMapReaderScratchLimit())
 {
  if(!TheronPCEFastMapReaderScratchTruncated && TheronPCEFastMovementContextTrace)
  {
   TheronPCEFastMapReaderScratchTruncated = true;
   fprintf(TheronPCEFastMovementContextTrace,
           "map_reader_scratch_truncated=sample_limit count=%u limit=%u\n",
           TheronPCEFastMapReaderScratchCount,
           TheronPCEFastMapReaderScratchLimit());
   fflush(TheronPCEFastMovementContextTrace);
  }
  return;
 }
 if(!TheronPCEFastMovementContextTrace)
 {
  const char *path = getenv("FIRESTAFF_THERON_PCE_FAST_MOVEMENT_CONTEXT_TRACE");
  if(path && *path)
  {
   TheronPCEFastMovementContextTrace = fopen(path, "w");
   if(TheronPCEFastMovementContextTrace)
    fputs("source=mednafen-pce-fast-theron-movement-context-v5 event_sequence_source=TheronTraceCDSharedEventSequence\n", TheronPCEFastMovementContextTrace);
  }
 }
 if(!TheronPCEFastMovementContextTrace)
  return;
 const uint16 pc = TheronTraceInstructionPC;
 const uint8 pc_mpr = HuCPU.MPR[pc >> 13];
 const uint32 event_sequence = TheronTraceCDSharedEventSequence++;
 fprintf(TheronPCEFastMovementContextTrace,
         "map_reader_scratch_%s sequence=%u event_sequence=%u frame=%u logical_address=%04x physical_address=%06x value=%02x pc=%04x pc_mpr=%02x physical_pc=%06x mpr0=%02x mpr1=%02x mpr2=%02x mpr3=%02x mpr4=%02x mpr5=%02x mpr6=%02x mpr7=%02x\n",
         kind, TheronPCEFastMapReaderScratchCount++, event_sequence,
         TheronPCEFastScriptFrame, logical_address, physical_address, value,
         pc, pc_mpr, (pc_mpr << 13) | (pc & 0x1fff), HuCPU.MPR[0],
         HuCPU.MPR[1], HuCPU.MPR[2], HuCPU.MPR[3], HuCPU.MPR[4],
         HuCPU.MPR[5], HuCPU.MPR[6], HuCPU.MPR[7]);
 fflush(TheronPCEFastMovementContextTrace);
}
typedef struct {
 unsigned sequence;
 unsigned frame;
 uint16 pc;
 uint32 physical_pc;
 uint8 mpr;
 uint8 opcode;
 uint8 bytes[4];
} TheronPCEFastInstructionContextRecord;
static TheronPCEFastInstructionContextRecord TheronPCEFastInstructionContextRing[128];
static unsigned TheronPCEFastInstructionContextSequence;
static unsigned TheronPCEFastInstructionContextNext;
static unsigned TheronPCEFastInstructionContextCount;
static bool TheronPCEFastInstructionContextDumped;
static bool TheronPCEFastMapReaderWindowDumped[2];
static void TheronPCEFastMovementInstructionContext(uint16 pc, uint8 opcode)
{
 TheronPCEFastInstructionContextRecord *record =
     &TheronPCEFastInstructionContextRing[TheronPCEFastInstructionContextNext];
 const uint8 mpr = HuCPU.MPR[pc >> 13];
 record->sequence = TheronPCEFastInstructionContextSequence++;
 record->frame = TheronPCEFastScriptFrame;
 record->pc = pc;
 record->physical_pc = (mpr << 13) | (pc & 0x1fff);
 record->mpr = mpr;
 record->opcode = opcode;
 for(unsigned i = 0; i < 4; i++)
 {
  const uint16 address = (uint16)(pc + i);
  const unsigned slot = address >> 13;
  record->bytes[i] = *(const uint8 *)(HuCPU.FastPageR[slot] + address);
 }
 TheronPCEFastInstructionContextNext =
     (TheronPCEFastInstructionContextNext + 1) % 128;
 if(TheronPCEFastInstructionContextCount < 128)
  TheronPCEFastInstructionContextCount++;
 if(pc != 0xC1FC || mpr != 0x6E || TheronPCEFastInstructionContextDumped)
  return;
 TheronPCEFastInstructionContextDumped = true;
 if(!TheronPCEFastMovementContextTrace)
 {
  const char *path = getenv("FIRESTAFF_THERON_PCE_FAST_MOVEMENT_CONTEXT_TRACE");
  if(path && *path)
  {
   TheronPCEFastMovementContextTrace = fopen(path, "w");
   if(TheronPCEFastMovementContextTrace)
    fputs("source=mednafen-pce-fast-theron-movement-context-v5 event_sequence_source=TheronTraceCDSharedEventSequence\n", TheronPCEFastMovementContextTrace);
  }
 }
 if(!TheronPCEFastMovementContextTrace)
  return;
 fprintf(TheronPCEFastMovementContextTrace,
         "tii_instruction_context target_frame=%u target_pc=%04x target_mpr=%02x ring_count=%u\n",
         record->frame, pc, mpr, TheronPCEFastInstructionContextCount);
 const unsigned first = (TheronPCEFastInstructionContextNext + 128 -
                         TheronPCEFastInstructionContextCount) % 128;
 for(unsigned i = 0; i < TheronPCEFastInstructionContextCount; i++)
 {
  const TheronPCEFastInstructionContextRecord *row =
      &TheronPCEFastInstructionContextRing[(first + i) % 128];
  fprintf(TheronPCEFastMovementContextTrace,
          "tii_instruction_context_record sequence=%u frame=%u pc=%04x mpr=%02x physical_pc=%06x opcode=%02x bytes=%02x%02x%02x%02x\n",
          row->sequence, row->frame, row->pc, row->mpr,
          row->physical_pc, row->opcode, row->bytes[0], row->bytes[1],
          row->bytes[2], row->bytes[3]);
 }
 fflush(TheronPCEFastMovementContextTrace);
}
static void TheronPCEFastDumpMapReaderInstructionWindow(
    uint16 candidate_pc, unsigned target_event_sequence, unsigned frame,
    uint8 stack_sp, uint8 stack_mpr, uint8 stack_low, uint8 stack_high,
    unsigned stack_low_logical, unsigned stack_low_physical,
    unsigned stack_high_logical, unsigned stack_high_physical)
{
 if(candidate_pc != 0x0D08 && candidate_pc != 0x0D0A)
  return;
 const unsigned slot = candidate_pc == 0x0D08 ? 0 : 1;
 if(TheronPCEFastMapReaderWindowDumped[slot] ||
    !TheronPCEFastMovementContextTrace)
  return;
 TheronPCEFastMapReaderWindowDumped[slot] = true;
 fprintf(TheronPCEFastMovementContextTrace,
         "map_reader_instruction_window target_event_sequence=%u frame=%u candidate_pc=%04x guest_sp=%02x stack_mpr=%02x stack_low_logical=%04x stack_low_physical=%06x stack_low=%02x stack_high_logical=%04x stack_high_physical=%06x stack_high=%02x ring_count=%u\n",
         target_event_sequence, frame, candidate_pc, stack_sp, stack_mpr,
         stack_low_logical, stack_low_physical, stack_low,
         stack_high_logical, stack_high_physical, stack_high,
         TheronPCEFastInstructionContextCount);
 const unsigned first = (TheronPCEFastInstructionContextNext + 128 -
                         TheronPCEFastInstructionContextCount) % 128;
 for(unsigned i = 0; i < TheronPCEFastInstructionContextCount; i++)
 {
  const TheronPCEFastInstructionContextRecord *row =
      &TheronPCEFastInstructionContextRing[(first + i) % 128];
  fprintf(TheronPCEFastMovementContextTrace,
          "map_reader_instruction_window_record sequence=%u frame=%u pc=%04x mpr=%02x physical_pc=%06x opcode=%02x bytes=%02x%02x%02x%02x\n",
          row->sequence, row->frame, row->pc, row->mpr,
          row->physical_pc, row->opcode, row->bytes[0], row->bytes[1],
          row->bytes[2], row->bytes[3]);
 }
 fflush(TheronPCEFastMovementContextTrace);
}
static void TheronPCEFastMapReaderInstructionContext(
    uint16 pc, uint8 opcode, uint8 accumulator, uint8 index_x, uint8 index_y,
    uint8 status, const uint8 *page1)
{
 /* Each observed instruction site gets its own cap so a hot PC cannot
  * consume the context budget for lower-frequency callees and stores. */
 static unsigned map_array_count[4];
 static unsigned map_index_count[7];
 static unsigned map_scratch_consumer_count[3];
 static unsigned pose_candidate_count[10];
 static bool map_array_truncated[4];
 static bool map_index_truncated[7];
 static bool map_scratch_consumer_truncated[3];
 static bool pose_candidate_truncated[10];
 static unsigned map_array_sequence;
 static unsigned map_index_sequence;
 static unsigned map_scratch_consumer_sequence;
 static unsigned pose_candidate_sequence;
 const bool map_array_pc = pc == 0x50FE || pc == 0x4FFC ||
                           pc == 0x4FD4 || pc == 0xAE66;
 const bool map_index_pc = pc == 0x50D2 || pc == 0x50D6 || pc == 0x4FA7 ||
                           pc == 0x50E4 || pc == 0x50E7 || pc == 0x50E9 ||
                           pc == 0x44E7;
 const bool map_scratch_consumer_pc = pc == 0x5999 || pc == 0x599D ||
                                      pc == 0xC208;
 const bool pose_candidate_pc = pc == 0xC5AE || pc == 0xC5DC ||
                                pc == 0xA007 || pc == 0xA097 ||
                                pc == 0x5D5C || pc == 0x5D5F ||
                                pc == 0xC160 || pc == 0x506A ||
                                pc == 0x50F1 || pc == 0x59A3;
 if(!map_array_pc && !map_index_pc && !map_scratch_consumer_pc &&
    !pose_candidate_pc)
  return;
 if(TheronPCEFastScriptFrame < TheronPCEFastMovementContextStartFrame())
  return;

 uint16 caller_return_pc = 0xFFFF;
 uint16 stack_return_candidate_pc = 0xFFFF;
 uint8 stack_return_low = 0;
 uint8 stack_return_high = 0;
 uint8 stack_mpr = 0;
 unsigned stack_low_logical = 0;
 unsigned stack_high_logical = 0;
 unsigned stack_low_physical = 0;
 unsigned stack_high_physical = 0;
 if(pc == 0x44E7)
 {
  if(HuCPU.MPR[1] != 0xF8)
   return;
  /* PCE Fast stack accesses use FastMap[MPR1], not the logical MPR0 window. */
  const uint8 *stack_page = HuCPU.FastMap[HuCPU.MPR[1]];
  const uint8 low = stack_page[0x100 + (uint8)(HuCPU.S + 1)];
  const uint8 high = stack_page[0x100 + (uint8)(HuCPU.S + 2)];
  caller_return_pc = (uint16)((((uint16)high << 8) | low) + 1);
  if(caller_return_pc != 0x50EF)
   return;
 }
 else if(pc == 0xAE66)
 {
  /* Preserve the raw stack-mapped value and addresses; this is not caller proof. */
  const uint8 *stack_page = HuCPU.FastMap[HuCPU.MPR[1]];
  const uint8 low_offset = (uint8)(HuCPU.S + 1);
  const uint8 high_offset = (uint8)(HuCPU.S + 2);
  stack_mpr = HuCPU.MPR[1];
  stack_low_logical = 0x2100u + low_offset;
  stack_high_logical = 0x2100u + high_offset;
  stack_low_physical = (stack_mpr << 13) | (stack_low_logical & 0x1FFFu);
  stack_high_physical = (stack_mpr << 13) | (stack_high_logical & 0x1FFFu);
  stack_return_low = stack_page[0x100 + low_offset];
  stack_return_high = stack_page[0x100 + high_offset];
  stack_return_candidate_pc = (uint16)((((uint16)stack_return_high << 8) |
                                         stack_return_low) + 1);
 }

 unsigned *count;
 bool *truncated;
 if(map_array_pc)
 {
  const unsigned slot = pc == 0x50FE ? 0 : pc == 0x4FFC ? 1 :
                        pc == 0x4FD4 ? 2 : 3;
  count = &map_array_count[slot];
  truncated = &map_array_truncated[slot];
 }
 else if(map_index_pc)
 {
  const unsigned slot = pc == 0x50D2 ? 0 : pc == 0x50D6 ? 1 :
                        pc == 0x4FA7 ? 2 : pc == 0x50E4 ? 3 :
                        pc == 0x50E7 ? 4 : pc == 0x50E9 ? 5 : 6;
  count = &map_index_count[slot];
  truncated = &map_index_truncated[slot];
 }
 else if(map_scratch_consumer_pc)
 {
  const unsigned slot = pc == 0x5999 ? 0 : pc == 0x599D ? 1 : 2;
  count = &map_scratch_consumer_count[slot];
  truncated = &map_scratch_consumer_truncated[slot];
 }
 else
 {
  const unsigned slot = pc == 0xC5AE ? 0 : pc == 0xC5DC ? 1 :
                        pc == 0xA007 ? 2 : pc == 0xA097 ? 3 :
                        pc == 0x5D5C ? 4 : pc == 0x5D5F ? 5 :
                        pc == 0xC160 ? 6 : pc == 0x506A ? 7 :
                        pc == 0x50F1 ? 8 : 9;
  count = &pose_candidate_count[slot];
  truncated = &pose_candidate_truncated[slot];
 }
 const char *context_kind = map_array_pc ? "map_array_instruction_context" :
                            map_index_pc ? "map_index_reader_instruction_context" :
                            map_scratch_consumer_pc ?
                            "map_reader_scratch_consumer_instruction_context" :
                            "pose_candidate_instruction_context";
 if(*count >= TheronPCEFastMovementContextLimit())
 {
  if(!*truncated && TheronPCEFastMovementContextTrace)
  {
   *truncated = true;
   fprintf(TheronPCEFastMovementContextTrace,
           "%s_truncated=sample_limit pc=%04x count=%u limit=%u\n",
           context_kind,
           pc, *count, TheronPCEFastMovementContextLimit());
   fflush(TheronPCEFastMovementContextTrace);
  }
  return;
 }
 if(!TheronPCEFastMovementContextTrace)
 {
  const char *path = getenv("FIRESTAFF_THERON_PCE_FAST_MOVEMENT_CONTEXT_TRACE");
  if(path && *path)
  {
   TheronPCEFastMovementContextTrace = fopen(path, "w");
   if(TheronPCEFastMovementContextTrace)
    fputs("source=mednafen-pce-fast-theron-movement-context-v5 event_sequence_source=TheronTraceCDSharedEventSequence\n",
          TheronPCEFastMovementContextTrace);
  }
 }
 if(!TheronPCEFastMovementContextTrace)
  return;

 const uint8 mpr = HuCPU.MPR[pc >> 13];
 const uint32 physical_pc = (mpr << 13) | (pc & 0x1FFF);
 if(pose_candidate_pc || pc == 0x4FA7)
 {
  stack_mpr = HuCPU.MPR[1];
  const uint8 *stack_page = HuCPU.FastMap[stack_mpr];
  const uint8 low_offset = (uint8)(HuCPU.S + 1);
  const uint8 high_offset = (uint8)(HuCPU.S + 2);
  stack_low_logical = 0x2100u + low_offset;
  stack_high_logical = 0x2100u + high_offset;
  stack_low_physical = (stack_mpr << 13) | (stack_low_logical & 0x1FFFu);
  stack_high_physical = (stack_mpr << 13) | (stack_high_logical & 0x1FFFu);
  stack_return_low = stack_page[0x100 + low_offset];
  stack_return_high = stack_page[0x100 + high_offset];
  stack_return_candidate_pc = (uint16)((((uint16)stack_return_high << 8) |
                                         stack_return_low) + 1);
 }
 uint8 peek_bytes[64] = { opcode };
 for(unsigned i = 1; i < sizeof(peek_bytes); i++)
 {
  const uint16 address = (uint16)(pc + i);
  const unsigned slot = address >> 13;
  peek_bytes[i] = *(const uint8 *)(HuCPU.FastPageR[slot] + address);
 }
 const uint32 event_sequence = TheronTraceCDSharedEventSequence++;
 fprintf(TheronPCEFastMovementContextTrace,
         "%s sequence=%u event_sequence=%u frame=%u pc=%04x pc_mpr=%02x physical_pc=%06x caller_return_pc=%04x stack_return_candidate_pc=%04x opcode=%02x code_window=",
         context_kind,
         map_array_pc ? map_array_sequence++ :
         map_index_pc ? map_index_sequence++ : map_scratch_consumer_pc ?
         map_scratch_consumer_sequence++ : pose_candidate_sequence++,
         event_sequence, TheronPCEFastScriptFrame, pc, mpr,
         physical_pc, caller_return_pc, stack_return_candidate_pc, opcode);
 for(unsigned i = 0; i < sizeof(peek_bytes); i++)
  fprintf(TheronPCEFastMovementContextTrace, "%02x", peek_bytes[i]);
 fprintf(TheronPCEFastMovementContextTrace,
         " a=%02x x=%02x y=%02x p_raw=%02x znflags=%08x s=%02x page1_00=%02x page1_14=%02x page1_15=%02x page1_2a=%02x page1_2b=%02x page1_2c=%02x page1_2d=%02x page1_2e=%02x page1_2f=%02x page1_30=%02x page1_31=%02x page1_32=%02x page1_33=%02x mpr0=%02x mpr1=%02x mpr2=%02x mpr3=%02x mpr4=%02x mpr5=%02x mpr6=%02x mpr7=%02x",
         accumulator, index_x, index_y, status, HuCPU.ZNFlags, HuCPU.S,
         page1[0x00], page1[0x14], page1[0x15], page1[0x2A], page1[0x2B],
         page1[0x2C], page1[0x2D], page1[0x2E], page1[0x2F],
         page1[0x30], page1[0x31], page1[0x32], page1[0x33],
         HuCPU.MPR[0], HuCPU.MPR[1], HuCPU.MPR[2], HuCPU.MPR[3],
         HuCPU.MPR[4], HuCPU.MPR[5], HuCPU.MPR[6], HuCPU.MPR[7]);
 if(pc == 0xAE66)
 {
  fprintf(TheronPCEFastMovementContextTrace,
          " stack_mpr=%02x stack_low_logical=%04x stack_low_physical=%06x stack_low=%02x stack_high_logical=%04x stack_high_physical=%06x stack_high=%02x",
          stack_mpr, stack_low_logical, stack_low_physical, stack_return_low,
          stack_high_logical, stack_high_physical, stack_return_high);
 }
 if(pose_candidate_pc || pc == 0x4FA7)
 {
  fprintf(TheronPCEFastMovementContextTrace,
          " stack_mpr=%02x stack_sp=%02x stack_low_logical=%04x stack_low_physical=%06x stack_low=%02x stack_high_logical=%04x stack_high_physical=%06x stack_high=%02x",
          stack_mpr, HuCPU.S, stack_low_logical, stack_low_physical,
          stack_return_low, stack_high_logical, stack_high_physical,
          stack_return_high);
 }
 fputc('\n', TheronPCEFastMovementContextTrace);
 (*count)++;
 if(pc == 0xAE66)
  TheronPCEFastDumpMapReaderInstructionWindow(
      stack_return_candidate_pc, event_sequence, TheronPCEFastScriptFrame,
      HuCPU.S, stack_mpr, stack_return_low, stack_return_high,
      stack_low_logical, stack_low_physical, stack_high_logical,
      stack_high_physical);
 fflush(TheronPCEFastMovementContextTrace);
}
static void TheronPCEFastMovementContext(const char *kind, unsigned int logical_address,
                                         unsigned int physical_address, uint8 value)
{
 const uint16 pc = TheronTraceInstructionPC;
 const uint8 mpr = HuCPU.MPR[pc >> 13];
 unsigned *count = &TheronPCEFastMovementDataReadCount;
 if(!strcmp(kind, "map_array_read"))
  count = &TheronPCEFastMapArrayReadCount;
 else if(!strcmp(kind, "map_locator_list_read"))
  count = &TheronPCEFastMapLocatorListReadCount;
 else if(!strcmp(kind, "movement_command_write"))
  count = &TheronPCEFastMovementCommandWriteCount;
 else if(!strcmp(kind, "input_latch_write"))
  count = &TheronPCEFastInputLatchWriteCount;
 else if(!strcmp(kind, "runtime_state_write"))
  count = &TheronPCEFastRuntimeStateWriteCount;
 else if(!strcmp(kind, "main_ram_write"))
  count = &TheronPCEFastMainRAMWriteCount;
 if(*count >= TheronPCEFastMovementContextLimit())
 {
  if((!strcmp(kind, "map_array_read") && !TheronPCEFastMapArrayReadTruncated) ||
     (!strcmp(kind, "map_locator_list_read") && !TheronPCEFastMapLocatorListReadTruncated))
  {
   if(!strcmp(kind, "map_array_read"))
    TheronPCEFastMapArrayReadTruncated = true;
   else
    TheronPCEFastMapLocatorListReadTruncated = true;
   if(TheronPCEFastMovementContextTrace)
   {
    fprintf(TheronPCEFastMovementContextTrace,
            "%s_truncated=sample_limit count=%u limit=%u\n",
            kind, *count, TheronPCEFastMovementContextLimit());
    fflush(TheronPCEFastMovementContextTrace);
   }
  }
  return;
 }
 if(TheronPCEFastScriptFrame < TheronPCEFastMovementContextStartFrame())
  return;
 if(!TheronPCEFastMovementContextTrace)
 {
  const char *path = getenv("FIRESTAFF_THERON_PCE_FAST_MOVEMENT_CONTEXT_TRACE");
  if(path && *path)
  {
   TheronPCEFastMovementContextTrace = fopen(path, "w");
   if(TheronPCEFastMovementContextTrace)
    fputs("source=mednafen-pce-fast-theron-movement-context-v5 event_sequence_source=TheronTraceCDSharedEventSequence\n", TheronPCEFastMovementContextTrace);
  }
 }
 if(TheronPCEFastMovementContextTrace)
 {
  const uint32 event_sequence = TheronTraceCDSharedEventSequence++;
  fprintf(TheronPCEFastMovementContextTrace,
          "%s sequence=%u event_sequence=%u frame=%u logical_address=%04x physical_address=%06x value=%02x pc=%04x pc_mpr=%02x physical_pc=%06x mpr0=%02x mpr1=%02x mpr2=%02x mpr3=%02x mpr4=%02x mpr5=%02x mpr6=%02x mpr7=%02x\n",
          kind, (*count)++, event_sequence, TheronPCEFastScriptFrame, logical_address,
          physical_address, value, pc, mpr,
          (mpr << 13) | (pc & 0x1fff), HuCPU.MPR[0], HuCPU.MPR[1],
          HuCPU.MPR[2], HuCPU.MPR[3], HuCPU.MPR[4], HuCPU.MPR[5],
          HuCPU.MPR[6], HuCPU.MPR[7]);
  fflush(TheronPCEFastMovementContextTrace);
 }
}
static void TheronPCEFastMovementStateWrite(const char *write_path,
                                               unsigned int logical_address,
                                               unsigned int physical_address,
                                               uint8 value);
static void TheronPCEFastMovementRuntimeStateWrite(uint8 zero_page_address,
                                                   uint8 value)
{
 if(HuCPU.MPR[1] != 0xF8)
  return;
 const unsigned int logical_address = 0x2000u + zero_page_address;
 const unsigned int physical_address = (0xF8u << 13) | zero_page_address;
 if(HuCPU.MPR[1] == 0xF8 &&
    (zero_page_address == 0x40 || zero_page_address == 0x41))
  TheronPCEFastMovementStateWrite("direct-zp", logical_address,
                                     physical_address, value);
 if(TheronPCEFastMovementContextMainRAMRangeContains(physical_address))
  TheronPCEFastMovementContext("main_ram_write", logical_address,
                               physical_address, value);
 if(zero_page_address != 0x31 &&
    (zero_page_address < 0x3F || zero_page_address > 0x41))
  return;
 TheronPCEFastMovementContext("runtime_state_write", logical_address,
                              physical_address, value);
}
static void TheronPCEFastMovementTIICandidateStateTransfer(unsigned int logical_address,
                                                    unsigned int physical_address,
                                                    uint8 value)
{
 if(TheronPCEFastTIICandidateStateTransferCount >= TheronPCEFastMovementContextLimit() ||
    TheronPCEFastScriptFrame < TheronPCEFastMovementContextStartFrame())
  return;
 TheronPCEFastMovementInstructionContext(0xC1FC, 0);
 if(!TheronPCEFastMovementContextTrace)
 {
  const char *path = getenv("FIRESTAFF_THERON_PCE_FAST_MOVEMENT_CONTEXT_TRACE");
  if(path && *path)
  {
   TheronPCEFastMovementContextTrace = fopen(path, "w");
   if(TheronPCEFastMovementContextTrace)
    fputs("source=mednafen-pce-fast-theron-movement-context-v5 event_sequence_source=TheronTraceCDSharedEventSequence\n", TheronPCEFastMovementContextTrace);
  }
 }
 if(TheronPCEFastMovementContextTrace)
 {
  const uint32 event_sequence = TheronTraceCDSharedEventSequence++;
  const unsigned int source_logical = HuCPU.bmt_src & 0xFFFF;
  const unsigned int source_mpr = HuCPU.MPR[source_logical >> 13];
  const unsigned int source_physical = (source_mpr << 13) | (source_logical & 0x1FFF);
  const uint16 pc = TheronTraceInstructionPC;
  const uint8 pc_mpr = HuCPU.MPR[pc >> 13];
  const unsigned int bmt_remaining = HuCPU.bmt_length;
  const uint8 stack_sp = HuCPU.S;
  const uint8 stack_mpr = HuCPU.MPR[1];
  /* PCE Fast PUSH/POP use HU_Page1, which SET_MPR maps to FastMap[MPR1].
   * Reading logical $0100 through PCERead would instead select MPR0. */
  const uint8 *stack_page = HuCPU.FastMap[stack_mpr];
  uint8 stack_bytes[16];
  for(unsigned int i = 0; i < sizeof(stack_bytes); i++)
  {
   const unsigned int stack_offset = (stack_sp + 1 + i) & 0xFF;
   stack_bytes[i] = stack_page[0x100 + stack_offset];
  }
  char stack_callsites[sizeof(stack_bytes) * 48] = { 0 };
  unsigned int stack_callsites_length = 0;
  for(unsigned int i = 0; i + 2 < sizeof(stack_bytes); i++)
  {
   const uint16 return_pc = stack_bytes[i] | (stack_bytes[i + 1] << 8);
   const uint16 callsite_pc = return_pc - 3;
   const unsigned int callsite_mpr = HuCPU.MPR[callsite_pc >> 13];
   const uint8 *callsite = (const uint8 *)(HuCPU.FastPageR[
       callsite_pc >> 13] + callsite_pc);
   const int written = snprintf(stack_callsites + stack_callsites_length,
       sizeof(stack_callsites) - stack_callsites_length,
       "%s%02x:%04x:%02x%02x%02x:m%02x", i ? "," : "", i,
       return_pc, callsite[0], callsite[1], callsite[2], callsite_mpr);
   if(written < 0 || (unsigned int)written >=
       sizeof(stack_callsites) - stack_callsites_length)
    break;
   stack_callsites_length += (unsigned int)written;
  }
  fprintf(TheronPCEFastMovementContextTrace,
          "tii_candidate_state_transfer sequence=%u event_sequence=%u frame=%u logical_address=%04x physical_address=%06x value=%02x opcode_pc=%04x opcode_mpr=%02x opcode_physical_pc=%06x bmt_remaining=%04x guest_sp=%02x stack_mpr=%02x guest_stack=%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x stack_callsites=%s source_logical_address=%04x source_physical_address=%06x source_value=%02x source_mpr=%02x destination_logical_address=%04x destination_physical_address=%06x destination_mpr=%02x mpr0=%02x mpr1=%02x mpr2=%02x mpr3=%02x mpr4=%02x mpr5=%02x mpr6=%02x mpr7=%02x\n",
          TheronPCEFastTIICandidateStateTransferCount++, event_sequence, TheronPCEFastScriptFrame,
          logical_address, physical_address, value, pc, pc_mpr,
          (pc_mpr << 13) | (pc & 0x1FFF), bmt_remaining, stack_sp,
          stack_mpr, stack_bytes[0], stack_bytes[1], stack_bytes[2],
          stack_bytes[3], stack_bytes[4], stack_bytes[5], stack_bytes[6],
          stack_bytes[7], stack_bytes[8], stack_bytes[9], stack_bytes[10],
          stack_bytes[11], stack_bytes[12], stack_bytes[13], stack_bytes[14],
          stack_bytes[15], stack_callsites, source_logical,
          source_physical, value, source_mpr,
          HuCPU.bmt_dest & 0xFFFF, physical_address,
          HuCPU.MPR[(HuCPU.bmt_dest & 0xFFFF) >> 13], HuCPU.MPR[0],
          HuCPU.MPR[1], HuCPU.MPR[2], HuCPU.MPR[3], HuCPU.MPR[4],
          HuCPU.MPR[5], HuCPU.MPR[6], HuCPU.MPR[7]);
  fflush(TheronPCEFastMovementContextTrace);
 }
}
static void TheronPCEFastMovementStateWrite(const char *write_path,
                                               unsigned int logical_address,
                                               unsigned int physical_address,
                                               uint8 value)
{
 if(TheronPCEFastMovementStateWriteCount >= TheronPCEFastMovementContextLimit() ||
    TheronPCEFastScriptFrame < TheronPCEFastMovementContextStartFrame())
  return;
 if(!TheronPCEFastMovementContextTrace)
 {
  const char *path = getenv("FIRESTAFF_THERON_PCE_FAST_MOVEMENT_CONTEXT_TRACE");
  if(path && *path)
  {
   TheronPCEFastMovementContextTrace = fopen(path, "w");
   if(TheronPCEFastMovementContextTrace)
    fputs("source=mednafen-pce-fast-theron-movement-context-v5 event_sequence_source=TheronTraceCDSharedEventSequence\n", TheronPCEFastMovementContextTrace);
  }
 }
 if(TheronPCEFastMovementContextTrace)
 {
  const uint32 event_sequence = TheronTraceCDSharedEventSequence++;
  const uint16 pc = TheronTraceInstructionPC;
  const uint8 opcode_mpr = HuCPU.MPR[pc >> 13];
  uint8 code_bytes[3];
  uint8 code_mpr[3];
  for(unsigned index = 0; index < 3; index++)
  {
   const uint16 address = (uint16)(pc + index);
   const unsigned slot = address >> 13;
   code_mpr[index] = HuCPU.MPR[slot];
   code_bytes[index] = *(const uint8 *)(HuCPU.FastPageR[slot] + address);
  }
  fprintf(TheronPCEFastMovementContextTrace,
          "movement_state_write sequence=%u event_sequence=%u frame=%u path=%s logical_address=%04x physical_address=%06x value=%02x opcode_pc=%04x opcode_mpr=%02x opcode_physical_pc=%06x code_bytes=%02x%02x%02x code_mpr=%02x%02x%02x block_move=%u bmt_src=%04x bmt_dest=%04x bmt_length=%04x mpr0=%02x mpr1=%02x mpr2=%02x mpr3=%02x mpr4=%02x mpr5=%02x mpr6=%02x mpr7=%02x\n",
          TheronPCEFastMovementStateWriteCount++, event_sequence, TheronPCEFastScriptFrame,
          write_path, logical_address, physical_address, value, pc, opcode_mpr,
          TheronTraceInstructionPhysicalPC, code_bytes[0], code_bytes[1],
          code_bytes[2], code_mpr[0], code_mpr[1], code_mpr[2],
          HuCPU.in_block_move, HuCPU.bmt_src, HuCPU.bmt_dest,
          HuCPU.bmt_length, HuCPU.MPR[0], HuCPU.MPR[1], HuCPU.MPR[2],
          HuCPU.MPR[3], HuCPU.MPR[4], HuCPU.MPR[5], HuCPU.MPR[6], HuCPU.MPR[7]);
  fflush(TheronPCEFastMovementContextTrace);
 }
}
'''
    insert_once(
        huc,
        "static INLINE uint8 RdMem(unsigned int A)\n{\n",
        helpers + "\n",
        "static void TheronPCEFastMapReaderInstructionContext(",
        before=True,
    )
    insert_once(
        huc,
        " TheronTraceMainRAMConsumerRead(A, physical_address, value);\n",
        " if(A >= 0xAEC0 && A <= 0xAEC2)\n  TheronPCEFastMapReaderScratchAccess(\"read\", A, physical_address, value);\n if((TheronTraceInstructionPC == 0x50D2 || TheronTraceInstructionPC == 0x50D6) &&\n    A >= 0x6A91 && A <= 0x6B02 && HuCPU.MPR[3] == 0x74 &&\n    physical_address == ((0x74u << 13) | (A & 0x1FFFu)))\n  TheronPCEFastMovementContext(\"map_locator_list_read\", A, physical_address, value);\n if(physical_address >= 0x0e8a00 && physical_address <= 0x0e8aff)\n  TheronPCEFastMovementContext(\"movement_data_read\", A, physical_address, value);\n if(physical_address >= 0x0e8b03 && physical_address < 0x0e8e09)\n  TheronPCEFastMovementContext(\"map_array_read\", A, physical_address, value);\n",
        "TheronPCEFastMapReaderScratchAccess(\"read\"",
    )
    insert_once(
        huc,
        " HuCPU.PCEWrite[wmpr](physical, V);\n",
        " if(A >= 0xAEC0 && A <= 0xAEC2)\n  TheronPCEFastMapReaderScratchAccess(\"write\", A, physical, V);\n if(A == 0x2905)\n  TheronPCEFastMovementContext(\"movement_command_write\", A, physical, V);\n if(HuCPU.MPR[1] == 0xF8 && (A == 0x2040 || A == 0x2041))\n  TheronPCEFastMovementStateWrite(\"WrMem\", A, physical, V);\n if(TheronTraceInstructionPC == 0xC1FC && HuCPU.in_block_move == IBM_TII &&\n    HuCPU.MPR[1] == 0xF8 && A >= 0x2040 && A <= 0x2041)\n  TheronPCEFastMovementTIICandidateStateTransfer(A, physical, V);\n if(A == 0x2911 || A == 0x2912 || A == 0x2920)\n  TheronPCEFastMovementContext(\"input_latch_write\", A, physical, V);\n if(TheronPCEFastMovementContextMainRAMRangeContains(physical))\n  TheronPCEFastMovementContext(\"main_ram_write\", A, physical, V);\n if(A == 0x2031 || (A >= 0x203f && A <= 0x2041))\n  TheronPCEFastMovementContext(\"runtime_state_write\", A, physical, V);\n",
        "TheronPCEFastMapReaderScratchAccess(\"write\"",
        before=True,
    )

    direct_write_hook = "TheronPCEFastMovementRuntimeStateWrite(EA, {value}); "
    direct_macros = {
        "RMW_ZP(op)": ("op; if(HuCPU.MPR[1] == 0xF8) TheronTraceDirectMainRAMWrite(EA, old, x);",
                       "op; " + direct_write_hook.format(value="x") + "if(HuCPU.MPR[1] == 0xF8) TheronTraceDirectMainRAMWrite(EA, old, x);"),
        "RMW_ZPX(op)": ("op; if(HuCPU.MPR[1] == 0xF8) TheronTraceDirectMainRAMWrite(EA, old, x);",
                        "op; " + direct_write_hook.format(value="x") + "if(HuCPU.MPR[1] == 0xF8) TheronTraceDirectMainRAMWrite(EA, old, x);"),
        "ST_ZP(r)": ("if(HuCPU.MPR[1] == 0xF8) TheronTraceDirectMainRAMWrite(EA, HU_Page1[EA], r);",
                     direct_write_hook.format(value="r") + "if(HuCPU.MPR[1] == 0xF8) TheronTraceDirectMainRAMWrite(EA, HU_Page1[EA], r);"),
        "ST_ZPX(r)": ("if(HuCPU.MPR[1] == 0xF8) TheronTraceDirectMainRAMWrite(EA, HU_Page1[EA], r);",
                      direct_write_hook.format(value="r") + "if(HuCPU.MPR[1] == 0xF8) TheronTraceDirectMainRAMWrite(EA, HU_Page1[EA], r);"),
        "ST_ZPY(r)": ("if(HuCPU.MPR[1] == 0xF8) TheronTraceDirectMainRAMWrite(EA, HU_Page1[EA], r);",
                      direct_write_hook.format(value="r") + "if(HuCPU.MPR[1] == 0xF8) TheronTraceDirectMainRAMWrite(EA, HU_Page1[EA], r);"),
    }
    for macro_name, (old, new) in direct_macros.items():
        replace_macro_once(huc, macro_name, old, new)

    replace_once(
        huc,
        "\t  b1 = RdAtPC();\n",
        "\t  b1 = RdAtPC();\n\t  TheronPCEFastMovementInstructionContext(GetRealPC(), b1);\n\t  TheronPCEFastMapReaderInstructionContext(GetRealPC(), b1, HuCPU.A, X_local, Y_local, P_local, Page1_local);\n",
    )
    remove_duplicate_pose_return_field(huc)
    add_callee_stack_capture(huc)


if __name__ == "__main__":
    main()
