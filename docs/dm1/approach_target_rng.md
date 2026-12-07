# PC34 APPROACH target direction

ReDMCSB `GROUP.C` F0209:2250-2262 takes the stored ACTIVE_GROUP target
through `T0209082_WalkTowardTarget` and calls F0228 at T0209084.
`PROJEXPL.C` F0228:1232-1280 consumes direction RNG for cardinal targets
and diagonal ties. Firestaff previously chose a dominant axis locally,
without that RNG call. It now uses the existing F0228 compatibility helper.
The visible branch also falls through from T0209081 to T0209084: the
source makes another F0228 call after the earlier party-direction calculation.
Firestaff previously reused those earlier directions and skipped this call.
Both branches now call F0228 at the source phase. No creature position,
health, event owner or RNG seed is installed.

## Focused evidence

A caller compiles the actual behavior source against protected current public
headers and the established engine bundle. With all candidate squares open,
16 seeds each cover a hidden cardinal target and a hidden diagonal target.
The preceding source fails 64 of 96 assertions; replacing the local direction
calculation with F0228 passes all 96. Assertions cover the movement direction,
RNG state after continuation and resulting continuation deadline. The existing
behavior suite plus the hidden controls passes 2,755 assertions in Release.
A second test models the earlier party-direction calculation and then verifies
the visible branch's fresh F0228 call with 16 seeds for cardinal and diagonal
targets. It adds 160 assertions, including target writeback. The preceding
visible implementation fails 64; the corrected complete suite passes 2,915.
The behavior/helper translation unit also passes all 2,915 assertions with
ASan/UBSan and leak detection. Its prelinked engine dependencies remain
Release objects; this is not a fully sanitized engine run.
This verifies the restored direction call; it does not prove complete F0209
scheduling or full-campaign parity.

## Separate original-media frontier

A read-only diagnostic campaign using the preceding behavior implementation
still reaches map4 at T27154. Its Bow continuation stops at T27350 with the
party on map3 `(1,10,E)` and Worm group33 on `(2,9)`, behavior7. The live
stored target is `(2,9)`, prior square `(3,9)`, home `(8,10)`, last-move byte196.
A C37 reaction remains queued at T27350 for the exact group/square. The four
corner squares are floor. There is no evidence here of a vanished event.

The relation between this frontier and the direction correction is unproven.
A fresh linked engine containing the hidden-only correction, with the old behavior
archive member excluded, completes the natural prefix through Matrix Gold.
The existing controller then loses two champions in Creature Cavern on map2
`(22,21,W)`, T9401, HP0/11/0; the full run exits1 after 43.56 seconds. All
hashed source and original-media inputs remain unchanged. The prior map4
receipt cannot be carried forward to this engine. Rework the actual-input
combat/resource route without installing health, RNG or actor state. Then
inspect the Bow visibility/movement/dispatch if that frontier returns. The Bow, map5 and
natural ending remain open. Original game bytes stayed local; only source and
synthetic controls were sent to the build host.

## Creature Cavern trap diagnosis

A separate original-media diagnostic run with the hidden-only correction reaches
the same T9401 death, with all hashed inputs unchanged. Before death, at
T9373, the party has HP32/26/40 and mana1/11/4 after two genuine paid Fireball
practice failures. The helper validates paid mana, source XP and no new C14;
no failed spell is counted as a projectile or hit.

At `(22,21,W)`, `(22,20)` and `(23,21)` are walls (raw0a and03).
The only floor exits are `(21,21)` occupied by living group50 and `(22,22)`
occupied by living group18. Thus a retreat planner cannot select a free edge
at the observed trap. Resource recovery and pocket avoidance must occur
before entry; adding a fabricated escape or ignoring a living owner would
invalidate the campaign proof. The visible APPROACH direction call is now also restored and verified by
focused tests. Reverify the actual-input route with both corrections before
carrying forward any previous campaign receipt.

## Both direction calls, before live corridor replanning

A new engine links the corrected behavior object explicitly; the old behavior
archive member is absent. Its local original-data campaign reaches the
original object portal and Gold57 gate, then stops during the Copper/fountain
maze on map1 `(25,25,N)`, T4457, HP47 for champion0. The whole test exits1
after17.73 seconds without a timeout; all hashed source and media inputs are
unchanged. This was the frontier before the controller fix below, superseding the hidden-only
Creature Cavern receipt above. No map2/map4 result applies to this engine.

The Copper controller checks for its southern Screamer blocker before starting
the entire fountain walk. A creature can move into the corridor during that
walk. Obtain the actual current blocker census and make combat/replanning
respond to the newly observed owner; do not assume the initial path check
remains true. The full campaign and natural ending remain unverified.

## Current campaign after live Copper corridor replanning

The initial Copper path was clear, but original Screamer153 later occupied
`(22,29)`. The controller now checks the current route before each real edge
and uses the existing public-input combat helper if the corridor closes.
That helper retains exact native death, ownership and food-allocation guards.

The local original-data run verifies all four Screamer153 deaths at `(22,29)`
with 2/2/1/2 source food drops. The controller clears the corridor at T4631,
party `(23,29)`, then passes the original Copper fountain/gate, actual map2
descent, central chest and Matrix Gold/first exit lock. The public driver and
all included campaign headers match the tested caller byte for byte.

The whole campaign still exits1: champion0 dies during Creature Cavern combat
against group19 at map2 `(17,28,E)`, T9877, HP0/22/5. Runtime was41.21 seconds,
without timeout or changed hashed inputs. This is the current frontier; map3,
map4, the complete campaign and natural ending require revalidation. The
controller installs no health, actor pose, RNG or timer state. This Release
campaign run is separate from the instrumented behavior-helper test suite.

## Unpromoted earlier-recovery pilot and gameplay references

A private caller enables the existing primary-caster recovery policy before
Creature Cavern. Its genuine closed-door rests restore the party repeatedly,
but champion0 later dies during the central-room shelter approach at map2
`(16,16,E)`, T12404, HP0/68/40. The full run exits1 after60.70 seconds with
unchanged hashed inputs. This policy has not been promoted; the public
campaign frontier remains T9877 as documented above.

The [Adventurer's Handbook scan](https://mocagh.org/ftl/dm-hintbook1-alt.pdf),
printed pages10 and16-17 (PDF pages12 and18-19), supplies door/rest tactics,
the Level3 overview and its map. The overview recommends keeping the main
area doors closed to confine roaming creatures. Ian Clark's
[PC walkthrough](http://dmweb.free.fr/games/dungeon-master/solutions/walkthrough-ian-clark/)
supplies room/key progression and explicitly identifies the PC edition.
Use these to review actual entrance-door isolation and the shelter approach,
then reverify them through ordinary inputs with live native owner/event
checks. Guide maps and strategies do not establish executable timing parity.
Only reference URLs are tracked; the scanned book stays local.
