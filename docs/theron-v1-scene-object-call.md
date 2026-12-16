# Theron scene object call entries

The cold JP instruction history shows $AFE8 selecting a drawing entry,
$B022 calling $5527 and the patched $B025 calling the selected entry.
At frames 4243–4244, the selected entries were $B29F, $B368 and $B431.
Their first $C1DF calls occur at $B2B1, $B37A and $B437 respectively.
These entries correspond to draw-gate indices 5, 6 and 7. The observed
calls are separate from the $B09E ground drawing entry.

The native adapter takes the completed tile setup, live work RAM and MPR5.
It executes the source coordinate saves for the first two entries and
selects the branch using the current $47. For a call, the result gives the
source call PC and the first inline descriptor bytes. For a nonzero $47,
it gives the branch destination. JP and US entry code and gate records
are checked against authenticated BIN or ISO media. The caller owns the
$C1DF stack frame, descriptor processing and subsequent drawing. This
adapter does not execute $C1DF or infer its output.

The private JP instruction history has SHA-256
`bba15b3b5bd48c60fb57f1c4c23db657e7bddaf160fe1d35e8807850ee195ce4`.
It was captured using a Mednafen 1.32.1 PCE Fast instruction ring for the
256 instructions before each $C1DF entry at frames 4230–4245. The trace
contains other callers as well. The media and capture are not distributed.
The source test exercises all $47 values for all three sites and checks
the inline bytes against the original media. It does not establish a
complete native $C1DF drawing path.
