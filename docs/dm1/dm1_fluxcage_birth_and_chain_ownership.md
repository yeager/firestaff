# Native PC34 Fluxcage birth and chain ownership

## Fresh source payload

ReDMCSB DUNGEON.C F0166:2135-2137 clears a newly allocated C15 and writes
Next=END. PROJEXPL.C F0224:982-984 links it and assigns only Type=C050.
Attack and Centered therefore remain zero, with packed Thing cell zero.
This differs from centered spell effects created through F0213.

The previous M11 constructor wrote Attack255 and Centered1, with runtime
cell255. The correction changes only fresh F0224 allocations: raw0032,
decoded/runtime Attack0, Centered0 and cell0. It preserves the exact C24
Thing, coordinates, GameTime+100 deadline and Next-independent fingerprint.
F0407 performed/tick/stamina/cooldown behavior remains in force. Existing
imported cages are not normalized and no serialization format changes.

The unchanged constructor fails the focused source-payload oracle in both
Release and ASan/UBSan. The corrected birth and multiple-cage controls pass,
including separate native/runtime/physical retirement at their C24 deadlines.
An older action-tail fixture also expected the incorrect 255/Centered1
payload; the broader run exposed that expectation. Its corrected oracle
additionally checks decoded and runtime flags and the native cell.

A separate private compatibility control exports a real cage from the
previous constructor through World serialization plus its native companion.
Import into the corrected executable preserves that old payload while a new
cage uses zero fields; both expire independently. Export occurs after the
original cooldown ends. This is generated synthetic evidence, not an
original-save or full M11 quicksave/load compatibility claim. No generated
world bundle or original game media is committed.

## Complete bounded chains

PROJEXPL.C F0221:895-901 searches through END. TIMELINE.C F0261:1906-1916
removes the exact linked C24 owner through F0164 and frees its Next word.
Four independent port limits stopped after 64 entries: F0221 presence,
source-bound viewport sampling, C24 snapshot authentication and expiry.

The regression creates a genuine cage through public F0224, then uses
actual F0515/F0514 operations to relink the same birth behind 64 synthetic
text records. Its C24 and fingerprint remain original. All four short
controls pass on the prior kernel; all four long controls fail. Expiry pops
the C24 normally but leaves the long-chain cage allocated and projected.

Traversal now uses the finite physical-Thing bound: four type bits plus ten
index bits, independent of reference cell aliases. Presence/view queries
retain their first-match behavior. Both C24 authenticators require complete
END termination, one exact owner and congruent raw/decoded Next links before
retirement or serialization. Existing typed-only rows retain their path
when no raw pool exists.

The first candidate passed twelve controls but failed two additional raw-only
cycle cases: decoded links reached the cage while raw links cycled before it.
It could despawn the runtime before native unlink failed, and accepted that
inconsistent snapshot. The final candidate rejects the mismatch before owner
mutation. Normal frame progression and popping a due rejected C24 are not
rolled back. These controls do not establish rejection of every malformed
world or original-binary parity.

## Integrated verification and remaining scope

All 159 selected Release and 128 ASan/UBSan checks pass without skips on 844
frozen relevant source files, with source and executable hashes unchanged.
The fourteen chain controls and two birth controls are synthetic; their
isolated baseline/candidate results are distinct from the broader run.

The permanent original-PC34 replay also passes in 88 seconds on this kernel,
reaching map5(17,6,N), tick30269, HP64/56/42 without wounds or poison.
It consumes three distinct Iron keys at their real locks, solves the timed
Solid-key puzzle through actual pad windows, stops the clock, reopens the
source doors and consumes original Corn for IAIDO223->823. All 88 campaign
source hashes and executable/media hashes match before and after execution.
This is regression evidence, not an original-media Fluxcage or ending run.

Native F0446 cleanup, source-ordered F0445 updates, GameWon obsolete-C24/C25
slot-reuse admission, native EVENT tie/slot ordering and the complete natural
ending remain open. Separate source/binary review also found missing F0311,
palette and mutation-order behavior in native F0231 melee; the selected
passing checks do not prove complete combat parity. Those candidates remain
private until their actual integration and broader verification are complete.
