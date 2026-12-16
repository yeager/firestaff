# Theron scene object removal

The JP source projection covers the non-head linked-list removal reached from
$68:5D8B through $6E:CA9A and $CBAA. The reader authenticates the complete
JP BIN or normalized ISO and checks the trampoline, dispatch, list traversal,
and stores against the original bytes. The caller supplies the target square's
validated ground reference and a mutable snapshot of the object links. Handles
retain their position bits in stored links, while source comparisons mask the
upper two bits. The predecessor receives the candidate's next word at $CC2B,
then the candidate receives $FFFE at $CC70.

The private cold JP capture at frame 4233 observed $CBAA, $CBE1, $CC2B,
$CC70 and $CC80 for handles $D808, $D807 and $D806. This supports the
non-head removal route. The trace is an observation of one startup route.
The tests use a format-only link snapshot and independently authenticate
source instructions in the original media.

The $CB0D head case, negative coordinates, invalid squares, placement
side effects, map flags, bank switching and scratch RAM are outside this
projection. The helper rejects missing, ambiguous or cyclic traversals before
the candidate and performs no writes on failure. The caller must provide
valid nonoverlapping output storage and the source-resolved square and records.
