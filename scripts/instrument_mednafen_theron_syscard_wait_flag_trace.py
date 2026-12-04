#!/usr/bin/env python3
"""Trace the System Card's absolute $0000 wait flag at $FCBF."""

from pathlib import Path
import re
import sys


source = Path(sys.argv[1]) / "src/pce_fast/huc6280.cpp"
text = source.read_text()
header_v2 = (
    '"source=mednafen-pce-fast-theron-tia-byte-trace-v2 '
    'event_sequence_source=TheronTraceCDSharedEventSequence '
    'target_pc_range=4600-46ff\\n"'
)
header_v3_legacy = (
    '"source=mednafen-pce-fast-theron-tia-byte-trace-v3 '
    'event_sequence_source=TheronTraceCDSharedEventSequence '
    'target_pc_range=4600-46ff,syscard-zp-2000-read-fcbf-write-bit20\\n"'
)
header_v3 = header_v3_legacy.replace(
    "syscard-zp-2000-read-fcbf-write-bit20",
    "syscard-0000-read-fcbf-write-bit20",
)
legacy_mode = text.count(header_v3_legacy) == 1
if text.count(header_v2) == 1:
    text = text.replace(header_v2, header_v3, 1)
elif legacy_mode:
    text = text.replace(header_v3_legacy, header_v3, 1)
else:
    raise SystemExit("FAIL: expected a supported TIA v2 or legacy v3 trace header")
if "TheronSyscardWaitFlagTrace" in text:
    raise SystemExit("FAIL: corrected System Card wait-flag tracing is already instrumented")

helper = r'''static void TheronSyscardWaitFlagTrace(const char *access,
                                      unsigned int logical,
                                      unsigned int value)
{
 static unsigned int rows;
 static bool truncation_reported;
 const uint16 pc = TheronTraceInstructionPC;
 const bool absolute_flag = logical == 0x0000;
 const bool direct_page_alias = logical == 0x2000;
 // Capture every absolute $0000 read so the trace exposes the PC observed
 // at this memory hook; the verifier separately requires the $FCBF wait read.
 if((!absolute_flag && !direct_page_alias) ||
    !((absolute_flag && !strcmp(access, "read")) ||
      (!strcmp(access, "write") && (value & 0x20))))
  return;
 FILE *trace = TheronTIAByteTraceOpen();
 if(!trace)
  return;
 if(rows >= TheronTIAByteTraceLimit)
 {
  if(!truncation_reported)
  {
   fprintf(trace, "tia_zero_page_truncated after_rows=%u limit=%u\n", rows,
           TheronTIAByteTraceLimit);
   fflush(trace);
   truncation_reported = true;
  }
  return;
 }
 const unsigned int slot = logical >> 13;
 const uint8 mpr = HuCPU.MPR[slot];
 const uint32 physical = ((uint32)mpr << 13) | (logical & 0x1FFF);
 const uint32 event_sequence = TheronTraceCDSharedEventSequence++;
 fprintf(trace,
         "syscard_flag_access event_sequence=%u row=%u access=%s logical=%04x mpr_slot=%u mpr=%02x physical=%06x pc=%04x value=%02x\n",
         event_sequence, rows++, access, logical, slot, mpr,
         physical, pc, value);
 fflush(trace);
}

'''
anchor = "static void TheronTIAByteTraceStart(void)"
if legacy_mode:
    text = text.replace("TheronSyscardZpFlagTrace", "TheronSyscardWaitFlagTrace")
    old_helper = re.compile(
        r"^static void TheronSyscardWaitFlagTrace\(const char \*access,\n.*?^\}\n",
        re.MULTILINE | re.DOTALL,
    )
    if len(old_helper.findall(text)) != 1:
        raise SystemExit("FAIL: expected one legacy System Card wait-flag helper")
    text = old_helper.sub(lambda _match: helper, text, count=1)
else:
    if text.count(anchor) != 1:
        raise SystemExit("FAIL: expected one TIA trace helper insertion point")
    text = text.replace(anchor, helper + anchor, 1)

read_marker = "static INLINE uint8 RdMem(unsigned int A)"
if not legacy_mode:
    if text.count(read_marker) != 1:
        raise SystemExit("FAIL: expected one HuC6280 RdMem insertion point")
    text = text.replace(
        read_marker,
        "static void TheronSyscardWaitFlagTrace(const char *access, unsigned int logical, unsigned int value);\n\n"
        + read_marker,
        1,
    )

# RdMem/WrMem cover ordinary logical accesses, indirect writes, and block
# transfers. HuC6280 zero-page instructions bypass them through HU_Page1.
read_call = re.compile(
    r"^(\s*)uint8 value = HuCPU\.PCERead\[wmpr\]\(physical_address\);$",
    re.MULTILINE,
)
if not legacy_mode:
    if len(read_call.findall(text)) != 1:
        raise SystemExit("FAIL: expected one PCE read in RdMem")
    text = read_call.sub(
        r'\1uint8 value = HuCPU.PCERead[wmpr](physical_address);\n'
        r'\1TheronSyscardWaitFlagTrace("read", A & 0xFFFF, value);',
        text,
        count=1,
    )
write_call = re.compile(
    r"^(\s*)HuCPU\.PCEWrite\[wmpr\]\(physical, V\);$", re.MULTILINE
)
if not legacy_mode:
    if len(write_call.findall(text)) != 1:
        raise SystemExit("FAIL: expected one PCE write in WrMem")
    text = write_call.sub(
        r'\1HuCPU.PCEWrite[wmpr](physical, V);\n'
        r'\1TheronSyscardWaitFlagTrace("write", A & 0xFFFF, V);',
        text,
        count=1,
    )

# These macros operate directly on HU_Page1 and do not call RdMem/WrMem.
for macro, pattern, call in (() if legacy_mode else (
    ("LD_ZP", r"(#define LD_ZP\(op\).*?x=.*?;.*?op;)(.*)$",
     ' TheronSyscardWaitFlagTrace("read", 0x2000 | EA, x);'),
    ("ST_ZP", r"(#define ST_ZP\(r\).*?HU_Page1\[EA\] = r;)(.*)$",
     ' TheronSyscardWaitFlagTrace("write", 0x2000 | EA, r);'),
    ("ST_ZPX", r"(#define ST_ZPX\(r\).*?HU_Page1\[EA\] = r;)(.*)$",
     ' TheronSyscardWaitFlagTrace("write", 0x2000 | EA, r);'),
    ("ST_ZPY", r"(#define ST_ZPY\(r\).*?HU_Page1\[EA\] = r;)(.*)$",
     ' TheronSyscardWaitFlagTrace("write", 0x2000 | EA, r);'),
    ("RMW_ZP", r"(#define RMW_ZP\(op\).*?HU_Page1\[EA\] = x;)(.*)$",
     ' TheronSyscardWaitFlagTrace("write", 0x2000 | EA, x);'),
    ("RMW_ZPX", r"(#define RMW_ZPX\(op\).*?HU_Page1\[EA\] = x;)(.*)$",
     ' TheronSyscardWaitFlagTrace("write", 0x2000 | EA, x);'),
)):
    macro_pattern = re.compile(pattern, re.MULTILINE)
    if len(macro_pattern.findall(text)) != 1:
        raise SystemExit(f"FAIL: expected one direct {macro} macro")
    text = macro_pattern.sub(r"\1" + call + r"\2", text, count=1)

source.write_text(text)
print("PASS: instrumented System Card absolute $0000 wait-flag tracing")
