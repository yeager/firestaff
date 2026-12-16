# Theron cold scene palette continuation

The bounded schedule can continue from background completion to the source
$C1D1 zero branch. The caller supplies live bank views and $29. The existing
base owner maps bank base+$0C and tests $693D,X (US $6911,X). A zero result
clears the selector, maps base+$0E, copies $6BF7 to $28BC through $D9FF
(US $DA3A), and increments the live counter. The nonzero $C1E4 path remains
caller-owned. Other scene work between the background return and this call
is caller-owned as well.

The base copy does not publish to VCE. At the main-display merge after
$A097 returns, the existing publication owner merges redraw bytes and
queues 16 words at VCE $000 when the live counter is nonzero. After $4398
returns, the counter is cleared. IRQ delivery and any actual queue flush
remain caller-owned. A queue can be serviced before the finish call. US
addresses follow the existing regional main-display and palette owners.

The optional private JP cold CPU trace uses the live PCE Fast X/Y registers and is identified by SHA-256
a32e24c845f875d0c5c44cc009632a58d2008e02da9f9a243a48280fba41b9a4.
It records the $D9B5 background handoff, two $435D IRQ flushes, the
$C1D9 zero test with X=$00, $DA15 transfer and $DA1C counter increment,
and the $C7DE draw entry with counter 1 and queue count 0. The trace ends
at draw entry and does not establish subsequent IRQ timing or publication.
Publication ordering is projected from the separately authenticated
main-display source. The projection does not implement $C1E4 or infer
live bank contents from static media.

Set FIRESTAFF_THERON_PALETTE_POST_TRACE to the private capture and run
the Python test. An unset variable exits 77. A supplied invalid capture fails.

## Draw return and deferred publication

The schedule maps the main-display entry through the existing $4222 owner
(US $4225) and leaves $A097 execution to the caller. Report the return only
after the caller has executed all intervening work, including the scene draw.
The $43C5 owner increments $05/$06 and enables IRQs. The caller can service
an IRQ before the merge samples live RAM. Publication requires that merge
boundary.

The optional private JP run42 trace has SHA-256
a6d6cd0c76e2619feae408ab4009400ff81f4a7e54e2119bccafacd93f39c47e.
It records $C7DE in frame 4233, $422A/$43C5 in frame 4248, the
$4398 queue stores and $4241 counter clear in frame 4248, and $435D
entry with the 16-word base queue in frame 4249. No interrupt occurred
between the observed queue stores in this run. The trace ends at IRQ
flush entry and does not record individual VCE port writes. Other IRQ
interleavings and other scene paths remain unproven.

Set FIRESTAFF_THERON_PALETTE_PUBLICATION_TRACE to the private capture and
run the publication trace Python test. An unset variable exits 77.

The earlier run41 capture sampled HuCPU.X/Y, which are stale while the
PCE Fast CPU loop uses X_local/Y_local. The run47 capture above samples
HU_X/HU_Y at the instruction boundary. Its other source and queue
observations agree with run41.
