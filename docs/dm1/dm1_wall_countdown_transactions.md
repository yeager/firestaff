# Native wall countdown transactions

ReDMCSB `TIMELINE.C` F0248:1203-1211 updates a C006 countdown through
`M041_SET_DATA`. SET increments a nonzero counter up to 511; CLEAR and
TOGGLE decrement it. Starting zero stays latched. The host now writes the
same nine data bits to both the decoded sensor and its original C03 word,
preserving Type, Next, Remote and Target.

A remote countdown completion also follows `MOVESENS.C` F0272:1198-1207:
resolve the actual destination square, select its native event type and
retain the encoded cell only for a wall destination. The outgoing deadline
uses current GameTime plus Remote.Value. This is separate from the copied
event-clock behavior of continuing C25/C49 events.

The original EVENT pool has stable indices. Firestaff's compact queue does
not: an outgoing wall event can shift a live C48/C49 and invalidate its C14
EventIndex. C005 AND/OR and C006 remote effects therefore run F0721 on a
private queue and authenticate every moved projectile owner before changing
the sensor. The existing F0180/F0181 index transaction now has separate
read-only planning and publication steps. Successful publication changes
only the admitted queue and raw/decoded index bytes; the projectile payload,
runtime, physical owner and RNG remain unchanged.

Admission precedes the counter/mask and once-only writes. A full queue or
invalid affected projectile leaves that sensor unchanged. Earlier wall
sensors and the dispatcher's already-consumed event are outside this
per-sensor transaction. Once-only disable uses F0272's existing M044 helper,
clearing the raw and decoded Type while retaining Data and Remote fields.
This does not change native equal-time ordering or the C13 altar path.

## Regression scope

`test_dm1_v1_f0248_c006_raw_countdown_runtime_pc34_compat` covers two real
wall-chain countdown records, SET/CLEAR/TOGGLE, the 511 bound, zero latch,
unchanged structural bytes, a disabled neighbor and separate delayed targets.

`test_dm1_v1_f0248_remote_c14_transaction_pc34_compat` creates an actual
F0212 projectile and F0219 off-party continuation before processing C006 or
C005. Thirteen cases cover earlier/equal/later deadlines, malformed owners,
full capacity, mask updates and raw/decoded once-only disable. A baseline
with raw/destination synchronization but without the queue transaction fails
eleven cases; equal/later controls pass.

Two older fixtures also require coherent source premises. The square-object
launcher test supplies raw and decoded pools and tests single/double shots
in separate fresh worlds, keeping each associated object's unique lifetime.
The launcher correction passes against the preceding published core.
The CSB countdown test keeps an explicit I34 listener in an adjacent corridor
with Audible set, but requires silence from timed C005/C006 events.
TIMELINE.C F0248 and MOVESENS.C F0272 do not request switch audio; F0275:1524-
1525 and F0276:1782-1785 own that request before calling F0272. A previous
fixture revision incorrectly expected sound from F0248. Both corrected quiet
cases fail on that revision; a separate real F0276 staircase-movement control
still requests the switch. Counter, target and delay assertions remain.

The continuous original-PC34 campaign separately exercises the four Riddle
Room alcoves and retrieval of the same original Bow, Mirror, Blue Gem and
Gold Coin. Synthetic queue controls do not establish complete dungeon,
edition, off-party AI or ending parity.

## Verified snapshot

The current combined core passes 133 selected Release and 102 ASan/UBSan
cases without skips. All 840 frozen source hashes match before and after each run; all
selected executable hashes also match afterward.

The permanent original-PC34 replay passes in 102 seconds at map5(12,18,N),
tick29863, with HP70/90/42 and no poison or wounds. Countdown135 emits
C10SET(13,20,cell0) at dispatch29798 + 1; countdown616 emits
C06CLEAR(13,19,cell3) at dispatch29816 + 1. Both raw Type_Data words remain
0006 after all four genuine item pickups. The 77 replay source hashes and
executable hash match before and after execution. A later test-only
continuation also verifies the original Iron-key pickup and Door68 passage,
reaching map5(14,20,E), tick29872 in 103 seconds with the same health and no
poison/wounds; its 78 source hashes and executable hash match. Remaining
dungeon branches and the ending are still open.

The subsequent northern-grave continuation consumes the original coin in
Once164 and carries both real Iron keys at map5(21,16,N), tick29975,
HP62/55/32 without poison/wounds. Its 110-second run preserves 79 replay
source hashes, the separate CSB dependency hash and executable hashes.
No Skeleton death or loot is established by that checkpoint.
