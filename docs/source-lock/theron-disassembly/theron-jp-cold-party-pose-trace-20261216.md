# Theron JP cold party-pose trace

A cold reference run with authentic JP Rev. 1 media reached the first-person
view. The sparse trace records 44,976 accesses. It joins writes of $B4=$02
and $B5=$03 at $C295/$C297 to reads at $C2AF and the pose commit at
$C48E–$C4A0. The commit copies $B4/$B5/$B0 to $27EE/$27EF/$27F0
and extracts the high two bits of $37 into $27F1. The observed direction
is 3. A separate target-write trace records all four stores, including the
unchanged zero at $27F0.

The trace also observes $29=$00 at $4F6E, $3F=$01 at $D8EC and
$37=$FF at $5104. These events establish the observed route for this run.
They do not establish that the saved pose drives the initial view. A
consumer trace on the same cold route did not observe subsequent reads of
$27EE–$27F1 after the commit. The live map lookup and rendering inputs still
need a causal join.

The reference-only instrumenter adds a bounded hook to an already
instrumented PCE Fast source tree. Set
`FIRESTAFF_THERON_PARTY_POSE_TRACE` to a private output file when
running the reference. Verify the resulting file with
`scripts/verify_theron_jp_cold_party_pose_trace.py TRACE`. The hook
deduplicates consecutive values per access, PC and slot, omits unchanged
writes and stops at 131,072 records. The verifier checks address mapping
and an ordered set of observed values. It cannot establish every access,
unchanged writes or exclusive provenance. Original media, firmware,
states and raw traces remain outside Git.
