# Scene direction state updates

JP $6B:490D–495C and US $6B:491B–496A contain the bounded
direction updates around the intervening scene calls. $68:5B8D
(US $5B8F) computes Y as the stage plus four times the direction
and stores the scaled direction in $8A.

The increment path sets bit 1 of the stage flags, indexes using the
old direction, stores $60+$BA and clears the entry four bytes later.
It then increments the direction modulo four. The decrement path
returns immediately if the stage's first row is zero. Otherwise it
decrements the direction modulo four and clears the row indexed by
the new direction. Both paths then call the scene drawing routines.
The increment path also calls $5D50 afterward.

The adapter models these state writes only. The caller owns entry
selection, drawing, the later call and timing. It accepts four stages
and four directions with binary arithmetic. The source verifier checks
the original JP/US BIN and ISO instruction spans. The unit test covers
all stages, directions and byte values of $BA. No runtime occurrence
of either path is asserted by the source check.

At JP $4450 (US $445E), the $C47F result is compared with three.
For other results the source clears the stage's first row and
direction, then calls the scene drawing routines. The reset adapter
accepts the live post-selector stage index and result.
