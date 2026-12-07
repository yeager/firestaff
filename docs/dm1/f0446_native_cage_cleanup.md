# F0446 native fluxcage cleanup

For the admitted PC 3.4 English and multilanguage graphics identities,
FUSE removes native C050 records on both the party square and Lord Chaos's
square. Previously, M11 retired runtime explosion instances while leaving
those native records linked and allocated.

ReDMCSB `ENDGAME.C`, F0446, lines 853–875 (`MEDIA233`, including I34E/I34M),
unlinks each cage and sets only its Next word to `THING_NONE`. The older
S10EA/S10EB branch at lines 831–851 has a distinct documented `BUG0_59`.
The new path does not extend its source policy to that edition or claim
native ending parity for other editions. Admission uses the existing
`bootAssetMd5` graphics identity, not a new executable hash check.

The native helper validates both target chains before intentional mutation.
F0515 maintains the compact square-head table, cumulative column offsets
and predecessor links. Freed C15 payload bytes remain intact. Runtime
mirrors retire by map, coordinates and explosion type: their indices need
not equal native C15 indices, and a missing mirror cannot keep a native
cage allocated.

The helper leaves the complete timeline unchanged, including queued C24
removals and C14 EventIndex owners. A C14 preceding a removed cage has its
Next link changed by normal unlinking; its payload and EventIndex survive.
GameWon, RNG and game time are not modified by the helper. Normal ending
processing owns those changes. An unexpected F0515 commit failure after a
successful preflight has no general rollback; the caller is single-threaded
and performs no callbacks during this transaction.

## Verification scope

The regression uses synthetic coherent native/raw fixtures. Its four modes
cover two-square ownership, compact-table shifts and repeated coordinates,
invalid second-square rejection, and the actual public M11 FUSE action.
The unchanged M11 baseline reaches accepted FUSE and fails specifically on
remaining native cages; its direct helper modes link the new module only
to isolate the helper contract. Later FUSE bursts may legitimately reuse
freed C15 slots. Post-GameWon public idle and ending-clock calls must leave
the pending queue and C14 indices unchanged.

All four new modes pass Release and leak-enabled ASan/UBSan. The unchanged
baseline M11 fails the native-owner assertion in both modes. Existing
action-stamina (1,851 assertions), ending-clock and C24 expiry suites pass
without skips in both configurations. Verification prelinks the new owner
and complete patched M11 objects against frozen engine archives; the ASan
cohort also prelinks the current sensor-diagnostic correction. It is not
a fresh build of every sanitizer library. Source, generated headers,
objects and archives are hash-bound; protected inputs remain unchanged.

These controls do not establish an authentic campaign ending. F0225 escape
transactions, real timer processing between ending mutations, the natural
Firestaff/Chaos route, and final presentation/audio remain open.
