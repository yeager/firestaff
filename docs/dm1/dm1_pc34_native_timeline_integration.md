# PC34 native timeline integration

Status: open. M11 still dispatches the compact compatibility queue. Correcting
the detached event-timer helper does not establish live scheduler parity.

## Component verification snapshot

The physical-backend contract, actual C20/C14/hash transaction test and
F0181/F0182/F0195 group test pass on TRV2. The group fixture includes genuine
raw/decoded/runtime C14 bindings and checks that cleanup preserves them at
physical indices beyond activeCount. Thirty-one existing M10 regression cases
also pass, including the 467-slot hash boundary and C14/C25/wall transactions.

The initial broad M11 component comparison was non-green. An isolated source build of main
`8c38eee60` and the candidate, both using the same off-stack probe fixtures,
compiler configuration, 8192-KiB stack, SDL dummy transport and pre-existing
DATA directory, produce byte-identical 633-line output. Each reports 484/631
passed, 31 asset skips and 116 failures. These unchanged failures require a
separate reference audit; this comparison proves no additional reported
invariant regression in the checked conditions. It is not a native-backend
campaign or physical display/audio test.

### Current projectile dispatch component

The opt-in F0887 backend now extracts the actual C4 root/physical slot and
keeps one by-value current EVENT receipt. C48/C49 entry requires the explicit
PC34 projectile profile and matching source, raw, decoded, runtime and SFT
owners. Authenticated F0216/F0219 transitions refresh the checkpoint; unrelated
commits cannot refresh a divergent owner or substitute an FFFF index.
Continued flight stores F0238's new physical slot without compact rebasing.

The constructed runtime test passes C48-to-C49 flight, C49 decay/motion,
rejection of eight corrupt-owner cases and three missing/wrong-profile cases.
An actual wall-hit fireball creates C15/C25 on the popped slot while its C14
still holds that old index. The C25 survives current-projectile retirement;
F0215 keeps Next=END through object movement and frees it last, preserving the
stale EventIndex. The test observes the completed transaction, not a separately
captured intermediate F0267 callback state.

A full destination SFT fixture verifies exact rollback of floor links,
EVENT/C4/free history and RNG on failed flight relinking. Other incomplete
native projectile handlers return a latched dispatch fault rather than a
successful pop or compact fallback. Stable hashing rejects in-flight/faulted
worlds and invalid empty pools. For a live sparse C25 it authenticates against
the actual queue while retaining all explosion fields in the hash-only legacy
projection; this does not enable native saves.

All 38 selected timeline/C14/C25/F0248/group/C11/tick regressions pass on TRV2;
the existing F0209 terrain executable also passes. The new broad comparison
reports 485/631 passed, 31 skips and 115 failures. Its sole changed invariant
is the corrected `INV_GV_07M` source-audio assertion; no engine behavior was
changed to satisfy it. Native queued F0218 impact ownership, remaining event
families, startup admission, main-loop fault propagation and an asserted-native
original campaign remain open. Ordinary M11 still uses the compact backend.

### Initial broad-probe failure triage

The first three reported failures do not establish source-parity defects:

- `INV_GV_07M` requires the host `M11_AUDIO_MARKER_DOOR` after a source
  door-rattle request. Original `TIMELINE.C F0241:808` requests sound index 2.
  The DM1 branch of `m11_audio_emit_source_sound_with_volume` routes through
  source-owned playback; `M11_Audio_EmitSourceSoundIndex` passes
  `M11_AUDIO_MARKER_NONE` and does not manufacture a host marker. The
  probe-only correction expects no generated marker and retains the source
  index assertion. It changes no engine behavior and passes the new comparison.
- `INV_GV_11` calls `probe_dm1_side_door_panel_blit`, which is a probe-local
  stub returning the asserted coordinates unconditionally. Those assertions
  therefore do not exercise the D1R renderer. Its remaining pixel-count test
  uses the synthetic view, whose `probe_try_load_original_font` attempts a
  direct `GRAPHICS.DAT` path under the supplied data root. The comparison
  fixture exposes that file under a `DATA` subdirectory instead. Missing
  source graphics leave the cleared viewport untouched; the pixel count is
  not evidence of an incorrect source side-door panel. Replace this stub
  with an actual renderer receipt and an admitted source-asset fixture.
