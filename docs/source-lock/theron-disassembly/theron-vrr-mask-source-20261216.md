# VRR masked plane transform

At $B9C5, TAI reads alternating VDC ports $0002/$0003 into
$2062–$2081. The input to the helper is that 32-byte bus stream.
It does not emulate the VDC read buffer or determine the VRAM address.

The following lookup at $B9CF combines a source byte with the previous
$A9, stores the result in $A9 and its complement in $A8. The helper
accepts the resulting mask directly. At $BA05, X starts at twice $BA.
For $BA in 0–7 and $B8 in 1–8, the loop count is
`min($BA + $B8, 8) - $BA`. The source's decrement loop would wrap
on zero, which the helper excludes.

Each iteration reads the four plane bytes at $62,X, $63,X, $72,X
and $73,X in that order. Each store preserves the bits selected by
$A8 and sets bits selected by $A9 when the corresponding bit of $B7
is set. X advances twice and Y decrements once. Bytes outside the
selected rows remain as read from VRR. The result is the complete
32-byte RAM buffer. The caller owns the source lookup, control byte,
row parameters and VDC state.

The source verifier checks both original Track 02 identities and the
instruction bytes for the transfer, mask setup, row setup and stores.
The optional existing causal verifier can compare the helper's test
executable using its `--native-helper` option. The captured frame
3796 has zero control and mask $FF, so nonzero control and partial
row coverage comes from instruction decoding and unit tests.

Set `FIRESTAFF_THERON_TRACK02_JP_RAW` and/or
`FIRESTAFF_THERON_TRACK02_RAW` to private original BINs to run the
source verifier. It exits with status 77 when neither is staged.
