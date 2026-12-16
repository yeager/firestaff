# Theron bitmap upload selection

The JP source at $B9A1 tests $B1 OR $BA, then compares $AD and $B8
with eight. A nonzero OR or either value below eight branches to $B9B9
for readback. Otherwise the source loads $A7, sets bit zero in memory
with SMB0, and tests the loaded value. A nonzero old value branches to
$B9F0 for upload. A zero old value falls through to readback. The source
therefore tests the old byte, including bits other than bit zero.

$B9B9 selects VDC MARR, reads 32 bytes into $2062, and initializes
$A9 from the table at $B991 indexed by $B1. $A8 is the complement.
The source then computes ($B1 + $AD - 1) modulo 256 with binary ADC.
If the result is below eight, it ANDs $A9 with the table at $B999
and recomputes $A8. $B9EE calls $BA05 to modify the buffer, then
$B9F0 selects MAWR and uploads it. The direct branch skips this
readback and mask processing. The US tables move to $BA14 and $BA1C,
with identical table values and equivalent control flow.

The selection helper reports the $A7 store and chosen action. The mask
helper covers $B1 < 8 and binary arithmetic. It refuses unsupported
input without modifying the output. The caller owns the actual $A7
store, VDC readback, $BA05 buffer mutation and upload, including timing,
CPU flags and memory mapping.

An isolated cold JP Mednafen probe recorded frames 4231–4233. Its 60
complete source sequences matched the native selection and mask helpers:
55 direct uploads and five readbacks. The first readback observed
$A7 changing from $00 to $01. The trace reader checks ordered PCs,
the latch value, and the mask values at the source boundaries.
The private trace is not distributed. This observation covers one cold
route and does not establish US runtime behavior or all callers.

Run the standalone C tests by linking
`src/theron/theron_v1_bitmap_selection.c` with
`tests/test_theron_v1_bitmap_selection.c` and
`tests/test_theron_v1_bitmap_selection_trace.c` separately, using
`-Iinclude`. Pass the private probe TSV to the trace executable.
The source check accepts `FIRESTAFF_THERON_TRACK02_JP_RAW`,
`FIRESTAFF_THERON_TRACK02_RAW`, and the regional
`FIRESTAFF_THERON_TRACK02_{JP,US}_ISO` variables for authenticated
normalized ISOs.