- `INV_GV_12` combines another source-graphics pixel threshold with a legacy
  minimap-inset expectation. `M11_GameView_Draw` does not draw the minimap;
  the main loop calls `DM1_V1_Minimap_RenderPc34Compat` separately. That
  overlay also requires the QoL option to be enabled and is disallowed by
  `DM1_V1_Minimap_SourceAllowsDiagnosticOverlay` for the synthetic fixture's
  `M11_GAME_SOURCE_DIRECT_DUNGEON` mode. This is not an original-renderer
  parity requirement.

## Source evidence

ReDMCSB `TIMELINE.C F0234:145–151`, MEDIA707, compares simultaneous events
by Type, then Priority, then physical address. The last address clause requires
equal Type but does not require equal Priority. Consequently slot0/prio1 can
precede slot1/prio2 by address while the reverse comparison succeeds by priority.
This relation must drive F0236–F0239 heap mutations, not a generic sort.
The [source-gap report](../reference/REDMCSB_MISSING_SOURCE_PATCH_REPORT.md)
records matching original-PC34 routine execution.

The new regression adds slot0/prio0 and slot1/prio2, deletes slot0, and reuses
it for prio1. Original PC34 keeps C4 `[0,1]` and extracts slot0 first. The old
helper reproduces the mismatch:18 of19 internal cases pass, but its heap root
is1 instead of0. MEDIA203's packed Type/Priority comparison remains a separate
policy; it must not change merely because PC34 needs MEDIA707 behavior.

## Additional pool and merge contracts

The 2021 ReDMCSB archive's `TIMELINE.C F0233:81–95`,
`F0237:393–412` and `F0238:649–660` show that I34E/I34M use a
linked free list. Deletion pushes its physical slot onto the head; allocation
pops that head. This is LIFO reuse, not a search for the smallest free slot.
A single deleted-slot oracle does not distinguish these behaviors. Delete
slots 0 then 1 and require the next allocations to return 1 then 0.

`F0652:423–483` scans physical EVENT records up to the largest-used ordinal.
It does not scan C4 heap order. A valid distinguishing sequence allocates
C29 at slot 0/tick 1, then C05 at slot 1/tick 5/location (4,4). Extract C29
and allocate C01 at slot 0/tick 5 at that location. C05 precedes C01 in C4,
but an incoming C10 TOGGLE must encounter physical slot 0 first: resolve
against C01, delete it and allocate C10 into slot 0, preserving C05 at slot 1.
A heap-order merge incorrectly modifies C05 instead. Full-capacity rejection
occurs before merge in F0238; C02 removes every conflicting C01/C10 at the
same map/location even when their ticks differ.

These are additional live-backend requirements. Component API work that
rejects merges transactionally is an intermediate step, not an admitted
replacement for the original scheduler.

## Runtime representation

Use one active source pool and C4 heap with a host payload sidecar indexed by
physical slot. An opt-in backend in `TimelineQueue_Compat` can keep existing
world-aware adapters while preserving the legacy backend for other profiles.
The native backend must own admission and dispatch; a shadow heap beside the
compact dispatcher is insufficient.

Keep these identifiers distinct:

- Pool capacity is the admitted source maximum,467 for the English PC34 new
  game, bounded by512 storage slots.
- Active count is the number of occupied source EVENT records.
- A physical slot is stable until F0237 frees it. C14 EventIndex names this slot.
- A heap ordinal indexes C4, whose entries are physical slots. Only C4 root
  chooses the next event; it is not necessarily physical slot0.

Expose physical-slot lookup, physical-order iteration, heap peek/pop, schedule
with returned slot, removal and source-controlled placement repair. Do not
iterate a native pool with `slot < activeCount`. Do not repair placement after
an arbitrary payload-only edit: under the non-strict comparison even an
unnecessary sift can change history. Follow the actual source call order.

C14 must retain its raw/decoded EventIndex across unrelated inserts/removals.
Replace compact-index rebasing only in the native backend, retaining strict
owner validation. During F0261, keep the extracted slot and current EVENT
available to validate the in-flight projectile before its source reschedule.
C15/C24/C25 retain their separate Thing/fingerprint ownership contracts.

