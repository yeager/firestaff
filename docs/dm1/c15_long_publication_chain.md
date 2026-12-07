# C15 publication after a long object list

A square containing 70 objects rejected a newly created native explosion.
The real F0887 producer appended C15, then its publication receipt searched
only 64 links. It could not find the new owner and rolled the publication
back. This was a Firestaff limit, not a missing ReDMCSB operation.

ReDMCSB `DUNGEON.C`, F0159 at line 1664 and F0163 at lines 1769–1836,
follows physical Things through the END marker. The receipt now follows
that complete chain. A 14-bit bare-Thing seen set bounds all possible
allocations and rejects cycles or cell-bit aliases. Missing records and a
NONE terminator reject; the exact published Thing must occur once.
Fingerprint, allocation, linking, event timing and payload rules are unchanged.

## Verification

The permanent regression builds 70 linked junk objects with real F0514,
then calls real F0887 to publish smoke. It checks the complete physical
chain, raw/decoded C15, runtime fingerprint, C25 position and T+1 deadline.
Malformed cycle/NONE reads must reject without changing the queue, RNG or
clock. The old receipt fails specifically at the producer call; the fixed
receipt passes. No producer or list-reader stubs are used.

The permanent regression and existing C15 layout test pass Release and
leak-enabled ASan/UBSan with the public engine cohort and actual M10 target
link dependencies. The unchanged receipt fails specifically at explosion
publication in both modes. CMake configuration registers the new target
once. These are synthetic source-shaped fixtures. Complete original-media
C15 lifetime, native EVENT ownership and the DM1 ending remain open.
