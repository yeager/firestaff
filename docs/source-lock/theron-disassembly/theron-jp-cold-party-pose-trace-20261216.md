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

To prepare the reference tree, run
`scripts/build_mednafen_theron_irq2_trace.sh SOURCE` with
`FIRESTAFF_MEDNAFEN_BUILD_ROOT` pointing to an isolated directory,
`FIRESTAFF_MEDNAFEN_ENABLE_PCE_FAST=1` and
`FIRESTAFF_MEDNAFEN_PATCH_ONLY=1`. Apply
`scripts/instrument_mednafen_theron_party_pose_trace.py` to the resulting
`source` directory. Configure and build using the flags in the build
script. The instrumenter requires the instruction-PC, target-write and
main-RAM consumer hooks installed by that script.

Run the reference with PCE Fast, System Card 3 and the authentic JP CUE.
The tested replay used `run@120:240`, `i@600:240`, `i@960:240`, then
`i@1320:60` through `i@2640:60` at 120-frame intervals, with a fresh
home and save directory. Set `FIRESTAFF_THERON_REPLAY_INPUT_SCRIPT` to
the comma-separated events. The captured values are specific to this
route and input schedule.
