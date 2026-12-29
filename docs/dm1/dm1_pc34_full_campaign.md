# DM1 PC34 full campaign verification

The continuous real-media controller reaches the original END handoff via
the Firestaff exchange, Chaos, Fluxcage and Fuse. This is an assisted run:
the test refills stamina and grants extra HP at combat boundaries. Mana,
movement cooldowns, wounds, item ownership and puzzle state remain live.
It does not establish an unassisted playthrough or complete visual parity.

## Reproduce locally

Use the local English DOS PC34 archive in the configured DM1 data directory.
Configure the build with `FIRESTAFF_DM1_WORKSPACE_DATA_DIR` pointing to that
directory if it is not at the default location. Then:

```sh
cmake --build build --target test_m11_dm1_pc34_campaign_first_key_real -j4
ctest --test-dir build -V -R '^m11_dm1_pc34_natural_chaos_fuse_end_real$'
```

The test configuration enables the full route and audio. A missing archive
can cause a skip; check for `Passed` rather than `Skipped`. The successful
2026-12-15 run reported `PASS CHAOS_FUSE native no-escape, F0446 and full
authenticated END phase4`. Keep the original archive and generated logs local.

## What the route covers

The controller uses movement, combat, inventory and rendered interactions to
recruit the party, solve the route through the dungeon, retrieve the original
Firestaff, exchange it for the complete Firestaff, and finish the encounter.
At the moving-pit bridge it drops surplus equipment on safe floor to meet the
native movement cadence. The test checks original object ownership and puzzle
events along the route. Separate tests cover source behavior and regressions;
this run alone does not cover every optional route, save state or display mode.

## Normal-resource probe

The normal-resource controller uses the equipped Katana in the first
Mummy corridor. The casters there can lack the Fire skill required for
reliable Fireballs, and paid failed casts consume time and mana. It also
uses real formation changes, inventory transfers and finite provisions.

On 2026-12-15, running the full route with
`FIRESTAFF_TEST_DM1_NORMAL_RESOURCES=1` and all DM1 assistance flags unset
passed the first descent, Creature Cavern, Room of the Gem, Time Is Of
The Essence, the first map3 Gold gate, Teowand and the west food route.
The route uses paid Ya Ir, Vi and Vi Bro spells, actual flask ownership,
and native poison cancellation. IAIDO subsequently died while poisoned
before the prisoner route. The unassisted ending remains unverified.
Long rests and travel consume finite food, which needs further route planning.

The Gem route now records free native object slots once at entry and
tracks Boulder allocations across combat and movement phases. Actual
Boulders can obscure the Star on the floor. The Time route picks up and
stores those objects through normal inventory input before taking the Star.

## Native map8 arrival checkpoint

The opt-in `m11_dm1_pc34_normal_map8_arrival_real` test starts from
the original PC34 boot with normal resources. It uses both original map6
rations, paid Ya and Vi potions, and 384 native rest ticks. The route
approaches the live Ghost118 from a reachable adjacent square and pays
CHANI's Des Ew mana. It collects the original Solid key, destroys Door152
with the Axe, uses a paid Ya for WUUF, opens the Solid lock, and consumes
the original Skeleton Key on C003/C004. The native stair handoff reaches
map8 at (12,26), facing south, with all three champions alive.

Run with `ctest -R '^m11_dm1_pc34_normal_map8_arrival_real$' --output-on-failure`
from a configured build with the original archive in the configured
workspace data directory. Missing media skips the test. This checkpoint
does not establish the subsequent map8 route or completion of the campaign.

## Normal-resource Teowand checkpoint

The opt-in `m11_dm1_pc34_normal_map3_teowand_real` test starts from
the original PC34 media and uses the public game input path. It follows
the finite-food route through the four map2 Gold gates and reaches map3
Teowand with all three original champions alive. It verifies the real
Des Ew projectile, native C25 Ghost32 death and smoke retirement, and
the original Worm30/31, Teowand, Gold and Ra owners. No combat assist
or resource injection is enabled.

The checkpoint uses `FIRESTAFF_TEST_DM1_NORMAL_MAP9_AFTER_REST=1`,
`FIRESTAFF_TEST_DM1_MAP8_DOOR122_NATIVE_ROUTE=1` and
`FIRESTAFF_TEST_DM1_NORMAL_MAP3_TEOWAND_ONLY=1` alongside native boot
and normal resources. It ends at map3 (20,18,N).


## Normal-resource west-food checkpoint

The opt-in `m11_dm1_pc34_normal_map3_west_food_real` test continues
the same native route to map3 (6,18,N). It resolves the genuinely
blocking Worm through paid source combat, verifies the delayed original
generator's native C04 birth and Worm Round allocations, and consumes
the original ration through ordinary input. The original Worm30/31,
Teowand, Gold and Ra remain owned. No combat assist or resource
injection is enabled.

