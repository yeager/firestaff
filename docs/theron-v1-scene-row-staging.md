# Theron row staging

The bounded projection enters at $CD0A with MPR6=$69 and decimal mode clear.
The caller supplies the live bus, MPR mapping callbacks and the state produced
by the preceding row prefix. $CD0A maps MPR3/4 using $00+$C1 and the following
bank, reads the stream at ($BE),$C0 and advances Y. A zero byte publishes
the incremented cursor and yields $C721. The caller must handle the $92
dependent $CA98 call and address advance.

For a nonzero record, bit 5 selects the shared stream. The original pointer
and cursor are saved, MPR3 is mapped to $00+$0C and the shared stream starts
at Y=0. $CC5F shifts $9E once per selected block. Its inline path advances Y
by eight; its indexed path reads the two-byte reference without advancing Y
and maps MPR5. $C2 bit 4 selects the mask unless $9E bit 6 suppresses it.
An existing $9B bit 0 selects intersection with the current mask. Otherwise
the mask is copied and $9B becomes one. $C2 bits 0..3 select the four
eight-byte planes at $2062, $206A, $2072 and $207A. After pointer restoration
and cursor publication, $9B bit 0 controls the final mask removal from all
four planes. The routine jumps to $C6C3.

The optional transfer entry projects $C6C3's bank selection and clipped-row
initialization, then delegates to the existing masked or plain bitmap flow.
It requires the caller's installed clipping patches and the documented bitmap
flow preconditions. It does not schedule interrupts or model CPU stack
cycles. The source stream must not alias scratch, staged buffers or patched
instruction operands. A downstream device failure may occur after writes.

The source reader authenticates the complete supplied regional BIN/ISO and
checks the $CD0A..$CDF3, $CC5F..$CC8F and $C6C3..$C6EB instruction bytes,
including the regional mapper call addresses. The live checks permit only
the identified writable AND/TII operands to differ. The tests exercise
authentic regional inline records and source bytes, plus controlled cases
for shared, indirect, empty and intersecting-mask paths. The VWR observer
checks the resulting 16 ordered writes for the zero-clipping masked path.
These tests do not establish that the chosen records occur in a live
first-person frame or that CPU timing is reproduced.