C11 now has explicit native physical-slot schedule, reschedule, throw-owner
and removed-owner operations. Its constructed regression exercises actual
F0212 projectile births, sparse slots, half-distance timing, opaque-byte
preservation and atomic rejection. Native F0212 publishes C48/C49 and binds
the returned physical slot to raw and decoded C14; its regression covers
LIFO reuse, four-bit StepEnergy, full-pool rejection and link rollback.
These are component proofs; native F0219 continuation and in-flight dispatch
remain incomplete. Migrate every remaining direct producer and map each
admitted source type and its
actual priority, including C11/C20/status events, rather than extending only
the current C25/C49/square/reaction ordering subset.

The existing `redmcsb_f0651_timeline_free_list_pc34_compat` component
separately models F0651's ascending free-list rebuild on an admitted load.
That is a source-controlled load transition, not permission to rebuild live
LIFO history after an arbitrary compact-queue conversion. Deferred save
integration must bind the actual source capacity and explicit load boundary
before applying F0651; the generic helper wire alone does not provide them.

## In-flight projectile ownership

`TIMELINE.C F0239:678–679` copies the heap-root EVENT and frees its physical
slot before F0261 dispatches the copy. F0219 then works on its local EVENT;
continued flight re-adds it and stores F0238's returned slot in C14.EventIndex
(`PROJEXPL.C:679–762`). A nested C20/C25 can reuse the extracted slot while
C14 still retains that old index. The active-world census now uses a
world-owned, by-value current-event receipt, not a requirement that the old
pool slot remain empty or still contain C49. An arbitrary FFFF index never
authenticates an orphan. This covers the current popped owner; the separate
still-queued F0218 impact path has not yet been migrated.

Keep the two impact call paths distinct. F0219 calls F0217 directly and
returns on impact; it does not call F0214 to delete the already-extracted
EVENT again. F0218 handles an externally struck, still-queued projectile and
calls F0214 to delete that projectile's queued EVENT. The host's shared
impact helper must preserve this distinction when migrated. Do not introduce
a second deletion of a reused slot or describe such a host-only deletion as
original behavior. Clear the current-event receipt in a common dispatcher
epilogue after every handler exit, and reject a queued duplicate owner.

## Non-EVENT host timers

The active PC34 M11 path applies F0331 hunger/thirst/stamina effects from the
source input-loop cadence, not a HUNGER_THIRST queue record. MOVE_TIMER has
no active M11 scheduler call, and the generic CREATURE_TICK path is bypassed
for DM1; F0195/F0209 use source C29–C41 reactions instead. These dormant host
kinds must not be assigned invented C3 types merely to make admission pass.
Legacy fixtures and other runtime profiles retain their separate behavior.

## Startup boundary

The existing capacity bind in `m11_game_view.c` occurs after the F0882 load
has already invoked F0195. Replacing that late capacity setter with native
initialization would discard or fabricate the startup event history. Both
file and bounded-buffer F0882 loaders must receive the admitted program
profile and initialize the source pool after dungeon header expansion but
before the first F0195 producer. The selected graphics/program hash is the
profile evidence; a missing hash is not permission to infer native ordering
from IMG3 or byte order. The existing other-edition loaders remain separate.

## Admission and verification

Bind MEDIA707 from the authenticated PC34 program profile before its first
producer runs. Do not infer this policy from endianness or rebuild a compact
queue into invented source history. Legacy fixtures and other editions keep
their existing backend until separately admitted. Program ordering policy is
not a new field in the original event wire format.

Keep staging transactions atomic across source pool, free-slot state, heap,
sidecar and raw C14 bindings. Include functional slot/heap history in runtime
hashes. The legacy256-entry serializer cannot preserve this state by packing
only active events; native save integration remains separately deferred.

Required evidence includes the slot-reuse oracle, unchanged MEDIA203 behavior,
C14 stability across actual C20/C25/C11 insert/removal, sparse-slot operations,
full-pool rejection, and source-ordered C11/group cleanup. A live M11 test must
create and dispatch same-tick, same-type events of different priorities with
real deletion/reuse. Existing cross-type ordering fixtures are regressions,
not proof of physical history. Finally rerun the original HoC-to-END campaign
with an asserted active native backend and no fallback to compact dispatch.
