# PC34 APPROACH direction and natural campaign verification

## Native direction correction

ReDMCSB `GROUP.C` F0209:2243-2262 takes both the visible-party and stored-target
APPROACH paths through T0209084 and F0228. `PROJEXPL.C` F0228:1232-1280
consumes direction RNG for cardinal targets and diagonal ties. Firestaff
previously reused earlier party directions in the visible path and chose a
local dominant axis in the hidden path. Both now call the existing F0228
compatibility helper at the source phase.

Sixteen seeds cover cardinal and diagonal targets in each path. The preceding
hidden implementation fails 64 of 96 assertions. The preceding visible
implementation fails 64 of 160 new assertions, including target writeback.
The corrected behavior suite passes 2,915 assertions in Release and with the
behavior/helper translation unit instrumented by ASan/UBSan and leak detection.
Its prelinked engine dependencies remain Release objects; this is not a fully
sanitized engine run or proof of complete F0209 timing parity.

## Recovery controller correction

The earlier original-data caller died in Creature Cavern at T9877. Requiring
the trained primary caster to recover earlier exposed a second controller
problem: at map2 `(16,16)`, the geometric route repeatedly chose a shortcut
through group50 on `(15,16)`, although `(16,15)` was free. Combat retreat and
disengagement then returned the party to the same decision point.

The controller now enables its existing primary-caster recovery policy before
Creature Cavern. During recovery it ages the actual movement gate, reads live
occupancy, and prefers a genuinely unoccupied route when one exists. Execution
stays in the original Cavern planner, retaining the monitored generator entry,
C14 lifetime, native input, group/death/drop and item-ownership guards. G68's
special navigation retains its own restrictions. No health, actor pose, RNG
seed or timer state is installed.

## Current original-data result

A fresh engine links the corrected behavior object explicitly, excluding its
old archive member. The local English PC3.4 campaign uses the public driver
and included headers byte for byte. It passes the original Copper fountain
and gate, actual map2 descent, central chest and Matrix Gold/first exit, then:

| Checkpoint | Actual pose | Tick | HP |
| --- | --- | --- | --- |
| Creature Cavern second Gold | map2 `(24,30,E)` | 17448 | 53/68/40 |
| Room Of The Gem third Gold | map2 `(26,30,E)` | 23083 | 53/68/40 |
| Ra190 pickup, one actual owner | map2 `(27,30,E)` | 23085 | 53/68/40 |

The recovery-only caller still exited with status 1 at Time's finite-Apple
proof, map2 `(14,17,N)`, T23983, HP53/68/40 (106.41 seconds). The corrected
item-lifetime check below advances beyond it. These Release campaigns are
separate from the instrumented behavior suite. Fourth Gold, map3/map4, the
full campaign and natural gameplay-to-END handoff require revalidation.

The earlier map4 and failed recovery prototypes belong to preceding callers;
they do not supersede this current result. Local receipts are under task
`approach-current-engine-v158`, including `collision-plan-release/RESULT.json`
and `COLLISION_PLAN_PUBLIC_BINDING.json`. Original media stayed local.

## Concurrent palette integration

After rebasing onto `00d8f58f2` (map creature palette selection), fresh current
M11 and viewport objects are linked explicitly, with both old archive members
excluded. The palette unit passes 29/29 checks. The local original-data
campaign then reproduces the preceding complete log byte for byte:
SHA256 `6c6056786e7725e783d7d8a5910ee2c7ba1d5e5eebe93c54fcd12de619351c15`.
It retains the checkpoints and same T23983 food-proof failure above. Runtime
was 121.31 seconds; all hashed inputs remain unchanged. Current public M11,
viewport, driver and included campaign headers match the tested copies.
Task `current-palette-campaign-v160/CAMPAIGN_COMPARISON.json` records this
integration result. This checks gameplay interaction with the new palette;
it does not establish physical display parity or a completed campaign.

## Time resource-trip Apple lifetime

The feed helper actually gives CHANI another original ration, Thing68da,
for sourceGain990 (food274 -> 1264). The newly recovered Apple28ea therefore
remains carried. The old check incorrectly required that particular Apple
to have been eaten, although the feeding policy had made another legal choice.

The corrected check retains both source-valid lifetimes. An actually eaten
Apple must have zero owners, no inventory occurrence, raw/typed Next=NONE
and its preserved payload. An uneaten Apple must occur in exactly one real
inventory, have one total owner, retain edible type29 and congruent live
raw/typed Next, preserve its payload and leave the cursor empty. Existing
mouth nutrition and retirement proofs still validate the ration actually eaten.

The local current-palette caller records `consumed0 carried1 owners1`, both
Next fields fffe, at T23983. The complete trace before this check is identical
to the failing baseline. The Time resource trip then completes with real food
and water. The full campaign exits with status 1 later: G68's northern Trolin lure loses
IAIDO at map2 `(18,2,E)`, T24275, HP53/0/40. Runtime was 104.70 seconds, without
timeout or changed hashed inputs. The public driver and included headers
match this caller byte for byte. Task
`current-palette-campaign-v160/APPLE_LIFETIME_PUBLIC_BINDING.json` records
this evidence. Improve the real lure/combat decisions; keep the survival guard.

## Gameplay references and scope

The [Adventurer's Handbook scan](https://mocagh.org/ftl/dm-hintbook1-alt.pdf),
printed pages 10 and 16-17 (PDF pages 12 and 18-19), supplies door/rest tactics,
the Level3 overview and map. Ian Clark's
[PC walkthrough](http://dmweb.free.fr/games/dungeon-master/solutions/walkthrough-ian-clark/)
supplies room/key progression and explicitly identifies the PC edition.
Keep timing assertions tied to original/reference code and runtime evidence.
Only reference URLs are tracked; downloaded scans stay local. RAR archives
and RAR-based SFX are outside the current task scope.
