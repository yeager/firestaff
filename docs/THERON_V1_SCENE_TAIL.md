# Theron bounded scene tail

The JP scene code at $DA5B tests the two stage-bound bytes. A zero
result transfers to $DBCF. With a nonzero bound, flag bit 0 selects
whether execution goes directly to $DADE or prepares $09 and calls
$5D97. The prepared byte is $B0 when X equals $2DF3 and $40 otherwise.

The caller supplies the actual $BA, $09 and $BB after $5D97. A nonzero
$BA calls $43BF. A zero $BA sets bit 1 in $09 and writes $BB+3 to $07
before the clear-rectangle sequence. The helper stops at these call
boundaries. It does not execute the subroutines, clear VRAM or establish
the live stage and flag producers.

At $DADE the continuation tests bit 1 of $B9. After $D961 it uses $BA
and the selected source bytes to prepare Y for the $DB02 bank call.
The continuation stops at that call or at $DB31.

The source verifier checks the JP instruction window against the
hash-verified private Track 02. Set FIRESTAFF_THERON_TRACK02_JP_RAW to
run it. The unit test covers byte values, branches and wraparound.
