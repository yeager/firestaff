# PC34 native timeline integration

Status: open. M11 still dispatches the compact compatibility queue. Correcting
the detached event-timer helper does not establish live scheduler parity.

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

C11 cancellation, rescheduling and throw-owner edits currently scan or move
compact entries. They need physical-slot operations, as do group-event cleanup
and every remaining direct producer. Map every admitted source type and its
actual priority, including C11/C20/status events, rather than extending only
the current C25/C49/square/reaction ordering subset.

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
