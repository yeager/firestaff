# PC34 F0267 arrival failure ownership

ReDMCSB `MOVESENS.C` F0267 runs F0276 source removal before physical
unlink for an ordinary square thing (lines 799–807). A levitating thing
unlinks directly. When a group cannot enter the destination because the
party or another group occupies it, lines 830–844 delete source events,
remove active group state, create a deferred C60/C61 move event, and return.
That event is the apparent owner of the detached group; this branch does
not restore it to the source square.

Successful group placement links the group at line 870 before arrival
F0276 at line 872. Other non-projectile arrivals call F0276 at lines
892–896; their physical link occurs inside that sensor path. The source
does not provide an explicit rollback step after a fatal F0238 event
insertion or an arrival sensor failure. A constructed failure test must
therefore distinguish the blocked-group deferred owner from a failed
arrival and inspect source list, destination list, sensor receipts and
timeline ownership separately. It should not assume source restoration.

Firestaff's source sensor-before-unlink path is in
`src/memory/memory_tick_orchestrator_pc34_compat.c` lines 17078–17108.
Its destination sensor dispatch begins at lines 17110–17124. The reaction
owner documents the deferred C60/C61 branch at lines 20371–20388. Exact
arrival-failure physical ownership remains unverified against the native
PC34 executable; no parity claim follows from the existing nine-case
constructed continuation test.
