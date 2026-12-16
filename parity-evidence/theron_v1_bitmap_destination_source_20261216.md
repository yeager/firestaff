# Theron bitmap destination producer

The original binary contains a bounded binary-arithmetic producer at JP
$B8A9–$B917 in bank $70. The US projection has the same instructions
and zero-page operands, with the table operands changed from $4842/$4844/$4845
to $4848/$484A/$484B. Track 02 user-data offsets are $930A9 (JP) and
$9392C (US). The corresponding table starts at $82042 and $82848.
The source check authenticates each raw Track 02 by MD5 before checking
the instruction bytes and observed table entries.

$B8C3 shifts $07 left three times into $B6 and X, then shifts the first
table byte four times into $B3:$B2. $B8DF loads $AB:$AA from the next
two relevant table bytes. It calls $B8A9 once per $BA >> 3, using
binary ADC and carrying into the high byte. $B8F8 copies $AA/$AB to
$B4/$B5. $B8BC adds $10 with carry to $B5 once per $BB >> 3. If this
count is nonzero, $B910 copies the result back to $AA/$AB. $B913 masks
both coordinates to their low three bits. Arithmetic wraps at 16 bits.
The helper refuses decimal mode and leaves its output unchanged on failure.
It supplies final values, without executing the intermediate stores, block
transfers, CPU flags, or VDC operations. Callers must resolve MPR2 and the
live table entry and preserve any required external side effects.

An isolated cold JP Mednafen probe recorded frames 4231–4233. The trace
reader compares all 20 complete $B8DF → $B8F8 → $B913 sequences against
the C helper, including both intermediate base and final destination.
Examples include $5BC0 → $5BD0 and $5F80 → $5F90. The probe observed
$B9F0/$B9FC entries and $B9B9 in that window. The source at $B9F0
selects MAWR with ST0 #0, transfers $20B4 to the VDC data port with TII,
selects VWR with ST0 #2 and uploads 32 bytes from $2062 with TIA.
$B9B9 instead selects MARR with ST0 #1 and uses TAI for the readback.
The source byte checks for those routines are covered separately by
`test_theron_v1_bitmap_upload_disassembly.py`.

The private trace is not distributed. The probe covers a narrow cold window
and is not evidence that these routines own all scene output. It does not
establish the caller's full state, VDC timing, or runtime US behavior.

Run the standalone checks with a C99 compiler, linking
`src/theron/theron_v1_bitmap_destination.c` with each of
`tests/test_theron_v1_bitmap_destination.c` and
`tests/test_theron_v1_bitmap_destination_trace.c`, using `-Iinclude`.
Pass the private probe TSV as the latter executable's sole argument.
Run `tests/test_theron_v1_bitmap_destination_source.py` with
`FIRESTAFF_THERON_TRACK02_JP_RAW` and/or
`FIRESTAFF_THERON_TRACK02_RAW` pointing to the original BINs.
