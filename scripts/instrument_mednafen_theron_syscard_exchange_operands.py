#!/usr/bin/env python3
"""Capture bounded operands for the authentic System Card response scan."""

from pathlib import Path
import sys


MARKER = "TheronPCEFastDratorMenuRouteStep(TheronTraceInstructionPC);"
TRACE_BLOCK = r'''{
 static FILE *exchange_operand_trace = NULL;
 static bool exchange_operand_attempted = false;
 static bool exchange_operand_truncated = false;
 static unsigned exchange_operand_rows = 0;
 if(!exchange_operand_attempted)
 {
  const char *path = getenv("FIRESTAFF_THERON_SYSTEM_CARD_EXCHANGE_OPERAND_TRACE");
  const char *capture_id = getenv("FIRESTAFF_THERON_CAPTURE_ID");
  exchange_operand_attempted = true;
  if(path && *path && capture_id && *capture_id)
  {
   exchange_operand_trace = fopen(path, "w");
   if(exchange_operand_trace)
   {
    fprintf(exchange_operand_trace,
            "source=mednafen-pce-fast-theron-syscard-exchange-operands-v1 event_sequence_source=TheronTraceCDSharedEventSequence capture_id=%s limit=8192 pcs=e1c2,e1e8\n",
            capture_id);
    fflush(exchange_operand_trace);
   }
  }
 }
 if(exchange_operand_trace && !exchange_operand_truncated &&
    (TheronTraceInstructionPC == 0xE1C2 || TheronTraceInstructionPC == 0xE1E8))
 {
  if(exchange_operand_rows >= 8192)
  {
   fputs("exchange_operand_truncated cap=8192\n", exchange_operand_trace);
   fflush(exchange_operand_trace);
   exchange_operand_truncated = true;
  }
  else
  {
   extern uint32 TheronTraceCDSharedEventSequence;
   const uint16 pc = TheronTraceInstructionPC;
   const uintptr_t zp_mapping = (uintptr_t)HU_Page1;
   uint8 ptr_lo = 0, ptr_hi = 0, other_lo = 0, other_hi = 0;
   uint8 remaining_lo = 0, remaining_hi = 0;
   uint16 pointer = 0, other_pointer = 0;
   uint16 logical = 0, other_logical = 0;
   uint32 physical = 0, other_physical = 0;
   uint8 value = 0, other_value = 0;
   uint8 mpr = HuCPU.MPR[1];
   uint8 mapped_mpr = 0, other_mpr = 0;
   unsigned valid = 0;
   if(zp_mapping)
   {
    ptr_lo = *(const uint8 *)(zp_mapping + 0xEC);
    ptr_hi = *(const uint8 *)(zp_mapping + 0xED);
    remaining_lo = *(const uint8 *)(zp_mapping + 0xFC);
    remaining_hi = *(const uint8 *)(zp_mapping + 0xFD);
    pointer = (uint16)(ptr_lo | (ptr_hi << 8));
    valid |= 1U;
    if(pc == 0xE1C2)
    {
     other_lo = *(const uint8 *)(zp_mapping + 0xEE);
     other_hi = *(const uint8 *)(zp_mapping + 0xEF);
     other_pointer = (uint16)(other_lo | (other_hi << 8));
     valid |= 2U;
    }
   }
   logical = pointer;
   if(pc == 0xE1C2)
   {
    const unsigned slot = logical >> 13;
    const uintptr_t mapping = HuCPU.FastPageR[slot];
    if(mapping)
    {
     value = *(const uint8 *)(mapping + logical);
     mapped_mpr = HuCPU.MPR[slot];
     physical = ((uint32)mapped_mpr << 13) | (logical & 0x1FFF);
     valid |= 4U;
    }
   }
   if(pc == 0xE1C2)
   {
    other_logical = other_pointer;
    const unsigned slot = other_logical >> 13;
    const uintptr_t mapping = HuCPU.FastPageR[slot];
    if(mapping)
    {
     other_value = *(const uint8 *)(mapping + other_logical);
     other_mpr = HuCPU.MPR[slot];
     other_physical = ((uint32)other_mpr << 13) | (other_logical & 0x1FFF);
     valid |= 8U;
    }
   }
   const uint32 event = TheronTraceCDSharedEventSequence++;
   if(pc == 0xE1C2)
    fprintf(exchange_operand_trace,
            "exchange_compare index=%u event_sequence=%u logical_pc=e1c2 a=%02x pointer_mpr=%02x left_pointer=%04x left_pointer_bytes=%02x,%02x left_logical=%04x left_physical=%06x left_mpr=%02x left_value=%02x right_pointer=%04x right_pointer_bytes=%02x,%02x right_logical=%04x right_physical=%06x right_mpr=%02x right_value=%02x remaining=%04x valid_mask=%x mpr0=%02x mpr1=%02x mpr2=%02x mpr3=%02x mpr4=%02x mpr5=%02x mpr6=%02x mpr7=%02x\n",
            exchange_operand_rows, event, HU_A, mpr, pointer, ptr_lo, ptr_hi,
            logical, physical, mapped_mpr, value, other_pointer, other_lo,
            other_hi, other_logical, other_physical, other_mpr, other_value,
            (unsigned)(remaining_lo | (remaining_hi << 8)), valid,
            HuCPU.MPR[0], HuCPU.MPR[1], HuCPU.MPR[2], HuCPU.MPR[3],
            HuCPU.MPR[4], HuCPU.MPR[5], HuCPU.MPR[6], HuCPU.MPR[7]);
   else
   {
    const uint8 scan_y = HU_Y;
    logical = (uint16)(pointer + scan_y);
    const unsigned slot = logical >> 13;
    const uintptr_t mapping = HuCPU.FastPageR[slot];
    if(mapping)
    {
     value = *(const uint8 *)(mapping + logical);
     mapped_mpr = HuCPU.MPR[slot];
     physical = ((uint32)mapped_mpr << 13) | (logical & 0x1FFF);
     valid |= 4U;
    }
    fprintf(exchange_operand_trace,
            "exchange_scan index=%u event_sequence=%u logical_pc=e1e8 a=%02x pointer_mpr=%02x pointer=%04x pointer_bytes=%02x,%02x y=%02x logical=%04x physical=%06x data_mpr=%02x data_value=%02x remaining=%04x valid_mask=%x mpr0=%02x mpr1=%02x mpr2=%02x mpr3=%02x mpr4=%02x mpr5=%02x mpr6=%02x mpr7=%02x\n",
            exchange_operand_rows, event, HU_A, mpr, pointer, ptr_lo, ptr_hi,
            scan_y, logical, physical, mapped_mpr, value,
            (unsigned)(remaining_lo | (remaining_hi << 8)), valid,
            HuCPU.MPR[0], HuCPU.MPR[1], HuCPU.MPR[2], HuCPU.MPR[3],
            HuCPU.MPR[4], HuCPU.MPR[5], HuCPU.MPR[6], HuCPU.MPR[7]);
   }
   fflush(exchange_operand_trace);
   exchange_operand_rows++;
  }
 }
}'''


def main() -> None:
    if len(sys.argv) != 2:
        raise SystemExit(
            "usage: instrument_mednafen_theron_syscard_exchange_operands.py SOURCE"
        )
    source = Path(sys.argv[1]) / "src/pce_fast/huc6280.cpp"
    if not source.is_file():
        raise SystemExit("FAIL: HuC6280 source is unavailable")
    text = source.read_text(encoding="utf-8")
    if "exchange_compare index=%u event_sequence=%u" in text:
        raise SystemExit("FAIL: System Card exchange operand trace is already instrumented")
    if text.count(MARKER) != 1:
        raise SystemExit("FAIL: expected one PCE Fast instruction trace marker")
    line_start = text.rfind("\n", 0, text.index(MARKER)) + 1
    indent = text[line_start:text.index(MARKER)]
    block = "\n".join(
        indent + line if line else "" for line in TRACE_BLOCK.rstrip().splitlines()
    )
    source.write_text(
        text[:line_start] + block + "\n" + text[line_start:], encoding="utf-8"
    )


if __name__ == "__main__":
    main()
