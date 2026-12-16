# Bitmap buffer mutation

The JP $70:BA05–BA49 and US $70:BA88–BACC instruction spans
are identical. The source verifier authenticates each original
Track 02 BIN and checks the complete span and key opcodes.

The routine starts X at twice $BA. It adds $B8 to $BA with
byte arithmetic, clamps the sum to eight, then subtracts $BA
to obtain the loop count. The decrement loop executes at least
once, so the bounded adapter rejects zero counts, wrapped counts
and rows outside the eight-row buffer.

Each iteration visits $2062+2*row, $2063+2*row,
$2072+2*row and $2073+2*row in order. It ANDs each byte with
$A8 and conditionally ORs $A9 when the corresponding bit
0–3 of $B7 is set. X advances twice and Y decrements.
The adapter reads and writes the caller bus in this order.
It accepts the two masks independently and requires binary
arithmetic. The caller owns readback, selection and timing.

An isolated cold JP trace records the 32-byte buffer at entry
and return for 193 calls. All captured results match both the
source arithmetic and the native helper. The trace uses a
bounded instruction hook and does not authenticate itself.
The source verifier can check the trace with
`FIRESTAFF_THERON_BITMAP_MUTATION_TRACE`. CTest supplies the compiled
helper for stream comparison. Standalone runs can supply its path with
`FIRESTAFF_THERON_BITMAP_MUTATION_HELPER`.

Set `FIRESTAFF_THERON_TRACK02_JP_RAW` and/or
`FIRESTAFF_THERON_TRACK02_RAW` to verify the original code.
The source test returns 77 when neither BIN is staged.