The test uses `FIRESTAFF_TEST_DM1_NORMAL_MAP3_WEST_FOOD_ONLY=1`
alongside the native boot and normal-resource settings of the Teowand
checkpoint. The next bounded checkpoint is described below.

## Normal-resource prisoner release checkpoint

The opt-in `m11_dm1_pc34_normal_prisoner_release_real` test continues
from west food through the native Rockpile, Door55 and Door54 approach,
then kills prisoner38 with the original ThrowingStar. It checks all seven
departure effects and four resident Worm transports, including physical and
AI ownership, source slots, history and scheduled C37 events.

The southwest approach uses ordinary F0070 input to put CHANI and IAIDO
in front, and moves away from blocked edges while replanning against live
groups. The verified endpoint is map3 (7,3,S), tick 24091, with
HP 37/27/48 and mana 14/5/5 for CHANI/IAIDO/WUUF. Gold, Ra and the
original carried possessions remain source-owned. No combat assist,
resource injection or forced creature state is used.

Set `FIRESTAFF_TEST_DM1_NATIVE_BOOT=1`,
`FIRESTAFF_TEST_DM1_NORMAL_RESOURCES=1`,
`FIRESTAFF_TEST_DM1_NORMAL_MAP9_AFTER_REST=1`,
`FIRESTAFF_TEST_DM1_MAP8_DOOR122_NATIVE_ROUTE=1` and
`FIRESTAFF_TEST_DM1_NORMAL_PRISONER_RELEASE_ONLY=1` with the authorized
PC34 archive. The test stops before the pit-barrier rest and map4 arrival.
The subsequent normal-resource campaign and ending remain unverified.

## Provisional map3 Vi replay after prisoner release

Two original PC34 runs started at native boot with normal resources and
`FIRESTAFF_TEST_DM1_NORMAL_MAP8_ARRIVAL_ONLY=1`. Both rebuilt the campaign
test against the same mix of retained engine objects and libraries. These
runs isolate the controller change. Neither verifies a clean current build.

At T24310 the nearest Worm was three tiles from (2,3,E). The fixed
checkpoint correctly refused to brew. The updated controller follows
the existing eastbound route up to (8,3), checking each movement receipt
and stopping at the first eligible square from x=2 onward. It reached
(4,3,E) at T24314 with the nearest Worm four tiles away. Each inventory
and spell action retained the pose and minimum distance checks. IAIDO
spent four mana (5 to 1) to prepare power 49 Vi in original flask 0x6015
at T24315.

The replay failed at T26827 at (8,1,S). During attack cooldown Worm
group 36 dealt 50 damage to IAIDO at 12 HP. The living-party check
rejected the result (64/0/48). This run did not reach map4.

### Provisional map3 recovery and formation comparison

Using the same retained libraries and native normal-resource inputs, the
controller preferred (8,2) over returning towards group 36 at T26690.
The closest groups were four tiles away. WUUF spent 16 mana (30 to 14)
on four Lo Vi doses in the original flask. IAIDO recovered from 38 to 94
HP at T26696. This change alone exposed WUUF to a fatal attack at T26770
when the party turned away from group 36 to face a prospective threat.

With both changes the traces matched through the two retreat candidates
at T26768. While the Katana cooled down, the party kept facing the
adjacent attacker instead of turning to prepare for another group.
The existing checked idle observed each tick. The party survived both
previous stops and reached T27992 at (1,18,E) with HP 64/19/48. The test
still failed. No safe exit was available and the emergency Vi guard
rejected recovery with one poison event pending. A diagnostic replay
matched the first 7,537 log lines. At T27992 the next C75 was due at
T27993, exactly one tick away. IAIDO had 17 mana, an empty flask (type 20)
was available and neither emergency dose had been used. The existing
guard requires more than one tick before poison to finish the cast.
Map4 remains unverified in this replay.

### Provisional poisoned retreat comparison

The next native normal-resource replay used the same retained libraries.
Its first 7,533 log lines matched the diagnostic run. At T27989, both
retreat candidates were two tiles from group 33. The exhausted, poisoned
fighter had 19 HP. The controller preferred (1,20) with one onward exit
over the less visited (1,18) with none. The party took the checked exit
to (1,21) at T27993 without changing the emergency Vi deadline.

At T28060 the party was alive at (1,22,E) with HP 64/17/48 and no
remaining poison events. Group 4 occupied (2,22). Approaching (1,21)
would have exposed IAIDO to group 33 at (1,20). The no-safe-edge guard
failed the run before map4.
