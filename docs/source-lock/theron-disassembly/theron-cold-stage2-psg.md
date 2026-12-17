# Stage-two PSG dispatcher boundary

The authenticated JP/US bootstrap reaches $4018 JSR $E0D8 after
storing 1 to direct-page $FF. System Card 3 maps $E0D8 to $FE0C.
The source saves X/Y and MPR6, maps bank $02 into page 6, and
compares the live $FF with $15. The $FF=1 path doubles the selector
into X, loads A from direct-page $F8, calls $FE2A and selects
$C019 through the indexed table at $FE2D. Execution stops at $C019
with both return frames and the saved registers/MPR still on the
mapped stack. The source-owned remainder is unimplemented here.

The reference is the headered System Card 3 image with MD5
ff1a674273fe3540ccef576376407d1d and body MD5
38179df8f4ac870017db21ebcbf53114. The vector, instructions and
table were checked against this image. The
[BIOS method index](https://stum.de/2025/pcenginebiosoffsets/)
identifies $E0D8 as PSG_BIOS. The implementation uses bounded
source semantics without mapping the BIOS at runtime.

Each step reports base instruction cycles. The caller owns clock
advancement, IRQ arbitration and live memory. The regional test
uses authenticated game media and explicit CPU/RAM fixtures. It
checks the return frames, mapper, live $F8 and rejection of other
selectors. No PSG command is executed by this projection.
