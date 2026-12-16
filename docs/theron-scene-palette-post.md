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

The optional private JP cold CPU trace is identified by SHA-256
27761df4a9af1d26eb6652fdf8a6cf97418effc87fa44d1ec033aa5c9df457af.
It records the $D9B5 background handoff, two $435D IRQ flushes, the
$C1D9 zero test with X=$05, $DA15 transfer and $DA1C counter increment,
and the $C7DE draw entry with counter 1 and queue count 0. The trace ends
at draw entry and does not establish subsequent IRQ timing or publication.
Publication ordering is projected from the separately authenticated
main-display source. The projection does not implement $C1E4 or infer
live bank contents from static media.

Set FIRESTAFF_THERON_PALETTE_POST_TRACE to the private capture and run
the Python test. An unset variable exits 77. A supplied invalid capture fails.
