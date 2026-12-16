# Theron scene pose return to the world scan

The source continuation checks $A6 at $C328. Nonzero branches to
$C446 without changing $B8/$B9. Otherwise $C435 decrements the word
modulo 65536. A zero result branches to $C446 and a nonzero result
returns to $C23B.

The adapter authenticates the existing continuation and world lookup
against the same Track 02 identity. Enter only after the caller has
completed the far draw and its return. The caller supplies live $A6,
$B4/$B5, $B8/$B9, $AD and $B3. On a scan, the active world dungeon
and level provide the runtime tile. The existing world step resolves
the retained initial descriptor reference against the caller's live
bank view when the tile admits a lookup.

The result reports the updated counter and whether a scan occurred.
A scan can reach $C332, $C446 or $C27A. A $C27A result still requires
the caller to handle external calls, copy and dispatch. No world,
bank or CPU memory is modified. Changed descriptor references remain
outside the supported retained-reference model. The adapter does not
execute the far draw, prove that it occurred, or infer post-return
register values. It supports $00=$68 and binary arithmetic for a
scan. Invalid input leaves the result unchanged.

The test uses authenticated JP/US BIN and ISO media and the loaded
first dungeon's coordinates. It checks both early exits, counter
underflow, and composition with the existing world step. Post-return
CPU values are explicit test inputs.
