# Theron JP cold non-head scene detach

The private JP cold trace at frame 4233 records $5D8B dispatching
$D808, $D807 and $D806. Each enters $6E:CA9A. The target square
resolves to $CC02. The candidate's next word is $FFFE, and the
non-head search reaches the candidate through $CBAA..CC08.
$CC2B maps the predecessor, reads the candidate successor with
$5179, and stores the successor low then high at $CC56/$CC5B.
$CC79/$CC7E write $FFFE to the candidate. $CC80 restores the
original handle; the far frame restores $B3..$BB before $CDBD.

The authenticated initial JP bank $74 word at $77A3 is $D806.
Bank $75 words at $69B4/$69B8/$69BC are $D807/$D808/$FFFE.
Processing the candidates in the observed order unlinks them
from the live list. The source's head case at $CB0D can modify
the map tile flag and is outside this helper's scope.

The caller supplies the live ground handle for the candidate's
square and physical bank views. This helper covers the non-head,
type-6, terminal-candidate case only. The caller owns square
resolution, remaining scratch state, far return and scan resume.
The 64-link limit and cycle detection are host bounds. The test
uses authentic JP BIN/ISO source tables and initial record links,
and checks the ordered sequence plus a rejected cycle.
