# Theron scene descriptor loop

$C435 can return to $C23B after the preceding pose and draw continuation.
The loop calls $50F1 with live $B4/$B5. $C23F checks the raw tile's
high three bits for $A0 and bit 3 for the open state. Other tile types
transfer to $C332. A closed matching tile transfers to $C446.

On the open path $C254 calls $502F (US $5034) with the coordinates.
The caller owns that coordinate lookup and the live bank views. The
existing $5142 selector resolves the first descriptor. $5391 (US $5393)
extracts its type from byte 3, bits 5–6. Type 1 requires $AD=4.
Otherwise $B3=3 admits the descriptor, and other values require a
nonzero intersection with the type. The admitted path enters $C27A.

$4FC2 temporarily stores Y in $B9 and decrements it while counting
flagged rows. Its initial $453A call has an inline save count of three.
The $453A/$4578 frame restores $B9–$BB on return, so the lookup
preserves the live $B8/$B9 counter. Other scratch writes and the actual
lookup are caller-owned. Invalid or unmapped descriptors fail without
publishing state. The projection does not prove a live tile, coordinate
lookup, input trigger, or subsequent draw occurred.

The source reader checks JP/US instruction spans on authenticated
Track 02 BIN/ISO media. Tests use their original bank bytes and check
all tile values, retained descriptor ranges and mask decisions.
