# Live scene stage visibility and flags

At JP $6B:C72D..C740, $C710 clears each byte at $B7+X and sets
it to one if X is below $DA and either $2977,X or $297B,X is
nonzero. This is a snapshot at that point in the drawing routine.
Other calls reuse zero page, including these bytes. Neighbor drawing
must use the snapshot from $C710, not the later contents at $DA01.

The stage flags have a separate lifetime. $6C:D520 initializes
$296F,X to $04. At $6A:CE55, A=$5B and $68:5BA3 ORs A into
$296F,X. $6A:DA01 reads this flag. When nonzero, $68:5B97
returns one if X+1 equals the live byte $DB and zero otherwise.
The existing dispatcher then branches on bit 4 and the bounds.
The six neighbor record flags cleared by $46D2/$46F9 are separate.

The helper models the visibility snapshot, the explicit $CE55 flag
update and the dispatch prefix for up to four stages. Call the flag
update only when the source path reaches $CE55. It does not derive
$DB, execute other flag writers, or run the intervening $C81E/$C85D
calls. Source stage slots must reflect the live bounds and flags.
The initial bands and later case 1 draw can be invoked separately in
source order, with the intervening operations still caller-owned.

A private cold JP capture observed frame 4232 $D4E4, frame 4234
$C807/$C710 with $DA=1, bounds $00AF and visibility 01 00 00 00,
then frame 4235 $5BA3 changing $04 to $5F, $DA01 reading $5F,
and $DA22 selecting case 1 with X=0. At $DA01 the scratch bytes
$B7..BA were 06 03 5F 00, illustrating their reuse.
The capture SHA-256 is
83a455dab819b4d58e2efdfa886df8cf9360738fde8829d1721a26affe60f22c.
Keep the capture and original media private.

The source test checks JP/US instructions in authenticated Track 02
BIN or ISO files. Set FIRESTAFF_THERON_V1_LIVE_STAGES_TRACE to
the private capture to check the observed sequence. Missing media
returns 77. The C test exercises bounded visibility and dispatch inputs.

The live initial-bands adapter derives the selected bounds and the
visibility snapshot from the same stage slots before invoking the
bounded initial canvas and neighbor operations. It requires the caller
to establish the $C807 boundary and retains separate neighbor flags.
It does not execute the intervening $C81E/$C85D operations.

The live case 1 adapter reads the selected slot at $DA01 and draws the
bounded $4E2C commands when dispatch selects case 1. It accepts $DB and
$2E1C independently and returns the dispatch boundary before subsequent
source calls. Other cases leave the device and output unchanged.
