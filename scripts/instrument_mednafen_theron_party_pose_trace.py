#!/usr/bin/env python3
"""Add a bounded sparse party-pose trace to an isolated instrumented Mednafen."""
from pathlib import Path
import sys

HOOK = r'''
// Trace the first occurrence of each value at each instruction for party state.
// Enabled only when FIRESTAFF_THERON_PARTY_POSE_TRACE names a private file.
static void TheronTracePartyPose(const char *kind, uint32 physical,
                                 uint8 value, int old_value)
{
 static FILE *trace = NULL;
 static bool initialized = false;
 static bool enabled = false;
 static unsigned count = 0;
 static uint8 seen[2][10][65536] = {};
 const uint32 offset = physical & 0x1FFF;
 unsigned slot;
 if(physical < 0x1F0000 || physical > 0x1F1FFF) return;
 if(offset == 0x29) slot = 0;
 else if(offset == 0x37) slot = 1;
 else if(offset == 0x3F) slot = 2;
 else if(offset >= 0x7EE && offset <= 0x7F1) slot = 3 + offset - 0x7EE;
 else if(offset == 0xB4) slot = 7;
 else if(offset == 0xB5 || offset == 0xB0) slot = 8;
 else return;
 if(!initialized)
 {
  initialized = true;
  const char *path = getenv("FIRESTAFF_THERON_PARTY_POSE_TRACE");
  if(path && *path)
  {
   trace = fopen(path, "w");
   if(!trace) { fputs("party_pose_trace_error=open\n", stderr); return; }
   fputs("source=mednafen-pce-fast-party-pose-v1 dedup=consecutive-value-per-pc-slot limit=131072\n", trace);
   enabled = true;
  }
 }
 if(!enabled || (old_value >= 0 && old_value == value)) return;
 const unsigned write = old_value >= 0;
 const uint16 pc = TheronTraceInstructionPC;
 // B0 and B5 share a slot but must retain distinct observations.
 if(slot == 8) slot = offset == 0xB0 ? 9 : 8;
 uint8 *previous = &seen[write][slot][pc];
 // A value of zero is encoded separately from the uninitialized entry.
 static uint8 zero_seen[2][10][65536] = {};
 if(*previous == value && (value != 0 || zero_seen[write][slot][pc])) return;
 *previous = value;
 zero_seen[write][slot][pc] = 1;
 if(count >= 131072)
 {
  if(count == 131072) { fputs("party_pose_trace_truncated=1\n", trace); fflush(trace); count++; }
  return;
 }
 fprintf(trace, "party_pose_%s sequence=%u physical=%06x offset=%04x value=%02x old=%d pc=%04x physical_pc=%06x a=%02x x=%02x y=%02x p=%02x",
         kind, count++, physical, offset, value, old_value, pc,
         TheronTraceInstructionPhysicalPC, HuCPU.A, HuCPU.X, HuCPU.Y, HuCPU.P);
 for(unsigned i = 0; i < 8; i++) fprintf(trace, " mpr%u=%02x", i, HuCPU.MPR[i]);
 fputc('\n', trace);
 fflush(trace);
}
'''


def replace_once(text: str, anchor: str, replacement: str) -> str:
    if text.count(anchor) != 1:
        raise SystemExit("FAIL: expected one anchor: " + anchor[:80])
    return text.replace(anchor, replacement, 1)


def main() -> None:
    if len(sys.argv) != 2:
        raise SystemExit("usage: instrument_mednafen_theron_party_pose_trace.py SOURCE")
    source = Path(sys.argv[1]) / "src/pce_fast/pce.cpp"
    text = source.read_text(encoding="utf-8")
    if HOOK in text:
        return
    anchor = "static void TheronTracePartyRAMWrite("
    text = replace_once(text, anchor, HOOK + "\n" + anchor)
    anchor = "void TheronTraceMainRAMConsumerRead(uint32 logical_address, uint32 physical_address,\n                                    uint8 value)\n{"
    text = replace_once(text, anchor, anchor + '\n TheronTracePartyPose("read", physical_address, value, -1);')
    anchor = "void TheronTraceDirectMainRAMWrite(uint32 offset, uint8 old_value, uint8 value)\n{"
    text = replace_once(text, anchor, anchor + '\n TheronTracePartyPose("write", 0x1F0000 + (offset & 0x1FFF), value, old_value);')
    anchor = " TheronTracePartyRAMWrite(A, V);\n"
    if text.count(anchor) != 2:
        raise SystemExit("FAIL: expected two BaseRAM write anchors")
    text = text.replace(anchor, anchor + ' TheronTracePartyPose("write", A, V, BaseRAM[A & 0x1FFF]);\n')
    source.write_text(text, encoding="utf-8")


if __name__ == "__main__":
    main()
