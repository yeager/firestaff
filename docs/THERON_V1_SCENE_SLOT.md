# Theron scene slot selection

The JP $6A:CC82 path checks the candidate stage and $BA direction
through $CB8A. $68:5B8D computes the byte index
(4 * stage + direction) modulo 256. $CB8A compares the low
byte at $2C0B and, if it is $FF, the high byte at $2C83.
Only $FFFF is empty.

If occupied, $CD1B tries stage 10 when its slot is empty and
the descriptor's $B3/$B4 bytes intersect the stage-10 mask
$0004. Otherwise $CD36 takes the stage from $B9, increments
$B9, and retries $CC82. $CC1D initializes $B9 to $0D.
The first stage 2 through 5 candidate is computed by the
separate scene-stage helper. If there is no such candidate,
the same stage-10 and cursor paths apply.

The resolver models selection against two stable 256-byte memory
windows beginning at $2C0B and $2C83. These windows overlap in
the original address space. It returns the stage, byte index and
updated cursor. It does not execute $D7D7, write the slot,
run $5179, or model effects of other routines that may change
the live arrays or cursor. Its caller supplies those values.
If all 64 distinct indices for the direction are occupied,
the original retry loop can continue indefinitely. The helper
returns EXHAUSTED after checking those indices. Invalid input
and exhaustion leave the output unchanged.

The source reader authenticates the JP media and checks the
stage helper's source evidence plus $CD1B/$CD36, $CC82 and
$68:5B8D. The standalone test uses synthetic slot snapshots
to exercise occupancy, stage-10 preference, cursor fallback,
byte wrap and exhaustion. It also checks media authentication.
No US behavior or actual live occupancy sequence is established.
