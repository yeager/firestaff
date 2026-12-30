# Firestaff

Firestaff is a clean-room engine for the Dungeon Master games. It reads the
original files you own, identifies each edition by its content hash and keeps
that data separate from the program.
Native English DM1 tests cover Luck during monster attacks, Giggler theft,
inventory effects, projectile-pool reclamation and source hand/payment order.
The reclamation tests cover constructed native and paid-caller cases. A
continuous original-media DOS 3.4 replay with normal resources now crosses
the Riddle Room, the timed Solid Key route and the native map 6 stair. Public
storage of three original Boulders preserves a live map 7 arrival. The full
normal-resource campaign remains open.
In a separate resource-assisted replay, ordinary input now carries the same
recruited party through the map 8 west doors and original stair into map 9.

Firestaff has bounded native routes for Dungeon Master, Chaos Strikes Back,
Dungeon Master II: Skullkeep and Theron's Quest using verified original media.
Nexus is available in the launcher and has Saturn data and asset support, but
does not yet reach playable gameplay through Firestaff. Coverage is deliberately
conservative: a route is available only when the selected edition has a
verified native handoff. Full campaign, save and visual parity remain active work for all five games.

[![CI](https://github.com/yeager/firestaff/actions/workflows/verify.yml/badge.svg)](https://github.com/yeager/firestaff/actions/workflows/verify.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

<p align="center">
  <img src="assets/branding/firestaff-logo.png" alt="Firestaff logo" width="360">
</p>

## Quick start

1. Install CMake, a C11 compiler, SDL3 and SDL3_ttf, then follow [Running Firestaff](#running-firestaff).
2. Put matching original game files under `~/.firestaff/data/`, or select
   another directory with `--data-dir`. See [Your game data](#your-game-data).
3. Scan the data, then open the launcher:

   ```bash
   ./build/firestaff --scan-data --data-dir "$HOME/.firestaff/data"
   ./build/firestaff --menu --data-dir "$HOME/.firestaff/data"
   ```

Start with the edition-specific status below before choosing a campaign.
A current local DOS PC34 DM1 replay reaches authenticated END from Hall of
Champions with explicit HP/mana/stamina test assists. The normal-resource
replay reaches map 7 alive. Full parity remains open. Other
campaigns remain bounded routes. Original game files are required; a BIOS or
emulator is not.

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

## Current status

Original English DM1 input preserves accepted commands in one queue, with
focused raw keyboard and mouse-hold controls. The assisted original-media
DOS 3.4 campaign reaches native Chaos FUSE and authenticated END phase 4;
its resource assists and dummy SDL drivers are recorded separately. The
normal-resource replay reaches map 7 through the original stair with all three
champions alive. Its Solid Key and unassisted ending remain open, as do physical
presentation, audio and broader edition parity.

| Game | Verified scope | Main remaining work |
|---|---|---|
| Dungeon Master | DOS PC34 normal-resource replay crosses the original prisoner and resident Worm routes, map 5 Riddle Room, Arena keys, map 8 chest and Green Gem, and Door98 to reach the native map 9 north stair with all champions alive. A separate assisted Hall-of-Champions replay reaches native Chaos FUSE and authenticated END phase 4. Startup and selected source behavior have focused coverage on other editions. | Progress beyond the map 9 north side branch, full unassisted campaign, physical presentation/audio and edition-wide parity remain open. Savegame work is deferred. [DM1 work](TODO-dm1.md), [verified results](DONE-dm1.md). |
| Chaos Strikes Back | Bounded Atari ST, Amiga and FM Towns startup/runtime routes using their own original data; selected native viewport, object and actuator behavior. | Complete campaign, rendering, audio and edition-specific gameplay verification. [CSB work](TODO-csb.md), [verified results](DONE-csb.md). |
| Dungeon Master II: Skullkeep | DOS, Amiga, FM Towns and Macintosh startup plus selected runtime routes; source-backed dungeon and save-data parsing. | Complete live command-panel and magic-map integration, combat and campaign/presentation parity. [DM2 work](TODO-dm2.md), [verified results](DONE-dm2.md). |
| Dungeon Master Nexus | Saturn disc/resource parsing and source-traced bounded title, Continue, saved-state and VDP scene projections. | Playable New Game/Continue dungeon handoff and full scene/gameplay rendering remain gated. [Nexus work](TODO-nexus.md), [verified results](DONE-nexus.md). |
| Theron's Quest | Original US/JP sources and native startup handoffs have focused coverage. Explicit JP CUE and US CloneCD selection and native keyboard bindings are verified. | Strict native replay still stops before interactive dungeon play. Movement, combat, and game-driven save and reload remain open. [Theron work](TODO-theron.md), [verified results](DONE-theron.md). |

Recent verified DM1 work includes:

- Native direction projections stay coherent for non-North groups, partial
  projectile/door deaths and teleporter rotation. Three new cases and thirteen
  retained controls pass; full native campaign remains under verification.

- Player melee preserves surviving native creature formations after partial
  death, including removal of the last slot. Four focused controls pass.

- Native spell/fire shields and footprints publish and expire their physical
  events, with nine constructed controls for payment, wrap and full-queue
  effects. See [verified scope](DONE-dm1.md).

- Native deferred group moves, generator re-enable, surviving-target player
  reactions and poison/antivenin ownership pass five focused targets. Full
  native campaign remains unverified; see [evidence and gaps](docs/dm1/dm1_pc34_native_timeline_integration.md).

- An explicit assisted native EVENT-pool run reaches map2 `(1,30,E)` at
  tick6741 with three living champions and a valid native ownership census.
  Original locks, object transport, combat, magic and stairs are checked.
  HP/mana and one stamina refill are logged test assists. Use the profile
  `tests/profiles/dm1_pc34_native_map2_assisted_probe.json` with the existing
  [campaign runner](tools/run_assisted_campaign.py). Full native END and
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
  [Reproduce the first-Gold probe](#native-i34e-first-gold-probe).
- The loaded native group validator now accepts the authenticated ACTIVE-slot
  union without raw-byte repair. Two native and eleven existing compact
  controls pass; the same test object fails the baseline. Later constructed
  controls verify core teleporter rotation and World-aware FUSE/PIT with
  GameWon C24 retirement/reuse. Actual M11 Chaos escape and a fresh complete
  original-media native campaign remain unverified; see [verified scope](DONE-dm1.md).
- A constructed native C37 move now preserves its sound/XP prefix and stops
  on a full-queue sensor publication failure. One retained test object fails
  on the baseline and passes nine cases with the combined terminal-cut and
  XP corrections. This is component evidence, not a native campaign pass;
  physical rollback and continuation RNG gaps remain open. See
  [verified results](DONE-dm1.md) and [remaining work](TODO-dm1.md).
- Core native PC34 monster writeback preserves the ACTIVE union across
  admission, updates, map changes and free rows. Eight constructed controls
  pass without manually repairing the admission byte. Default M11 startup
  remains legacy. An opt-in original English I34E NEWGAME probe verifies
  native capacity 467, 15 actual first-map ACTIVE/C37 owners and eight ticks;
  it does not establish dispatched AI or a native campaign. See [the probe
  command](#native-i34e-startup-probe) and [remaining work](TODO-dm1.md).
- A staged original-PC34 route recruits CHANI/IAIDO/WUUF through mirror input
  and tests Level 9–13 with controlled starting pose/Fire skill and HP/mana
  cheats. It recovers the original Topaz, Emerald and Level12 RA Keys,
  uses the Topaz and Emerald locks and verifies the red button's doors and the
  eight-tick cycle of moving pits. Normal inventory load-sharing then permits
  the live crossing, original Master Key pickup and ordinary Level13 entry.
  It also verifies the Skeleton lock, Magnifier/Eye, original Ruby pickup
  and timed return teleporters before Level12. The joined HoC route below
  now retrieves Winged/Square Keys, completes the Amalgam exchange and reaches the ending with resource assistance.
  See [verified scope](DONE-dm1.md).
- The recorded assisted DOS PC34 replay (`e7e2975d2`) runs from Hall of Champions through
  Gem/RA, Snake, Zoooom, Clockwise, Ruby, Topaz, Emerald and the moving pits,
  returns from Level13 through six stairs and retrieves the original Firestaff
  in the Tomb. The original Arena chest and Level13 Skeleton Keys, four RA
  Keys, Ruby and Master are consumed at their actual locks. The route then
  uses Winged/Square Keys and casts Zokathra at the Amalgam to exchange the
  original Firestaff for the original complete Firestaff. The Axe remains
  uniquely carried. Later HP/mana and late-stamina test assists apply; normal
  balance and broader edition/presentation parity remain open. That replay traps Chaos through native Fluxcage/Fuse and completes authenticated END playback. See [verified scope](DONE-dm1.md).
- Native PC34 FUSE HNM creation, Chaos escape and physical continuation,
  plus authenticated projectile/creature/explosion type ordering with reciprocal
  C14 event indices. Focused Release and sanitizer controls pass for both
  admitted PC34 editions. The recorded assisted English PC34 replay reached the native ending. See
  [native FUSE scope](docs/dm1/f0225_native_escape.md).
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
  See [ending evidence and limits](docs/dm1/f0446_native_runtime_updates.md).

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
[integration evidence and gaps](docs/dm1/dm1_pc34_native_timeline_integration.md).

The current source-sound/reaction correction verifies canonical delayed-thud
priority and party-square door-action sound, native ACTIVE-slot admission and
a bounded blocked-party attack-entry branch. All 37 selected final normal
tests pass; one known compact C37 baseline failure is excluded and remains open. This does
not establish the remaining native AI, ordinary native startup or a fresh full
campaign; see [verified components](DONE-dm1.md) and [open work](TODO-dm1.md).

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
pass; see [off-party movement evidence](docs/dm1/dm1_offparty_movement_and_session.md).

The subsequent melee-journal fix keeps reported health consistent with actual
raw and decoded creature health after a miss. Its regression reproduces the
error in the Release baseline and passes with the fix in both Release and
ASan/UBSan; actual damage and RNG order are unchanged. See
[melee evidence](docs/dm1/dm1_pc34_native_melee.md).

Apple IIGS now renders authentic Hall of Champions D1, D2 and D3 wall
ornaments. Original-media checks compare the visible pixels for D1 center
and side faces and all five D2 and D3 side/front views, including source
shrink sampling, depth-specific palette mapping and transparent pixels.
Eleven available IIGS-tagged checks pass; one optional alcove route is skipped
by its test gate. Full IIGS rendering parity remains open. See
[verified DM1 results](DONE-dm1.md).

### DM1 campaign evidence

The public and experimental routes have different verification boundaries:

A local DOS PC34 replay of the current source reaches native Chaos FUSE and
authenticated END from Hall of Champions. It uses explicit HP/mana/stamina
assistance and dummy SDL video/audio. A separate normal-resource replay
reaches map 7 alive after source-paid healing and public floor storage.
Both use unchanged local original media.
See [the test, evidence and limits](docs/dm1/dm1_pc34_assisted_full_ending.md).

| Route | Last verified result | Limitation |
|---|---|---|
| Current normal-resource PC34 checkpoint (2026-12-21) | The continuous original-media route enters map 8 through the native stair, spends 160 native REST ticks and finite original-flask Vi, carries the Lightning Bolt scroll, and opens Doors97, 122 and 132 through rendered button input. A later source-paid replay uses the native upper stair and pit, picks up the unique original chest, extracts its Green Gem, and opens Door98. From `(9,9,N)`, one further WUUF Lo Vi heals CHANI and ordinary direct movement reaches the six-plate entry. Public inventory and rendered floor input activate the first three plates with distinct original items `0x2802`, `0x1827` and `0x1810`. Public pickup reuses `0x1827` on the fourth and sixth plates and `0x1810` on the fifth. Public inventory input covers the vacated third plate with original item `0x282a`, then ordinary movement crosses the spent fireball field to `(21,3,E)`, T34720, HP20/19/13, with all three plate items, cover item, chest and Gem uniquely owned. A later source-owned Vi heals CHANI, and a rendered CHANI Lo Ful Ir reaches the northwest corridor `(9,0,W)` at T34787, HP20/19/13, reducing group75 HP195 to 173. A public source-owned Throwing Star then hits for one more native HP at T34792. Public retreat and five native ticks let group75 wander to `(7,1)`; guarded movement reaches `(8,0,W)` at T34807, HP15/19/13, with unique star, chest and Gem. A separate branch reaches the native map9 stair and returns to map8. | The northwest sensor continuation and full normal-resource completion remain unverified. On this machine, the exact normal-resource field-exit profile currently stops at map 3 Teowand before reaching the plates; the later checkpoint has not been reproduced here. See [verified results](DONE-dm1.md) and [remaining work](TODO-dm1.md). |
| Earlier normal-resource PC34 checkpoint (2026-12-20) | Continuous original-media replay passes map 2 and map 3 west food, kills both generated Door55 Worms by native button input, cures poison with paid potions, and releases the prisoner with an actual Throwing Star. Four resident Worms retain their original HP, possessions, AI owners and source history at map3 `(7,3,S)`, T29049. | The later map 4 handoff is documented in the current checkpoint above. |
| Assisted PC34 map 9 stair (2026-12-21) | Original-media replay reads the map 8 Lightning Bolt scroll through native inventory eye input, waits for the original Pain Rats to vacate Door122's corridor, opens Doors122 and 132 by rendered clicks, then reaches map 9 through the original stair at T32455. | Earlier HP, mana and stamina assists apply. The chest at map8 `(9,7)` remains on the floor; this does not verify its pickup or a normal-resource map 9 route. |
| Assisted PC34 chest route (2026-12-21) | A later original-media replay takes the upper stair and original pit onto the map8 chest, extracts its Green Gem, opens Door98 through its source sensor, activates all six pressure plates, covers the vacated upper plate with an original waterskin, and crosses the fireball corridor. It opens the northwest fake wall and enters its chamber `(1,1,E)` at T32806, with the original Skeleton Key uniquely held by live group74. | Earlier resource assists apply. This is a bounded probe; key acquisition, Door74 and RA Key continuation remain open. |
| Current assisted PC34 ending (2026-12-20) | The original-media Hall-of-Champions replay reaches native Chaos FUSE and authenticated END phase 4 at T66804; the runner exits 0 and checks unchanged media, profile and binary hashes. | Explicit resource assists and dummy SDL video/audio apply. Physical presentation, unassisted completion and remaining editions are unverified. |
| Normal-resource diagnostic (2026-12-12) | Avoids the fatal prisoner stair approach and passes the recovery-counter stop through actual F0331 phases; all three remain alive at map3 T31214. | Still exits 1 when retreat is blocked and an artificial stamina reserve refuses a strike; no map4 handoff or complete normal-resource campaign. See [the diagnostic profile](docs/testing/campaign_parity_procedure.md#normal-resource-diagnostic-profile). |
| Fresh assisted PC34 campaign (2026-12-12) | Continuous HoC-to-END, native phase4 at T69396; 900 frames, 43 queued sounds, completed and uninterrupted. Exit 0; process reaped. | Explicit resource assists; dummy-driver transport. Normal resources, physical presentation/audio, manual UX and remaining editions are unverified. |
| Earlier APPROACH component snapshot | The source F0228 target-direction call is restored; 2,915 behavior assertions pass in Release and with the behavior/helper translation unit instrumented by ASan/UBSan. | Recovery and live route selection pass Creature Cavern, Gem and Ra pickup with HP53/68/40. Time's food ownership check passes; its northern Trolin lure then loses IAIDO at map2 `(18,2,E)`, T24275, HP53/0/40. Later maps and the natural ending need revalidation. See [evidence](docs/dm1/approach_target_rng.md). |
| Preceding native F0266 snapshot (`5055d1499e`) | Completes Time, Teowand with native Ghost C25 death, western food, Door55 crushing, prisoner release and native map4 arrival at T27154 with HP53/41/40 and no poison. All four released Worms, 12 new-map active groups and 26 retained-item owners pass the entry census. | The Bow shortcut returns to map3 and stops at `(5,10,E)`, T27214, behind Worm33 at `(6,10)`. Bow, Mirror, map5, full campaign and natural ending remain open. See [current evidence](docs/dm1/prisoner_antivenin_native_campaign.md). |
| Earlier native event-order snapshot (`9cfbb81ce`) | Completes Creature Cavern, Gem, Ra, Time's fourth Gold, map3 arrival, first supplies and first Gold/gate. | Stopped at a blocked southern Worm approach at T24650, map3 `(9,28,N)`, HP53/64/40. This predates the F0266 source-impact correction. See [route evidence](docs/dm1/time_eastern_lure_campaign.md). |
| Earlier public integrated PC34 snapshot | Uses real input to lure the Trolins, recover the fourth Gold, enter map 3, reach Teowand and western food, and release the prisoner with source-owned food and monster lifetimes. | Predates the native event-order correction. Made actual Worm contact and completed the northern lure, then stopped at tick 26492 at `(4,6,E)` behind other living Worms. This does not verify the current runtime. |
| Staged PC34 Level 9–13 route | Original mirror recruitment of CHANI/IAIDO/WUUF, both Keys of B, Skeleton Key, Magnifier, Clockwise, Cross Key, Ruby Key, Topaz and Emerald keys and locks, Level12 RA alcove pickup, green toggle, moving-pit controls/crossing, original Master Key and ordinary Level13 entry. | Controlled map8 starting pose/Fire skill, HP/mana refills and earlier conditional group125 cleanup apply. This staged variant uses a controlled start. The joined HoC route is recorded below; return to Firestaff and ending remain open. See [verified results](DONE-dm1.md) and [remaining work](TODO-dm1.md). |
| Earlier assisted PC34 staff-return checkpoint | Completes the continuous Ruby/Topaz/Emerald and Tomb route, retrieves Firestaff and Winged Key, then returns down six stairs and enters Level14 through map12 `(3,10)`. The Winged Key is consumed at its original C004 and fake wall `(2,9)` opens. The Square Key opens its door, and a genuine Zokathra cast permits the Amalgam exchange. The possession trap and original up-stair then return to map12 `(6,11,d3)`, tick74882; complete Firestaff `0x1450` and Axe `0x141e` are uniquely carried, with base Firestaff `0x1467` on the wall. | Later HP/mana and late-stamina refills apply. Lord Chaos, Fluxcage/Fuse, ending, normal resource balance and remaining edition parity remain open. See [verified results](DONE-dm1.md). |
| Earlier natural PC34 scroll checkpoint | Reaches map7 and opens the Solid-key door, then arrives on map8 `(12,26,d2)` at T31218. Natural Lo Vi recovery raises CHANI to 18 HP. It crosses the fake wall `(8,30)`, opens Door97 from its real D1C button, crosses to `(10,23)`, and picks up, reads through the held inventory eye, and stores the original scroll `0x9c0d` with text `LIGHTNING BOLT / OH KATH RA.` The replay exits 0. | CHANI/IAIDO/WUUF have Air skill `4/1/1` and mana `10/8/22`; Lo-power Lightning needs Air 5 and 17 mana, so no cast or Ruster damage is verified. The eastern Door133, gem/pit sequence, map9–14 and ending remain open. Save/audio/presentation parity remain open. Original PC34 DOS data is read locally from the v34 ZIP. See [current campaign evidence](docs/dm1/dm1_pc34_private_map5_campaign.md). |
| Earlier private native-runtime experiment | Defeats the real map-4 Swamp Slime, solves the Riddle Room and recovers the northern grave’s second Iron key. A later source floor-row fix allows the actual paid Fireball that previously failed to link. | v21 stopped at tick 31555 at `(19,20,W)`, HP53/93/49, with a live Eye blocking the southern-grave approach. This frozen run predates the current working-branch route. |
| Historical public-input replay (`893516026`) | Reached map 5 after the Riddle Room, three Iron Key locks and the timed Solid Key/Corn route. | This older result does not verify the current runtime. |

See the [public Time route and source food evidence](docs/dm1/dm1_pc34_public_time_and_worm_food.md).

The PC34 transactional floor-row fix reclaims emptied creature squares instead
of exhausting the fixed object table; rejected moves retain their original
owner and cell bits. See the [verification scope](docs/dm1/dm1_pc34_floor_row_compaction.md).

The earlier Hall-of-Champions-start replay exits 0 on the Chaos level at map12
`(6,11,d3)`, tick74882. After the Amalgam, it verifies the complete-staff
possession trap, defeats the original Red Dragon and returns by the original
up-stair. Complete Firestaff `0x1450` and Axe `0x141e` remain uniquely
carried; base Firestaff `0x1467` remains on the Amalgam wall. Later HP/mana
and late-stamina test assists apply. Lord Chaos, Fluxcage/Fuse and the ending
remain open.
Earlier private v21 results and the older scroll checkpoint are documented in
[campaign experiment evidence](docs/dm1/dm1_pc34_private_map5_campaign.md).
The preceding arithmetic regression is documented in
[map-edge evidence](docs/dm1/dm1_ornament_coordinate_ub.md).

The earlier wrong portal sound came from generic creature movement cues
bypassing the original source-map and distance checks. English DOS PC34
movement requests now use the actual M11 pending-sound owner, preserving
immediate-versus-pending order and source Sound Blaster byte attenuation
before host resampling. Focused Release and ASan/UBSan tests cover ownership,
phase ordering, long teleporter chains and SDL dummy transport. Local
original-data checks cover all 35 sound events at five source volumes.
This does not establish physical audio or all-PC-device parity; see
[source movement audio evidence](docs/dm1/dm1_pc34_source_movement_audio.md).
Campaign survival, remaining creature AI, native event-queue integration and
the complete FUSE-to-ending handoff remain priorities; see
[DM1 TODO](TODO-dm1.md). The historical map-5 receipt above does not establish
that the current campaign passes.

The five-game launcher has authentic-media keyboard/mouse selection and
handoff checks. Headless SDL/CLI checks establish only their stated scope;
physical input, display and audio require separate verification. Detailed
platform boundaries and reference-capture evidence are in
[Platform status](docs/PLATFORM_STATUS.md),
[Project status](docs/PROJECT_STATUS.md) and each game's TODO/DONE records.

### Native I34E startup probe

This opt-in test uses the existing campaign executable but exits after genuine
Hall recruitment, first-map admission and eight real ticks. It authenticates
the original English DOS 3.4 owners, selects native capacity 467 before event
production, and checks physical/raw/ACTIVE/event ownership. It does not run
combat or END. Default startup remains unchanged; custom data, capacity 2916
and other editions are outside this result.

```sh
python3 tools/run_assisted_campaign.py \
  --binary build/test_m11_dm1_pc34_campaign_first_key_real \
  --profile tests/profiles/dm1_pc34_native_first_map_probe.json \
  --archive "$HOME/.firestaff/data/dm1/Dungeon-Master_DOS_EN_Version-34.zip" \
  --workdir .codex-scratch/native-first-map --timeout 120
```

The runner supplies both explicit profile flags after removing inherited
Firestaff flags, uses dummy SDL drivers, and reaps its child. Missing original
media skips with 77. The recorded Linux run passes in 6.364 s; the C37 count
stays at 15 through all eight ticks. Event identity and AI dispatch were not tracked.

### Native I34E first-Gold probe

This separate profile runs real Hall recruitment, action-menu Mummy combat,
original key/lock interaction and first Gold gate passage with normal resources.
The recorded run ends at tick 699, map1 `(1,3,S)`, with two living champions,
fourteen physical/raw/ACTIVE owners, fourteen validated C37 rows, capacity
467 and no native fault.

```sh
python3 tools/run_assisted_campaign.py \
  --binary build/test_m11_dm1_pc34_campaign_first_key_real \
  --profile tests/profiles/dm1_pc34_native_first_key_probe.json \
  --archive "$HOME/.firestaff/data/dm1/Dungeon-Master_DOS_EN_Version-34.zip" \
  --workdir .codex-scratch/native-first-gold --timeout 120
```

The four-key profile disables resource assistance. The runner clears inherited
Firestaff flags, uses dummy SDL and reaps its child; missing original media
skips with 77. The recorded run exits 0 in 17.15926949 seconds using retained
runtime archives. This does not establish a full native campaign, normal-resource
game completion, a full rebuild or physical display/audio behavior. Later full-route
readers still need native slot/union adaptation. [Scope and remaining work](TODO-dm1.md).

### Language selection

Firestaff offers 20 interface languages: English, Swedish, German, French,
Spanish, Italian, Portuguese, Dutch, Polish, Czech, Russian, Japanese,
Korean, Simplified Chinese, Danish, Norwegian, Finnish, Hungarian, Turkish
and Indonesian. **Auto** uses the system language when it is supported and
otherwise uses English. A language chosen in the start menu or with
`--lang <code>` takes precedence over Auto.

For the Japanese FM Towns edition of DM2, Firestaff keeps the original Towns
disc as the only game-data owner. A built-in, GDAT-keyed bridge maps the
disc's authenticated text records to canonical English gettext entries, so no
PC-English `GRAPHICS.DAT` is required at runtime. The selected catalog then
applies the chosen supported language, including Swedish. Catalog completeness
is checked in CI; an unavailable or invalid catalog falls back to canonical
English rather than to text from another edition. See
[translation status](po/README.md) for the generated per-language coverage.

Focused real-media checks and their current boundaries are documented in
[TODO-dm2.md](TODO-dm2.md), [DONE-dm2.md](DONE-dm2.md),
[DM2 platform variants](docs/dm2/dm2_variants_platform.md)
and the [DM2 FM Towns wiki guide](docs/wiki/DM2-FMTowns-Guide.md).

### Theron's Quest runtime boundary

The native runtime and emulator reference captures are tracked separately.
Original JP reference input and position observations support bounded source
checks. Strict native JP and US replays reach the selected slot path and
still stop before interactive dungeon play. A game-driven save and reload
remain unverified. See [native launch status](docs/theron-native-launch.md),
[capture readiness](docs/theron/THERON_CAPTURE_READINESS.md), and
[input notes](docs/theron/theron_input.md).

## Chaos Strikes Back editions

Firestaff recognises original CSB editions by hash rather than by their folder
names. The scanner currently covers the following families when the required
matching data is present:

| Original family | What Firestaff does with it today |
|---|---|
| Amiga 3.1 and 3.5 | Default CSB route when a verified native program handoff is available. Native startup, entrance, supported HUD and viewport material use the Amiga data path. |
| Atari ST 2.0 and 2.1 | Native media uses its own animation, runtime, HUD and supported viewport-material routes. |
| FM Towns English and Japanese | Native CD installations use their version-specific Towns packages for the supported title, Game and Utility routes. |
| PC-9801 Japanese 3.1 | Not supported. The media is retained only as preservation reference and cannot select a data, startup, gameplay or input route. |
| X68000 Japanese 3.1 | Not supported. The media is retained only as preservation reference and does not select a data, startup or gameplay route. |

Recognition is deliberately separate from a playability claim. A recognised
edition has passed the data gate; it does not imply that every screen, save
format or gameplay path has reached parity. Firestaff keeps each edition on
its own data path and never borrows files from another release to make a route
appear to work.

### CSBWin legacy saves

A complete original-named legacy CSBWin slot can resume with matching Atari
ST 2.0/2.1 `GRAPHICS.DAT` and `DUNGEON.DAT`, from both the launcher and CLI:

```bash
firestaff --game csb --data-dir /path/to/CSB --save /path/to/CSBGAME2.DAT
```

The loader validates the full save body and source provenance before starting.
It does not treat an arbitrary 512-byte header, renamed copy, compact roster,
or `DMSAVE.*` file as a CSB resume. Extended Features/DSA saves remain
fail-closed pending authenticated real-save coverage; its behavior is
source-locked against CSBWin reference code and does not create a CSBWin game
route.

## Your game data

No game data is included. Keep your legally owned files in any directory and
tell Firestaff where to look. It searches recursively and can inspect supported
loose files, ZIP archives and disc-image containers without relying on
filenames. Archives that need an external command-line tool are skipped by
default. To allow an installed `7zz`, `7z`, or `bsdtar` to inspect them, pass
`--enable-external-archive-tools` to the scan or game-launch command. The
scan output identifies archive candidates it skipped. See [game-data setup](docs/DATA_SETUP.md)
for details.

For the DAT-based games, `GRAPHICS.DAT` and `DUNGEON.DAT` must come from the
same original edition. The launcher rejects incomplete or mismatched pairs.
Optional title, animation, music and save files stay useful when they belong
to the same edition, but they do not replace the required game data.

Suggested layout:

```
~/.firestaff/data/
  dm1/
  csb/
  dm2/
  nexus/
  theron/
```

Use the launcher setting or `--data-dir` to select another root, then inspect
what was recognised:

```bash
firestaff --scan-data
firestaff --data-dir /path/to/games --scan-data
```

See [game-data setup](docs/DATA_SETUP.md) for the accepted media and the role
of optional files for each game. The [game-data format reference](docs/GAME_DATA_FORMATS.md)
explains the verified containers, record families and save boundaries.

Firestaff never requires, searches for, reads, or bundles a BIOS, firmware,
System Card, or external emulator. The only runtime input is your legally
obtained game data in the local data directory; repository CI enforces this
boundary.

The reproducible source dependency inventory is available as
[`sbom/firestaff.spdx.json`](sbom/firestaff.spdx.json) (SPDX 2.3). It excludes
game media and every user-local input.

## Included tools

Firestaff also ships desktop tools for working with files you own. They are
optional and never run while playing a game.

| Tool | Purpose | Documentation |
|---|---|---|
| Firestaff Artpack Studio | Creates and validates Modern-mode artpacks without modifying original game media. | [Artpack Studio guide](docs/shared/artpack_studio.md) |
| Firestaff Dungeon Studio | Views and edits supported dungeon data, with a built-in screenshot option for documentation and review. | [Dungeon Studio source](scripts/firestaff_dungeon_studio.py) |
| Firestaff Savegame Editor | Inspects and edits supported save files; always keep a backup of an original save. | [Savegame Editor source](scripts/firestaff_savegame_editor.py) |

The desktop bundles build translations from their `.po` source catalogs during
packaging. Generated `.mo` files are not stored in the source tree.

## Running Firestaff

Build from source when a suitable package is not available:

```bash
git clone https://github.com/yeager/firestaff.git
cd firestaff
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=OFF
cmake --build build --target firestaff --parallel 1
./build/firestaff --scan-data
```

This builds the game without registering the large CTest suite or hashing
test-only game archives during configuration. To configure the full test
suite, use `-DBUILD_TESTING=ON` in a separate build directory, then build the
specific test targets you need before running them with `ctest`.

Desktop builds require CMake, a C11 compiler, SDL3 and SDL3_ttf. Linux install
packages include runtime dependencies for SDL3, SDL3_ttf and Vorbis. Debian and
RPM packages also install the Python-based Artpack Studio and declare its
Python, Pillow and Tk runtime dependencies. Preview packages bundle their
studio tools. Their package metadata also includes external ELF/GLIBC requirements
from inside those bundles; see [Linux packaging](docs/linux/packaging.md).
Debian and RPM package builds require Vorbis development files so
their binaries include compressed Track 01 audio support. On Debian or Ubuntu,
install the runtime with the package manager so dependencies are resolved
automatically. Source builds also need development packages (for example,
`libsdl3-ttf-dev` on Debian-based distributions). On macOS, install the
libraries through Homebrew:

```bash
brew install sdl3 sdl3_ttf
```

Useful command-line options:

```text
firestaff --game <dm1|csb|dm2|nexus|theron>
          --data-dir <path>
          --platform <auto|pc|amiga|atari-st|fm-towns|mac|pce|saturn>
          --dm1-fmtowns-ja
          --csb-fmtowns-ja
          --csb-utility-disk
          --csb-new-adventure <save>
          --scan-data
          --enable-external-archive-tools
          --fullscreen
          --scale-mode <n>
          --no-music | --music
          --version
```

Run `firestaff --help` for the short launcher reference. `firestaff --help-dev`
lists scripted input, boot probes, media captures, and diagnostic flags used
when testing builds. Help and version text are written to standard output.

`--game` starts the selected game directly. When you choose Return to Menu
afterward, Firestaff exits. Add `--menu` to open the launcher first and return
to it after the game ends.

Use the shared data root to choose a game in the five-game launcher:

```bash
./build/firestaff --menu --data-dir "$HOME/.firestaff/data"
```

To request one game from the command line, use its game ID:

```bash
./build/firestaff --game dm1 --data-dir "$HOME/.firestaff/data"
./build/firestaff --game csb --data-dir "$HOME/.firestaff/data"
./build/firestaff --game dm2 --data-dir "$HOME/.firestaff/data"
./build/firestaff --game theron --theron-native us --data-dir "$HOME/.firestaff/data/theron"
./build/firestaff --game nexus --platform saturn --data-dir "$HOME/.firestaff/data/nexus"
```

Theron accepts `us` or `jp` with `--theron-native`; choose the region whose
authentic Track 02 data is installed. Nexus currently admits and renders the
five authentic MAPD title planes in a bounded sequence, but Firestaff does not
yet reproduce the native Saturn title composition or menu and its playable
route remains gated. A
successful menu selection or data scan does not by itself mean that a game is
fully playable. See the
[platform status](docs/PLATFORM_STATUS.md) for each edition's verified scope.

In the startup menu, **Settings → Audio → Music Volume → Off** disables
music while preserving sound effects and UI audio. `--no-music` applies the
same choice for a direct CLI launch; `--music` explicitly re-enables it.

Nexus decodes and renders the five retail MAPD title planes from the original
CUE/BIN in a bounded sequence. That source-backed asset route does not yet
reproduce the native Saturn title composition or menu.
Ymir reference evidence confirms a no-save Japanese retail cold boot and a
separate English-version disc-image cold boot to the native title menu, plus a
separate Japanese diagnostic replay from New
Game to a native 3D corridor viewport. Replaying the English screenshot from
the captured frame reproduces it pixel-for-pixel; the English source join has
126 informative matches among 137 textured draws, with 11 zero-filled spans
excluded. These are emulator results; they do not establish Firestaff's full
Saturn title composition or menu rendering/control. Firestaff's menu, HUD,
viewport and dungeon routes remain fail-closed until their real consumer
ownership and presentation evidence is bound.

Firestaff never delegates Nexus startup or gameplay to Mednafen (or another
emulator); emulator tooling is used only outside the product to obtain and
validate capture evidence.

`--csb-fmtowns-ja` explicitly selects the hash-verified Japanese FM Towns
package and fails if that original package is not present; it never guesses
from the host language or substitutes the English package.

`--dm1-fmtowns-ja` explicitly selects the hash-verified Japanese FM Towns
edition and fails closed if its original members are unavailable; the default
FM Towns selection remains the English edition.
### Theron's Quest (PC Engine CD)

Select the region whose original data is installed:

```bash
./build/firestaff --game theron --theron-native us --data-dir "$HOME/.firestaff/data/theron"
./build/firestaff --game theron --theron-native jp --data-dir "$HOME/.firestaff/data/theron"
```

An explicitly selected authentic JP CUE retains its own audio and Track 19
companions. An explicit US CloneCD descriptor binds its own IMG and SUB
companions. US native media also accepts an authenticated ZIP. Invalid selected
companions and regional mismatches are rejected.
A matching original CUE can retain Track 01 CD audio and, for JP, the Track 19
name bank. A loose Track 02 does not borrow audio from an unrelated package.
Original-media tests cover JP direct-CUE and directory admission; audio-track
validation does not establish in-game track selection or playback parity.
Supported external archives require `--enable-external-archive-tools`.

Firestaff's keyboard and mouse controls dispatch bounded native commands.
Their availability does not establish original PCE input timing, mouse
hitboxes or visible gameplay effects. Consult [Theron input notes](docs/theron/theron_input.md)
and [data inventory](docs/theron/THERON_REALDATA_INVENTORY.md) for the current
route requirements. Reference-emulator setup belongs to the
[capture runbook](docs/theron/THERON_MAC_SDL_MEDNAFEN_LOCAL.md); an emulator is
not a runtime dependency.

The strict original-media cold replays currently stop during scene startup.
Native dungeon entry, live movement and game-driven save and reload still need
end-to-end verification. The latest regional boundaries are recorded in the
[native launch status](docs/theron-native-launch.md).

### CSB utility and hint modes

New Game in Chaos Strikes Back starts in the prison, where you recruit the
party. Save there, then take the party to the main dungeon. For Atari ST and
Amiga, choose the save in the launcher's save list and press Action, or run
`firestaff --csb-new-adventure <save> --data-dir <path>`. This does not
change the prison save, but your next quicksave replaces it. For FM Towns, use **Make New Adventure** on its Utility Disk, below.

`--csb-utility-disk` opens the separately preserved FM Towns C06 Utility Disk
after the normal verified CSB F31 boot; it implies `--game csb --platform
fm-towns` and fails closed if that package is unavailable. The start menu also
has a dedicated **CSB Utility Disk (FM Towns)** entry. This is distinct from
the Atari R1 Hint Oracle (`--csb-hint-oracle`) and never substitutes its data
or UI. Conflicting explicit `--game` selections are rejected, and the Utility
Disk and Hint Oracle modes cannot be combined. The Hint Oracle needs
`--data-dir <root>` containing the verified Atari
R1 `HCSB.HTC`, `HCSB.DAT` and native `MINI.DAT`; those files may be loose or
inside a supported archive. `--save <MINI.DAT>` is optional and selects an
explicit native save instead of the verified R1 `MINI.DAT` found in that root.
CSB F31J's Japanese C06 Utility chooser and native Japanese text paths
(including inscriptions and some messages) require the user's authorised
256 KiB `FMT_FNT.ROM`. Set `FIRESTAFF_FMTOWNS_FONT_ROM` to that file before
launch. Firestaff reads it in place for original glyphs. Without a valid ROM,
the chooser remains unavailable and affected text cannot be rendered. The
ROM is never installed into game data or replaced with a system font.

Run the local test suite with:

```bash
ctest --test-dir build --output-on-failure
```

Some tests need original game data and skip when that corpus is not present.

For the reproducible DM1 → CSB → DM2 workflow, evidence requirements and
media/build separation, see the [campaign test procedure](docs/testing/campaign_parity_procedure.md).

The approved [DM1 Modern design](docs/design/DM1_MODERN_APPROACH.md) records
the exploration, inventory and optional map/journal target and its implementation
stages. These are design requirements, not completed runtime features.

## How the project is built

The launcher selects a game and its verified data. The game layer then owns
rendering, input and runtime state, while the data layer reads the original
files and models the dungeon.

```text
Launcher
  └─ Game runtime
       └─ Dungeon and data layer
            └─ Original game files supplied by the player
```

Gameplay work is checked against primary references. DM1 and CSB use
[ReDMCSB](http://dmweb.free.fr/Stuff/ReDMCSB_WIP20210206.7z), with CSBWin and
documented original formats as additional references. DM2 uses skproject;
Nexus and Theron's Quest use their respective platform analysis and original
media.

The [documentation index](https://yeager.github.io/firestaff/DOCUMENTATION_INDEX.html)
links the user guides,
data notes and technical references. The [project status](docs/PROJECT_STATUS.md)
is the place to check the current boundary before relying on a development
route.

## Legal

Firestaff is a clean-room engine reimplementation. You need game files from
copies you legally own; the repository contains no copyrighted game data.

Dungeon Master, Chaos Strikes Back and Dungeon Master II are trademarks of FTL
Games. DM Nexus is a trademark of Victor Interactive Software. Theron's Quest
is a trademark of Working Designs and Victor Interactive Software.

## License

MIT. See [LICENSE](LICENSE).
