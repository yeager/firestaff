# DM1 resident teleporter ownership

## Failure and source requirement

The original-PC34 map3 prisoner puzzle provides a natural reproducer. After
the genuine Throwing Star kills Mummy38 and its seven delayed effects fire,
four C08 teleporters relocate groups33,34,36,37. The previous F0249 adapter
unlinked each resident and reused detached-group insertion, creating a new
active owner without retiring the old one. Both source and destination
reaction queues eventually drained and the prisoners stopped moving.

ReDMCSB TIMELINE.C F0249:1387-1401 passes the real source square to F0267.
MOVESENS.C F0267:855-887 preserves an existing same-party-map ACTIVE_GROUP,
creates one only on an actual arrival from another map, and removes it when
leaving the party map. F0180 publication precedes old-square F0181/F0182
cleanup. The correction reuses that resident move path rather than treating
transport as a new group lifetime.

## Compact timeline ownership

Native EVENT indices are stable; Firestaff's compact queue indices move.
F0180 insertion and F0181 deletion therefore stage the real F0721 ordering,
then authenticate every affected raw/typed/runtime C14 owner before
publishing the queue and its index bytes. Unaffected projectile payloads
remain unchanged. Equal-time event type and source priority participate in
ordering; a time-only insertion estimate is insufficient.

F0401 frightened-group replacement commits its final delete-plus-insert
queue once, against original indices. F0003 party-map transition privately
stages pointed-to typed and raw C14 pools as well as World/C04; a late
admission failure must not leak indices into the original projectile pool.
This does not claim rollback for every mutation in F0267 or F0182: source
F0182's local aspect clear precedes its queue admission.

## Evidence and limits

The 13 permanent source-shaped controls cover same-map transport, attack
cleanup, actual arrival, occupied retry, departure ownership, coherent
F0212T100/F0219T101/C49T104 transport, source priority, malformed raw/runtime
owners, F0182 removal, F0401 replacement and F0003 success/late rollback.
The rewritten permanent tests pass in Release, as do the 87 existing
selected Release regressions (100 total, no skips). All 13 new controls
and 54 selected existing controls also pass ASan/UBSan (67 total, no skips).
The final C24 executable initially failed to link because the dedicated
host disk was full; the unchanged linker command was then directed to
owned temporary /dev/shm space, where the actual test passed. The executable
was hashed and removed. The 25-file core manifest matches before/after the
87-check run; the expanded 29-file manifest matches both builds before/after
the permanent and sanitizer runs. Synthetic checks are not original-executable
parity. All seven selected permanent original-media CTests also pass,
including the unchanged full campaign prefix to T26957; no tests skipped.

A fresh original-media scratch replay verifies one active owner per
prisoner, preserved source slots1/2/3/4 and full movement history, exact
initial destination C37 ownership, and no old-square reactions. At T27760,
groups33,36,37 have genuinely moved. The former route then encounters
living Worm33/34 at T27783; that route failure is not counted as a complete
campaign pass. The permanent gameplay route now uses actual sight contact and a bounded
two-square leash to lure the released living Worms, and reaches map4(1,8,W)
at T28462 with HP70/71/42. Its strengthened full replay passes in 86.20
seconds on 56 frozen source files. It checks full destination raw/typed
floor chains, unique active/source/timer owners, Star retirement and raw
Once184 synchronization. This extends the campaign, not off-map AI parity.

A separate manual `crossout-followup` control still fails. GROUP.C
F0209:1923-1944 processes off-party groups before ACTIVE_GROUP access and
Freeze Life; the current consumer lacks that early branch. The positive
`crossout-transfer` test proves departure ownership and initial C37
publication only. The failing follow-up is not registered as WILL_FAIL or
used to imply complete off-map AI. Broad terrain, platform and complete
campaign/ending parity remain open.
