# DM1 evidence from the README, December 2026

This text stood in the repository README until 2027-01-01. It records single
test runs of December 2026 and is kept for reference. Current status is in the
[README](../../README.md#status) and [TODO-dm1.md](../../TODO-dm1.md).

## DOS English 3.4 loss presentation (2026-12-14)

Actual F0320 party loss now owns F0444 without inventing victory or FUSE
receipts. The source scream request and 240-frame wait precede authenticated
C006. Successful presentation acknowledgement starts Delay300. Original-font
restart controls retain the input cut and 899-edge window; credits use C005.

Thirteen focused controls pass, including two retained victory targets and ten
input/terminal targets. A root-local original-media pixel/timing control passes
both no-restart and constructed restart-permission cases. It checks every 898
redraw edge, explicitly visits 12816 ms and retains the exact 12817 ms transition.
A separate original-media control starts native NEWGAME, recruits two actual
champions and receives two fatal attacks from original Mummy 169 after a one-time
assist setting current HP to 1. It verifies source C38 ownership, committed damage and party
death, decoded SCREAM sink identity and authenticated C006/C005 presentation.
Presentation acknowledgement is headless. Normal-resource loss, physical SDL,
audible completion and genuine saved-game restart remain unverified. Full
campaign and game/platform parity remain open.

The normal-resource replay passes the first Gold gate, map 2 puzzles, the
map 3 prisoner release, the native map 4 stair, and the map 5 Riddle Room.
The normal-resource run also opens southern Door72 after paid Vi recovery,
collects the third Iron key, crosses the two Timed Solid pads, consumes the
original Solid key and feeds Corn to depleted WUUF. A paid map 6 Vi then
carries the party to map 7; its Solid key and full completion remain open.

## Status table as it stood in December 2026

Original English DM1 input preserves accepted commands in one queue, with
focused raw keyboard and mouse-hold controls. The assisted original-media
DOS 3.4 campaign reaches native Chaos FUSE and authenticated END phase 4;
its resource assists and dummy SDL drivers are recorded separately. The
normal-resource replay reaches map 7 through the original stair with all three
champions alive. Its Solid Key and unassisted ending remain open, as do physical
presentation, audio and broader edition parity.

| Game | Verified scope | Main remaining work |
|---|---|---|
| Dungeon Master | DOS PC34 normal-resource replay crosses the original prisoner and resident Worm routes, map 5 Riddle Room, Arena keys, map 8 chest and Green Gem, and Door98 to reach the native map 9 north stair with all champions alive. A separate assisted Hall-of-Champions replay reaches native Chaos FUSE and authenticated END phase 4. Startup and selected source behavior have focused coverage on other editions. | Progress beyond the map 9 north side branch, full unassisted campaign, physical presentation/audio and edition-wide parity remain open. Savegame work is deferred. [DM1 work](../../TODO-dm1.md), [verified results](../../DONE-dm1.md). |
| Chaos Strikes Back | Bounded Atari ST, Amiga and FM Towns startup/runtime routes using their own original data; selected native viewport, object and actuator behavior. | Complete campaign, rendering, audio and edition-specific gameplay verification. [CSB work](../../TODO-csb.md), [verified results](../../DONE-csb.md). |
| Dungeon Master II: Skullkeep | DOS, Amiga, FM Towns and Macintosh startup plus selected runtime routes; source-backed dungeon and save-data parsing. | Complete live command-panel and magic-map integration, combat and campaign/presentation parity. [DM2 work](../../TODO-dm2.md), [verified results](../../DONE-dm2.md). |
| Dungeon Master Nexus | The original Saturn program is ported to C and runs from your disc image: title, New Game, all 15 levels, champions, inventory, spells, combat, saved games, sound, music and the three films. An assisted automatic player has played every level from its entrance to its exit. | Only level 1 has been played side by side with the original. [Nexus work](../../TODO-nexus.md), [verified results](../../DONE-nexus.md). |
| Theron's Quest | Original US/JP sources and native startup handoffs have focused coverage. Explicit JP CUE and US CloneCD selection and native keyboard bindings are verified. | Strict native replay still stops before interactive dungeon play. Movement, combat, and game-driven save and reload remain open. [Theron work](../../TODO-theron.md), [verified results](../../DONE-theron.md). |

Recent verified DM1 work includes:

- Native direction projections stay coherent for non-North groups, partial
  projectile/door deaths and teleporter rotation. Three new cases and thirteen
  retained controls pass; full native campaign remains under verification.

- Player melee preserves surviving native creature formations after partial
  death, including removal of the last slot. Four focused controls pass.

- Native spell/fire shields and footprints publish and expire their physical
  events, with nine constructed controls for payment, wrap and full-queue
  effects. See [verified scope](../../DONE-dm1.md).

- Native deferred group moves, generator re-enable, surviving-target player
  reactions and poison/antivenin ownership pass five focused targets. Full
  native campaign remains unverified; see [evidence and gaps](dm1_pc34_native_timeline_integration.md).

- An explicit assisted native EVENT-pool run reaches map2 `(1,30,E)` at
  tick6741 with three living champions and a valid native ownership census.
  Original locks, object transport, combat, magic and stairs are checked.
  HP/mana and one stamina refill are logged test assists. Use the profile
  `tests/profiles/dm1_pc34_native_map2_assisted_probe.json` with the existing
  [campaign runner](../../tools/run_assisted_campaign.py). Full native END and
  normal-resource completion remain open.

- English I34E creature melee now follows the original derived-Dexterity/RNG
  hit gate. Reference vectors and four real native C38 fixture cases pass.
  Normal-resource original-media progression reaches Copper/fountain, then
  stops before the first stairs; further map/puzzle checks will use explicit
  temporary assists. Full current native END remains unverified.

- An original English DOS 3.4 native run reaches the first Gold gate with
  normal resources: real Mummy combat/death, original key pickup and lock
  consumption, two living champions at tick 699 and a fault-free native
  capacity 467 endpoint census. This is bounded gameplay, not a full native campaign.
  [Reproduce the first-Gold probe](dm1_pc34_native_probes.md#native-i34e-first-gold-probe).
- The loaded native group validator now accepts the authenticated ACTIVE-slot
  union without raw-byte repair. Two native and eleven existing compact
  controls pass; the same test object fails the baseline. Later constructed
  controls verify core teleporter rotation and World-aware FUSE/PIT with
  GameWon C24 retirement/reuse. Actual M11 Chaos escape and a fresh complete
  original-media native campaign remain unverified; see [verified scope](../../DONE-dm1.md).
- A constructed native C37 move now preserves its sound/XP prefix and stops
  on a full-queue sensor publication failure. One retained test object fails
  on the baseline and passes nine cases with the combined terminal-cut and
  XP corrections. This is component evidence, not a native campaign pass;
  physical rollback and continuation RNG gaps remain open. See
  [verified results](../../DONE-dm1.md) and [remaining work](../../TODO-dm1.md).
- Core native PC34 monster writeback preserves the ACTIVE union across
  admission, updates, map changes and free rows. Eight constructed controls
  pass without manually repairing the admission byte. Default M11 startup
  remains legacy. An opt-in original English I34E NEWGAME probe verifies
  native capacity 467, 15 actual first-map ACTIVE/C37 owners and eight ticks;
  it does not establish dispatched AI or a native campaign. See [the probe
  command](dm1_pc34_native_probes.md#native-i34e-startup-probe) and [remaining work](../../TODO-dm1.md).
- A staged original-PC34 route recruits CHANI/IAIDO/WUUF through mirror input
  and tests Level 9–13 with controlled starting pose/Fire skill and HP/mana
  cheats. It recovers the original Topaz, Emerald and Level12 RA Keys,
  uses the Topaz and Emerald locks and verifies the red button's doors and the
  eight-tick cycle of moving pits. Normal inventory load-sharing then permits
  the live crossing, original Master Key pickup and ordinary Level13 entry.
  It also verifies the Skeleton lock, Magnifier/Eye, original Ruby pickup
  and timed return teleporters before Level12. The joined HoC route below
  now retrieves Winged/Square Keys, completes the Amalgam exchange and reaches the ending with resource assistance.
  See [verified scope](../../DONE-dm1.md).
- The recorded assisted DOS PC34 replay (`e7e2975d2`) runs from Hall of Champions through
  Gem/RA, Snake, Zoooom, Clockwise, Ruby, Topaz, Emerald and the moving pits,
  returns from Level13 through six stairs and retrieves the original Firestaff
  in the Tomb. The original Arena chest and Level13 Skeleton Keys, four RA
  Keys, Ruby and Master are consumed at their actual locks. The route then
  uses Winged/Square Keys and casts Zokathra at the Amalgam to exchange the
  original Firestaff for the original complete Firestaff. The Axe remains
  uniquely carried. Later HP/mana and late-stamina test assists apply; normal
  balance and broader edition/presentation parity remain open. That replay traps Chaos through native Fluxcage/Fuse and completes authenticated END playback. See [verified scope](../../DONE-dm1.md).
- Native PC34 FUSE HNM creation, Chaos escape and physical continuation,
  plus authenticated projectile/creature/explosion type ordering with reciprocal
  C14 event indices. Focused Release and sanitizer controls pass for both
  admitted PC34 editions. The recorded assisted English PC34 replay reached the native ending. See
  [native FUSE scope](f0225_native_escape.md).
- English DOS PC34 source melee at the live command boundary, including
  strength, stamina, luck, weapon identity and creature death/fear ordering.
- Physical projectile and explosion ownership through movement and expiry,
  plus delayed hurt-sound event insertion that preserves projectile owners.
- Edition-specific explosion levitation policies and bounded creature-target
  lookup through long floor-object chains.
- Source-ordered PC34 FUSE updates through timeline, draw, pending sound and
  PIT waits, connected to authenticated native END playback on the earlier
  recorded source snapshot. That SDL dummy replay checks all 900 original END
  frames and queues 43 source PCM cues in Release and ASan/UBSan through the
  shared main-loop player. It does not certify the current native backend's
  complete campaign. Physical presentation/audio and
  original-binary timing parity remain unverified.
  See [ending evidence and limits](f0446_native_runtime_updates.md).

An opt-in PC34 timeline backend now passes constructed tests for physical
projectile dispatch, still-queued impacts during group movement, C25 slot
reuse, C11 timing, group continuation, door/square continuations, pending
teleporter transport, group-death cleanup, source-timed damage graphics,
Vi altar rebirth, fresh Fluxcages, GameWon field retention and input fault/clock
gates. The expanded normal cohort has 59 passes and one original-media skip;
the skipped altar route passes locally with authenticated data. Ten focused
ASan/UBSan checks also pass. Deferred group moves check the original target
blocker before teleporter processing. Ordinary M11 still uses the compact
scheduler. Native startup, moved Fluxcage expiry without GameWon,
custom-dungeon capacity handling and full campaign parity remain open. See
[integration evidence and gaps](dm1_pc34_native_timeline_integration.md).

The current source-sound/reaction correction verifies canonical delayed-thud
priority and party-square door-action sound, native ACTIVE-slot admission and
a bounded blocked-party attack-entry branch. All 37 selected final normal
tests pass; one known compact C37 baseline failure is excluded and remains open. This does
not establish the remaining native AI, ordinary native startup or a fresh full
campaign; see [verified components](../../DONE-dm1.md) and [open work](../../TODO-dm1.md).

Native remote sensor events now use the square scheduler. Focused normal and
sanitizer baseline/candidate controls verify actual group-deletion-triggered
publication, retained C14 ownership and full-queue partial effects. These
constructed components do not establish native startup or campaign parity.

Native group death also stops cleanup after a failed sensor publication and
preserves the source HP/ACTIVE alias at that boundary. Focused normal and
sanitizer components distinguish this from an earlier drop-sound failure;
full native startup, nested sensor fatal paths and campaign parity remain open.

Source-backed off-party movement uses edition-specific timing, bounded
teleporter checks and the original current-group/fluxcage process state.
The combined off-party/moving-explosion snapshot passes 265 selected
registered tests against both Release and sanitizer library cohorts. These
are focused snapshot results, not a full-suite result for every later commit.
Four optional original-save media branches remain unexecuted on the build
host; savegame work is currently deferred. Public test registrations also
pass; see [off-party movement evidence](dm1_offparty_movement_and_session.md).

The subsequent melee-journal fix keeps reported health consistent with actual
raw and decoded creature health after a miss. Its regression reproduces the
error in the Release baseline and passes with the fix in both Release and
ASan/UBSan; actual damage and RNG order are unchanged. See
[melee evidence](dm1_pc34_native_melee.md).

Apple IIGS now renders authentic Hall of Champions D1, D2 and D3 wall
ornaments. Original-media checks compare the visible pixels for D1 center
and side faces and all five D2 and D3 side/front views, including source
shrink sampling, depth-specific palette mapping and transparent pixels.
Eleven available IIGS-tagged checks pass; one optional alcove route is skipped
by its test gate. Full IIGS rendering parity remains open. See
[verified DM1 results](../../DONE-dm1.md).

### DM1 campaign evidence

The public and experimental routes have different verification boundaries:

A local DOS PC34 replay of the current source reaches native Chaos FUSE and
authenticated END from Hall of Champions. It uses explicit HP/mana/stamina
assistance and dummy SDL video/audio. A separate normal-resource replay
reaches map 7 alive after source-paid healing and public floor storage.
Both use unchanged local original media.
See [the test, evidence and limits](dm1_pc34_assisted_full_ending.md).

| Route | Last verified result | Limitation |
|---|---|---|
| Current normal-resource PC34 checkpoint (2026-12-21) | The continuous original-media route enters map 8 through the native stair, spends 160 native REST ticks and finite original-flask Vi, carries the Lightning Bolt scroll, and opens Doors97, 122 and 132 through rendered button input. A later source-paid replay uses the native upper stair and pit, picks up the unique original chest, extracts its Green Gem, and opens Door98. From `(9,9,N)`, one further WUUF Lo Vi heals CHANI and ordinary direct movement reaches the six-plate entry. Public inventory and rendered floor input activate the first three plates with distinct original items `0x2802`, `0x1827` and `0x1810`. Public pickup reuses `0x1827` on the fourth and sixth plates and `0x1810` on the fifth. Public inventory input covers the vacated third plate with original item `0x282a`, then ordinary movement crosses the spent fireball field to `(21,3,E)`, T34720, HP20/19/13, with all three plate items, cover item, chest and Gem uniquely owned. A later source-owned Vi heals CHANI, and a rendered CHANI Lo Ful Ir reaches the northwest corridor `(9,0,W)` at T34787, HP20/19/13, reducing group75 HP195 to 173. A public source-owned Throwing Star then hits for one more native HP at T34792. Public retreat and five native ticks let group75 wander to `(7,1)`; guarded movement reaches `(8,0,W)` at T34807, HP15/19/13, with unique star, chest and Gem. A separate branch reaches the native map9 stair and returns to map8. | The northwest sensor continuation and full normal-resource completion remain unverified. On this machine, the exact normal-resource field-exit profile currently stops at map 3 Teowand before reaching the plates; the later checkpoint has not been reproduced here. See [verified results](../../DONE-dm1.md) and [remaining work](../../TODO-dm1.md). |
| Earlier normal-resource PC34 checkpoint (2026-12-20) | Continuous original-media replay passes map 2 and map 3 west food, kills both generated Door55 Worms by native button input, cures poison with paid potions, and releases the prisoner with an actual Throwing Star. Four resident Worms retain their original HP, possessions, AI owners and source history at map3 `(7,3,S)`, T29049. | The later map 4 handoff is documented in the current checkpoint above. |
| Assisted PC34 map 9 stair (2026-12-21) | Original-media replay reads the map 8 Lightning Bolt scroll through native inventory eye input, waits for the original Pain Rats to vacate Door122's corridor, opens Doors122 and 132 by rendered clicks, then reaches map 9 through the original stair at T32455. | Earlier HP, mana and stamina assists apply. The chest at map8 `(9,7)` remains on the floor; this does not verify its pickup or a normal-resource map 9 route. |
| Assisted PC34 chest route (2026-12-21) | A later original-media replay takes the upper stair and original pit onto the map8 chest, extracts its Green Gem, opens Door98 through its source sensor, activates all six pressure plates, covers the vacated upper plate with an original waterskin, and crosses the fireball corridor. It opens the northwest fake wall and enters its chamber `(1,1,E)` at T32806, with the original Skeleton Key uniquely held by live group74. | Earlier resource assists apply. This is a bounded probe; key acquisition, Door74 and RA Key continuation remain open. |
| Current assisted PC34 ending (2026-12-20) | The original-media Hall-of-Champions replay reaches native Chaos FUSE and authenticated END phase 4 at T66804; the runner exits 0 and checks unchanged media, profile and binary hashes. | Explicit resource assists and dummy SDL video/audio apply. Physical presentation, unassisted completion and remaining editions are unverified. |
| Normal-resource diagnostic (2026-12-12) | Avoids the fatal prisoner stair approach and passes the recovery-counter stop through actual F0331 phases; all three remain alive at map3 T31214. | Still exits 1 when retreat is blocked and an artificial stamina reserve refuses a strike; no map4 handoff or complete normal-resource campaign. See [the diagnostic profile](../testing/campaign_parity_procedure.md#normal-resource-diagnostic-profile). |
| Fresh assisted PC34 campaign (2026-12-12) | Continuous HoC-to-END, native phase4 at T69396; 900 frames, 43 queued sounds, completed and uninterrupted. Exit 0; process reaped. | Explicit resource assists; dummy-driver transport. Normal resources, physical presentation/audio, manual UX and remaining editions are unverified. |
| Earlier APPROACH component snapshot | The source F0228 target-direction call is restored; 2,915 behavior assertions pass in Release and with the behavior/helper translation unit instrumented by ASan/UBSan. | Recovery and live route selection pass Creature Cavern, Gem and Ra pickup with HP53/68/40. Time's food ownership check passes; its northern Trolin lure then loses IAIDO at map2 `(18,2,E)`, T24275, HP53/0/40. Later maps and the natural ending need revalidation. See [evidence](approach_target_rng.md). |
| Preceding native F0266 snapshot (`5055d1499e`) | Completes Time, Teowand with native Ghost C25 death, western food, Door55 crushing, prisoner release and native map4 arrival at T27154 with HP53/41/40 and no poison. All four released Worms, 12 new-map active groups and 26 retained-item owners pass the entry census. | The Bow shortcut returns to map3 and stops at `(5,10,E)`, T27214, behind Worm33 at `(6,10)`. Bow, Mirror, map5, full campaign and natural ending remain open. See [current evidence](prisoner_antivenin_native_campaign.md). |
| Earlier native event-order snapshot (`9cfbb81ce`) | Completes Creature Cavern, Gem, Ra, Time's fourth Gold, map3 arrival, first supplies and first Gold/gate. | Stopped at a blocked southern Worm approach at T24650, map3 `(9,28,N)`, HP53/64/40. This predates the F0266 source-impact correction. See [route evidence](time_eastern_lure_campaign.md). |
| Earlier public integrated PC34 snapshot | Uses real input to lure the Trolins, recover the fourth Gold, enter map 3, reach Teowand and western food, and release the prisoner with source-owned food and monster lifetimes. | Predates the native event-order correction. Made actual Worm contact and completed the northern lure, then stopped at tick 26492 at `(4,6,E)` behind other living Worms. This does not verify the current runtime. |
| Staged PC34 Level 9–13 route | Original mirror recruitment of CHANI/IAIDO/WUUF, both Keys of B, Skeleton Key, Magnifier, Clockwise, Cross Key, Ruby Key, Topaz and Emerald keys and locks, Level12 RA alcove pickup, green toggle, moving-pit controls/crossing, original Master Key and ordinary Level13 entry. | Controlled map8 starting pose/Fire skill, HP/mana refills and earlier conditional group125 cleanup apply. This staged variant uses a controlled start. The joined HoC route is recorded below; return to Firestaff and ending remain open. See [verified results](../../DONE-dm1.md) and [remaining work](../../TODO-dm1.md). |
| Earlier assisted PC34 staff-return checkpoint | Completes the continuous Ruby/Topaz/Emerald and Tomb route, retrieves Firestaff and Winged Key, then returns down six stairs and enters Level14 through map12 `(3,10)`. The Winged Key is consumed at its original C004 and fake wall `(2,9)` opens. The Square Key opens its door, and a genuine Zokathra cast permits the Amalgam exchange. The possession trap and original up-stair then return to map12 `(6,11,d3)`, tick74882; complete Firestaff `0x1450` and Axe `0x141e` are uniquely carried, with base Firestaff `0x1467` on the wall. | Later HP/mana and late-stamina refills apply. Lord Chaos, Fluxcage/Fuse, ending, normal resource balance and remaining edition parity remain open. See [verified results](../../DONE-dm1.md). |
| Earlier natural PC34 scroll checkpoint | Reaches map7 and opens the Solid-key door, then arrives on map8 `(12,26,d2)` at T31218. Natural Lo Vi recovery raises CHANI to 18 HP. It crosses the fake wall `(8,30)`, opens Door97 from its real D1C button, crosses to `(10,23)`, and picks up, reads through the held inventory eye, and stores the original scroll `0x9c0d` with text `LIGHTNING BOLT / OH KATH RA.` The replay exits 0. | CHANI/IAIDO/WUUF have Air skill `4/1/1` and mana `10/8/22`; Lo-power Lightning needs Air 5 and 17 mana, so no cast or Ruster damage is verified. The eastern Door133, gem/pit sequence, map9–14 and ending remain open. Save/audio/presentation parity remain open. Original PC34 DOS data is read locally from the v34 ZIP. See [current campaign evidence](dm1_pc34_private_map5_campaign.md). |
| Earlier private native-runtime experiment | Defeats the real map-4 Swamp Slime, solves the Riddle Room and recovers the northern grave’s second Iron key. A later source floor-row fix allows the actual paid Fireball that previously failed to link. | v21 stopped at tick 31555 at `(19,20,W)`, HP53/93/49, with a live Eye blocking the southern-grave approach. This frozen run predates the current working-branch route. |
| Historical public-input replay (`893516026`) | Reached map 5 after the Riddle Room, three Iron Key locks and the timed Solid Key/Corn route. | This older result does not verify the current runtime. |

See the [public Time route and source food evidence](dm1_pc34_public_time_and_worm_food.md).

The PC34 transactional floor-row fix reclaims emptied creature squares instead
of exhausting the fixed object table; rejected moves retain their original
owner and cell bits. See the [verification scope](dm1_pc34_floor_row_compaction.md).

The earlier Hall-of-Champions-start replay exits 0 on the Chaos level at map12
`(6,11,d3)`, tick74882. After the Amalgam, it verifies the complete-staff
possession trap, defeats the original Red Dragon and returns by the original
up-stair. Complete Firestaff `0x1450` and Axe `0x141e` remain uniquely
carried; base Firestaff `0x1467` remains on the Amalgam wall. Later HP/mana
and late-stamina test assists apply. Lord Chaos, Fluxcage/Fuse and the ending
remain open.
Earlier private v21 results and the older scroll checkpoint are documented in
[campaign experiment evidence](dm1_pc34_private_map5_campaign.md).
The preceding arithmetic regression is documented in
[map-edge evidence](dm1_ornament_coordinate_ub.md).

The earlier wrong portal sound came from generic creature movement cues
bypassing the original source-map and distance checks. English DOS PC34
movement requests now use the actual M11 pending-sound owner, preserving
immediate-versus-pending order and source Sound Blaster byte attenuation
before host resampling. Focused Release and ASan/UBSan tests cover ownership,
phase ordering, long teleporter chains and SDL dummy transport. Local
original-data checks cover all 35 sound events at five source volumes.
This does not establish physical audio or all-PC-device parity; see
[source movement audio evidence](dm1_pc34_source_movement_audio.md).
Campaign survival, remaining creature AI, native event-queue integration and
the complete FUSE-to-ending handoff remain priorities; see
[DM1 TODO](../../TODO-dm1.md). The historical map-5 receipt above does not establish
that the current campaign passes.

The five-game launcher has authentic-media keyboard/mouse selection and
handoff checks. Headless SDL/CLI checks establish only their stated scope;
physical input, display and audio require separate verification. Detailed
platform boundaries and reference-capture evidence are in
[Platform status](../PLATFORM_STATUS.md),
[Project status](../PROJECT_STATUS.md) and each game's TODO/DONE records.
