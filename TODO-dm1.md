## Creatures beside the corridor

- Creatures straight ahead still stand one row higher than F0635 puts them.
  The reviewed Modern rectangles depend on it.
- Things at D3L2 and D3R2 that a nearer wall hides completely are still
  recorded as drawn. They do not show.
- Without carved stone (no OpenGL, or `FIRESTAFF_DM1_MODERN_STONE=0`) some
  views with a creature beside the corridor keep the original sprites.

## Real-ESRGAN in V2.1

The weights of the [REAL-ESRGAN filter](docs/dm1/modern_display_scaling.md) were
partly trained on DIV2K pictures (academic use only). Settle that before a
release includes them.

## Modern carved stone

Measure the [carved stone](docs/dm1/modern_carved_stone.md) on real
graphics cards at 3840 × 2160 and 32:9. Some items at the edge of the view or under others keep
their original pixels, with a smooth outline. Check creature motion in live
play on a real graphics card. Consider sharing the stone with CSB Modern.

The moving water of the [modelled fountain](docs/dm1/modern_carved_stone.md#modelled-wall-fittings)
was only seen with software OpenGL. Look at it in live play on a real
graphics card, in DM1 and in CSB.

## Modern jointed creatures

The [creature bodies](docs/dm1/modern-creature-skins.md) need a play test on
a real graphics card, including memory use of their maps and motion between
game steps. The CPU renderer still uses the shared meshes.

## Progressive presenter test on original media

`test_m11_dm1_modern_progressive_real` stops at the recorded creature walks
beside the view (`lateral_creature_check`). They expect creatures on given
squares at given ticks, recorded before creatures followed the party's scent,
and need a new recording. The checks after them do not run. These still
expect creatures in the old places, one member per slot in stored order, or
models in views that now keep the original sprites:

- the Oitu pairs and trios on map 11, and the floor ornament poses,
- `mixed_field_check`, `lateral_field_check` and `split_field_check`,
- `mummy_trio_check`, `screamer_pair_check` and `screamer_group_check`,
- `wizard_eye_check` and `vexirk_lateral_check`.

Its GPU run (`m11_dm1_modern_progressive_gpu_real`) stops earlier in software
OpenGL: the G561 key differs from the CPU picture by 1.05 of 255 (limit 1),
and after that the outline of a side creature differs too much.

## From New Game to the ending

Goal: DM1 PC 3.4 English played from New Game to THE END. In order:

1. Play it by hand. On the event list that the menu starts, a script goes from
   New Game to THE END without any help. It saves and reloads like a player
   (698 tries), sleeps when hurt, drinks at fountains, carries food, brews
   healing potions, throws fireballs while there is mana and steps round the
   Red Dragon. `FIRESTAFF_TEST_DM1_RETRY_PATH` repeats such a run. With help
   it also plays Atari ST 1.2, Amiga 2.0 and Amiga 3.6 until Lord Chaos is
   fused. No person has played the whole game in Firestaff yet.
2. Find events that the game rejects (`pc34NativeTimelineFault`). The safety
   net steps back a few seconds, and stderr then says "DM1 stopped at tick".
   Each such line is a fault to fix. Random play
   (`test_m11_dm1_pc34_soak_real <seeds> <ticks>`) finds none now.
3. Let saves made by the original Atari ST and Amiga programs continue on the
   original's event list, as those of PC 3.4 do. They load on the older list,
   which can swap simultaneous events.
4. Draw creature groups on FM Towns in the cell order of PC 3.4, as Atari ST
   and Amiga already do (no FM Towns DM1 media was at hand). Give Modern mode
   models for the weapons the original shows from behind in flight (arrow,
   dagger, axe, club); they are still drawn as the original's pixels.
5. Finish FM Towns and Apple IIgs. The original's screens when the party dies
   are missing on both, Resume at the IIgs entrance does nothing, and Modern
   mode still shows the original picture there.

## Source audit follow-up (2026-12-30)

GROUP.C, PROJEXPL.C, ENDGAME.C, REVIVE.C F0280-F0283 and the creature, door
and missile parts of DUNVIEW.C have been compared with the PC 3.4 English
source; the deviations found are fixed. The PC 3.4 code compares sight as an
unsigned word, so Invisibility does not hide the party there. Drawing of floor and wall ornaments
has not been compared line by line.

On Atari ST the shrunken mirror of the Hall differs by one column of pixels at
its right edge. The original keeps the picture it shrank for the left side,
ten pixels wide, and shows it on the right, where there is room for eleven.
Which one it keeps depends on what was seen first, so this was left alone. Far
creatures and things may keep the colours of the level before in the same way.

On PC 3.4 a movement arrow stays lit, in a hatched form, when an inventory is
opened by a click in the same tick as the step, until the inventory closes
(F0362, F0355, F0363). Firestaff shows the plain hatched arrow.

## DM1 tests that still fail on main

Run in a cloud container on 2026-12-30 with original PC34, Amiga and Atari
media. `~/.firestaff/data/dm1` must point at the zip folder. No known game
fault is behind the first two groups; the third is not diagnosed.

Setup, not Firestaff:

- FM Towns, STX and full retail manifest tests need media that was absent.
- The `m12_main_menu_dm1-*` routes and `dm1_motion_present_diagnostics`
  need the whole DM1/CSB/DM2 collection and a real display.

- `dm1_v1_hud_glyph_source_gate`, `hud_status_name_source_gate`,
  `runtime_presentation_source_gate` and `title_launcher_handoff_gate` search
  for code text that has moved.

Outdated expectations left to repair:

- Modern picture hosts and probes measured with the older 448x272 view:
  `source_projectile_host`, `wall_dynamic_host`, `multi_projectile_host`,
  `source_creature_host`, `source_fireball_host`, `static_entrance_probe`
  and the `t447`, `first_monster_modern` and `public_projectile` probes.
- `mummy_legal_retreat_audit` and `next_mummy_frame_audit`: the party now
  faces a wall that hides the Mummy at that point of the scripted route.
- `f0322_poison_runtime_source_lock`: its own prediction of the blow uses the
  random numbers from before the PC 3.4 hit rule.
- `pit_falling_damage_gate` and `pit_chain_sensor_timeline_gate`: the landing
  sensor's text and the tick after the whole party died.
- Scripted walkthroughs that need a new recording:
  - `campaign_first_key`: Copper key and fountain, tick 4758.
  - `campaign_level11_ruby_to_level13`: the walk to Skeleton lock 268.
  - `normal_map3_west_food`, `normal_prisoner_release`, `normal_door54`, the
    `natural_*` routes and `level9_campaign_*`: exact checks at the timed
    entrance, the Worms and the Ghost before the map 3 Teowand.
  - Native-boot routes (`native_map3_west_food`, `normal_map3_teowand`,
    `normal_map7_cheese`, `normal_map8_arrival`, `short_native_map12`): a
    champion dies to the Worms on map 3.
- `dm1_v1_required_file_popup_gate` and `dm1_pc34_multilanguage_required_gate`
  fill in version rows that the menu no longer reads at that place.
- `m11_rest_runtime_source_lock` measures F0331 on a synthetic world. The
  original dungeon check `idle_rest_regen_real` passes.

Not diagnosed:

- Tests write the user's own settings file. A saved French edition then makes
  `m11_dm1_source_loss_monster` and `m11_dm1_native_menu_newgame` fail; run
  them with an empty `HOME`.
- `dm1_v1_pc34_loose_startup_paths` and `conflicting_native_dungeon_rejected`:
  a folder with a second, renamed or invalid dungeon file still starts.
- `m11_action_stamina_runtime_source_lock` finds SONG.DAT where its fixture
  expects none.
- `dm1_v1_event_timer_source_lock` gives a projectile event a priority; the
  original gives it none (F0212).
- Many `pass5xx`-`pass9xx` source locks need a ReDMCSB folder or search for
  code text that has moved.
- `dm1_v1_projectile_source_peer_no_collision` and
  `dm1_v1_explosion_group_carried_drop_sensor` on the compact timeline.
- `m11_dm1_hoc_c127_resurrect_reincarnate_full`,
  `hoc_rendered_mirror_click_route`, `hoc_runtime_frame_admission_consumption`
  and `non_hoc_inscription_host_presentation_receipt`.

## Modern model quality

Raise the [103 assessed model scores](docs/dm1/modern-model-quality.md)
toward 100 through source-faithful geometry, materials and animation.
Verify close views under varied lighting and in the live renderer.
The [object inventory](docs/dm1/modern-object-quality.md) lists 53 source
identities without a catalog mesh and procedural paths outside this review.
Review alternate creature forms and animation contact before full credit.

## Tripo candidates

The [Mummy](docs/dm1/tripo-mummy-quality-trial.md),
[Demon](docs/dm1/tripo-demon-quality-trial.md) and
[Vexirk](docs/dm1/tripo-vexirk-quality-trial.md) trials lacked rigs and
contained visible artifacts. Their proportion studies informed the native
Bob models. Continue reviewing the remaining shape and material gaps in
live lighting before awarding full quality credit. Keep each asset within
the user's 90-credit limit.

## Modern Giant Wasp claws

Check the pale toe tips during a live G639 to G642 transition at D2
and D3. The mesh checks cover the bend but not distant visibility.

## Modern HDR display

Verify [HDR output](docs/dm1/DM1_MODERN_HDR_DISPLAY.md) on physical
Direct3D and Metal displays, including startup on SDR and moves
between monitors. Confirm the Metal upload fix with the GPU readback
test and a 2848-pixel-wide side texture on macOS. Verify AUTO on an HDR launch display, explicit SDR
and the BT.2020/PQ swapchain on real
HDR10 hardware, including whether the driver advertises ST 2084
on SDR at launch, return to menus, clipping and reference white.
HDR10 metadata is still missing. Check the actual Vulkan
surface format on the linear fallback. Measure
4K frame time and memory including the two SDL textures before raising
the 2848×800 HDR side limit.

## PC34 Hall input replay

Extend the [Hall mouse replay](docs/parity/DM1_PC34_DOSBOX_HALL.md)
to entrance timing and cursor motion. Trace the two tick-zero RNG
advances and the draw per successful step in DOS. Check the full
inventory from a recorded start clock without synchronizing G0349
at the mirror. Native startup currently uses a fixed seed.

## PC34 Lord Chaos

Follow a natural turn into a cast through the encounter on map 12.
Compare the moving cloak and casting hand with a retail capture.
The controlled D1–D3 checks isolate each pose without a projectile.

## PC34 Dragon palette and projectile

Compare the indexed D1 colors against a live VGA capture on map 13.
The host currently remaps slots 9 and 10 before the dungeon palette
takes effect. The controlled G668 cast now retains the Modern Dragon
under its native fireball. Verify natural encounters, distant front,
rear and attack views, and compare the D2/D3 profiles with retail
captures. Controlled host checks cover the approach from the west.

## PC34 Materializer

Compare a natural charge and disappearance on map 11 against the
[controlled D1–D3 cases](docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-materializer-projection).
Check spark spacing through a full turn. The Modern core stays solid while the
original scatters some samples inside it. Check off-centre views
and overlapping group members separately.

## PC34 Couatl

Find a live G844 bite at D3. On the [map 4 route](docs/dm1/modern_couatl_bite.md)
the attack ends before Halk can take the second backward step.
Review the remaining gap around the low loop and wing tips against the
PC34 shadows. Check overlapping members and retail bite timing.

## PC34 Lord Order and Grey Lord

Preserve the visible fluxcage fields and explosion pixels while fitting
Modern meshes during the early FUSE draws. Compare their order and
timing with a retail capture. Repeat the controlled map 12 sequence
through normal Firestaff acquisition and party input.

## Modern Mummy face and linen

Compare the [revised linen](docs/dm1/tripo-creature-import.md#mummy-face-and-linen)
under alternate room lighting and at longer distances. Check the
apparent socket separation on the two-Mummy encounter.

## Modern Mummy

Check the distant turn against F0115. On the torch route at tick
415 and in the doorway at tick 417, ACTIVE faces west while GROUP
faces south. D3 and D2 still show the rear. Check C696 placement
and ACTIVE offsets separately from the D1C attack selection.

## Modern pendants

Verify distant G558 views and the red stone's brightness at low light.
Check The Hellion on a continuous campaign route to map 12.

Investigate the separate PC34 real alcove sweep with a manually
initialized champion. At (4,17,S) on map 0 the click returns ignored
with scroll 0x1c20 in hand. This also occurs at d86484af3dd.

## Modern Moonstone

Check the map 9 Moonstone at (12,27), including smaller projections,
obstructions and dark palette levels. Review the minimum brightness of
the folded chain in those views.

## Modern Mirror of Dawn

Review the original map 4 TP50 exit. At (7,19,N) some pixels behind
G563 have no confirmed G78 owner. Preserve the native image until the
underlying writers can be identified. Check distant views and piles.
Icon 134 still needs its cyan rim glints and a closer fit to the four
cyan grip pixels.

## Modern Corbamite

Check a normal walk to the map 8 stone, the Door100 alcove and a
dropped Zokathra spell. The current Corbamite pickup starts at (2,1,E)
and covers one D1C floor view. Review the shared pose against the
different spark positions in inventory icon 138.

## Modern floor magical boxes

Check close drops of G562 and G578, including a mirrored green box,
and a green box in a 32:9 side lane. The native comparisons cover
D1C. The hinge design, handle thickness and metal finishes are inferred.

## Modern floor Rabbit Foot

Compare a close drop and a side view before extending G572 beyond D1C.
The two verified centre views have only 12 source pixels each. The
shape of the toes and the cap remain an interpretation of icon 137.

## Modern floor Magnifier

Check an actual mirrored drop of G577 and its surroundings. Map 9
(18,2,S) retained the original sprite. The controlled projection test
covers mirroring and clipping. The raised glass has a fixed reflection.

## Modern floor rope

Check a naturally dropped G571 in a visible 32:9 side lane and in a pile.
Confirm that picking up the top item restores the side bands when the
remaining object is alone. The catalog checks perturb links directly.
The original map 8 comparison covers the D1 centre view. The side test
used a controlled subtype change. Review the size of the central opening
and the overlap of the two turns from an oblique angle.

## Modern elven clothing

Compare G506 in the side lanes and in a pile. The controlled Hall
drops and map 2 centre views cover isolated garments. Keep the
original image wherever the near floor underlay is incomplete.

## Modern floor leg plates

Check Leg Plate and the Poleyn of Lyte in native floor views. Compare
the far knee and leather loop after a mirrored drop. The map 11 test
covers the original placement of the Poleyn of Darc.

## Modern floor mail

Check the folded leg armour after a native pickup and drop on the
other side of the corridor. The floor checks cover the original map
3 and 5 placements and the combined coverage of the map 4 pile.

## PC34 Pain Rat

Compare the D2 rear, D3 and attack frames in a lit retail scene.
The [dark map 8 captures](docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-pain-rat-projection)
leave the D2 rear and D3 silhouettes invisible. Check pairs and
side lanes separately from the verified single centred placement.

## Modern Ruster

Compare the G601 feet and feelers during a natural map 8 turn. The
controlled D1 profile still has the largest gap in silhouette coverage.
Check side lanes and two-member groups separately from the
[centred D1–D3 views](docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-ruster-projection).

## Modern Giggler

Check the G774–G779 silhouettes in live distant groups.

## Modern Wizard Eye

Verify G595 during an unassisted attack and compare its D3 projection
with the PC34 source. The two near-map checks use a controlled attack
cue.

## Light shafts in Modern DM1

Identify any source-supported daylight opening before binding directional
shafts to a native map. Verify split and decorated grates, multiple
panels and mesh silhouettes. The [authored aperture](docs/dm1/modern_scene_foundation.md#directional-shafts-in-authored-scenes)
supports states 1–4 of one bare vertical D1 G248 preview.

## PC34 Vexirk groups

Verify partial occlusion in D3R, nonzero positional aspect offsets and
other groups sharing the frame. The map 8 tests cover a fully hidden
right lane at (4,10,N) and an unobstructed pair at (7,16,N).
Verify left-lane spells, a creature-cast D1R fireball, D2R combat,
high-energy shots and an incoming D0C exclusion. Check other G0210
aspects, interleaved or overlapping shots and native save timelines. Reproduce the map 8 fight in DOSBox-X.
The [Hall control](docs/parity/DM1_PC34_HALL_SPELL_PROJECTION.md)
covers player casts at D0C through D3C and D1R through D3R.
Check the movement lock after firing a bow or using a magic item.
Check G523 throws in the left corridor and other thrown object aspects.
Check mixed projectile ownership, left-lane Silk Shirt meshes and other
garments sharing G523 in flight. Keep a partially hidden shirt on the
original sprite until bloom leaves the foreground wall unchanged.
Verify odd-cell pile
shifts for the near pickup targets and side lanes. Check the Hall
corridor text and nearby mirror payload before showing a landed shirt in 3D.
Review kinetic scaling for other materials and CSB.

## Modern side views

Shorten the scene draw while the party moves, which the
[kept dungeon](docs/dm1/modern_display_scaling.md#kept-dungeon) does not help.
Then shorten contact shadows, reflections and the temporal filter, and
keep the scene on the GPU instead of reading it back, first for FSR 1 at
3840 × 2160. Repeat the measurement on idle hardware and on a discrete graphics
card. Consider FSR 1 for the side views and CSB Modern.

## Modern 32:9 side creatures

Compare surface detail during movement at higher side resolutions.
The matching CPU and OpenGL colour checks use 2136×600.

Exercise the raw GROUP slot checks through a live map transition.
Existing failure cases deliberately perturb individual records.
Verify a left-side Mummy approach and attacks for both Mummies and
Vexirks. Find a side view with overlapping robes. Map 8 covers wall
occlusion of the pair and independent motion in separate silhouettes.
Verify Rockpile groups and shifted or attacking Ghosts. Check Demons
from the front and rear and during attacks. Check G600 front and attack views
and a right-band Ruster. Verify these side views against a native PC34
saved timeline as well as controlled host entries.
Check other species and multiple Things against native movement.

## Normal-resource campaign continuation

The direct native stair route reaches map9 without collecting the Green Gem.
Continue from that separate checkpoint and verify a complete campaign using
ordinary inputs and finite resources. The gem-bearing route remains a
distinct profile.

## PC34 floor-object pixel alignment

Verify Modern clipping, per-item floor restoration and occlusion for
[separate and stacked G554/G523 pairs](docs/parity/DM1_PC34_C2500_CENTER_DEPTH_2026-12-27.md#odd-cells-and-mixed-piles)
in the same square.

Check the [G555 greaves](docs/parity/DM1_PC34_G555_SUPPORT_2026-12-27.md)
in left lanes and mixed groups. Check the squared toe on the D1R
mask and the D1C contact 0.37 pixels past the bottom run without
shifting the verified C2500 rectangle.

## Modern 3D presentation

The base dungeon viewport uses 896 × 544 rendering on GPU and CPU. Large
drawables can use higher GPU scene targets with adaptive scaling. Source
ownership still limits ornament outlines and unregistered objects retain
source artwork. Verify full live visual parity and frame time on target
GPUs, and continue authoring individual non-weapon item and ornament geometry.
Check distant G568 blue garments, G522 and G523 folded garments and the
Fine Robe pile on map 2 before extending the near-floor tests to stacks.
Find a genuine PC34 Cape before admitting subtype 0 alongside the Cloak
of Night on the floor.
Check the G271 side projection and distant views of the wood-mounted
ring against native movement before extending the full-size G272 model.
The source-owned interface remains reconstructed from the original grid.

Review ray bending and multiple glass layers. The current
[flask path](docs/dm1/tripo-item-import.md#long-neck-flasks) handles
one layer of same-pixel transmission for verified floor stacks.
Check residual sprite shadows where a floor item is fully obscured,
lacks a model or overlaps other items in a creature view.

Extend the [live Couatl G626 bite](docs/dm1/modern_couatl_bite.md)
checks to other formations and compare attack timing with retail.
Both G624 mirror profiles admit the mesh in the verified map 4 poses.

Check other creature types against the member-specific F0115
direction, attack and flip rules. The [Oitu checks](docs/dm1/tripo-item-import.md#oitu-reflection)
cover authenticated single Oitus on the party map.

Review distant floor transitions during live walking and turns at
high light levels. The map 11 still-frame and jitter checks cover
the original G78 pattern beside the Boots of Speed.

Extend the [G78/G79 walk](docs/dm1/modern_general_static_ownership.md#live-ceiling-transitions)
to a torch-lit map with moving creatures and floor sensors. The current
route covers the entrance and two turns in the Hall of Champions.
Review [wall lighting](docs/dm1/modern_general_static_ownership.md#live-wall-transitions)
at moving ornament edges and in encounters beyond the first Mummy.
Check overlapping fields and a multi-member group inside a field.
[Four Screamers](docs/dm1/modern_general_static_ownership.md#four-screamers-in-the-map-1-corridor)
cover a full group in the centre lane without a teleporter.
[Side views](docs/dm1/modern_general_static_ownership.md#screamers-moving-to-either-side)
cover three recorded draws in both lanes. Verify a D1R view with actual
indexed creature draws.
[Three Mummies](docs/dm1/modern_general_static_ownership.md#three-mummies-and-the-floor-marking)
cover a partially occupied centre formation and F0108 floor markings.
[Two Screamers](docs/dm1/modern_general_static_ownership.md#two-screamers-beside-a-wall-ornament)
cover a centre pair beside G268. Check lateral pairs, other creature
types and attack poses separately.
[Two separate D2 fields](docs/dm1/modern_general_static_ownership.md#ghost-between-two-separate-fields)
cover one moving Ghost with a fully visible silhouette. Verify views
where the fields or a foreground wall obstruct the actor.
[Two map 7 Ghosts](docs/dm1/modern_general_static_ownership.md#two-ghosts-at-portal-93)
cover lateral approaches and two single-member groups at one field.
[The third Ghost](docs/dm1/modern_general_static_ownership.md#third-ghost-behind-the-wall)
covers clipping behind a nearer wall. Verify other occluders, including
doors, before extending this path.
The [portal 4 return](docs/dm1/modern_general_static_ownership.md#returning-through-portal-4)
covers two nested right-side fields. Verify a mirrored encounter with
the same wall inscription checks.
Review distant creature contacts in other corridors. The
[first Mummy](docs/dm1/MODERN_CONTACT_SHADOWS.md#first-mummy-at-the-open-grate)
is the only verified case for projecting soles directly onto G78.
At the [first grate](docs/dm1/modern_source_local_light.md#torch-burnout-and-room-lighting)
the foreground averages 18 after burnout against 13 in PC34. Review
the remaining brightness difference across more maps and moving lights.
[Sidestepping the first Mummy](docs/dm1/modern_general_static_ownership.md#sidestepping-the-first-mummy)
covers both turns and a melee hit beside G542. Check other approach
directions and near stair edges.
[Closing the grate](docs/dm1/modern_general_static_ownership.md#closing-the-grate-on-the-first-mummy)
covers one centred Mummy in D1C. Check multi-member groups, side doors,
other door states and more C15 effects. The separate D0C pattern pass
still needs its own ownership check.
[Stepping into the doorway](docs/dm1/modern_general_static_ownership.md#stepping-into-the-first-doorway)
covers four C2500 items and the G358 ornament behind the Mummy.
Check the same view after picking up an item. The guard currently
requires all four item draws. Verify other wall fixtures separately.

Follow the Stone Golem’s G612 swing through a natural turn on map 6.
[Controlled checks](docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-stone-golem-projection)
cover the centred profiles at D1–D3 and both swing reflections.
Check the new G612 foot placement through an uninterrupted step.
D3 keeps the indexed Golem. Any 3D replacement must fit the complete
head below the ceiling without leaving the source square.

Follow map 9 Skeleton group 126 through a natural turn and attack.
Verify the G259 wall inscription and floor item together before
enabling 3D G830–837 silhouettes at D2 and D3. Check the rear heel
and shield rim. The [controlled projections](docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-skeleton-projection)
cover the D1 mesh and D2/D3 indexed fallback.

Check Animated Armour’s G646 during a live attack on map 11. Group
20 turned through G645, mirrored G644 and G643 on approach, but no
G646 appeared in 180 sampled frames. The [controlled projections](docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-animated-armour-projection)
cover the strike and the D1–D3 silhouettes.

Verify the Trolin’s G638 strike in live combat. The [map 10 comparison](docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-trolin-projection)
covers both G864 profiles and the host tests control the swing.
Check the trailing heel and the gap between the face and club as
an active group turns through the two G636 profiles.

Recheck the map 8 door 132 walk in a clean build. In a focused local
replay both before and after the G630 lighting edit, group 73 stayed at
(8,12) with direction byte 0x09 on step 214 (world tick 216). The
lateral test expects (8,13) and 0x0a before checking the distant pair.

Compare the Vexirk’s hood, hand motion and sparks at distance and
check the G630 robe under other light levels. Map 8 LIGHT0 single
casts are covered. Several map 8 views still use the original sprite
fallback.

Check Black Flame G618 against retail combat. The [map 12 plate](docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-black-flame-projection)
needs a 3D silhouette that stays behind its near rim and covers its
centre without hiding surviving floor pixels.

Compare the Ghost’s G608 claw strike with retail combat and check
the revised hooks and thin wisps in dim light at D3. The [centred comparison](docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-ghost-projection)
covers four retail resting views and host strikes on maps 3 and 7.

Check the Rockpile’s G606 lightning against retail combat.
The [centred comparison](docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-rockpile-projection)
covers resting views at D1–D3 and host strikes. Map 2 still keeps
the indexed image beside the false wall at (7,23).

Verify the Water Elemental’s G652 surge during live PC34 combat.
The [map 10 comparison](docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-water-elemental-projection)
covers the pool and controlled host strikes at full light. Check
the D1 rim and the revised jets and white spray under dimmer light.

DM1 PC34 I34E source uses `SELECTOR.C F8360` for the Entrance; both
`ENTRANCE.C F0797` and its `F0097` post-door call are excluded from I34E.
A local captured corridor raster equals Firestaff's isolated C255
helper, but that does not verify the PC34 source path. The earlier direct
loaded-map probe differed from newer emulator screenshots, but the actual
startup route now matches the DOSBox-X viewport exactly at the first Hall
frame and first right turn (0/30,464 differing pixels each). Remaining
full-frame differences are confined to the original host cursor. The
original binary party tuple, tick and command dispatch remain uninstrumented;
see the first-turn audit.

DM1 PC34 F0034 champion-bones naming now matches the ReDMCSB prefix
order. A focused public setter/getter A/B check passed on trv2. Full
original-media presentation remains unverified. The available DOSBox-X
entrance/first-turn/mirror captures contain no held bones; the existing
FMTOWNS pixel test explicitly converts a native junk record into a
temporary bones fixture because the startup dungeon has none. A PC34
visual oracle needs a real champion death, generated bones, ordinary
pickup and a matched original/Firestaff frame. No such bounded local
capture route has been verified.
The authenticated-media Vi altar test does pick up generated bones through
ordinary pointer input, but its death is invoked by a controlled test probe;
it is not a source-paid DOSBox-X death/pickup oracle. The first-monster test
uses a large party shield to avoid death, so it also provides no held-bones
capture.

## Normal-resource PC34 map 3 after first Gold (2026-12-21)

Current main replay check (2026-12-22): a one-tick ordinary wait at the cleared
map1 Screamer food stop passes the map2 Creature Cavern guard and second Gold
checkpoint. A bounded native REST behind the Time Is Of The Essence switch
then clears the live guard, crosses SET7, passes fourth Gold and its exit, and
reaches map3 in two original-media replays. A public detour collects an
original map1 Screamer Slice for the Time route meal and preserves the unique
Apple through the map3 first-play check in two original-media replays. The
original Apple meal now pays for a longer native rest; two full original-media
replays pass Rockpile29, first Gold, Wasp25, and Teowand with Worm30/31 alive
and Ghost32 retired. Waking from the Door59 rest at two-thirds IAIDO stamina
passes the Axe input and map3 west-food checkpoint in two full original-media
replays, with the original ration consumed and all three champions alive. The
focused northwest profile now stops in the map3 prisoner east corridor at
tick27420, `(3,3)`, HP32/40/32 after the source star-impact prisoner death.
The longer normal-resource profile feeds the original prisoner ration to WUUF,
passes its prior death point, and currently stops at tick30348, map3 `(0,4,N)`,
HP30/37/48 when group36 closes the recovery exit. Shortening the native
stamina wait or extending it by another pulse did not open a safe route.
The older map8 six-plate receipts below remain historical route evidence, not
a passing end-to-end regression on current main. Earlier map3 Teowand failures
below were superseded by this current-main replay. See the
focused profile and `docs/dm1/dm1_pc34_map2_guard_current_main_trace.md`.

An earlier authenticated first-Gold checkpoint at `(23,30,E)`, T18985, retained all
three original champions and the unique Gold key. That earlier original-media
Worm/Teowand continuation was blocked. A local per-edge diagnostic of
the unchanged route recorded WUUF at 464/500 stamina before Worm preparation;
the living-Worm lure repeatedly circles its four-square corridor, and WUUF
reaches 0 stamina at T19878 near `(28,22)`. His HP falls from 33 to 0 by
T19898 at `(30,23,E)` while the public movement gate waits. Food is -520,
water 1778 and poison dose 0 at that endpoint. This proves an exhausted
route and a failed normal-resource continuation, not the exact final damage
source. Shorten the actual-input Worm lure or find original food/recovery
before claiming Teowand or later-map parity. Rest attempts at `(16,24)` and
`(16,20)` were interrupted by live groups; reallocating the original Cheese
to WUUF made IAIDO unable to recover for the first-Gold approach. Those
experiments were reverted.
Another original-media trial used ordinary REST at `(23,21)` after the
southern passage. A live group interrupted it after 16 ticks; WUUF's stamina
rose only from 33 to 53, and the continuation still lost him before Teowand.
Directly targeting `(17,27)` from the west entry or from `(12,30)` was also
source-blocked by the current live group positions. These trial route edits
were reverted.
An opt-in original-media idle-lure trial for Worm30 reached the corridor at
tick19657 instead of 19693, but spent 122 decisions waiting for the live
group. CHANI had only 16 HP at `(9,24,E)` on tick19682, where the prepared
antivenin step failed. The trial code was reverted; fewer movement inputs
alone did not yield a safe continuation.
An opt-in trial of the existing Worm combat controller also stopped at
`(9,25,N)`, tick19519, HP40/59/31: no unoccupied source-passable path
reached an adjacent attack square for Worm30. It made no Worm kill or food
receipt. The trial code was reverted; combat needs a different real approach
before it can replace the living lure.
An opt-in shorter source-paid REST after first Gold woke at tick19249 with
HP41/66/40 and food -485/84/-341 instead of the full-rest tick19361.
It changed live Worm positions: the lure stopped on an all-vertex blocked
frontier at `(9,26,N)`, tick19428, HP34/58/33. The shorter-rest trial was
reverted; it needs a route that handles that actual occupancy.
An opt-in source-paid attack trial against Worm31 reduced its first creature's
HP from 155 to 98 over eleven attacks without a kill or food drop. The party
reached the Ghost frontier at `(25,18,W)`, tick19825, HP42/11/33, but could
not pay the required Des Ew cast. A one-attack variant reduced Worm31 to
128 HP, then stopped at `(10,28,N)`, tick19441 because the current planner
found neither a nearby Worm nor a valid Wasp frontier. Both trial edits were
reverted. A useful combat route must preserve the later Ghost spell and
handle the changed live occupancy; no food recovery was proved.

## Normal-resource PC34 map 9 north side branch (2026-12-21)

The source-paid original-media route opens Door97, carries the Lightning Bolt
scroll, opens Doors122 and 132, triggers sensor252, and picks up the unique
original chest after the native upper pit fall at `(9,7,N)`, T34558,
HP9/18/13. Public chest input extracts its uniquely owned Green Gem; a
public drop activates sensor253 and opens Door98. Twenty-four ordinary
movement inputs reach the native stair and map9 `(12,0,S)`, T34615,
HP9/19/13, with all three champions alive and the chest and Gem uniquely
owned. This north landing is a side branch: the original corridor ends at
`(12,3)` with a wall at `(12,4)`, and no live or terrain route reaches a
map10 stair or floor food from the landing. Public reciprocal stair input
returns to map8 `(10,4,N)`, T34617, HP9/19/13, with chest and Gem uniquely
owned. Find a source-paid alternate stair or puzzle route toward map10.
The focused replay uses 160 native REST ticks and finite original-flask Vi;
no state refill or pose write is involved. Assisted route topology does not
establish this normal-resource continuation beyond the north branch.

## Earlier normal-resource PC34 map 7 Ghost corridor (2026-12-21)

The continuous original-media replay now stores three native 81-weight
Boulders through public floor input at map 6 `(25,25)` and moves the original
chest through public inventory input. All four keep unique owners; party
loads become 171/163/37. The same source-paid route enters map 7 `(12,20,E)`
at T33391 with HP24/29/7. Ordinary movement reaches `(17,15,E)` at T33421,
HP13/10/5, but the live-group-aware route to Solid Key `(20,2)` is blocked
by Ghost118 until the paid cast above. A strict no-adjacent-Ghost planner cannot
leave the eastern stair landing, and the alternate map 6 stair `(22,29)`
is not reachable from the live map 6 pose `(25,25)` in this replay. Check
public-input Ghost avoidance or one paid Lo Des Ew and source-owned food
before claiming the key; CHANI has 13 mana, enough for only one 12-mana cast.

## Earlier normal-resource PC34 map 7 Solid-key approach (2026-12-21)

A source-paid IAIDO power-two Lo Vi at the actual map 6 stair raises HP
16 to 38, spends mana 6 to 0 and restores the original flask. The continuous
original-media route then enters map 7 `(12,20,E)` at T33404 with 17 live
groups. The Solid-key approach fails at `(15,19,E)`, T33421, HP 0/3/3.
Inspect native needs and nearby group timing before choosing an ordinary
map 7 route or further paid recovery. No Solid key is claimed by this
normal-resource run.

## Normal-resource PC34 map 6 live-group survival (2026-12-21)

Feeding the original Corn2890 to depleted WUUF raises his native food from
-275 to 325 at T33103. The continuous original-media run reaches the map 6
stair at `(25,25,N)`, T33361, with all three alive and five initial live
groups. The next route stops at `(28,26,N)`, T33397, HP 17/0/7 when IAIDO
dies. The later paid Vi and map 7 arrival are verified above.

## Normal-resource PC34 map 5 descent survival (2026-12-21)

Original food ThingE8E0 and five ordinary inventory transfers give every
living hero a two-tick native movement cadence. The continuous original-media
run crosses both real Timed Solid pad windows, picks up Solid288F at T33063,
consumes it at the original lock, and eats Corn2890 at T33103. The map 5
descent controller originally reached `(4,29,N)` at T33215 with CHANI/
IAIDO/WUUF HP 68/67/0. The later Corn recipient decision solves this
frontier, as verified above.

## Normal-resource PC34 Timed Solid frontier (2026-12-21)

The continuous original-media replay retires southern group43 with two
native Katana attack receipts (81 to 33 to 0 HP), toggles the two original
AND166 inputs, and picks up the third uniquely owned Iron282E at T32905.
The earlier four-tick movement cadence prevented the pad crossing at T33240.
Source-paid load sharing now solves this timing frontier, as verified above.

## Normal-resource PC34 southern ring obstruction (2026-12-21)

The continuous original-media replay transfers an original backpack item to
make room for paid Vi, raises IAIDO from 51 to 66 HP, applies native F0070
formation, and opens map 5 Door72 with public input. It reaches `(15,22,E)`
at T32831 with HP 68/66/36. Live group443 occupies `(17,22)`, cutting off
the prior empty-ring route to the two southern wall buttons. Its native
retirement and the third Iron are verified in the newer checkpoint above.
No resource or dungeon-state write is part of this normal-resource route.

## Normal-resource PC34 corridor after TP54 (2026-12-21)

The continuous original-media route now crosses TP54 at T32169 after its
native destination occupant moves. At map 4 `(9,17,N)`, group 41 stands on
the adjacent `(10,17)` tile and blocks every F0702 path to the planned
`(12,15,E)` approach. A diagnostic 128-tick native idle kept the party alive
(HP 68/48/35) but did not open a route; no stationary wait is claimed as a
solution. Seek a source-paid lure, alternate path or real attack that opens
the corridor while conserving the four riddle items. Door60 and map 5 remain
unverified with normal resources.

## Normal-resource PC34 TP54 frontier (2026-12-21)

The continuous original-media route now carries the four original Bow,
Mirror, Blue Gem and Coin riddle icons through the Treasure Stores, and
closes the native return pit. Three source-owned Worm 33 Rounds pay for the
Bow return without changing earlier resident combat. At map 4 `(3,20,N)`,
T32151, HP 68/47/35, the TP54 preflight rejects the combined exact F0704
projection or unoccupied-destination assertion. Determine whether native
group occupancy at `(9,17)` or changed source portal geometry blocks that
hop. Wait for a moving owner only if the live destination is occupied; retain
actual portal input, sound and ownership checks. Map 5 remains unverified
with normal resources.

## Normal-resource PC34 Bow return after paid map 4 Vi (2026-12-21)

Two source-paid arrival Vi doses raise IAIDO HP 27 to 57 and permit the
original Bow pickup. The ordinary upper-shortcut return reaches map 4
`(0,13)` at T31235, but IAIDO has zero HP. At arrival CHANI has Healing
skill 1, IAIDO and WUUF skill 4; CHANI's 30 mana cannot fund another native
Lo Vi at her current skill. The nearest original map 4 floor ration is at
`(11,8)` with 990 nutrition, but the live F0702 planner cannot reach it from
`(1,8,W)`. A lower-stair return from the Bow floor was also blocked by live
map 3 topology at `(10,9)` before any return input. Find source-owned food
or a shorter safe route while preserving all three living champions; the
map 5 handoff remains unverified with normal resources.

## Normal-resource PC34 after native map 4 arrival (2026-12-21)

The continuous original-media normal-resource replay now reaches map 4
`(1,8,W)` at tick 30870 with HP 68/27/14, 12 native map 4 groups, 30 retained
owners and unique key equipment ownership. Bounded controller choices use
real movement, paid Vi, a native Worm Round and per-tick HP/event ledgers;
they do not write resources or dungeon state. The map 4 riddle continuation
still fails at tick 31040: IAIDO is at zero HP, with food -524 and stamina
zero. Preserve the map 4 arrival as a verified milestone and find a
source-paid route that keeps the party alive through the riddle and map 5.

## DM1 wall sensor visual verification

The opt-in PC34 static owner page now excludes opaque F0107 wall-ornament
pixels. Add the separate readable-inscription glyph mask before admitting
those views; full multi-sensor viewport parity remains open.

Compare multi-sensor wall ornaments against a matching original-media frame.
The focused metadata regression verifies source ordering, including zero,
without establishing full viewport pixel parity.
The ReDMCSB [Bugs and Changes](http://dmweb.free.fr/Stuff/ReDMCSB/Documentation/BugsAndChanges.htm)
portrait-over-ornament case explicitly concerns custom dungeons; the
original DM walls lack the competing sensors in that example. It is a
reference for sensor ordering, not a matching original-media pixel oracle.

## Normal-resource PC34 continuation after prisoner release (2026-12-20)

A local original-media continuation from the same prisoner release reached a
previously hidden controller gate: the finite Vi preparation was attempted at
map 3 `(4,3,E)`, where the nearest resident Worm was three squares away, even
though the gate required four. Moving that preparation to `(3,3,E)` preserved
the original flask, Katana, mana payment and native input receipts. Deferring
the next approach until the real Katana cooldown expired then reached tick
31129 with all three champions alive and certified damage to resident groups
33 and 36. At `(10,6,N)`, IAIDO had 78/775 stamina, below the controller's
one-eighth action threshold, while groups 33 and 36 occupied adjacent squares;
no safe edge was found. A separate local trial that removed the stamina
threshold from the combat loop failed earlier at tick 30915: the shared
Katana test helper still enforced the same threshold at 95/775 stamina, so
no source action was attempted. ReDMCSB `MENU.C` F0407:1623-1624 deducts
stamina for the actual action without this test-only one-eighth gate. These
are controller diagnostics, not a passing map 4
handoff or evidence that the game engine needs a combat rule change. The next
route must preserve finite food and stamina or find a genuine bypass before
the residents close the stair approach.

A source-driven follow-up removed that gate from both the combat loop and the
shared Katana input helper. Original-media replay then accepted a real action
at 89/775 stamina (damage 5, native player-attack receipt) and further actions
at lower stamina. The route still failed at tick 31071: group 33 blocked the
only retreat at map3 `(11,4)`, group 36 attacked from `(11,3)`, and IAIDO died
after the genuine prepared Vi dose had already been consumed. This proves the
low-stamina action is available but does not make the current two-Worm corner
survivable. The next tactic should avoid entering that cul-de-sac while both
groups remain live, or use source-paid ranged damage before contact.

Reference cross-check: Greatstone's [DOS PC 3.4 level-four map](http://greatstone.free.fr/dm/db_data/dm_pc_34/dungeon.dat/map_4.html)
places the map-3 down stair at `(6,8)` immediately behind the portcullis at
`(6,7)`; its other adjacent tiles are walls. The observed four resident
transports and later occupied stair approach must therefore be solved in that
same narrow corridor. The matching [DMWeb creature-generator reference](http://dmweb.free.fr/community/documentation/dungeon-master-and-chaos-strikes-back/creature-generators/)
describes generated HP separately from these original resident groups; the
controller must not treat a generated Worm's easy retirement as resident
combat proof. ReDMCSB `CHAMPION.C` F0331:2387-2412 charges food and water
during stamina recovery, which explains why a long idle or repeated kiting
loop is not a free resource solution. ReDMCSB `MENU.C` F0401:967-984 checks
actual fear resistance against the source random draw; at the observed skill
and resistance, the available War Cry and Calm actions do not guarantee a
fleeing Worm. A diagnostic run that removed the controller's contact-edge
avoidance reached the same tick-31129 frontier, so that single guard was not
the reason the stair remained blocked.

A further controller trial selected the original resident actually occupying
the requested waypoint before falling back to the nearest resident. The
normal-resource replay reached tick 32920. It authenticated both native deaths
of resident group 36 through the existing melee/death/ownership ledger, and
the stair path became temporarily open several times, but subsequent real AI
movement closed it again before the party crossed. IAIDO died at map3 `(9,2)`
after group 34 attacked during a real Katana cooldown; CHANI and WUUF had
already fallen below zero food. This longer run shows that targeting the
waypoint occupant is useful, but still does not establish a surviving native
map-4 handoff. The next controller attempt should preserve an exit from the
northern cul-de-sacs and obtain authentic food before extended resident
combat, or find a genuine earlier passage while the stair path is open.

A read-only map/source cross-check found another controller mismatch:
Greatstone marks map3 `(6,5)` as a trick wall; the prisoner-release receipt
proves its open bit, and ReDMCSB `CLIKMENU.C` F0366 admits open/imaginary fake
walls for party movement. The controller's side searches had filtered that
tile out after F0702 had already accepted it. Including source-passable fake
walls in those searches is correct, but the normal replay still reached the
same tick-32920 death; this was not the missing stair route by itself.

A bounded original-media Fireball diagnostic at map3 `(0,3,S)` found resident
group 33 at `(0,5)`. CHANI's actual Lo Ful Ir cost 13 mana, created one
authenticated native C14 and hit both Worms after the real flight, changing
their HP from 147/152 to 143/148. That is eight total HP for the paid cast,
so this specific low-power ranged tactic cannot economically retire the
roughly 300-HP group before the current food/stamina frontier. The diagnostic
code was removed after observation; no spell damage was inserted into the
resident lifetime ledger or counted as a passing campaign result.

The focused original-media replay now passes the previous map 3 west-food
checkpoint, the generated Door55 Worm's two native deaths, the original
Door54 button and the original prisoner release with all three champions alive.
Normal input changes formation through F0070 and pays for one antivenin
and one Vi after the crush; the
source-owned food drops and flask are preserved. The continuous normal run
then reaches the resident Worm combat near map3 `(10,6)` but cannot yet
complete it with finite food, stamina, and HP. A separate local trial brewed
a paid Vi at `(3,3,E)` and reached tick31129 with IAIDO alive, but the
resident groups still blocked the stair route. Find a surviving native route
past this frontier before claiming the map 4 handoff. The local
original-media profile reports fear resistance 10 for Magenta Worm;
ReDMCSB MENU.C F0401:947-987 permits a War Cry to frighten it only when
the real random draw reaches that resistance. At the observed Influence
levels 2/3/3, War Cry has a range of only 5/6/6; Teowand's Calm reaches
range 10, whose draw is still below 10. Neither can frighten this Worm
at this point. No map 3 stair bypass has been verified. The assisted full
ending remains separate evidence.

A bounded native idle trial at `(11,1)` did not expose a path to the
occupied stair approach over 128 ticks; the party later lost WUUF. Mirror
lifecycle, asset census, and focused plate/door checks do not prove all
rendered pixels or interactions.

## Earlier normal-resource PC34 Creature Cavern diagnostics (2026-12-20)

The earlier original-media replay with the normal-resource profile
passes the live Copper Mummy, fountain and gate, the first map-2 descent,
central chest, Matrix Gold and first exit lock. Its normal-resource controller
omits five extra idle ticks after each Katana Slash in the Copper and northern
Mummy encounters; the existing cooldown paths still consume native ticks.
The assisted profile retains its former timing. That replay's next
stop was Creature Cavern group 19 at tick 13157, map 2 `(17,24,E)`:
WUUF drops from HP 8 to 0 during the attempted long shelter retreat. The
replay does not prove a complete unassisted campaign. Find a surviving route
using native movement, combat and healing before claiming later progression.
At that pose the live group is adjacent at `(18,24)`. The controller's
four-step native retreat finds no free move, so merely calling it before the
shelter does not change the failure. Skipping shelter recovery at that pose
also leaves the same death at tick 13157. A separate, reverted trial avoided
under-skilled Fireball attempts for all creature types: it reached the
central room at tick 14048, then a different live group killed WUUF during
the attempted Time shelter route. These are controller diagnostics, not
evidence of an engine combat defect or normal-resource completion.
A narrower reverted trial avoided under-skilled casts only against group 19.
It killed that original group by tick 13554, passed a real Time shelter and
continued through the Gem corridor, but WUUF died at tick 19752 near
`(19,14)` while group 50 still had two creatures. The next controller work
is a surviving native route or recovery at that second live-group frontier;
the trial is not a passing campaign result.

## Gold57 and subsequent campaign verification (2026-12-15)

- The normal-resource Gold57 endpoint passed. This older replay lost a
  champion during the Copper route; the 2026-12-20 section above supersedes
  that failure and records the later Creature Cavern stop.
- The assisted first map 2 descent passes. Continue the assisted campaign
  through later maps and independently verify normal-resource progression.

## Normal-resource campaign continuation (2026-12-15)

- The native PC34 Iron/Solid prefix passes at map 1 (9,3,W), tick 2372.
- The earlier live Mummy6 attempt after AND55 lost a champion. The
  2026-12-20 normal-resource continuation above now survives that group.

## Native projectile integration and current campaign gates (2026-12-14)

The new I34E F0165 port passes 25 constructed targets in 27 runs, including
the four focused components and shared-runtime regressions. A root-local
authenticated DOS English 3.4 first-Gold prefix also passes at tick720 with
normal resources and explicit native-boot selection. A fresh complete campaign on
those archives, normal-resource completion, other editions and physical SDL
remain open. Earlier assisted ending and route results apply to their own
recorded runtime snapshots.

The separate private-controller replay on the previous C040 runtime reached Chaos
with the original Axe and complete Firestaff. Its cage controller placed
opposite cages 120 ticks apart despite the original 100-tick lifetime. A new
source-reviewed deadline/pose controller stops before its first cage because
the east casting pose is unreachable in that snapshot. A bounded real approach
is being prepared; FUSE and authenticated END phase4 are still required.

A private normal-resource continuation verifies real alternate-caster Lo Vi
payments, recipient HP, flask restoration and handoff with the paid C11 still
pending. A real recast extends that event by the original half-distance rule.
The next stop at tick4791 clears the runes without the successful cast phase
expected by the Vi helper; validate that source failure and restore custody
before resuming tactics. Normal Copper and later levels remain unverified.
These controller headers are not included in the C14 component publication.

## First required-Axe custody transition (2026-12-14)

A read-only diagnostic captures the first transfer at tick28074, party map9:
(23,7,N). Allocated raw/typed C04 group103/type2 holds Axe141e, with one full
Thing1067 floor owner at map9:(22,7) and one coherent current-map ACTIVE row.
The later map10-entry query has no projected off-map floor/ACTIVE owner; this
alone does not prove a canonical orphan. Recover through fresh same-map
carrier admission and real combat/drop/pickup before leaving map9. Keep the
required-item endpoint and fresh lethal/drop guards; do not hunt a cached
record by index alone. The diagnostic was intentionally stopped after these
facts, with owned processes reaped; it is not a full campaign result.

## Normal-resource continuation (2026-12-14)

The four-key native first-Gold prefix passes at tick720 with both champions
alive and no resource assists. The separate map2 prefix stops before AND55 at
tick3712, fault0, on the Vi helper's mana assertion. A read-only debugger capture
shows initial8, paid4 and actual5/max11: original F0331 adds exactly1 at that
phase (criteria32, wisdom40). Preserve exact rune payment and verify the source
regeneration gate; do not add resource support or a +/- tolerance. The map2
endpoint remains unverified until the corrected phase oracle passes.

## Latest assisted native replay (2026-12-14, runtime 11755e7ba)

The current published Loss/input runtime reaches Level 13 at map12:(5,3,S),
tick 39000, native fault0. Zoooom, the original Level 12 locks and moving pits,
Master Key pickup and the northern descent pass. All five checked keys remain
uniquely carried. The required Axe141e has one global reference but no party
owner: C04 record 103/type2 references it in Slot, with nonzero HP words, but no
verified physical floor owner. Nonzero HP and Slot alone do not admit a living,
reachable group. Locate the first custody transition and validate raw/typed
allocation, floor chains and ACTIVE/cache ownership before choosing recovery.
Keep the endpoint's party-carry oracle and genuine kill/drop/pickup guards.

This replay completed with exit1 after 968.35s, without a signal interruption;
owned processes were reaped and input files stayed unchanged. FUSE/END was not
reached. HP/mana/stamina support was enabled; no ZERO_HP_BEFORE_ASSIST marker
occurred. This remains assisted coverage, not normal resource balance.
The earlier interrupted Level 11 and older floor-Axe runs below are historical
results from different snapshots, not the current custody result.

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

## Current source-input verification (2026-12-14)

The coherent ordinary-input build passes fifteen focused targets, including
F0361 raw-word dispatch, real SDL queue filtering, current-mouse hold ownership,
and the twelve retained input/compatibility controls. The F0003 native,
compact-success and rollback controls also pass. These are bounded constructed
controls, not complete physical-input or campaign parity.

Root-local authenticated DOS English 3.4 NEWGAME, Hall scroll placement,
object names/cursor pixels and genuine recruited-food continuation controls
pass with this build. The cursor control covers 605 original Things. The Hall
control recruits a third actual ration owner and completes paid food before
resuming the retained raw-key command. The complete object control also passes:
976 original records in Original/V2.1 inventory roundtrips, 43 chest residents,
and original C08 food completion. These component results do not prove a
continuous campaign or normal resource balance.
The normal Original frontend completes two genuine resurrections in a real
X11 software window without debug mode, using SDL-queued complete keypresses,
source-state/presentation waits and no boot/resource overrides. This is bounded
scripted transport/presentation coverage, not physical mouse or GPU parity.

The first new-input campaign stopped at Zoooom, map9:(23,18,S), tick27172,
native fault0, because its movement period was 4 rather than the earlier 3.
Actual paid Vi treatment and a source speed precondition now pass the unchanged
southern-edge sequence at tick27514 and continue into Level 11. That replay was
interrupted by SIGTERM at about tick31556; its full endpoint remains unproved.
The historical Level 13 result below is not a result for this new input build.

## Current native campaign verification (2026-12-14)

The current English input cohort passes twelve constructed/compatibility
targets in a coherent Linux build, including typed FIFO, F0357, original freeze, modal/terminal routing,
CSB save-wire compatibility and the retained stolen-container UI control.
An original-media selected-menu NEWGAME test starts the native 467-slot backend
and makes one ordinary Hall movement without boot or resource overrides.

Continuous campaign verification is still open. The typed-queue cohort passes
all three corrected food transactions, generated Skeleton/Arena, Ruster,
chest transfer and Level 10 chest opening. The native map-handoff correction
now passes the previously rejected return stair at ticks20473→20474 and the
continuation returns to Level 10 with the Ra Key, defeating Snake126 while
retaining it. Level 11 Skeleton/Cross Key, western branch and southern Door136
routes also pass. The private controller now recognizes its own freshly paid
Des Ew retirement of Water Elemental150 instead of attempting a second kill.
The next continuous replay passes the Ruby detour, Level 11 exit and Level 12
Topaz/Emerald/Ra keys, green wall and moving-pit cycle. Paid Vi healing using
the party's original flask reduces the movement interval from 4 to 3; the next
replay crosses the live pits, retrieves the Master Key and descends to Level 13.
It stops at map12:(5,3,S), tick39088, native fault0: all five checked keys are
uniquely carried, but the earlier Axe has one global owner and is not in the
cursor or direct champion slots. A separate read-only replay locates its unique floor owner at map9:(0,30),
already before late Vi treatment. A paid Giggler death at that square is
correlated with the loss; the theft itself is not separately proved. Genuine
post-kill pickup and subsequent party carry are being tested. This is
assisted coverage, not a normal-resource or full FUSE/END result. Older
View1873312 results remain separate historical coverage.

A local real-window SDL route now completes two genuine resurrections using
source-state and actually presented candidate waits. Both candidate panels
close; the final script is consumed and the party contains two champions.
This bounded route uses no boot/resource overrides and is not full input parity.

Next checks:

- Continue the corrected native route toward genuine FUSE/END.
- Extend physical input verification beyond the two-recruitment SDL route.
- Complete PressingMouth/closed-imaginary-wall hold ownership and cursor/render
  behavior, raw keyboard coverage and full physical SDL input verification.
- Keep normal-resource balance, save/load, presentation/audio and other-edition
  completion open. A unique global item owner does not prove party carry.

An earlier assisted original-media replay, before the private equipment-recovery
controller change, used the published source-ordered English C38 runtime. It
passes the corrected map3 and map4 routes, the three original map5 Iron
locks, the clock/Solid sequence and the stairs to map7 (in-game Level8).
The original Arena chest key is retrieved through real chest input and
stored in another champion's genuinely empty backpack; the empty chest,
exact key identity and restored action hands are checked. That replay stopped
at map7:(3,9,W), tick18142, native fault0, on the route to the Solid-key
lock. The lock and later levels are not passed with this runtime. The
controller exhausts its 512-decision Mummy22 route after Giggler21 steals
the required Katana. A source-correct equipment recovery phase is not yet
verified; increasing the budget would not resolve that assumption.

The Gem preparation originally could not satisfy its exact HP readiness check:
WUUF had current HP2000 with maximum999 after a native maximum change. The
private declared current-to-existing-maximum assist now handles that case,
without changing maxima or reviving champions. This assisted result does not
establish normal resource balance. The private controller changes are not yet
a published campaign implementation; later levels remain unverified with this
runtime.

The earlier real-window movement-overtaking gap now has a shared accepted-parent
FIFO and focused regression coverage. Broader physical input remains to be
verified; longer scripted waits are not evidence of input-order parity.

The PC entrance central-strip crop is corrected with a 32-frame source
oracle and authentic renderer captures; broader entrance timing and other
platforms remain separate verification work.

An earlier live-Luck runtime passed the prisoner route and reached map4
(in-game Level 5), then stopped waiting for Couatl42 alignment at the closed
grate. Those later checkpoints belong to that earlier attack/RNG ordering.

An earlier runtime, before the live-Luck correction, reached map8 (in-game
Level 9) after retiring three Ghosts, the Giggler and three blocking Mummies,
opening the Solid lock and crossing the Arena route. It stopped during the
Axe/Ruster fight with HP104 remaining after 30 logged attacks; the exact
break condition was not logged. That is historical coverage, not a result
for the corrected Luck runtime. A separate test build reobserves the moving
Ruster after cooldown and logs each existing break phase; this later route
remains unverified with corrected Luck. Continuous native FUSE/END, normal resources, default
native startup and physical SDL remain open. Optional unreachable hunts
remain deferred coverage.

Apple IIGS 2.0/2.1 C009 now selects limit 20/21 from the authenticated
G20/G21 program identity at native startup. Both revisions share one graphics
hash, so graphics identity alone cannot select this limit. ReDMCSB
`MOVESENS.C F0276:1722-1727` defines the two numeric branches. The original
media startup regression checks the bound limit for both revisions.
A focused original-media startup check passed for G20 and G21 with
`SDL_AUDIODRIVER=dummy`. The complete IIGS startup regression now also passes
for both original disk images. Its earlier stair-torch pixel assertion used
the first of two wall sensors; ReDMCSB `DUNGEON.C F0172:2600-2624` lets the
later same-face storage sensor replace that ornament. The corrected test
checks the visible second graphic, both raw map ornament indices, and every
opaque/transparent pixel in the native D1C box. Physical display and audio
parity remain separate work.

The combined ABI64 runtime passes 15 focused targets, including English Giggler
theft/inventory, PC sensor priorities,
saturated countdowns, unchanged AND
signals, both constructed smoke policies, pit publication and genuine C08
transport of 70 linked things.
Per-landing F0187 and resident ATTACK partial-death event cleanup have focused
regressions. Live fleeing after partial death, detached smoke, full-pool/drop failure ordering
and the older invalid whole square-transport fixture remain open. Physical SDL input, audio
and visual verification are still required.

Earlier coherent-runtime tests cover native FUSE/PIT and five C24
retirement/reuse cases, together with the existing C24 regression. A fresh
continuous campaign through actual FUSE/END remains required. Default native
startup, normal-resource completion, save/audio/visual and other-edition
parity remain open. The 32-record post-win receipt history is bounded and does
not establish arbitrary retire/rebirth capacity parity. M11's remaining
packed-direction consumers and sparse/mixed-direction controls remain open.

Native C77/C78/C79 shield/footprints publication and expiry pass nine
constructed cases, including payment, WORD/byte wrap and full-queue prefixes.
Exact redraw timing and broader scent-window cases remain open. The pit
partial-death transport publication and full-death HP clearing now have focused
passing regressions. Do not equate any of these components with a full native
campaign. Default startup and normal-resource completion remain open.

## Combat and resource follow-up (2026-12-12)

English I34E F0311 derived Dexterity and RNG ordering pass reference vectors
and actual C38 controls. English native F0193 now has five constructed source
controls and two actual M11 inventory cases. Other-edition theft and original
BUG0_12 stale inventory Next tails remain open. The English-policy ordinary
F0230 live Luck snapshot, signed bounds and exact-byte writeback now have focused
passing controls. Native cached-direction admission also has a constructed API
regression; that does not establish a genuine full-world or campaign result.
Ordinary native English C38 target/attack/aspect/sound/continuation order now
has focused passing controls, including terminal handler-error propagation.
Player F0231 and unbound/other-edition Luck, complete F0230 damage/fatal prefixes
and broader pool failures remain open. F0166 reclamation/capacity and a failure
before first C48 publication are unproved. The separate public F0212
NULL-reservation wrapper retains its older FFFF/rollback policy; the new
source-bound creature birth does not establish parity for that wrapper.
Do not repeat the superseded REST-wake,
AND55 or first-descent investigations: the published assisted map2 run passes
those boundaries, including real food collection before AND55 and original
Gold57 object transport. See [verified results](DONE-dm1.md).

Normal-resource completion remains unproved. The current native controller
loses CHANI before the first stairs at tick7058; an older compact-controller
experiment loses IAIDO to Worm34 after paying a real MELEE25 cost. These are
negative controller observations, not proof of an engine damage bug. Stop
optimizing those combat bots while native map/puzzle/event coverage is
incomplete. Use the explicitly logged, authorized resource assists for that
coverage and retain strict item, owner and puzzle checks.

Manual UI, physical display/audio, original-binary timing and remaining
editions stay open. Default M11 construction remains compact; a historical
assisted END replay does not establish a fresh native END result.

## Native PC34 startup integration (2026-12-12)

Opt-in authenticated factory English I34E NEWGAME now constructs the native
pool before F0196/F0195 and validates source capacity 467. A local original-ZIP
probe reaches actual map1 with 15 physical groups, 15 ACTIVE owners and 15 C37
events, then advances eight native ticks without fault. A later bounded
normal-resource run performs real Mummy combat, original key/lock interaction
and first Gold gate passage at tick 699 with two living champions. The
native capacity 467 endpoint has fourteen physical/raw/ACTIVE owners and fourteen validated C37
rows, without fault. Default M11 construction remains legacy.

Complete ordinary startup integration and a fresh native campaign before
claiming full native playability or parity. Keep save/import, unsupported editions,
custom dungeons and source-unowned probes separate and fail closed. Capacity 2916
is not admitted or tested by this factory-data result. Never reset a populated
legacy timeline to switch backends; initial source producers must use the
selected native pool from construction.

## Loaded native movement callers (2026-12-12)

The loaded-owner C04 union validator now passes two genuine-admission native
controls and eleven existing compact controls. Current-map native byte5 is
its authenticated ACTIVE source slot; typed formation remains packed.
Invalid source-slot ownership rejects without mutation. This closes the shared
validator mismatch, not full movement parity.

Core teleporter execution now has actual constructed coverage; see
[Native ACTIVE direction projections](DONE-dm1.md#native-active-direction-projections-2026-12-12).
World-aware FUSE/PIT and GameWon C24 retirement/reuse also have constructed
runtime coverage; see [the verified scope](DONE-dm1.md#native-fusepit-and-c24-lifetime-ownership-2026-12-13).
These results do not establish actual M11 Chaos escape or a fresh complete
original-media native campaign. Physical restore/partial-publication and generic WANDER
continuation RNG order remain open. Later full-route test readers need native
physical-slot/raw-union adaptations; live ACTIVE count must not be equated
with retained source-slot storage. No raw alias repair should be needed.

## Native sensor continuation gaps (2026-12-12)

Failed native F0268 insertion now marks the continuation terminal, and
reaction-owner failure branches deliver their existing XP prefix once. A
combined nine-case constructed control covers a genuine admitted C37 move,
retained C20/first remote, three switch sounds and 150 source-scaled Steal XP.
It does not establish all F0267 owners or native campaign parity.

Keep physical unlink/link ordering and arrival-failure source restoration
(Plan B), generic WANDER's next-deadline RNG draw before physical F0267,
and generic F0249/F0215/F0188 failure receipt ownership open. Original
sound-before-OnceOnly ordering, receipt-buffer exhaustion, party
preflight/rollback and wall paths need separate coverage.

Audit F0165 reclamation and movement rollback separately. Preserve the admitted
English PC34 priority0 policy. Complete native startup integration and original-
media native campaign coverage before claiming full native playability or parity.

## Source CM2 and regression follow-up (2026-12-12)

Extend the bounded native first reaction roll of zero blocked-party slice to the remaining
F0209 semantic/terrain branches using independent source RNG/heap oracles.
Preserve genuine partial publication on full native capacity. Verify unchanged
NOT_SELECTED fallback behavior separately; selection does not prove that the
legacy fallback itself matches original AI. Complete ordinary native startup integration before claiming a native campaign.

The existing compact packed-directions C37 test fails identically on public2445
and the corrected candidate. Its inherited target(-1,-1), party-on-wall setup
and assumption that the only exit must be taken do not prove the required south
move. Keep the issue open. Build a coherent PREINPUT APPROACH target and valid
party tile, then derive F0200/F0228/F0202/RNG and movement results independently,
including a rejected fourth-candidate case. Do not copy current coordinates
into the expected result or force exhaustive exit search into the runtime.

## Paid projectile follow-up (2026-12-12)

Paid PC34 C2 birth and the source-full/no-eligible NoBirth case have normal
and sanitizer component coverage. Native F0165 reclamation now has constructed
runtime/caller coverage; original-media integration remains open. Audit the
host runtime-full/raw-free capacity gap separately. It is not allocation NONE.
Verify the merged Fireball observations through actual public casts, then
integrate per-creature damage/death evidence into the normal-resource route.
Native startup, remaining statuses and a fresh complete campaign stay open.

## Native projectile follow-up (2026-12-12)

Opt-in authenticated I34E NEWGAME now constructs the native pool before
initial producers and validates genuine ACTIVE owners; see
[Native PC34 startup integration](#native-pc34-startup-integration-2026-12-12).
Ordinary default startup and broader edition admission remain open. Keep killed/deferred completion,
capacities and the continuous original-media campaign open. Per-creature
Fireball cause/death/drop observations and their controller integration still
require runtime verification before they can support campaign transitions.

## Approved Modern presentation target (2026-12-11)

Validate the opt-in source luminance detail across additional maps, palettes,
and overlapping objects before considering default admission. The current
PC34 entrance, HoC and T447/T448 measurements cover a small set of poses.

Implement the approved [DM1 Modern design](docs/design/DM1_MODERN_APPROACH.md)
after the gameplay foundation: exploration/combat, inventory/containers and
optional map/journal. The plan distinguishes the final detailed viewport from
an initial UI prototype, source-owned rules from Custom variants, and actual
rendering from inert V2 interfaces. The user approved the mockups as the visual
target. An opt-in geometric viewport now runs in V2.1/V2.2 with a classic
fallback for unsupported source visuals. PBR/HDRI preview assets, CPU and
GPU shading, temporal resolve, bloom, blur, contact approximations and
exposure have focused component coverage; several GPU presentation effects
are prototypes outside the live host. The preview has no complete source
object artwork or full visual-state coverage, and the original-media Modern
campaign has not been verified. DM1 playability and parity remain first,
then CSB and DM2.

The opt-in map1 floor color calibration reduces source RGB error in three
authenticated poses. The authenticated Arrow Screamer cutout also restores
the obscured floor; verify broader live gameplay and visual parity before
default admission.

The source creature draw-list presenter now admits authenticated T447 and
Arrow frames with exact cutout masks. Extend Modern geometry and source
object coverage to the five-creature map1 `(0,19,E)` view; its current host
fallback is an existing visual-state guard.

The source projectile draw-list presenter reuses authenticated C14 slots
across Arrow and public fireball frames. Verify a live multi-projectile
source frame and broaden visual-state admission only with matching object
and static ownership checks.

## Latest unassisted route and native prerequisites (2026-12-11)

An unpublished normal-resource replay verifies original zero-based map3
prisoner release and four-group transport. Actual inventory input transfers
the uniquely owned Moonstone and Teowand to WUUF. Two paid Lo VI BRO doses
then remove the recipients' actual C75 events while preserving the other
hero's chain. A protected 255-tick REST completes without damage or owner
failure. The subsequent fight reaches T28838 with all three alive
(HP52/13/40), but exhausts its 256-decision budget and IAIDO's stamina.
Worm33 still has two creatures with HP119/121; more budget alone is not a
verified solution. One genuine Fireball needs a strict per-creature impact
ledger before it can join this replay. Map4 and a fresh complete END remain
unproved. Higher-level and assisted END results below are historical
snapshots. Ordinary M11 still uses the compact queue.

The checked native C04 allocator and C70–C74 status paths have component
coverage. C75, C77/C78/C79 and physical poison cancellation remain open.
Wire actual F0185/F0245/C65 source phases and killed/deferred completion next;
resolve the F0183/F0195 raw ACTIVE-index projection separately. C60/C61 alias
behavior needs edition-matched original-binary evidence. Complete remaining
status producers/consumers, physical F0323 deletion, capacities and startup
before asserting an ordinary native campaign. Preserve the strict resident
lifetime and source-owned damage/drop checks in the route work.

## Current natural PC34 continuation (2026-12-08)

The current working-branch natural DOS PC34 input replay exits 0 after reaching
map8, clearing map7's original three-Mummy group, opening its Solid-key door,
and taking the real stair at `(4,20)`. The heroes arrive at `(12,26,d2)` at
T31218 with 10 live groups. Lo Vi raises CHANI from HP4 to 18. The party enters
the original imaginary fake wall `(8,30)`, then reaches the far-side corridor
`(8,31)`. It moves to the west face of Door97 at `(8,23)`, clicks the actual
D1C button, opens the door and crosses it to `(10,23)`. There it picks up the
original scroll `0x9c0d`, reads its full text `LIGHTNING BOLT / OH KATH RA`
through the held inventory eye, and stores the same item in the party.

Ruster group57 at `(15,30/31)` remains alive. Five natural Katana attempts
dealt nine damage while party HP fell from `18/70/42` to `19/46/16`; repeated
melee is a poor route. At the scroll checkpoint CHANI/IAIDO/WUUF have Air skill
`4/1/1` and mana `10/8/22`. Lo-power OH KATH RA requires Air 5 and 17 mana;
no Lightning cast or damage is claimed. One real WUUF Lo Des Ven attempt
passed the source underpractice roll at Water 1/Wisdom 47 and paid 11 mana.
Campaign tracing found F0327 failed to copy the poison payload into the live
projectile. The runtime mirror now follows C14 kinetic energy for Poison Bolt.
F0412 gives this Lo/Water1 cast KE21; F0327 raises it to 24 and the replay
measures KE24→19→14 with stepEnergy5 before Ruster contact. F0216 calculates
impact attack1, and Ruster's Defense100 reduces damage to zero. The replay now
asserts KE14, impact attack1 and unchanged Ruster HP. From firing pose
`(11,30)`, Door133's west button approach `(17,31)` is unreachable while group57
blocks the corridor, but reachable in the same terrain search with groups
ignored. A full original map8 weapon census found no verified class-10 bow
ammunition; the subtype-47 item at `(3,1)` is outside Firestaff's weapon table
and has no group-free route from arrival. Earlier campaign ammunition remains
uncensused. In the actual replay Ruster advances to `(12,30)`, and WUUF's
ordinary War Cry changes its behavior to flee. Following the vacated squares
with normal movement drives it from `(13,30)` to `(17,31)`. Repeated War Cry
keeps it fleeing, but it blocks Door133's button square at `(17,31)`; a rendered
button click from `(16,31)` does not open the door. Party HP ends at `21/40/42`.
From that adjacent pose, CHANI's source-accepted Lo Ful Ir (Fire5, mana13)
creates a real Fireball projectile and reduces Ruster HP `194→192`; it costs
all of CHANI's remaining mana, so this is not yet a sustainable kill route.
Map8's only actual teleporters loop at `(2,30)` or send the party back to map7
`(15,18)`, so neither bypasses the corridor. Door122 at `(3,22)` can be opened
from its south side with ordinary movement and a real button click. From the
reachable corridor north of it, the group-free movement planner still cannot
reach Door132 at `(7,12)`. A test-only HP/mana and party-pose cheat placed the
party east of Door132; its real rendered button then opened it, and the normal
live-group planner plus 19 ordinary movement inputs reached stair `(10,5)` and
arrived at map index9 `(12,0,d2)`. This confirms the door and stair runtime,
but not the natural Door132 puzzle route. The continuous campaign-to-D probe
below now defeats Ruster with normal Axe actions under test-only survival
refills, opens Door133 and candidate-B sensor424, follows C's turn field,
defeats the live group blocking the way to Door122 with practiced native
Lo Ful Ir, and opens Door122 through its south button.

2026-12-09 Level 9 Ruster progression: the full PC34 campaign reaches map8
`(12,26,d2)` with the original Ruster group57 alive at 194 HP and carries its
map3 Axe onto IAIDO through normal inventory input. Live M11 movement reaches
the Ruster, and 83 ordinary Axe MELEE actions defeat it. Explicit test-only HP
and mana refills keep the party alive between attacks; no Ruster HP, position,
or combat result is edited. After the fight, ordinary movement reaches
Door133's west button, opens the original door, reaches candidate-B sensor424,
and opens its original fakewall at `(20,28)`. Ordinary movement then proceeds
through B to spinner C and its native 180-degree turn. Matching Ian Clark's
walkthrough, the party turns west at C, reaches `(0,30)`, then turns north and
reaches `(0,27)`. The route continues on the main spine through Door122 `(3,22)`
and Door132 `(7,12)` to D's north-button approach `(1,14)`. Native sensor351
opens fakewall `(1,12)`, and ordinary movement enters the original item chamber
at `(1,11)` and picks up its Torch, Drumstick and Stormring through normal
inventory inputs. This verifies the D-room passage. The later Gem/fireball
campaign continuation reaches the northwest sensor282 chamber from the north
corridor, not directly from D. Its relationship to the “far-north passage” in
Ian Clark's walkthrough is not established. The
Level 9 east stair to Level 10 is verified on this continuous route. E's
original sensor252 moves the chest to pit `(9,7)`; its wall button opens the pit
and native falling-item resolution sends the chest to Level 10 `(11,2)`. The
party descends the east stair, arrives at `(12,0)`, and picks up the chest by
its rendered floor-item lane. The latest continuous PC34 CTest opens it through
the normal inventory UI, extracts the original Green Gem exactly once, and
returns with it up F to Level 9 `(10,5)`. A campaign continuation clears roaming
group71 before group72, reaches the Gem stair, transfers the gem through the
upper pit, opens Door98, recovers original dropped items from map8 `(2,16)` with
rendered floor pickup, activates all six fireball plates with six distinct
native projectiles, and crosses the corridor. It then defeats group75 with
native Lo Ful Ir, reaches the chamber at `(7,0)`, walks to the NW wall
actuator `(3,2)`, opens fakewall `(2,1)` with sensor282, enters the chamber,
and defeats live Vexirk group74 with native Lo Ful Ir. Ordinary rendered floor
pickup recovers its Skeleton Key and the original Corbamite. It then uses
ordinary inventory and wall input at sensor283 to open Door100, re-equips the
Skeleton Key, opens sensor267's lock and ascends the original Skeleton Stairs
to map index7 (Level 8). The complete run passed in 147.84 seconds; combat
uses only test-only HP/mana refills.
Group70 blocks the route at Door122. The continuation pays for 38 real Lo Ful Ir casts, with
normal Fire practice and only HP/mana refills as test cheats, defeats the live
group, reaches Door122 at `(3,23)`, and opens it through its south button, then
opens Door132 from its east face and activates sensor351 from `(1,14)` facing
south. Test movement enters the D item chamber and takes the original Torch,
Drumstick and Stormring through ordinary pickup and inventory storage. Natural
movement also triggers E's sensor252. The south-face pit-button click then
opens the pit and sends its original chest to Level 10 `(11,2)`. Ordinary
movement takes the east stair and the rendered floor-item click picks up the
chest. Its Green Gem remains inside. The registered campaign test verifies this
continuous sequence on the
original PC34 archive. `m11_dm1_pc34_level9_campaign_ruster_to_d_testcheat_real`
passes in 138 seconds. This proves combat and gate progression under test
survival refills;
a cheat-free survival/combat replay remains open. Axe is slow: its action
receipts show frequent misses and small damage. A test-only Lo Zo cast also
uses normal keyboard rune input and the real cast zone from an artificial
pose at Door133. F0409 matches the lower 24 bits, giving packed sequence
`0x606b0000`, index14. The initial run found the prior map7 Fireball's C14
EventIndex stale; Firestaff now rebases a uniquely matched owner using the
staged C49 queue index. The rerun publishes a native Open Door C14 and opens
Door133 (`0x94→0x90`) while Ruster remains alive. That validates spell runtime,
but the artificial pose does not establish a natural Lo Zo bypass; natural
campaign progression instead uses the verified Ruster combat route above.

2026-12-09 route retest: `m11_dm1_pc34_level9_door132_west_face_real` passes
from its deliberately injected west-face pose `(6,12)`: the ordinary rendered
button opens original Door132. Its stair-to-west-face movement is a terrain
planner check with groups ignored; it does not simulate that approach or prove
a natural route. The longer `m11_dm1_pc34_campaign_level9_to_snake_real` also
passes: after the test-cheat Ruster/B/D setup, it verifies the continuous F-to-G
gem transfer, pit descent, Door98 passage, and F return. This narrows the
remaining Level 9 uncertainty to the natural route through its early gates and
Ruster encounter; it does not establish a cheat-free campaign.

The latest extension follows the DMWeb Level 10 Snake corridor from that stair
arrival to `(4,11,d3)` while retaining the RA Key and keeping original Level 10
groups active, except group125: its wandering Wizard Eye blocked the first west
tile in this run, so a test-only lethal-health edit invokes the native death/drop
cleanup to clear it. At Snake step 6, the original Skeleton group126 is defeated
with native Lo Ful Ir projectiles (8 shots; HP/mana refilled only for test
survival); its unique Wooden Shield drop is verified at `(12,15)`. This
establishes one Snake passage and one native fight, not the Zoooom route, the
rest of Level 10, or a cheat-free campaign.

The original inscription strings decode at `(7,30)` (“WHEN IS ROCK NOT ROCK”),
`(17,5)` (“WHAT IS UNDER FOOT IS SOON OVERHEAD”) and `(23,14)` (“LIGHTER
THAN A FEATHER”), matching DMWeb's sequence. Ruster group57 is still alive
after the five-attack probe. Sensor424 at `(24,26)` is a candidate for DMWeb's
button B: it is a once-only C001 click sensor targeting the closed fake wall
`(20,28)`, which the hintbook describes as B's secret chamber. This link is
not gameplay-verified; the earlier arrival survey found its approaches
unreachable. The map census shows four downward stairs at `(10,5)`,
`(14,17)`, `(16,27)` and `(19,29)`, plus VI potions at `(23,20)` and `(28,0)`;
access and pickup are unverified. The Level 9 walkthrough sequence includes
the gem/pit route, fireball plates, the NW Skeleton-Key chamber and central
stair lock, the Corbamite riddle, and the RA Key before descending to Level 10.
The campaign now verifies the gem/pit and fireball route, opens the NW chamber,
fights the key-bearing Vexirk, uses the Corbamite alcove, consumes the key at
the Skeleton Stairs, and ascends to Level 8. Ordinary movement reaches the
paired north-facing down stair at map7 `(8,19)` from `(8,20)` and returns to
Level 9 at `(16,25,d2)`. The continuous test defeats original group77 with
native Lo Ful Ir, opens Door74 at `(13,19)` through its rendered button, enters
the RA Key chamber, takes the key from wall `(11,16)` through rendered input,
and exits via main Level 10 stair `(14,17)` to `(16,12,d3)` carrying the key.
The separate east stair used to retrieve the Green Gem chest on Level 10 is
also verified.
Level 9 entry recovery passes; its safe-area extent
and later recovery remain untested. The next campaign work is to continue the
original levels through the natural FUSE/ending handoff. Save, audio, visual and other-edition parity remain separate open
work. RAR files remain out of scope. See the
[campaign evidence](docs/dm1/dm1_pc34_private_map5_campaign.md),
[DMWeb walkthrough](http://dmweb.free.fr/games/dungeon-master/solutions/walkthrough-ian-clark/)
and [FTL hintbook](https://mocagh.org/ftl/dm-hintbook1-alt.pdf#page=30).

2026-12-08 update: the original Level 9 stair at `(10,5)` now hands off to map
index9 after a test-only pose/resource cheat at Door132, followed by its real
button, group-aware planner and 19 normal movement inputs. From map index9, a
separate test-only forced-approach replay verifies F0705/M11 handoffs through
map index13. This does not close the natural Level 9 puzzle route or gameplay,
puzzles, combat, or ending on maps9–13. The replay does not edit game data.

2026-12-08 focused PC34 continuation: a fresh real-media replay with an
authentic CHANI mirror and controlled starting pose/resources defeats Ruster
with nine source-accepted Lo Ful Ir projectiles (HP `194→0`), opens Door133
with its original rendered button, opens Door122 and Door132 with their
original buttons, then uses 21 ordinary M11 movement inputs and the native
stair handoff to arrive at map index9 (Level 10) `(12,0,d2)`. The later
map10–13 transitions in that probe still use explicit test-only stair poses.

A separate probe starts at that verified north arrival, sets the 22 live groups
on the floor to zero HP as a test-only combat cheat, and confirms three
ordinary M11 forward steps to `(12,1)`, `(12,2)`, and `(12,3)`. This is an
alternate stair branch; it ends at ordinary walls on row `y=4` and does not
reach the Snake maze.

2026-12-08 PC34 stair-link probe: DUNGEON.DAT has four map8 down stairs
resolving to map9 arrivals `(12,0,d2)`, `(16,12,d3)`, `(18,22,d2)`, and
`(21,24,d1)`. A real-media regression uses a clearly marked test-only
approach at map8 `(16,28,d0)`, then ordinary M11 input takes the original
stair at `(16,27)` to map9 `(18,22,d2)` and the original stair at `(18,24)`
to map10 `(18,24,d2)`. The focused CTest passes. This proves an alternate
floor link and continuation only; the cheated approach does not prove a
natural route to that stair, and the Deceiver/Snake puzzle remains open.

2026-12-08 Level 10 PC34 entry audit: ReDMCSB movement collision treats a
normal wall as blocking in every direction (`CLICKMENU.C:F0366`). The north
arrival `(12,0,d2)` is a side branch ending at normal walls on row `y=4`; no
fake wall, sensor, or teleporter connects it to the main floor. The likely
Snake entry is map8 stair `(14,17)`, which resolves to `(16,12,d3)` beside
anchor A `(14,12)` and the inscription `(14,11)`. Ian Clark's DMWeb walkthrough
describes the north-facing inscription followed by the south/north/south/north
Snake route. A focused real-media test uses a test-only map8 approach and
combat clear, then takes the original stair and follows the S-shaped corridor
with ordinary M11 turns and steps to the Skeleton group at `(3,11)`. PC34 data
has no sensor on this tested corridor. The earlier claim of eight active reset
fields is unsupported and has been removed. A separate controlled combat test
recruits authentic CHANI, restores group126's original HP82 after a test-only
hostile clear, and defeats it with two accepted native Lo Ful Ir projectiles
(82→41→0), with test-only HP/mana/Fire-skill boosts. Its native death drops the
original Wooden Shield at `(3,11)`; ordinary pickup and IAIDO backpack input
preserve it. Ordinary M11 movement then reaches and picks up original Key of B
`0x2851` at `(3,12)`. Carrying it to the original north lock, a rendered keyhole
click consumes it, opens door `(2,10)`, and ordinary movement enters that
branch. A test-only combat pose, HP/mana refill and native Lo Ful Ir projectiles
defeat PC34's Wizard Eye group79 (HP164); its original second Key of B `0x2853`
appears on the floor with one owner. Ordinary travel through that branch,
travel to the drop square, and use of the second key remain open. From a
test-only pose on the Wizard Eye's actual death square, an ordinary rendered
floor-item click picks up the key with exactly one owner. From a second
test-only pose at the final lock, the ordinary rendered keyhole click consumes
it, opens door `(20,12)`, and ordinary movement enters that doorway. Natural
travel to the drop, the rest of the eastern exit route, the south branch and
floor completion remain open.
Natural Level 9 access and Snake reset behavior also remain unverified. Local
PC34 data has no sensors along the tested S-route corridor. It has twelve
sensor-driven teleport tiles around `(22–24,14–18)`, the separate “Zoooom”
ring from DMWeb's walkthrough. From the test-only final-door approach, ordinary
M11 movement reaches pad `(22,14)` and observes its target `(23,18,d1)`; the
next east pad `(24,18)` resolves to `(23,14,d0)`. This is only the start of the
ring. Tick-controlled ordinary M11 input reaches the east pad `(24,17,d1)` and
steps off onto the safe treasure square `(25,17)`. It contains the original
Stormring, Flammitt and Dagger; the rendered floor-item click retrieves the
Dagger. The southern ring edge `(22,19)` is a candidate exit, but its natural
step-off from Zoooom remains unverified. A 2026-12-09 ABI audit invalidated
the local Level 10 runtime-test results recorded below: the CTest executable
and manual probes linked against `libfirestaff_m11.a` built from commit
`138061b9aa`, while the test source came from a later tree that changed the
layout of `M11_GameViewState`. This invalidated the earlier runtime claims,
so the source library and tests were rebuilt after commit `16d43c9d32`. The
current-source reruns now pass `m11_dm1_pc34_level10_snake_entry_real`,
`level10_snake_combat_real`, `level10_zoooom_south_corridor_real`,
`level10_door125_button_real`, `level10_door125_route_real`, and
`level10_skeleton_key_real`. These remain controlled original-media probes,
not proof of a natural route from Level 9 or a complete Level 10. The stale
results remain invalid; no product bug was established by them.

Source-only PC34 map data gives a candidate route after Door125 is opened:
from `(6,23)`, follow the south/east perimeter via `(0,31)`, `(6,31)`,
`(16,29)`, `(20,28)`, `(27,18)`, `(25,13)`, `(23,11)`, `(21,9)` and the
already-open Door154 at `(21,8)` to the group-generator plate at `(21,7)`, then
approach the wall sensor at `(22,6)`. Sensor48 there targets the closed fake
wall `(23,7)`; Wizard Eye group101 at `(23,6)` is behind it and carries the
original Skeleton Key (`0x28a5`). This matches the hintbook's P-to-Q button
sequence. The static route crosses no original group square, but it does cross
the group-generator sensor472 at `(21,7)`, which can release nearby monsters.
It also uses the already-open doors at `(24,22)` and `(21,8)`. Ordinary M11
movement and generator behavior remain unverified. Source data places group125
at `(15,21)` without a carried item. The keyhole sensor47 at `(19,22)` targets
the fake wall beside the central stair, but the test-only keyhole/stair runtime
result also needs a current-build rerun.

ReDMCSB source and the original PC34 data clarify both triggers: sensor472 is
a floor group generator (`C006`) that does not activate merely because the
party walks over `(21,7)`. A corridor event reaching that square spawns one
Giant Scorpion with health multiplier 6; the sensor can re-enable after eight
ticks, so repeated corridor events can spawn another. Sensor48 is a once-only
`C001` wall ornament at `(22,6)`. From `(22,7)`, face north and click it; its
SET effect opens fake wall `(23,7)` after one tick, leading toward group101.
This confirms the hintbook sequence in source, not a live traversal.

For a natural group101 fight, the source/test helpers suggest keeping the
original Katana uniquely equipped by IAIDO, dragging IAIDO into party-relative
cell1 with the normal formation input, and protecting CHANI/WUUF behind. After
opening the wall, `(22,6)` facing east is a candidate adjacent pose to the
Wizard Eye at `(23,6)`. Use returned melee-contact actions and require a native
attack receipt scoped to group101/map9/champion1 plus HP loss or an explicit
miss. This remains a route/combat hypothesis until rerun against current M11
libraries; the earlier empty-action-hand probe did not establish a combat bug.

The separate side teleporter `(25,16)` was reported to land at `(15,12)`, beside
a stair back to Level 9; that runtime result also needs current-build
verification. Natural Zoooom departure, combat, passage beyond Door125, and the
lower-floor stair remain open.
The MOCAGH Level 10 hintbook says the key is beyond the eastern scorpion area
and should be saved for Level 11.
PC34 source data maps that lock: C004 sensor47 at `(19,22)` requires icon183
and targets the closed fake wall `(19,23)`, immediately beside the map9→map10
stair `(18,24)`. The real rendered keyhole, wall opening and stair descent are
now covered from a test-only keyhole pose; natural backtracking from the east
key carrier through this lock remains unverified.
The north pocket does not establish a map-data defect. DMWeb says the Snake
exit is east; that wording has not yet been reconciled with the PC34 corridor.
Keep the Snake's reset fields distinct from the Zoooom ride: the hintbook
describes the former as a return-to-start mechanism, while the walkthrough
places Zoooom after the second Key of B door. Next verify a natural step-off,
normal Wizard Eye combat, the route beyond Door125 and the lower-floor stair;
avoid the east-side return teleporter.

The campaign run now covers the Snake corridor only after test-clearing Wizard
Eye group125; group126's Skeleton combat is native and drops its original
Wooden Shield. The open Level 10 priority is a natural, live-group route after
Snake through the second Key of B, Door125 and Zoooom toward the Skeleton Key
and central stair. Existing isolated probes are not evidence of this continuous
route.

The new `m11_dm1_pc34_campaign_level10_first_key_b_real` extends the campaign
through the second Key of B and the original Snake reset. Starting from the
authentic PC34 archive, it opens and enters the `(2,10)` branch with the first
key, waits for group79 (Wizard Eye) to approach, defeats it with native Lo Ful Ir
after test-only HP/mana refills, and recovers the dropped key using the rendered
floor-item click and ordinary inventory input. Live group71 (another Wizard
Eye) blocks the return; the test waits for it to approach and defeats it with
native spells, then walks back to `(2,10)`. It keeps the second Key of B in the
champion's backpack, follows ordinary movement to Snake reset pad `(8,13)`,
observes the original teleporter destination `(14,12)`, then walks to stair
`(16,12)` and returns to Level 9 `(14,17,d1)` with the key still owned. This
matches DMWeb's distinction between the Snake reset and the later Zoooom puzzle.
References: [Greatstone PC 3.4 Level 10 map](http://greatstone.free.fr/dm/db_data/dm_pc_34/dungeon.dat/map_10.html)
and [DMWeb's Ian Clark walkthrough](http://dmweb.free.fr/games/dungeon-master/solutions/walkthrough-ian-clark/).
After returning from the Snake stair, a natural continuation retains the
second Key of B, defeats the live Level 9 groups on the alternate route with
native Lo Ful Ir under test-only HP/mana refills, crosses the original fakewall
at `(8,30)`, reaches the alternate up stair `(16,27)`, and descends back to
Level 10 `(18,22,d2)`. This establishes a second natural Level 10 entry with
the key retained. The approach to Door97 `(7,23)` and to the eastern Key of B
sensor/door `(19,11)` / `(20,12)` is still not naturally reachable from that
landing; Door125, Zoooom and Level 10 completion remain open.
The other Level 9 return stair at `(19,29)` has only one approach square,
`(18,29)`, and its source link lands on Level 10 `(21,24,d1)`. Greatstone's
Level 10 map shows that landing has only the adjacent square `(22,24)` before
the separate stair at `(23,24)`; its static terrain does not connect to
Door125, Zoooom or the Skeleton-Key corridor. A static map audit also finds no
route from the Snake return landing `(14,17)` to `(18,29)`, even with doors and
the documented candidate fakewalls treated as passable. These are source-map
findings, not a live traversal test. References: [Greatstone PC34 Level 9
map](http://greatstone.free.fr/dm/db_data/dm_pc_34/dungeon.dat/map_9.html) and
[Greatstone PC34 Level 10 map](http://greatstone.free.fr/dm/db_data/dm_pc_34/dungeon.dat/map_10.html).
The campaign's group-aware planner and the terrain-only planner both reject
the eastern lock approach from `(18,22)` and the Door125 approach at `(8,23)`.
The campaign also removes group125 earlier with a test-only lethal-health edit,
so this run cannot verify its natural Wizard Eye fight. Door125 is a separate
route: its focused test starts from a controlled pose, and live Wizard Eye
group125 at `(15,21)` prevents the group-aware route to its button. The
documented post-Door125 Skeleton Key route and Zoooom's south exit have not
been joined to a natural campaign traversal.
The PC34 data also has a distinct eastward Key of B lock: sensor295 at `(19,11)`
opens door `(20,12)`. That lock, Door125 and the Zoooom path are verified only
from controlled test positions beyond their natural approach, and Level 10
completion remains open.

The 2026-12-10 original-media campaign now crosses the eastern Key of B
lock and Zoooom to the treasure square `(25,17)`; see DONE-dm1.md. Earlier
claims that the branch was disconnected were incorrect. Two separate blockers
explained the failed direct plans: live group78 and closed portcullis `(18,11)`.
The campaign defeats group78 with native Lo Ful Ir, visits party sensor294 at
`(18,10)`, waits for the native SET event to open the portcullis, then walks to
sensor295 and consumes the carried second Key of B at its rendered keyhole.
Test-only HP/mana refills and the existing earlier group125 lethal-health
cleanup remain in this campaign. This does not establish native group125
combat or Level 10 completion. The southern Zoooom departure, Door125, Skeleton Key recovery, central lock
and descent to Level 11 are now joined in the original-media campaign; see
DONE-dm1.md. Next continue the campaign from map10 `(18,24,d2)`. Native
group125 combat and removal of earlier test setup remain separate gaps.

The separate Level 9 up stair at `(17,29)` resolves to map7 `(9,23,d3)`, directly south of
the wall at `(9,22)`; it is not the stair used by the Green Gem sequence. With the three recruited living champions and 20 live
groups, the ordinary group-aware planner and movement reached `(8,22)` without
a position change. A normal rendered wall click triggered the original
packed-cell-3 sensors; one source tick changed `(8,21)` from `c0` to `c4`, and
the normal F0702 resolver accepted passage into that square. The ordinary M11
stair input returned the party to map8. The Green Gem chest and door mechanisms are verified in controlled and
focused runs; the complete natural route between those puzzles remains open. A separate original-campaign probe opens map8 Door122, Door132
and Door133 with their real rendered buttons after test-only party position and
resource resets. The original sensor252 at `(9,11)` activates object-only
teleporter167 at `(28,0)`, changing that tile from `b0` to `b8`. Its scope3
record targets the closed pit at `(9,7)`, carrying the original chest there.
The real-media C004 regression now triggers the teleporter with ordinary
movement, retrieves and opens the chest through the normal UI, and drops its
Green Gem into the sensor253 pit at `(9,7)` to open Door `(9,8)`. Chest and pit
approach poses remain controlled; this does not verify the whole Level 9 route
in one natural campaign.

2026-12-09 Level 9 E/F follow-up: the real D-to-E-to-upper-pit replay reaches map7
through an up stair and falls through the original upper pit to the
Level 10 chest at `(11,2)`. A separate controlled Level 10 replay opens that
chest through the normal inventory panel, takes the authentic Green Gem and
returns through the original F stairs to map8 `(10,5)`. These were initially separate replays; the new
`m11_dm1_pc34_campaign_level9_to_snake_real` joins the return from Level 10,
combat on Level 9, the Green Gem stair, pit transfer and Door98 in one PC34
run. The route kills original group72 with native Lo Ful Ir projectiles and
uses test-only HP/mana refills. Normal movement avoids the map8 `(10,8)` floor
sensor after the second E lever click closes the gem pit. The isolated
`m11_dm1_pc34_level9_cross_floor_gem_real` still covers pit return and Door98
passage from a controlled map7 pose. Combat without refills and remaining
Level 9 puzzles are still open.

2026-12-09 Level 9 E/F to Level 10 gem return: the new
`m11_dm1_pc34_level9_e_to_f_green_gem_return_real` continuation opens E's
original gem pit from the south wall face with rendered input, verifies the
original chest falls to map9 `(11,2)`, and defeats the live Vexirk through
native Lo Ful Ir projectiles. Ordinary movement and rendered floor pickup
retrieve the chest; the original Green Gem is taken through the normal chest
inventory UI and carried back up F to map8 `(10,5)`. The preceding D/E setup
and Fire skill/HP/mana refills are controlled test aids. This connects E→F→the
Level 10 chest→F return in one PC34 run. The newer
`m11_dm1_pc34_level9_campaign_green_gem_return_real` verifies the same chest,
normal inventory extraction, and F return within the campaign from the Hall of
Champions. It stops at Level 9 `(10,5)`. In
`m11_dm1_pc34_campaign_level9_to_snake_real`, ordinary test-refilled Lo Ful Ir
combat clears roaming group71 first, then group72; the party reaches the Gem
stair, transfers the original Green Gem through the upper pit, and opens and
crosses Door98 in this same campaign. It recovers dropped equipment at map8
`(2,16)` with rendered floor input, activates all six plates with distinct
native fireball receipts, crosses the spent corridor and kills group75. It
reaches map8 `(7,0)`. Fire skill, HP and mana refills remain test-only aids;
later Level 9 puzzles and the cheat-free campaign remain unverified.

2026-12-09 Drrak map cross-check: its Level 9 note specifies the gem sequence:
move the chest down the stair at `(08,22,10)`, retrieve it, ascend again at
`(08,23,16)`, then drop the Green Gem at `(07,21,12)` to open `(08,21,13)`;
the alternative is to descend through the pit and use the green button.
Drrak's floor and coordinate grid differs from the original PC34 data, so its
coordinates must not be copied directly. In PC34, stair `(11,11)` on map8
resolves to map7 `(3,5)`, near the original gem pit, while the separate stair
`(17,29)` resolves to `(9,23)` and is not the stair used by this gem sequence.
In the continuous F→G campaign, ordinary movement and native Lo Ful Ir combat
clear roaming group71 before group72; the party reaches approach `(11,12)` and
ascends to map7 `(3,5)` with the authentic Green Gem. It drops the gem through
the original upper pit, opens Door98, recovers dropped equipment at map8
`(2,16)` through rendered floor input, activates all six fireball plates and
crosses the corridor. Native Lo Ful Ir then defeats group75 guarding the NW
chamber entrance, and the party reaches `(7,0)`. The second E lever action closes map8
pit `(9,7)` after the chest falls. The route avoids map8 floor sensor `(10,8)`,
whose C001 toggle would reopen the pit or close Door98. Throwing the authentic
gem into map7 pit `(1,1)` now follows loaded F0267 through one pit and lands it
on map8 `(9,7)`. Sensor253 fires, Door98 `(9,8)` opens, and the gem remains
uniquely owned. Ordinary movement then drops the party through map7's open pit
to map8 `(9,7)` and passes through Door98 to `(9,9)`, leaving the gem uniquely
on the landing square. The regression is registered as
`m11_dm1_pc34_campaign_level9_to_snake_real`.
[Drrak interactive map repository](https://github.com/drrak/dungeon-master),
[Gamer Walkthroughs, Level 9](https://gamerwalkthroughs.com/dungeon-master-walkthrough/level-9-pain-rats/).

2026-12-08 Level 9 lower-floor follow-up: after the Door132 pose cheat and
real rendered button, the campaign reaches sensor252 and sends the original
chest through teleporter167 to map8 `(9,7)`. The collision-aware route planner identifies the
down-stair at `(10,5)`, but the ordinary walk from the sensor area fails on
its first M11 edge, so this is not a natural descent proof. A test-only pose
at `(9,5,d1)` followed by the normal F0702/F0705 stair checks and M11 input
does hand off to map9 `(12,0,d2)`; the original chest remains on map8 `(9,7)`.
From that landing, live-group planning reaches only the same return stair at
`(12,0)`, which lands back at map8 `(10,5)`. Map9 stairs at `(16,12)`,
`(18,22)` and `(21,24)` resolve to map8 `(14,17)`, `(16,27)` and `(19,29)`.
A forced approach followed by the real `(16,12)` stair input returns normally
to `(14,17)`. From each of the four map8 return landings, both the live-group
and terrain-only planners find no route to any of the four squares adjacent to
the chest pit `(9,7)`. Map8 teleporter165 `(12,5)` has scope1 (creatures only)
and cannot carry the party around the wall. A test-only placement at `(8,7)`
followed by ordinary rendered floor-item input retrieves the original chest,
confirming pickup separately from navigation. Natural chest access and the
intended gem route remain unresolved; correlate the handbook's F/G labels with
map geometry and puzzle gates before calling this a game defect. Continue the
Level 9 route through the chest, gem pit, door and later puzzles. The probes do
not claim a natural chest recovery or whole-floor completion.

2026-12-08 Level 9 gem chute verified, party route unresolved: the original
PC34 Green Gem can be thrown through map7's open pit `(1,1)` and falls to the
closed sensor pit at map8 `(9,7)`. The focused M11 throw/idle path fires original OnceOnly sensor253 exactly once
and opens Door98 `(9,8)`. This matches the hintbook sequence to drop the gem
through the pit and return to the door. The later continuous loaded campaign test now verifies this transfer after
closing the pit with E's second lever action and avoiding the toggle sensor.
The campaign replay with `FIRESTAFF_TEST_DM1_LEVEL9_CHEST_ROUTE=1` exits 0 and
reaches map8/Level 9 Lo Vi recovery, but its explicit output still says natural
chest recovery is unverified. In that actual landing `(10,5)`, none of the four
tiles adjacent to the chest pit `(9,7)` is reachable with the current live
groups and door state; the terrain-only probe likewise finds no route. A
separate test-only Door98 open at other stair returns did not establish the
natural route. Earlier Door100/button findings were made under artificial door
states and are not evidence that Door100 is the hintbook's gem door. The later
F-to-G regression recovers the chest in its own continuous run, triggers
Door98 and avoids the map8 `(10,8)` toggle sensors. Door100 and the remaining
Level 9 puzzles still need ordinary route verification. A follow-up campaign probe
returns through the real index-9 stair to index-8 `(10,5)` with native groups
intact. With Door98 open and Door100 closed, neither the four dry squares around
the chest pit nor any of the four adjacent positions around sensor283 is
reachable, even in the terrain-only search. Sensor283 is attached to solid wall
`(23,16)` in packed cell 0. Type 2 has different meanings in floor and
wall-click paths; the floor-contact interpretation is unverified and must not
be used as evidence. In the wall-click evaluator, type 2 means “click with any
object,” and this sensor targets Door100. A controlled geometry probe confirms
that `(23,15)` is the only reachable adjacent floor from the G-stair return,
and only after Door100 is opened in test state; the final approach to that
position passes through Door100 itself. Original Door100 has no button and is
neither magic- nor melee-destructible. ReDMCSB `CLIKVIEW.C:F0377` also
explicitly routes clicks on alcoves to item placement and skips
`F0372` wall-sensor dispatch for both empty and occupied hands. The live M11
probe agrees: the wall click at `(23,15)` did not disable sensor283 or queue a
Door100 event. This means the apparent C002 wall-click route is not usable
through the original C080 path while the wall is classified as an alcove; do
not “fix” it by bypassing that source rule. The complete PC34 teleporter scan
finds no inbound teleporter to map8 from another map. The five map8 teleporter
targets are `(2,30)`, `(12,6)`, `(20,1)`, `(21,5)` and the Green Gem pit
`(9,7)`; none lands at or beyond Door100. Sensor records have map-local
targets, so no remote sensor on another floor can actuate this door. The
natural Door100 route and reason for this original sensor/door configuration
remain unresolved; 1,024 idle ticks did not activate it. The party never
levitates per ReDMCSB F0264 and extracted PC34 source; preserve real pit falls.
The focused original-media gem regression passes and checks unique gem
ownership, the sensor's OnceOnly transition, and delayed Door98 opening.

PC34 map8 has non-once-only C001 floor sensors 254 and 377 at `(10,8)`,
toggling pit `(9,7)` and Door98 `(9,8)`. ReDMCSB `MOVESENS.C:F0276` fires
when a party/object is added to the sensor square. The continuous gem regression
keeps its ordinary movement path off `(10,8)` after the second E lever click;
the focused pit-return test still separately checks the ordinary path from
`(9,7)` through Door98.

2026-12-08 Level 9 pit-return check: the focused original-PC34 regression now
uses a controlled test start at map7 `(1,2)`, throws the real Green Gem through
the original open pit `(1,1)`, and then moves the party through that same pit.
F0704/M11 lands the party on map8 `(9,7)` beside the uniquely owned gem;
ordinary turns and movement enter the sensor-opened Door98 `(9,8)` and cross
to `(9,9)`. The real-media run passes. This verifies the hintbook's pit-return
and gem-door passage mechanics, but it does not prove a natural route from the
Level 9 G stairs to the upper pit or complete the remaining Level 9 puzzles.

2026-12-09 Level 9 up-stair route census: an isolated PC34 probe starts from
the verified natural Level 8 arrival `(12,26,d2)` while retaining original
map8 groups, doors and sensors. The route planner finds no path to the G-stair
approach `(18,29)` even with group occupancy ignored; the live planner also
finds none. An earlier diagnostic mislabeled `(14,17)` as the F-stair return;
that stair actually descends to map9 `(16,12)`. The real F stair is map8
`(10,5)` → map9 `(12,0)` and returns to map8 `(10,5)`. A post-E/F route
census from that actual landing, with B/C/D puzzle doors already open, still
found no path to the G approach. The earlier G-stair probe also
treated `(17,30)` (a wall) as the approach; original PC34 geometry shows the
only adjacent corridor is `(18,29)`, entered westward onto the stair. The
probe now checks that authentic side and starts from the actual F-return
landing. The Drrak comparison identifies `(11,11)` as the PC34 stair associated
with the gem puzzle, while `(17,29)` is a different stair. These static
searches do not apply the required puzzle transitions.
The FTL hintbook and the walkthrough say that the entry area is intentionally
isolated by its first illusionary wall,
then requires
button B, spinner C, button D, and the E chest/pit sequence before returning
up F and continuing up G. A later continuous real-media regression now follows
those actions through the Green Gem and Door98 using ordinary movement and
combat inputs. It does not claim that all Level 9 puzzles are complete.
[FTL Adventurer's Handbook, Level 9](https://mocagh.org/ftl/dm-hintbook1.pdf#page=58),
[Gamer Walkthroughs](https://gamerwalkthroughs.com/dungeon-master-walkthrough/level-9-pain-rats/).

2026-12-09 focused Level 9 entry probe: starting from controlled natural
arrival `(12,26,d2)` with original groups retained, ordinary M11 movement
crosses the original first fakewall at `(8,30)` to `(8,31)`, then opens Door97
with its rendered button, crosses it and retrieves/reads the original scroll
at `(10,23)`. This confirms the entry illusion wall and Door97 passage; it does
not verify named wall A. The handbook says the button for Level 9 secret wall
B is five steps east and two north of that wall. Original PC34 sensor424 at
`(24,26)` targets fakewall `(20,28)`, matching that relative placement. After
the test-only Ruster combat refill defeated the original Ruster with nine
native Fireball projectiles, ordinary movement reached Door133 and its real
button opened it. The party then reached sensor424 at `(25,26,d3)` and an
ordinary rendered wall click opened fakewall `(20,28)`. This verifies sensor424
as B, with only the Ruster fight resources supplied by the test. The route
census before combat correctly stopped at Ruster and closed Door133; it was not
evidence that B was unreachable after the required corridor encounter.

The current replay exposed a stale controller click at `(112,82)`: the source
front ornament at sensor424 renders at viewport `(97,92)` with size `30x28`,
so that pointer misses its material even though generic input is accepted.
The controller now clicks `(112,139)`, including the 33-pixel top panel, and
the original fakewall opens. The same source-material click reaches D button
S351. Focused assisted original-media Level 9 D chamber, Level 10 east plate
and Zoooom Door125 tests pass. This corrects controller input; the Ruster
fight still uses test-only refills and does not prove a normal-resource route.

The post-B probe then crossed the original hidden teleporter at `(2,30)` with
ordinary movement and observed the party rotate 180 degrees after native tick
processing, matching the walk-through's spinner C and Greatstone's map marker.
The Ruster fight still used test-only HP/mana replenishment. The Adventurer's
Handbook and Gamer Walkthrough both identify C as the 180-degree spinner; the
ordinary-input probe confirms its native turn at `(2,30)`. An updated replay
then defeated the actual corridor Hellhound group70 through native Lo Ful Ir
projectiles, with only the test refill of HP/mana. It retired through the
native death path, allowing ordinary movement to Door122 `(3,23)` and its
original button to open. Door132 `(7,12)` also opened from its reachable east
button with ordinary movement. Terrain-only movement then reached `(1,14)`;
the next step south is blocked by live Hellhound group71, which starts near
`(1,19)`. A native projectile damaged it `303→263`, but the probe did not
continue after the test party's poison consistency guard detected a dead
champion. No group owner was edited to force passage.

The D-room control is now identified in the original PC34 data. At `(1,15)`,
sensor614 is a local-effect ornament and sensor351 is the remote C001 wall-click
sensor targeting fakewall `(1,12)`. The square immediately north, `(1,11)`, has
the original Torch, Drumstick and Stormring in its linked item chain. This
matches the walkthrough's D button and north chamber. The previous note that
there was no Stormring behind this wall was wrong. ReDMCSB `MOVESENS.C:F0275`
matches the wall sensor cell to the opposite party direction, so S351 cell0
must be clicked from `(1,14)` while facing south. The controlled PC34 replay
now reaches `(1,14)` after Door132, uses that original rendered click, observes
fakewall `(1,12)` open, enters `(1,11)` by ordinary movement and picks up the
original Torch, Drumstick and Stormring through the normal pickup and inventory
inputs. The Stormring remains uniquely held as Thing `0x5455`. The combat test
uses only declared test-only party pose/HP/mana/Fire-skill setup and native
Lo Ful Ir projectiles; group71 remains live south of D. Its presence does not
block this north-side D route. The other closed map8 fakewalls include `(2,1)` and `(15,26)`;
`(20,28)` is the B fakewall and opens normally. Sensor267 at `(15,25)` requires
object icon `183` (the Skeleton Key) to open fakewall `(15,26)`. The original
PC34 census confirms map8 group74, a Vexirk at `(0,1)`, carries Thing `0x284b`,
icon183 / `SKELETON KEY`; this matches treasure #10 in the FTL Adventurer's
Handbook (Level 9, p.29), which says the northwest hidden-chamber Vexirk
carries the key for this level's central stair. Group101 at `(23,6)` on map
index9 is a separate Level 10 key instance. Original sensor282 at `(4,2)`
opens NW fakewall `(2,1)`, and sensor267 at `(15,25)` is the once-only C004
keyhole for fakewall `(15,26)`. The source census and NW chamber mechanics are confirmed. A focused
original-media replay with controlled chamber/keyhole poses and test-only
lethal HP now verifies the rendered sensor282 click, native Vexirk death/drop, normal key
pickup, and sensor267 consumption/wall opening. Natural navigation to the
chamber, live combat, the I-to-L route and central-stair handoff remain open.
The [FTL Adventurer's Handbook, Level 9](https://mocagh.org/ftl/dm-hintbook1-alt.pdf#page=30)
and [Gamer walkthrough, Level 9](https://gamerwalkthroughs.com/dungeon-master-walkthrough/level-9-pain-rats/)
place the Skeleton Key chamber at I and its central-stair lock at L.

2026-12-10 NW key / Corbamite / Skeleton Stairs integration: the registered
real-media `m11_dm1_pc34_level9_skeleton_key_real` now continues from its
controlled NW sensor282 arrival through the original Vexirk key drop, normal
rendered Skeleton Key pickup, Corbamite `0x284f` pickup at `(3,1)`, and normal
movement to sensor283. It defeats route groups75, 73, 72, 71 and76 with native
Lo Ful Ir projectiles and test-only HP/mana refills. Clicking C002 sensor283
with the authentic Corbamite opens original Door100 `(22,15)`; the Corbamite
remains uniquely owned and lands on `(23,16)`. After normal inventory input
retrieves the Skeleton Key, ordinary movement reaches sensor267 `(15,25)`, its
native event consumes the key and opens fakewall `(15,26)`, and ordinary
movement crosses that wall to the north-facing approach at `(16,26)`. A native
stair input then ascends through the original Skeleton Stairs to map index7
(Level 8), matching the F0705/F0154/F0155 stair resolver. Group77 remains
alive. Party arrival and lethal Vexirk HP are controlled test setup; the test
does not yet prove the whole campaign from the dungeon entrance or a
cheat-free route. The walkthrough's return through the fireball-puzzle area
has not been required to reach the Corbamite sensor in this replay.

Separately, `m11_dm1_pc34_level9_campaign_ruster_to_gem_return_real` passed in
152.87s, verifying the uninterrupted D-to-Level-10 chest/Green Gem pickup and
return via F with test-only survival refills. This is separate from the NW
Skeleton Key route and does not complete the entire Level 9 campaign.

2026-12-09 D-to-E real-media continuation: after the controlled-arrival probe
opens the original B path, defeats groups57 and70 through native projectile
combat, and uses the original Door122/Door132 inputs, ordinary movement reaches
D and retrieves its original Stormring. From `(1,11)`, the group-aware planner
and normal M11 movement reach the E-side path while other original groups remain
alive. Walking over E sensor252 triggers its original once-only floor actuator;
the source chest `0xe405` moves from `(28,0)` to pit `(9,7)`. The real-media CTest
`m11_dm1_pc34_level9_d_to_e_chest_real` covers this segment with explicitly
controlled campaign start/resources and native combat/movement. From E, ordinary
M11 movement reaches the adjacent floor squares, then the original wall sensor
on the south face of `(10,8)` can be clicked through the rendered wall input.
That native event changes the Green Gem pit `(9,7)` from `0x50` to `0x58` while
Door98 `(9,8)` remains closed. The original chest then transfers through the
pit to map index9 `(11,2)`, confirming that E drops it to the next level. The
nearby pit squares remain unreachable directly from E while Door98 is closed;
the earlier planner output did not mean the E chamber itself was sealed.

2026-12-09 Level 9 E-to-F combat continuation: the PC34 real-media test now
walks from E through the live group field to an adjacent position beside
original Vexirk group73, defeats it with five ordinary Lo Ful Ir casts, and
uses the native map8 `(10,5)` stair handoff to arrive at map9 `(12,0,d2)`.
The combat retains the original Vexirk and projectile runtime; test-only Fire
skill, HP and mana refills keep the campaign probe running. `dm1_pc34_floor_descend_real`
supplies seven ordinary movement inputs before the native stair transition.
This focused `m11_dm1_pc34_level9_e_to_f_vexirk_real` CTest starts from the
controlled D-route setup used by the preceding probe; it does not prove a
natural campaign from HoC, or completion of Level 9 and beyond. The F/G
handbook labels still need to be reconciled against the PC34 map before treating
this stair as the only intended continuation.

2026-12-09 F-to-G/B/D continuation recheck: reran
`m11_dm1_pc34_campaign_level9_to_snake_real` against the local original PC34
archive. The continuous D-route checkpoint replay reaches E, uses the real F
stair and real Level 10 chest, picks up the original Green Gem through the
inventory UI, returns up F, and takes the ordinary Level 9 stair associated
with the gem puzzle. It throws the gem into the original upper pit, follows
the native pit fall and Door98, then throws original carried objects onto
fireball plates and crosses the corridor with ordinary M11 movement. From the
post-corridor landing it opens the original B fakewall with its rendered
button, proceeds through C's turn field, opens D's north wall, collects the
original Stormring and reaches E. The run passes. Test-only party/resource
refills and a controlled D-route start remain in use; this is not yet a
natural HoC-to-Level-10 campaign or the Skeleton Key route. In a separate
G-stair census from the authentic F return, neither group-aware nor
terrain-only movement reaches `(17,30)`, confirming that G must not be used as
the assumed main continuation. The Handbook and Drrak Level 9 landmark list
are consistent with treating the key chamber/central stair as a separate
branch. The campaign now connects the original entrance through Door122 under
explicit HP/mana test survival refills. Cheat-free survival on this route,
Door122-to-D, D-to-E, a route to the NW key chamber, and the complete Level
9/10 campaign remain open.

Separate authentic PC34 replays now cover two parts of the handbook's F/G
sequence: the D-to-E-to-G replay ascends G and reaches the original Level 10
chest through the upper pit; the E-to-F replay opens that chest via normal
inventory UI, takes the Green Gem `0x2848`, and returns up F to Level 9. They
are separate test starts and do not yet prove one continuous campaign holding
the gem from Level 10 to the upper pit. In the G-route replay, original group72
near `(16,13)` was defeated through native melee with a test-only HP refill
between actions. Independently, the Green Gem throw test starts at map7 `(1,2)`
with the authentic gem, drops it through the upper pit, verifies sensor253,
waits for Door98, then falls through and crosses the door with normal M11
inputs. This now has its own registered `m11_dm1_pc34_level9_cross_floor_gem_real`
CTest. Natural uninterrupted F/G navigation and remaining Level 9 puzzles
remain open.

Source cross-check: ReDMCSB `DUNGEON.C` (map direction and object table) and
`DEFS.H` (Stormring icon), plus the original PC34 `DUNGEON.DAT` linked item
chain. The [Gamer walkthrough's Level 9 D section](https://gamerwalkthroughs.com/dungeon-master-walkthrough/level-9-pain-rats/)
identifies D as the button that reveals the north Stormring chamber.

References used for this route: [FTL Adventurer's Handbook, Level 9](https://mocagh.org/ftl/dm-hintbook1-alt.pdf#page=30),
[Gamer walkthrough, Level 9](https://gamerwalkthroughs.com/dungeon-master-walkthrough/level-9-pain-rats/),
and the [Greatstone PC 3.4 Level 9 map](http://greatstone.free.fr/dm/db_data/dm_pc_34/dungeon.dat/map_9.html).
ReDMCSB `MOVESENS.C:F0275/F0276` owns the wall-click and floor/pit sensor paths;
the observed PC34 tile and Thing transfers match those source mechanisms.

2026-12-09 HoC follow-up: a real PC34 mirror census locates HALK at map0
`(7,9,north)` and DAROOU at `(9,7,west)`. Ordinary movement and rendered C127
selection/C040 confirmation recruit HALK with HP90, strength55 and Fighter5.
The paired original-media census reports HALK's real Club and menu actions
THROW/BASH; DAROOU has HP60, strength42, no action-hand item, and
PUNCH/KICK/WAR CRY. Both skip-safe tests pass. ReDMCSB `MENU.C` G0492/G0493
and F0383 show why the available actions matter: JAB has damage factor 8,
while axe MELEE has factor 60 and requires Fighter5; `DUNGEON.C` G0238 gives
the original map3 supply Axe strength49 and KE33. The real map3 supply pickup
is already exercised by `dm1_pc34_map3_first_play_route_real.h`; the next
natural Ruster test should retain that Axe and transfer it through ordinary
inventory UI before trying HALK's source-eligible action. PC34's Ruster is
Defense100 in `DUNGEON.C` G0243 row5. The Handbook says Rusters are usually
manageable in melee without mana, but the prior weak Katana Jab and Fireball
probes do not establish a combat defect or a natural kill route.

2026-12-08 Level 8 A pit check: a separate original-PC34 probe starts from a
test-controlled approach east of the plate at `(15,20)`. Normal movement onto
the plate at `(14,20)` applies sensor231's original toggle to the west pit
`(13,20)`, changing it from `0x50` to `0x58`. A second ordinary movement falls
through to Level 9 `(21,26)`. This confirms the plate and fall runtime; the
route from the Level 9 G stair `(9,23)` to A remains unresolved. The Green Gem
chute `(1,1)` and A pit `(13,20)` are distinct Level 8 pits with different
Level 9 landings, so keep them separate until the handbook's E route is
matched to the original map.
The separate G-button probe uses a test-controlled approach to its wall; the
original click opens tile `(8,21)`, and ordinary M11 movement enters it. From
inside that chamber, both live-group and terrain-only route searches fail to
reach the A plate `(14,20)` under the current tile state. These searches do
not simulate floor-sensor enter/leave effects, so they cannot rule out a route
that activates a teleporter or opens another passage. Trace ordinary M11
movement and record sensor-driven tile changes from the G area before judging
the connection.

2026-12-09 G-area trace instrumentation: the controlled PC34 probe records
C001 sensors and square-state tile deltas after each ordinary M11 step in the
G area, including newly queued event fields and renewed live reachability to A
`(14,20)`. After visiting a reachable C001 it matches pending square events by
map and target, accounting for HOLD resolving to SET or CLEAR, then waits to the
recorded due tick (bounded to 1,024 ticks) before checking tile deltas and
replanning. Out-of-bound events are reported as undrained. It visits at most
eight candidate C001 squares; if none are reachable, the probe dumps all map
sensors and special tiles and resolves teleporter destinations. It remains
diagnostic instrumentation, not proof of a continuous natural route. The
current-source original-media runtime was run locally against the installed
PC34 archive. With the
documented test-only group defeat and controlled stair pose, ordinary movement
reached the G button, opened its door, and entered the chamber at `(8,21)`; the
live and terrain-only searches still could not reach A `(14,20)`, and no
reachable C001 candidate was selected from inside. Several other map squares
changed on movement ticks without a newly queued square event in the edge
trace; their cause is unresolved, so do not attribute those deltas to the G
route. This confirms the G door interaction only and leaves the natural
campaign route open.

Reference cross-check: [FTL's Level 8 hint sheet](https://www.mocagh.org/ftl/dm-hintbook1-alt.pdf#page=28)
describes A as the plate for the pit immediately west of it and G as a separate
north secret chamber. Greatstone's PC34 map and the original data place the
campaign Solid Key `0x684d` at `(20,2)`; its C004 sensor225 opens the door at
`(2,12)`, and the ordinary stair at `(4,20)` leads to map8 `(12,26,d2)`. That
full route is already verified in the natural campaign replay. The
[walkthrough](https://www.mogelpower.de/cheats/loesung.php?id=17364) also
describes the Skeleton Key central stair, a separate shortcut. The G-to-A
route and central stair are side-route work, not blockers for the documented
main exit. Keep A's pit and the Level 9 Green Gem chute as separate mechanics.

2026-12-09 G-area map census: the no-candidate probe now records the full
original-PC34 map7 sensor and special-tile census. The G chamber still has no
reachable C001 floor sensor, and its teleporter squares resolve to the same
map/tile with a direction change, so they are turning fields rather than
transfers. The census identifies A sensor231 at `(14,20)` toggling pit
`(13,20)`, distinct from the G wall-button sensor317 at `(9,22)` targeting
`(8,21)`. Nearby route gates include closed fakewalls `(6,15)`, `(6,20)`,
`(10,18)`, `(11,24)`, `(15,24)`, plus doors `(2,12)`, `(4,25)`, `(16,5)`;
there are multiple stairs between maps6–8. Determine the intended map7 route
from the G stair using the native sensor/button and fakewall states; the
census does not establish a connection to A or identify a defect. The edge
trace also observed tile-byte changes without newly queued square events, so
their causes remain unresolved.

2026-12-09 G wall-sensor approach check: after opening G and entering the north
chamber with test-only group clearing, the authentic PC34 route search cannot
reach the correct south-side approach `(10,25)` for sensor397 or east-side
approach `(17,25)` for sensor250. Their targets are fakewalls `(11,24)` and
`(15,24)`. This rules out those two direct button/fakewall links from G under
the tested map state. It does not test the wider map7 detour. The FTL hint
sheet and walkthrough cross-check above show that this optional side route is
separate from the already verified Solid Key and `(4,20)` campaign exit.

2026-12-08 G-area follow-up: with a test-only cheat setting all 17 live Level 8
groups' HP to zero, the party still uses ordinary M11 movement from the
original G stair landing `(9,23)` to the west button approach `(8,22)`. The
original rendered click opens `(8,21)` and one ordinary step enters it. The
static search finds no reachable floor sensor between that landing and the
button approach, and no direct static route from inside the chamber to A
`(14,20)`. Floor-sensor events are not simulated by the route search, so the
A connection remains unresolved.

2026-12-08 Door100 cross-floor audit: the PC34 sensor record has no target-map
field, and the event queue resolves its coordinates against the current floor.
Thus a same-coordinate sensor on another floor cannot actuate map8 Door100;
sensor283 remains the only local target in the map8 census. Keep the route
blocked pending a source-consistent explanation or a verified original route.
The campaign combat probe also tried the available west corridor: test-only
HP/mana/skill boosts and a controlled firing pose allowed ordinary Lo Des Ven
rune input to create a native FF86 projectile from WUUF at map8 `(10,30)`,
facing original Ruster at `(12,30)`. The ReDMCSB-backed cast helper rejected its
own accepted cast before projectile travel, so no Ruster damage, Door133 opening
or stair progression was verified. The prototype cheat was removed; repair the
cast receipt check before using this path as further playability evidence.

2026-12-09 Door132 west-face route hypothesis: original PC34 map index8
(human Level 9) terrain data gives a group-square-free route from the return
stair `(10,5)` to `(6,12)`, immediately west of closed Door132 `(7,12)`.
That door has its original button and a north/south-orientation bit of zero;
from `(6,12)` facing east, ReDMCSB `DUNGEON.C` classifies the door as
front-facing, and `CLIKVIEW.C:F0377` can toggle it with the normal button hit
zone. The existing route probe tests only the east face `(8,12)` after a
test-controlled Door122 approach, so a rendered west-face click from the return
stair still needs runtime verification with the current M11 build and live
groups. Static terrain reachability expands from 29 to 125 squares if Door132
opens, reaching party sensor252 `(9,11)`; it still does not reach Door98/the
Green Gem pit, Door122, Door97, the G stair `(17,29)`, or the A plate. Treat
this as one candidate route gate, not a resolution of the Level 9 puzzle.
The focused real-media CTest registrations were incomplete: only the controlled
west-face Door132 click, the Level 9 Door98 C001 toggle, and the G-button
chamber-entry probe were registered. Added a separate registration for the
existing Level 8 A-plate/pit test; its approach is test-controlled, while plate
activation, pit fall and map handoff use ordinary M11 input. The G probe opens
the original wall through its rendered button, enters by ordinary movement,
and records the post-entry route search to A; it does not yet test a
sensor-guided route to the plate. The Door98 probe uses a test-only open-door
state matching the verified Green Gem effect and checks the two-sided wall
sensor toggle round trip through four ordinary rendered clicks. Sensors 377
and 254 occupy separate packed wall cells 0 and 2 at `(10,8)`, dispatched by
F0275 from the north and south faces. A former probe incorrectly tried to walk
into that wall as if it were a floor C001. These isolated tests do not establish the
natural Level 9 puzzle route or A-plate approach.

Follow-up isolated route test `FIRESTAFF_TEST_DM1_LEVEL9_CHEAT_RUSTER_ROUTE=1`
uses original PC34 data and recruits authentic CHANI, then applies explicit
test-only party/HP/mana/Fire-skill setup. Nine ordinary Lo Ful Ir casts each
create an owned FF80 projectile and advance through native flight and impact;
Ruster group57 falls from HP194 to zero. Ordinary movement and rendered input
then activate Door133's original west button. Test-only approach poses reach
the original Door122 and Door132 buttons; each opens through its real button
and animation. From the Door132 approach, the group-aware planner finds map8's
down stair and ordinary movement plus M11 stair input reach map9 `(12,0,d2)`.
The test then uses forced party approaches for the remaining original stairs,
while F0705 and M11 perform handoffs through map13. The focused run exits 0.
This verifies a cheat-assisted combat route, three original button doors, one
ordinary down-stair route after those gates open, and the remaining stair
links. It does not prove a natural Door100/gem route, maps9–13 combat or
puzzles, or the ending.

## PC34 campaign after APPROACH direction correction (2026-12-07)

The current original-data caller passes Creature Cavern, Room Of The Gem and
Ra190 pickup at T17448/23083/23085, HP53/68/40. Earlier primary-caster recovery
and live collision-aware retreat remove the previous controller cycle while
retaining native generator, C14, combat/death/drop and item-owner guards.

Time's resource trip now proves that the original Apple is either genuinely
consumed or uniquely carried when another real ration is eaten. The next
stop is the northern G68 Trolin lure at map2 `(18,2,E)`, T24275, HP53/0/40.
Improve real lure, formation and combat decisions while preserving the strict
survival, owner and event checks. Fourth Gold, later maps and the natural
ending remain unverified. See [evidence](docs/dm1/approach_target_rng.md).

## PC34 natural ending verification (2026-12-07)

The working runtime now performs source-ordered F0446/F0445 updates and
connects native END playback. Release and sanitizer component checks pass;
the local original END completes through SDL transport with 900 verified
RGBA frames and 43 queued PCM cues. Complete a natural campaign through the
actual main-loop handoff, obtain original-binary presentation/timing evidence
with supported media sources. RAR archives and RAR-based SFX are outside
scope and are not DM1 completion requirements. EUDATA companion resolution now
has focused checks of the production helper using original bytes.
The full local French installer contains authenticated END; diagnostic
extraction does not establish runtime support. Component playback does not close
full-game parity. See [runtime evidence](docs/dm1/f0446_native_runtime_updates.md).

## PC34 map4 Bow frontier (2026-12-07)

Before the hidden APPROACH correction, the source-input controller passed
native map4 arrival at
T27154, `(1,8,W)`, HP53/41/40, no poison, with all four released Worm groups
alive, 12 new-map active groups and 26 retained-item owners validated.
Southern-floor waiting, a closer group37 leash and a fresh path check to the
stair corridor avoid the previous ring and corner traps.

The next stop is the real Bow shortcut after returning through the upper
stairs and opening fakewall5,12: map3 `(5,10,E)`, T27214, HP53/41/40.
Group33 at `(6,10)` blocks the route to the original Bow floor. Continue
through real movement, contact or source-owned combat while preserving
native group/event/drop and item ownership checks. Mirror, map5, the full
campaign and natural ending remain unverified. See
[current evidence](docs/dm1/prisoner_antivenin_native_campaign.md).

## Native F0266 projectile verification (2026-12-07)

The native source-impact bridge and strict material-HP100 regression are
implemented. Focused PC34 movement cases cover C48 exclusion, non-material
passage, source/destination impacts, partial/full deaths, weapon retention
and floor drops, source smoke, impact explosions and pre-retirement thuds.
The source-cell follow-up also passes sequential impacts after compaction;
the broader 74-run selection and original campaign have been repeated.
Initial Fireball/Lightning burst targets are now separate from C15/C25
placement, including a party on the projectile square. Before closing the
complete parity item, verify poison/RNG and event-index
mutation boundaries, non-PC34 source policies and the complete campaign. See [source and verification](docs/dm1/f0266_source_impact_gap.md).

## ReDMCSB F0489 graphics-cache runtime binding (2026-12-07)

The earlier statement that the composed F0489 route has no production caller
was too broad. Production DM1 floor ornaments already load the remapped source
graphic through `M11_AssetLoader_Load` in `m11_draw_dm1_zone_blit` and
`m11_draw_dm1_floor_ornaments` (`src/engine/m11_game_view.c:53348-53377,
54441+`). The D3L2/D3R2 F0111 door-front transaction also loads its source
panel and ornaments through the active loader (`:57716+`, `:57845+`). The
provider in `m11_draw_viewport_background` is only the F0098 floor/ceiling
provider and is not the F0108/F0111 production seam.

Remaining work is to compare the loader/cache contract and emitted native
pixels against ReDMCSB, not to add a duplicate provider. ReDMCSB
`MEMORY.C:2505-2582` distinguishes unexpanded graphics, per-tick cache usage
reset, cache hits, source dimensions, used-list insertion, and edition-specific
bitmap expansion. Verify cache identity/reuse, dimensions, stride, transparency,
palette, and composition with authentic PC34 HoC floor-ornament and D3 door
frames first; then trace each other supported edition's own loader and viewport
path before claiming cross-platform cache parity. Existing loader calls alone
do not establish pixel parity.

## ReDMCSB F0349 mouth-route platform coverage (2026-12-07)

ReDMCSB `PANEL.C:F0349` has a source-shaped PC3.4 live mouth transaction and
the IIGS route admits source-valid charged water flasks and potions as well as
food; authentic IIGS 2.0/2.1 water-flask use has been exercised. The common M11
mouth handler is also used by Atari ST and FM Towns input mappings, but the
available original-media mouth evidence does not establish the full
edition-specific potion, water, food, empty-hand and presentation behavior on
each supported platform. Add bounded original-media route checks for DOS 3.4
and Multilanguage, Atari ST, Amiga, and FM Towns, including item ownership,
vitamin/stat mutation, timers/RNG, swallow sound and frame timing. Keep F0349
`PARTIAL` until each supported edition route is compared; PC34 or IIGS coverage
does not establish the other platforms. ReDMCSB `PANEL.C:1743-1949`,
`ATARIST.H:192`.

2026-12-07 PC34 selector-door cadence recheck: reran the complete
`dm1_v1_pc34_native_cli_boot` real-media CTest against the installed DOS 3.4
archive. Its authentic I34E selector entrance presented 32 door frames at
16–17 ms intervals (517 ms total), consistent with the source's one-VGA-retrace
step at 70 Hz. The separate F0438 31-frame entrance path is not exercised by
this PC34 selector route; do not use its 55 ms host pacing to explain or change
the PC34 selector animation. This confirms frame cadence only, not a paired
native DOSBox hardware/display capture or other PC editions.

## Sensor diagnostic saturation (2026-12-07)

The diagnostic-list capacity fix passes native Release and leak-enabled
ASan/UBSan regressions and a controlled original-media comparison. Group37
retains C37 after the REST where the old engine lost it. The corrected
automated route now stops at a blocked prisoner-return path at tick25746,
map3 (0,6,E). Continue real-input lure/replanning from the new monster
positions, then Bow/Mirror and the full campaign. See [evidence](docs/dm1/f0276_diagnostic_receipt_saturation.md).

## F0303 equipment follow-up (2026-12-07)

The shared active skill adapter now resolves raw object subtypes through
F0033 instead of treating them as icons. The focused integration
checks pass Release and ASan/UBSan. Authentic acquisition/XP provenance and
full campaign parity remain open; see [scope](docs/dm1/f0303_equipment_icons.md).

## ReDMCSB projectile timing follow-up (2026-12-06)

2026-12-07 action dispatch: original I34E shield HIT completion is corrected
and verified. The 44-action routing audit finds active paths for all 39
actions with explicit source cases; this is routing evidence, not proof of every
effect or complete gameplay. Continue the authentic Bow campaign and verify
the next death independently. Full native event ownership remains open.


2026-12-06 partial death: the authentic UM replay reaches its first Worm
member death at T28144. Read-only observation verifies food allocation and
RNG but exposes a physical HP-tail mismatch, corrected in F0738 with
baseline-distinguishing tests. The corrected authentic death now passes
Release/ASan and a read-only source oracle for all four HP words and food/RNG.
Continue the Bow campaign under an explicit verified partial-death contract;
stop at the next death for a separate source proof. Full campaign and native
event ownership remain open.


2026-12-06 F0190 follow-up: the count and exact-I34E C37 cleanup regressions
pass Release and ASan/UBSan. A natural original-media ATTACK/pending-C37
occurrence remains unproved. Continue the public campaign through the Bow
route with source-exact drops; full native event ownership and campaign
completion remain open.


The authenticated F0219 source-map helper correction passes its 108-case
baseline/fixed matrix in Release and ASan/UBSan. Continue real-media map-crossing
and full dispatcher/campaign verification; the helper matrix alone does not
establish those. Full campaign and native ownership remain open. See
[evidence](docs/dm1/dm1_projectile_source_map_cadence.md).

## Public campaign frontier (2026-12-06)

The real-input public-engine continuation passes the G68 lure, fourth Gold,
map3 first Gold, Teowand, western food and the prisoner release. Actual
F0191/F0186 predeath observations independently prove both two-Worm food
lifetimes; exact material, cell, physical owner and retirement guards remain.
The current route establishes actual ATTACK contact at T25739 from `(0,6,E)`,
completes the northern lure and bypasses resident36 through genuine paid
Fireballs, ready-Vi healing, retreat and fresh ordinary movement. All four
released two-Worm groups remain alive. Actual map4 arrival passes at T26573.
The replay stops later at T26633, map3 `(5,10,E)`, HP53/51/23, after returning
upstairs for the original Bow: resident34 occupies `(6,10)`. Continue bounded
real-input lure/replanning while retaining all living-group, item-owner and
projectile-retirement guards.
Full campaign, native ownership and FUSE/ending remain required. See
[evidence](docs/dm1/dm1_pc34_public_time_and_worm_food.md).

## Floor-row compaction follow-up (2026-12-06)

Transactional empty-row leakage is fixed; keep the fixed source capacity.
Verify the candidate public campaign independently of the private v21 proof.
The latter passes the actual paid Fireball but remains incomplete at T31555,
map5 `(19,20,W)`, with a live Eye obstructing the southern-grave approach.
Continue real-input survival/replanning and native-provider integration.
See [evidence](docs/dm1/dm1_pc34_floor_row_compaction.md).

## Earlier private v13 campaign frontier (2026-12-06)

A frozen original-PC34 native-runtime/controller experiment passes map4,
the actual Riddle Room, Door68 and the northern grave. Real backward input
vacates Door73 so the existing source door/button mechanism can affect the
actual Skeleton occupants; the unique original coin is consumed and the
second Iron282F/key176 is picked and stowed at T30220. Release and strict
ASan/UBSan produce identical 5,615-line logs without sanitizer diagnostics.
Overall exit remains 1 at T30356, map5 `(20,23,N)`, HP24/40/49: the southern
AND166 output has opened the fakewall, but live Eye43 at `(19,23)` blocks the
return from the button alcove. Extend genuine bounded replanning/lure from
this actual alcove while retaining source poison and owner guards. The
runtime/controller changes remain unpublished; integrate and verify against
current public sources before replacing the public campaign boundary below.
Full campaign and ending remain open. See
[scoped evidence](docs/dm1/dm1_pc34_private_map5_campaign.md).

## Campaign verification follow-up (2026-12-06)

Continue northern/prisoner route survival with genuine player input. Validate
changed loot expectations against each creature lifetime's actual pre-death
RNG and source drop order, retaining exact physical owner/death checks.
Diagnostic attack health now describes misses correctly; it does not replace
raw/decoded ownership evidence or establish campaign completion.

## Current off-party integration boundary (2026-12-06)

Source off-party movement/session history is integrated and verified; see
[the evidence and limits](docs/dm1/dm1_offparty_movement_and_session.md).
The integration's earlier combined replay lost IAIDO against group68 at
T22157; the later public controller boundary is recorded above. Continue
legitimate campaign survival and complete remaining AI,
native C4/ACTIVE/C15 consumer ownership and FUSE/ending integration. Original
uninitialized-storage behavior and full save/presentation parity remain open.

## Explosion movement follow-up (2026-12-06)

The bounded F0267 destination C15/BUG0_29 sensor path is implemented; see
[its source and test boundary](docs/dm1/dm1_pc34_explosion_sensor_movement.md).
Still verify complete event-capacity transactions, long source-owner admission,
native C4/C15 provider adoption and actual campaign/ending integration.
The source departure levitation policy remains separate from arrival.

2026-12-06 DM1 PC pixel-grid and viewport triage: the October 19:06:27 screenshot
shows uniform fine dark lines across the HUD, viewport, and objects, matching
the optional DM1 V2 pixel-grid post-process. The screenshot does not record
whether V1 or V2 presentation was active, so it proves the grid was visible,
not that it leaked into V1. `m11_apply_pixel_grid_overlay` now requires active
V2 presentation; its SDL 4x regression verifies that the enabled grid leaves
V1 pixel boundaries untouched and draws only for V2. Current host settings
have the grid disabled. Separate screenshots at 19:06:42, 19:06:54, and
19:07:15 show coarse grayscale/noisy walls, doors, and ornaments that the
regular grid does not explain; keep those viewport defects open. ReDMCSB
`DUNVIEW.C:F0107`, `F0115`, and `F0128` (lines 3502, 4547, and 8318; traversal
8468-8542) remain the source references for alcove classification, object
composition, and viewport traversal. A 2026-12-06 DOSBox-X 2026.07.02 C407
capture attempt posted its route and click but produced 0/2 PNGs, so it did
not establish the original runtime pose or permit a matched-pose pixel diff.
The later one-frame follow-up below verifies the initial no-party view, but
not the reported later wall, inscription, alcove, or object states; capture
those with source coordinates before attributing or changing their rendering.

2026-12-06 macOS original-window capture fallback: the DOSBox-X F12+P and
DOSBox Staging Cmd+F5 writers both produced no files in this session. The
`DM1_DOSBOX_CAPTURE_BACKEND=macos-window` path now captures the on-screen
emulator window with macOS `screencapture`, crops the displayed 4:3 DOS image,
and normalizes it to 320x200. A single PC34 entrance-menu frame passed the raw PNG and frame-health
checks. At that point this proved the capture backend only. Repeated two-frame
click/Enter attempts remained byte-identical; the running emulator was not
the macOS frontmost process (`loginwindow` was), so no mouse/Enter input route
was proven. A later AUTOTYPE capture and initial-frame pixel comparison are
recorded below; this failed click attempt did not provide them.

2026-12-06 DOSBox-X AUTOTYPE focus-independent input: the installed
DOSBox-X 2026.07.02 help documents `AUTOTYPE` as scripted keyboard input to a
running DOS program. An isolated PC34 run queued `AUTOTYPE -w 25 -p 0.1 enter`
before launching `DM -vv -sn -pm`; `loginwindow` (PID 192) remained the
frontmost app before and after the key was delivered. At the comparable 28s
control point with no AUTOTYPE, the original remained in `SELECTOR`; with
AUTOTYPE it reached the first dungeon screen. The opt-in
`DM1_DOSBOX_AUTOTYPE_SEQUENCE`, `_WAIT`, and `_PACE` settings are now supported
by `scripts/dosbox_dm1_original_viewport_reference_capture.sh`. A one-frame
run through that capture path passed raw PNG health and the pass80
`dungeon_gameplay` classifier (320x200 raw SHA-256
`0770845c73ad8a263fdc295f11064efe3f655d2c8ac71df3b09c789d658da323`; the
224x136 crop is kept under user data, outside Git). This establishes a
focus-independent keyboard route and a classified original dungeon frame; it
does not identify the exact C407 position or validate mouse input. The
initial-frame Firestaff comparison is documented below; later-state viewport
defects remain open.

2026-12-06 DM1 PC34 first-frame investigation: an authenticated direct CLI
`--boot-probe --boot-probe-frames 1` capture with original PC 3.4 media records
map 0, party `(1,3)`, direction 2, tick 1, and zero champions. The 864x540
presented screenshot is useful as a reproducible direct-start diagnostic, but
the receipt also reports `dm1StartupHandoffExecuted=0`,
`dm1CompleteEntranceToHoC=0`, and `dm1HoCRenderCommandCount=0`; it is not the
source C407 handoff or a complete HoC first-view capture. The DOSBox-X
`F12+P` attempt produced no raw screenshots at this point; the later one-frame
AUTOTYPE capture and comparison are documented below. Keep the reported
later-state wall/inscription, alcove, and door artifacts open until their
source coordinates are pinned and the complete 224x136 viewport is compared.

Follow-up, 2026-12-06 PC34 initial HoC frame comparison: a one-frame DOSBox-X
macOS-window capture using `AUTOTYPE` is classified as `dungeon_gameplay` and
passes the raw-frame health gate. Firestaff's authentic PC34 boot-probe frame
is 320x200 and reports map 0, party `(1,3)`, direction 2, no champions, and
tick 1. Its presented screenshot compares RGB-identically to the captured
original outside the host cursor: all 54 differing pixels lie inside the
cursor's `(251,53)-(259,67)` bounding box, and there are zero differences
outside it. The original frame SHA-256 is
`0770845c73ad8a263fdc295f11064efe3f655d2c8ac71df3b09c789d658da323`.
This verifies the visible initial no-party dungeon frame only. The original
capture has no source-coordinate receipt, and this one-shot route is not the
two-frame C407 handoff gate. It does not cover later HoC movement, the user's
reported alcove/door/inscription/trapdoor state, held items, or other editions.

2026-12-06 PC34 HoC apple/alcove triage: the authentic PC 3.4 F0115 real-media
capture test passes for the original apple Thing `0x6892` at map 0 `(2,11)`,
graphic 526. A local diagnostic render found the floor apple from adjacent
party poses `(1,11,E)`, `(2,10,S)`, and `(3,11,W)`, with source rectangles
`(76,116,19x13)`, `(69,124,19x13)`, and `(143,124,19x13)`. These are runtime
material receipts, not an original-executable pixel comparison or a match to
the user's screenshot pose. A complete authentic PC34 wall-alcove scan counted
35 source alcove-item squares, 76 alcove receipts, and 33 front-wall receipts;
it found no graphic-526 apple in the wall-alcove lane. Thus the screenshot's
striped apple is not yet tied to this floor-apple route. Preserve the broad
wall/viewport report as open until a C407 screenshot pose and full-frame
Firestaff capture can be paired; do not infer a transparency fix from the
isolated source-pixel test.

2026-12-06 PC34 HoC held-object overlay integration: the real-media
`m11_dm1_hoc_wall_material_receipt_pc34` route now takes the authentic stair
TORCH with C080, renders the complete game frame, applies the same
`M11_GameView_DrawLeaderHandCursor` overlay used by the main loop, and checks
all 18x18 cursor pixels against the original GRAPHICS.DAT icon and shadow over
the underlying frame. The test passes, covering this real wall-item pickup
through the full presentation overlay. The companion
`m11_dm1_real_object_names` gate now checks all 605 valid PC34 object Things,
including the HoC apple, over a rendered full game frame. After the original
apple Thing `0x6892` is dropped and reacquired through the M11 floor-item
route, the gate repeats the full-frame cursor pixel comparison without
replacing the held Thing. All focused authentic-media checks pass. These
checks validate Firestaff's source runtime against original GRAPHICS.DAT and
the ReDMCSB F0702 cursor contract; they do not establish native pixel parity
against the original executable or resolve whether the user's screenshot was
captured in this same cursor state.

2026-12-07 PC34 F0115 source-scale correction: ReDMCSB's I34E/PC34 build uses
the MEDIA721 branch in `DUNVIEW.C`, not the MEDIA508 three-size branch. The
floor-item planner now follows the five G2030 scale factors, M078 dimensions,
and matching G2031 palette/shift groups, while preserving the original C2500
and C2548 bitmap origins. Four focused PC34 tests pass, including the authentic
HoC apple graphic at its D2 and D3 sightlines and original-media first-monster
combat. These source and asset checks do not constitute an original-executable
frame comparison; the reported striped items and broader viewport parity stay
open pending a matched in-game capture.

Earlier development boundary (2026-12-06, before the public continuation above): EN PC34 source melee, movement
edition policy, AUTO target ownership and delayed-hurt C14 timer preservation
pass 181 selected Release and 159 ASan/UBSan cases without skips. Original
first-monster combat and the bounded END component pass separately. The
permanent natural replay reaches map2 Matrix Gold, then CHANI dies during the
map1 fountain resource trip at T7990 (5,30,W). Complete that surviving-Mummy
encounter and the remaining natural campaign without state/seed injection.
The current C04 Cells pool is a host/wire facade; explicit native C04/ACTIVE
adoption, literal native EVENT/C4 history, full C15 ownership beyond runtime32,
all producer/query/serialization lifetimes and actual FUSE/Draw/Sound/PIT/END
handoff remain required. See docs/dm1/dm1_pc34_native_melee.md.

Historical verified PC34 campaign (`893516026`, 2026-12-05): the permanent continuous
CHANI/IAIDO/WUUF public-input replay reaches map5(17,6,N), T30269,
HP64/56/42, with no wounds or pending poison. Original Bow9424/icon49,
BlueGem6830/icon129, Mirror2895/icon134 and GoldCoin682d/icon127 are genuinely
carried across the native stairs. All 26 inventory lifetimes present at
map4 entry retain unique owners through that stair handoff; later specific
consumptions are described below. The four Riddle Room alcoves are solved
with genuine placement and retrieval of those same objects. Countdown135
produces C10SET(13,20,cell0) at sourceT29798+1; countdown616 produces
C06CLEAR(13,19,cell3) at sourceT29816+1. Both raw/typed counters stay zero
after all pickups. Original Iron2911/icon176 is then picked through the
rendered alcove, preserving payload0089 and unique ownership after the
actual raw/typed549/550 local rotation. Ordinary input crosses the genuinely
open, buttonless, nondestructible Door68 while its raw0020 stays unchanged.
The northern grave branch then consumes original Coin282D in Once164,
proving raw/typed retirement and the exact C07SET20,16 deadline. The original
second Iron282F is picked and stowed; Iron2911 and all other prior carried
owners remain unique. Bounded actual Door73/Skeleton interaction opens a
free route; no Skeleton death or drop is asserted at that northern checkpoint.
The following southern branch observes complete current C04/physical/AI/timer
retirement, returns through the real Door73 button and frees an actual full
backpack slot through ordinary inventory UI. Two paid LoVi casts use the
carried flask and produce a genuine Healer level-up. Actual wall Thing cells
select the two southern buttons; their separate C06TOGGLE target bits change
AND166 raw/typed 3->2->0 and publish its own C07SET20,21 deadline. Original
third Iron282E/icon176/payload0089 moves floor->cursor->inventory. All three
Iron keys and earlier carried owners remain unique at that checkpoint;
Eye43 remains alive there.
The three distinct Iron keys are then consumed at actual Once locks202/172/
264, each with raw/typed retirement and its own C10SET deadline. Ordinary
input crosses all three genuinely opened doors. Floor400/398 starts the
native clock; actual pad-off windows and Door131 yield Solid288F/icon178.
Its four real lock sensors consume that key, stop all three AND masks,
CLEAR both pads and open Door126. Floor399 reopens Door130. Actual Door123
input reaches original Corn2890, which grants IAIDO223->823 and retires its
raw/typed lifetime while retaining payload009e. Earlier carried owners are
preserved except these specifically proven consumptions.
The strengthened permanent replay passes in 88 seconds on the integrated
Fluxcage-corrected kernel, with all 88 frozen relevant source files and
executable/media hashes unchanged before/after execution. The preceding
southern-grave endpoint remains historical evidence on its recorded kernel.

Fresh F0224 now retains the original zero Attack/Centered/cell payload.
Presence, viewport, snapshot and C24 expiry handle complete bounded chains;
raw/decoded Next disagreement is rejected before owner retirement. All 159
selected Release and 128 ASan/UBSan checks pass without skips on 844 frozen
relevant source files, with source/executable hashes unchanged. The earlier
action-tail fixture expected incorrect 255/Centered1 fields and is corrected
to the source contract. See docs/dm1/dm1_fluxcage_birth_and_chain_ownership.md.
This does not establish original-media Fluxcage, full combat or ending parity.

This continuation uses the real upper-stair Bow shortcut and live Worm
lure, native Mirror teleporters with one BUZZ14 per hop, five accepted paid
Lo Des Ven casts through the closed Portcullis and actual Couatl42 death.
Every projectile retires its raw/typed/runtime/physical/timer owner. Native
lever rotation, both translating plate547 entries and delayed pit toggles,
Axe/C02 destruction of Doors66/67, genuine item pickups, a live Screamer
bottleneck lure and Door60 precede the actual F0705/F0284/F0003 map5 entry.

The preceding map4(1,8,W), T28462 checkpoint completes the original map3
prisoner puzzle and proves a real sight-contact lure of released living
Worms. All 12 actual map4 destination C04 groups have unique physical/AI/
source-slot/C37 owners; full raw/typed floor chains are checked independently.

The earlier west-food checkpoint still proves plate129/C05/generator122,
Door57's two native Worm deaths and five uniquely born Rounds (three then
two), paid Des Ew Ghost death and complete smoke cleanup, and original
ration2828 consumption (+990). The extension separately proves plate121/
C05/generator118, a reused first-free C04 lifetime, two Door55 Worm deaths,
two actual Round births (+350 each), and original food287e (+990).
These observed allocations are birth provenance, not an independent proof
of optional-drop RNG. Cleanup is asserted before the exact loot count.

Throwing Star144a kills the HP1 prisoner Mummy38 and retires its complete
raw/typed/runtime/physical/C49 owner. Seven exact delayed effects release
four two-Worm groups with preserved history/source slots and open the
original fakewall/text/door path. All four groups remain alive at that prisoner
checkpoint. All 25 pre-existing carried owners survive; Gold287c, Ra28fe,
Teowand143d, flask2015, TimeStar1462 at map2(17,4) and throw-Star144a at
map3(7,5) retain their actual unique owners. No pose/stat/AI/RNG writes or
save installation are used.

This revision includes exact C25 ownership, source-native door admission,
C24 snapshot ownership, the C100/C101 lifecycle correction and native C25
insertion rebasing for live C14 owners, plus resident teleporter and group
reaction index corrections. Native C25/C49 continuations now retain the
consumed event clock while newly created impact effects retain GameTime.
The current wall/countdown revision also synchronizes C006 raw data,
resolves native remote destinations, preserves C14 indices through C005/C006
publication and commits each sensor only after queue/owner admission.
The preceding wall-event snapshot passed 133 selected Release and 102 ASan/UBSan
checks without skips on 840 frozen source files. This also covers CSB's
source-silent timed C005/C006 events and a still-audible F0276 movement
control; the earlier CSB sound expectation was incorrect. The separate
original-data campaign is above.
See docs/dm1/dm1_wall_countdown_transactions.md for the per-sensor scope.
The preceding native-event-clock revision passed seven selected original-
media CTests on 69 frozen relevant files, including its then-current map4
campaign in 87.55 seconds. That seven-test count belongs to that snapshot.
The deliberately overdue controls are synthetic; no natural overdue
original-media producer is claimed. See docs/dm1/dm1_native_event_clock.md.
Historical endpoints and validation counts below belong to their recorded
snapshots. The permanent campaign headers reuse existing formation,
inventory and path helpers with scoped policies; no pose/stat/AI/RNG writes
or weaker death/food ownership oracles were added.

Resident teleporter follow-up (2026-12-05, correction verified): the
pre-correction original-media scratch replay exposed duplicate ACTIVE_GROUP
owners for groups33/34/36/37 after C08 transport. Old source-square and new
destination timers eventually drained, leaving the Worms stationary. ReDMCSB TIMELINE.C F0249:1387-1401 and MOVESENS.C
F0267:857-885 preserve same-party-map active state, start F0180 and then
cancel old-square reactions with F0181. The published correction also stages
compact C14 index changes across F0180/F0181, F0401 and F0003. The fresh original-media scratch replay now proves a single active owner
and preserved full source history for all four groups; by T27760 groups33,
36 and37 have actually moved. The old route then correctly encounters
living Worm33/34 at T27783, rather than stationary prisoners. The 87 existing
Release checks and all 13 new permanent controls pass on the corrected
core; 67 selected ASan/UBSan controls also pass without skips. The route is now a permanent campaign extension; it is not complete
off-map AI or full-game proof.

Off-party F0209 continuation is now covered by the permanent
`crossout-followup` source-shaped regression. The runtime takes the early
GROUP.C F0209:1923-1944 path before ACTIVE_GROUP access: one RANDOM4 choice,
F0202 admission, F0267 movement when admitted, and a C37 continuation using
the PC34 distance/movement interval. The regression proves that the group
continues without synthesizing ACTIVE_GROUP. This is a focused synthetic
control; original-media replay and broader off-party AI parity remain open.

Continue from the verified map5(17,6,N) Corn checkpoint with the three Iron
keys and Solid key legitimately spent, finite nutrition recovered and live
current creature owners. Verify the western teleporter, bottom Skeleton
encounter, actual map6 stairs and later dungeon. Inactive/off-party Des Ew, Materializer
aspects and broader native bite/poison combat still need their own coverage.
Read actual physical NPC owners and allow legitimate source-pool reuse
after a proven retirement; never install initial positions or infer species
from a stale slot number. Ordinary Fireball must not become an automatic
Ghost kill. Shortcut's later Gold is optional and must preserve real key
consumption and event order.

Before claiming a complete DM1 ending, restore the actual Chaos/FUSE source
transactions. Admitted PC34 F0225 now uses native HNM/C15/C25 creation,
native F0221/F0223 inputs, per-untried RANDOM4 selection and F0267/F0180
owners (PROJEXPL.C:1083-1119). Synthetic baseline-distinguishing controls
pass; full original-media escape and ending verification remain open.
Native C48/C49/C37/C25 type ordering and C14 index relocation have focused
coverage, while EVENT pool/address-tie and broader producer closure do not.
The current original-data campaign passes Creature Cavern and Time, then
stops on the southern Teowand approach at map3 (9,25,N), T23888, with all
three champions alive. The same stop was reproduced with the updated
F0115 renderer. Continue from the actual occupied route and preserve native
event order.
F0446 native C050/raw C15 cleanup on both squares is implemented for the
admitted PC34 graphics identities, with runtime mirror retirement and
queued C24/C14 owner preservation controls (ENDGAME.C:853-875). Complete
original-media lifetime verification remains open; other editions retain
their existing cleanup path. Verify Chaos's cage/double-step reaction and real timer processing
between F0445/F0446 mutations. The natural HoC route through RA/Master/
Winged/Square, Zo Kath Ra and the C016 Amalgam exchange now passes. Its
continuation to Chaos and final presentation still need original-media proof.

PC34 additionally requires its actual edition-specific ending flow:
F0445 resets the input-wait flags, processes timeline/draw/pending sound,
waits for the PC34 PIT flag and only then increments GameTime. There is no
generic Delay3. I34E/I34M bypass the older map(0,0) text/780/600/F0444 block
and hand off through F0666/F0750 to native ANIM END. The owned END stream
has a bounded control/resource decoder. Its init and next functions have
test callers only. The runtime still needs the handoff, frame presentation,
and sound scheduling for that stream. Its 900 decoded frames and 43 sound
commands currently verify decoding only. Native
EVENT slot/tie history and per-event live C13 dispatch also remain open;
private cleanup/GameWon controls do not establish this full pipeline.

EN PC34 F0231 is now opt-in at the actual M11 source-command boundary and
uses F0311, palette, actual hand weight/icon, F0312 and ordered F0190/XP/
stamina/C31. Extend source-specific coverage beyond this admitted English
edition and the focused combat routes. BUG0_81 zero-strength behavior retains
an explicit defined-zero compatibility policy; arbitrary original stack
contents are not reproduced. Complete the natural campaign and native ending
integration rather than treating passing arithmetic fixtures as full parity.

Continue the source-present F0216/F0217 boundary through F0266 early impacts
when the party or a creature crosses a projectile. Regular C48/C49 dispatch
now invokes the raw source impact helper with admitted edition policy; this
does not establish the remaining early-impact path, all special creature
cases or complete original-binary parity. Preserve each real C14 owner and
its native timeline relation rather than falling back to frontend-only
flight after a rejected source step. Keep remaining poison attack in each
C75 event and byte42 equal to the real byte-sized chain count; do not
normalize orphan compatibility doses into invented native events. These
are Firestaff integration gaps in available ReDMCSB source, not missing
upstream routines.

The long-floor-chain correction removes four
independent 64-node limits affecting F0267 movement/unlink and F0266/F0218
projectile contact. Real F0212/F0219 creation precedes the synthetic contact
controls; short/long collision receipts agree and a cyclic chain is rejected.
The integrated snapshot passes 143 selected Release and 112 ASan/UBSan
checks without skips on 842 frozen relevant source files, with source and
executable hashes unchanged. This synthetic long-chain evidence does not
establish every early-impact producer or a naturally long original-media
collision. See
docs/dm1/dm1_long_floor_chain_collisions.md for the source and evidence scope.

C15 publication receipts now traverse complete native lists, including more
than 64 links, with physical cycle/alias rejection. This closes the bounded
producer failure; it does not establish full EVENT/C15 lifetime or ending
parity, nor remove every other compatibility-list limit.

Native C25 now retains the exact original packed C15 Thing independently
of its runtime slot and mutable Next link. Focused source-shaped tests
cover append/staggered owners, requeue, cells, malformed metadata, legacy
strict receipts and the existing export/import/quick-resume contract.
The permanent original-media campaign now passes on that runtime through
the map4 endpoint above, retaining the earlier west-food checkpoint.
Genuine Falchion access opens Door21 before
finite Screamer153 recovery. Corrected C25 door admission preserves the
original raw0060 Door26, while fresh movement planning follows actual
Cavern creatures. This replay is bounded prefix evidence; it does not prove
the rest of the dungeon or the ending.
The resolver detects cycles/duplicate bare Things in the target square's
chain, but does not census every other square/map for an already duplicated
owner. Global duplicate-cross-square admission remains unverified. Full
original-media C25/Des Ew coverage and ending parity are not established
by these bounded synthetic tests.

Native explicit-receipt C100/C101 rebirth effects now have source-shaped
lifecycle regression coverage: initial delay five, Type++ in raw/typed/runtime,
one-tick continuation, strong-explosion request and exact final retirement.
The ordinary C13 altar still creates an ownerless F0213 effect; migrate that
caller to authentic C15/C25 creation and verify its original-media lifetime.
F0213 creation spell sound remains separate. Native C25 catch-up is now
verified by ten dedicated controls and the real C25/C49 interleave, with
the late-ZO clock contrast preserved (d734eabb8). This does not migrate
C13: its own F0255 successors still use world time and need the source
copied-event +5/+1 deadlines. F0213 creation must retain current GameTime.
The altar migration must preserve F0255 phase-2 progress even when F0213's
C15 pool is exhausted. Audit native C25-before-C13 same-time ordering and
retain the native C25/C14 insertion correction when adding C13 successor
publication. Separate genuine same-time baseline controls now prove missing
native C25-before-C13 and C48-before-C25 ordering; two legacy controls pass.
The C25/C49 clock interleave deliberately did not assert equal-time order.
Do not enable broader native sorting without updating actual C14 permutation
planning and preserving imported-event behavior. C13 still needs its own
admission/rebase integration. A later
genuinely live C49 is required as a control; checking only the altar's own
events cannot establish projectile-owner safety. DM1's
ordinary off-party F0219 +3 branch (PROJEXPL.C:755-759) provides such a
producer: launch at T100, dispatch at T101 to C49T104, then create C25T102.
The pre-correction standalone native probe exposed the now-fixed C25
insertion failure: the real queue owner moved to index1 while raw/typed
C14.EventIndex stayed0. Both physical owners and RNG remained unchanged.
Generic snapshot serialization still succeeded, so it is not a C14-owner
oracle. Reuse that genuine producer when validating C13's separate edits. Native C25 birth and requeue
now admit affected owners and rebase their exact raw/typed indices, with
fourteen passing focused controls. The reproduction is source-shaped runtime
evidence; the original-media campaign separately passes on the correction.
F0190/smoke may still fill the queue after admission, so this does not prove
a generally atomic damage/fullqueue transaction.

Audit the remaining native Des Ew C25 consumers against PROJEXPL.C
F0220:832-846. Ghost damage belongs to the delayed C25, not the zero-damage
FF83 projectile impact. An original-PC34 Ghost32 encounter now verifies
the active, current-map path: paid Lo Des Ew publishes FF83 with the F0327
low-energy launch adjustment, C14 retirement leaves HP1 unchanged, and the
actual type3 C15/C25 kills it on the next source phase. Raw/typed C04, AI,
event and explosion owners retire, including the complete type40 smoke
lifetime. This is one original-media native-engine encounter, not full
Des Ew or original-executable parity. Replace C25's
active-AI-only creature lookup with authentic floor-owner admission where
needed for inactive/off-party groups. Connect the existing Materializer19
aspect gate to its live C25 consumer. Ordinary Fireball must not become an
automatic nonmaterial-creature kill.
The off-party C25 creature lookup now uses the source square's raw/typed C04
floor chain before falling back to the AI cache for isolated worlds without
decoded Thing data. A permanent source-shaped regression uses fixed seed 1
and one raw C04 Ghost at HP 1000 with no active AI entry; the independent
F0220/F0191 oracle requires damage 16, HP 984 and RNG af3ec7e3. Raw and typed
HP now agree at 984 and the native RNG reaches the oracle value. This synthetic
runtime check is not an original Ghost encounter or executable capture.
Ordinary Fireball still does not become an automatic nonmaterial-creature kill.
The F0213:145-158 creation sound now follows the authenticated native C15/C25
publication, and the M11 path defers emitted-explosion audio until that
publication succeeds. A controlled projectile against an original PC34 wall
verifies one DM1_SND_SPELL request and one audio playback for the actual raw
C15/C25 owner. The projectile is synthetic; this does not prove a natural
campaign encounter or original-executable sound timing. Connecting the
Materializer19 aspect gate to its live C25 consumer remains open.

Native F0230 champion-hurt audio now uses its own authenticated C20 at T+1
before the poison draw (PROJEXPL.C:1404-1407, SOUND.C:1523-1544), retaining
the source location, SoundIndex and priority 80/82/84/86. Both the M10 F0207
path and M11 live combat share the queue helper; F0889 keeps its damage/HUD
emission silent to avoid early duplicate playback. The PC34 original-media
combat test verifies the champion sample, and the M10 source test verifies
the exact C20 payload and due tick. The original-media HoC combat route now
also verifies the queued C20 and accepted champion sample against Amiga v2.0,
Amiga 3.6, Atari ST v1.2 and FM Towns media. The IIGS original-media combat
route verifies that natural monster damage triggers the matching champion
sound in the native DOC mixer. Amiga 3.6 now records the accepted source sound
index consistently with the other DM1 backends. These headless tests prove
source decoding and handoff into the native mixer/PCM path, not successful
host-device queueing, audible output or physical-device timing; verify those
separately. Repeat C20 validation against remaining supported editions.
Projectile and NORMAL poison damage remain silent.

Remaining transport scope includes party-entry C02 message printing and
complete native F0324 fall injuries. The current fixed fall amount does not
prove wounds, source RNG, rope-first-hop stamina or ordered scream/BUZZ
parity. C05/C06 target admission and selected wall-text raw synchronization
are verified, but complete binary parity of every actuator is not implied.
Full off-party-map AI, Lord Chaos's special paths, subsequent rooms/levels,
the complete dungeon/ending and other editions remain in scope. These
source-present gaps require Firestaff integration work, not an upstream
missing-source claim or modification of the external reference archive.

Early-impact F0215 weapon floor ownership now has a focused source
regression: the thrown Rock retains its cell on the actual impact square,
while the group moves to a different square, and C14 remains reusable.
Release and ASan/UBSan checks pass. Potion/explosion effects
and broader early-impact parity remain separate; this weapon fix alone must
not be described as complete F0217 parity.
Ordinary F0401/FLEE handoff, durable byte counter, source-owned movement
continuations and exact C37/WANDER scent sampling now have native coverage.
Lord Chaos's separate special path, complete off-party-map AI/reentry and
other editions still require their own source and authentic-runtime proof.
A missing next scent post fails bounded validation; no unproven native
out-of-bounds memory parity is claimed.

2026-12-04 Matrix continuation exposed C37 move/retry duplication: the
physical move bridge and F0209 both scheduled a continuation, filling all
256 timeline slots (202 events for group22) before the actual Door23
button. The source-shaped single-owner correction now passes the natural
Matrix branch and first Gold lock to map2 (22,30,E). Ordinary C29 danger
moves now use physical movement, F0206, F0182 cleanup and one F0179/F0208
continuation in original RNG order, with blocked/throttled controls.
CM2/C30 and Lord Chaos's fluxcage/double-square danger path still need
separate source and authentic-runtime completion; do not generalize the
ordinary C29 proof to those paths or increase queue capacity.

2026-12-04 the first natural PC34 descent and central map2 chest route
now pass to (14,17,N). The same actual party retrieves Chest6401, opens
its exact source contents and retains the original gear, raw chains and
six initially closed branch doors. The Matrix branch now yields actual
Gold Key280d/canonical184 and opens first exit sensor11/Door29; the later
locks were closed controls at that earlier boundary. Continue the other authentic
CHOOSE YOUR DOOR branches, remaining Gold locks and ending. The chest's
two Gold Coins127 are not keys; no whole-map or ending replay is claimed.

2026-12-04 natural PC34 continuation now passes Iron49, Key Of B50,
the live corridor hazards, source51 and both AND55 inputs to map1(18,20,S).
The natural continuation through creatures-only TP18, object-only TP16,
Gold2817 and sensor57 now reaches map1 (23,21,E). Actual food weight,
pit closure/crossing, original key ownership and reusable lock all pass.
Controlled C14 transport/landing is a separate original-data proof.
The Copper Coin/fountain route now also reaches (16,26,W), with actual
water-flask fill/drink, coin consumption and gate passage. Continue through
the remaining map2 branches and full dungeon/ending; remaining editions
still need their own proof.

2026-12-04 IIGS natural-combat replay intermittently rejects its static
planned forward step from map1 (6,1,S). The fully relinked current runtime
failed once, then three ordinary ReadTimeHex-seeded runs passed without
skips. The helper plans against geometry while live C04 groups move; that
is a source-reviewed risk, not a proven cause of the observed rejection.
New failure diagnostics retain the actual group positions, attack clock,
blocked/cooldown receipt and health context. Preserve the real damage and
recurring-attack assertions; capture the blocker before changing the oracle.

2026-12-04 native DM1 stamina now consumes the source F0028 prelude bit
before dispatch. Clean after-Draw original evidence supersedes the older
pre-Draw tick33 receipt; exact source cost and zero input-RNG on rejected
candidate/invalid/cooldown cases now pass. Extend authentic action/RNG
coverage to remaining families/editions and independent CSB runtime owners.
Original repeated DISPELL also verifies native compact-SFT flight/retirement
and raw C14 reuse after correcting insertion into initially empty squares.

2026-12-04 projectile follow-up: ordinary original PC34 Arrow throw now
verifies raw C14 ownership and first-move grace. Extend authentic evidence
across remaining magical actions, rune spells, off-map cadence and editions.
Original Yew Staff/TIGGY DISPELL now proves named FF83 publication.
The original incomplete Firestaff offers SWING, not INVOKE; obtaining its
complete form through the real Power Gem puzzle remains unverified.
Source review suggests separate rune-publication event-rebasing and off-map
cadence gaps; neither has an authentic failure replay yet.
Positive SONG.DAT/C2 admission is separately verified; synthetic FUSE does
not establish an original ending or its audio.

2026-12-04 native IIGS action menus now pass original G20/G21 ELIJA/IAIDO
pixel and pointer checks. Remaining edition and full-frame parity are open.

2026-12-04 combat-facing verification: extend authentic targeted captures
of GROUP/F0390/passive-F0331 orientation across remaining editions. The two
source damage-facing bytes, producer/consumers, strict quiet-time boundary,
leader/actor exceptions and portrait-zero candidate gate are now bound and
covered by source units plus the continued original PC34 campaign. This is
not a same-state emulator-frame or all-edition facing-parity claim.

2026-12-04 live F0331 recovery is now verified for PC34 idle/rest and
G20/G21 resting pass counts, with source-policy fixtures for early Atari.
Remaining editions need authentic recovery/facing-route evidence. Complete F0331 and
all-edition gameplay parity are not established.

2026-12-04 natural Topaz/Gold/Emerald route now passes from the original
startup through recruitment, mummy combat, WUUF/Vi healing, both key doors,
the two actual levers, closed pit and Emerald pickup at (7,5,E). The route
exposed and now verifies both Local.Multiple high12 decoding and local wall
rotation coordinates. Nine local checks, three original native lifecycle
regressions and fourteen source-only fixture checks on trv2 pass. The host batch covers shared/CSB contracts with synthetic/source evidence,
not original-media CSB parity.
The natural replay now also passes the paired SET/CLEAR-pad puzzle,
consumes Emerald at its actual lock, crosses the opened door and acquires
the original Solid and Iron keys. The replay now consumes Iron/Solid, defeats the two actual Screamers,
retains their genuine source-ranged food drops, opens Gold44 and solves the
three-pad TOGGLE sequence, then defeats the next four/two Screamer groups and opens Gold43, ending at
(22,3,N). The next real segment now passes two food-weight HOLD plates,
the moving corridor Mummy, party TP3/TP4, Gold283a/sensor4 and the closed
pit24,5, reaching (24,6,S). Iron/Key Of B, AND55 and the object-teleporter
puzzle now also pass to (23,21,E), as detailed above. The Copper
Coin/fountain route also reaches (16,26,W); western rooms, map2 descent
and the full dungeon/ending remain open.
No live pose, statistics, item ownership or RNG state is injected.

2026-12-04 C004 Green Gem floor gate reproduced: the actual map8
(9,7) sensor requires source F0032 type131, while the item-floor adapter
returns the original gem record subtype28. The real chest/gem/scroll UI
preconditions pass, but the gem produces no door event and leaves sensor253
active. The independent wrong-scroll control passes. This path also indexes
a map-local tile buffer with a global compact SFT index; the actual map8
indices are 295 and 875, respectively. Canonical typing and validated local
map indexing now pass the original-media regression: the gem queues one
source-delay SET, disables the source in raw and decoded state, and opens
the original door. Retrieving the same gem creates no duplicate event. Pure
fixtures separately cover last-same-type/HOLD and the compact/local index
difference. PC34 progression, Vi Altar and C008 regressions also pass. The original-data probe uses controlled
approaches to the genuine chest and closed pit, not a natural map8 route.

2026-12-04 C008 possession blocker reproduced with original PC34 data:
ordinary IAIDO recruitment and alcove pickup of the real Firestaff
(Thing 0x1467) succeed, but its subtype 7 is compared with source object
type 27. The HoC possession sensors consequently emit no events. Five
controlled original-data cases fail for hand/inventory possession, walk-on,
walk-off, two co-located source sensors and turning; the no-staff control
passes. Source F0274 also requires all 30 living-champion slots, separate
G4055 and only one level of chest contents. Canonical F0032 mapping, ordered
OnceOnly dispatch and one complete movement possession context now pass
the original-data regression, including all three ordered leave/enter
receipts at the two-sensor destination. PC34 natural progression, Vi Altar
and Amiga/Towns lifecycle regressions pass. This does not prove a natural route to the Firestaff or the ending.

2026-12-04 F20 map-ornament owner regression fixed: the new real-fountain
check exposed an unavailable map table despite the original south-wall
sensor. The selected dungeon is inside the CUE-selected ISO, rather than a
direct ZIP member. M11 now retains its small authenticated dungeon body for
metadata reads, releasing it on relaunch/shutdown. Original EN/JP lifecycle
checks now resolve the source fountain and floor chest; the F20 torch route
and natural PC34 campaign also pass. This does not close native-frame
parity or the separate floor-pit raster evidence gap below.

2026-12-04 fountain source ownership: Atari MEDIA007 owns G0193 through
its selected C558, not the later compiled DUNVIEW initializer. M11 now reads
the BE16 singleton at offset3206 after native layout validation, with its own
cache validity and no PC-list fallback. The ST1.2 EN controlled original test
passes bare-hand rejection with untouched recruitment water, normal waterskin
and flask fill/drink, canonical bytes, weights/load, cursor and ownership.
The blanket Atari refusal is superseded; IIGS and unrecognized layouts still
lack an admitted fountain owner here. A natural route to the fountain room,
other Atari editions' input coverage and IIGS runtime proof remain open.

2026-12-04 fountain follow-up: canonical waterskin/flask fill and subsequent
consumption now pass against the actual PC34 map1 fountain. The old code only
changed decoded fields, leaving wrong weight and undrinkable raw records.
The verified probe uses a controlled approach; a natural route must still
solve the intervening level-one locks. CLIKVIEW.C F0377's MEDIA720 bare-hand
gate is now bound to exact registered PC34/A36 identities. Original PC34/A36 positive checks and Amiga 2.0
EN/FR/DE negative checks pass without changing recruitment water. The sensor
call after filling is source-compared, not proof of every co-located sensor outcome.

2026-12-04 new Amiga data: the two newly supplied A36 variants pass the
source lifecycle and natural first-combat checks. SGT/WOW playable-demo
variants match the registered demo fingerprint and now pass controlled
HALK/SYRA/IAIDO recruitment and C161 checks through the explicit demo policy.
A full natural demo run remains open. French/German 2.0 flat ZIP/ADF packages
now pass exact-tuple admission and the full controlled recruitment, floor-chest ownership and reincarnation
checks. Their native rendering tables come from each authenticated original
dm executable, rather than a missing Atari-style Graphic558 record. General
French/German text rendering and natural campaign progression remain open.

2026-12-04 Amiga/Towns recruitment follow-up: the source-policy table now
binds registered retail Amiga 2.x/3.6 and F20 editions separately from Atari's
chest-bonus behavior. Authentic Amiga 2.0 EN, newly provided hash-matched
Amiga 3.6 and F20 EN/JP controlled lifecycle checks pass, including source skills, zero mana, reincarnation and canonical
chest persistence without a foot bonus. Amiga 2.0/F20 first-combat and torch
routes pass. A36's natural first-combat test also passes against the new
packages; its old canonical-filename CTest skip is superseded by this direct
media run. Amiga 2.1 still needs matching lifecycle evidence. Demo graphics
and five source candidates are now identified; its separate bootstrap check
is pending. IIGS keeps its separate owner. The F20J check covers English champion
records, not general Japanese decoding or full platform parity.
The ordinary-input PC34 healing route also restores the original weapon,
returns the same empty flask and resumes dungeon movement through the open
key door, retaining the killed mummy and expiring the caster cooldown.
Deeper campaign progression remains open.

2026-12-04 retained-drink presentation: original PC34 KU consumption now
refreshes the cursor to empty-flask icon 195 while preserving the original
Thing. The focused original-media check reproduces the stale cursor before
and passes after the fix. The ordinary-input PC34 campaign now
returns to recruit WUUF, transfers his original flask to IAIDO, casts Lo Vi
for exactly four mana and heals naturally injured CHANI through her own
inventory. It verifies source healing and same-flask ownership/raw bytes.
This proves one healing/resource loop. Deeper campaign progression, physical
cursor captures and the equivalent IIGS original-corpus check remain open;
the latter test is media-skipped locally.

2026-12-04 Atari recruitment follow-up: authenticated S1.x editions now use
source MEDIA029 raw statistics/Luck minimum 10 and original DM1 reincarnation,
with the common source skills, gear and RNG bootstrap. The installed ST1.0a EN, ST1.2 EN/DE and ST1.3 FR
media pass the controlled BORIS/HALK lifecycle and original-chest modifier
route, including canonical close/reopen persistence. ST1.0b and ST1.1 still
need the same original-media checks. Early Atari's Rabbit's Foot chest bonus is implemented separately from
PC34/IIGS's slot-limited rule. Full BUG0_37 chest redraw/repacking behavior,
complete natural campaigns, and other DM1 platforms' recruitment remain open.

2026-12-04 PC34 live HoC wall-ornament assertion corrected and verified.
With the authentic loose PC34 `DATA` tree under
`~/.firestaff/data/dm1/dos_extract/Dungeon-Master_DOS_EN_Version-34/DATA`,
F0128 viewwall 10 is D1L-right and samples map square `(3,14)`. The original
square byte is `0x10`; ReDMCSB DUNGEON.C F0172 computes the visible sensor side
as `normalize(cell - direction) + 3` (MEDIA720), so cell 1 selects M551 right
and local sensor ordinal 7. The current map's G0261-equivalent table maps that
ordinal to global ornament 38. ReDMCSB DUNVIEW.C F0122 then calls F0107 for
`M551_RIGHT_WALL_ORNAMENT_ORDINAL` at viewwall 10. The test had incorrectly
expected global 32 / graphic 323 / 16x19; it now verifies the source selection,
G0194 coordinate set 1, graphic 335, and exact 20x40 placement. It compares all
216 opaque pixels from an isolated production F0107 draw with an independent
original-media C696/F0791 oracle. The full focused executable also passes its
120 original F0107 source-raster combinations and existing HoC receipts.
Verification used the current M11/M12 libraries and original PC34 data; a full
clean rebuild, source-ordered final viewport comparison at this pose, and
wider visual/platform parity remain open. No production renderer change was
warranted by this stale test expectation.

PC34 HoC inscription visual evidence is also incomplete. The
`m11_dm1_all_visible_inscription_stale_state_pc34` test visits 56 live visible
text poses and verifies source M648 bytes, line layout, and expected opaque
glyph pixels, but it does not compare transparent/background pixels or prove
that previous glyph pixels disappear from the framebuffer. Its no-text case
checks receipt clearing and source hash only. ReDMCSB DUNVIEW.C F0107 draws an
opaque wall patch before the C10-transparent M648 glyphs, so this test alone
cannot detect ghost ink or a mismatched patch. The side/depth test also accepts
the first matching pose rather than proving every inscription view. No
renderer defect is established; capture a matched original PC34 HoC frame and
compare the complete source-ordered viewport, including background, glyph
transparency, and the no-text transition.

Follow-up, 2026-12-06: the separate real-media
`m11_dm1_hoc_inscription_palette_transition_pc34` gate now also reuses one
framebuffer for a hidden->visible->hidden transition at each original HoC
inscription pose. It confirms the reused visible frame equals its clean-frame
render and that redrawing after hiding the text restores the clean baseline.
It also redraws from the text frame into a no-text corridor pose in the same
framebuffer and compares that result to the clean corridor frame. All 546
existing corridor transitions and both original inscription poses pass against
the PC34 ZIP. This rules out retained glyph pixels in these tested draws; it
does not identify the noisy wall/viewport discrepancy in the October screenshots
or establish a matched full-frame original-runtime diff.

2026-12-04 PC34 mixed loose-tree dungeon selection: M11 previously rejected
the launch when the selected PC34 `GRAPHICS.DAT` had a same-directory
`DUNGEON.DAT` from another edition, even if the install tree contained one
unique dungeon with the authenticated PC34 hash. The resolver now selects that
unique hash match; absent, ambiguous, or nonmatching candidates remain
fail-closed. The complete `dm1_v1_pc34_native_cli_boot` test passed against the
installed original PC34 archive, including the mismatched-only rejection case,
the mixed-tree selection, and the scripted route through the Hall of
Champions. This fixes data binding and launch for those cases; it does not
establish title/Entrance pixel parity or resolve the reported wall and object
rendering defects.

2026-12-04 F20 floor-pit parity gate remains open: the real-media test's
`matched > 0` check is only a layer-reachability receipt, not a raster match.
An attempted full-bitmap assertion against the final composed frame failed:
the result varies with facing even when the party is artificially placed on
the open pit, so that pose is not a valid native parity oracle and later
viewport transactions can overwrite source pixels. The unmodified F20E/F20J
tests still pass across their source plans. Add a source-order-aware pixel
oracle or capture immediately after the F0104 primitive before claiming
floor-pit parity; do not infer that the mismatches prove a renderer defect.

2026-12-04 PC34 floor-pit pixel gate: the authentic-media runtime test now
requires every non-transparent pixel in the selected original open-pit source
rectangle to match the final indexed framebuffer (`exact == expected`), rather
than accepting a partial match. The installed PC34 archive produced map 1,
party `(7,8,d0)`, pit `(7,8)`, D0C graphic 57, and 1,458/1,458 exact pixels
with no occlusion. The focused CTest passes. This proves one source/material
placement; it does not identify the user's screenshot pose or establish other
pit views, depths, orientations, platforms, or native display parity.

2026-12-04 PC34 playability update: source-backed mirror recruitment now
materializes original skills, statistics, equipment, food/water and party
cells. Real-media HALK zero-mana and BORIS low-Luck/equipment checks pass;
PC34 reincarnation preserves vitals and consumes the original RNG sequence.
Inventory removal and controlled death balance equipment modifiers. The
ordinary-input campaign prefix now recruits CHANI and IAIDO before the first
mummy and Gold Key door. The Vi-altar input route accommodates authentic
starter-equipment death piles. These checks do not prove the full campaign.
Next: extend natural play through healing/potion use and longer resource
management; wire and verify the edition-specific F0280/F0282 policies for
other DM1 platforms rather than applying PC34's statistic floor globally.

2026-12-04 PC34 HoC apple composition comparison: strengthened
`m11_dm1_f0115_floor_item_runtime_capture_pc34` to draw the authentic HoC
apple at map 0 `(2,11)` twice at the same tick and party pose. The second draw
differs only by clearing that square's first-Thing chain head. The real graphic
526 retained all 79 C10-transparent source pixels and painted 166 source
pixels; the complete 320x200 indexed framebuffer had zero differences outside
the 19x13 apple rectangle. This rules out off-sprite composition changes for
this isolated pose, not the user's unidentified screenshot pose, native
presentation, or other floor-item/depth routes. The focused real-media test
passes using the installed PC34 ZIP in place; no game data was copied.
An independent Python decoder of the original ZIP member's PC34
`GRAPHICS.DAT` record 526 matches the live loader: the file SHA-256 is
`2c3aa836925c64c09402bafb03c645932bd03c4f003ad9a86542383b078ecf8e`, the
64-byte compressed record SHA-256 is
`98ce6b2da20abbc130fd060ea93796c214a3bbd2b3db91255e9c89f443ec6aac`, and
the 19x13 expanded pixels have SHA-256
`3415e94d1baff7be5a17762ee166a632b2dbb035ed54b88607aa0f341eea6287` and
FNV-1a `3c8c016d`. The independent implementation follows ReDMCSB
`IMAGE2.C:F0687/F0688/F0689` (`MEDIA707`) and the `IMAGE3.C` I34E path;
the real-media CTest now asserts the pixel FNV-1a. This rules out a pixel
decode mismatch for graphic 526, but does not prove a native executable
capture or identify the screenshot's exact item pose/composition layer.

2026-12-04 Atari ST 1.0 saved-session update: the old status below saying
Atari save import is unimplemented is superseded. The M11 save-path dispatcher
now recognizes Atari FormatID 1, and its transactional adapter joins the
authenticated F0435 C0-C4 party, groups, event queue, and F0434 dungeon before
publishing the session. It restores movement cooldowns, saved spell symbols,
leader hand, magic caster, timeline and signed champion stats. Active C01/C02, C05-C10, C11-C13, C20, C24/C25,
C29-C41, C48/C49, C53, C60/C61, C65, C70-C75 and C77-C79 records are mapped with owner and per-creature ordinal
validation; unsupported event records fail closed.
The authentic local `save_disk_working.st::DMGAME.DAT` now passes a real
`M11_GameView_LoadDm1SavePath` regression: 214 checks pass, including the world
pose, tick, timeline, movement state, spell caster and Atari runtime origin.
The regression reads the existing `.firestaff/data/atari` disk image in memory;
no BIOS or game data were copied. It advances the resumed timeline and accepts
a first turn command, then advances 32 more ticks until the five saved events
have drained. It checks that the game clock advances and party facing changes.
This proves one resume-and-play path for the authentic save, not full
parity for all Atari saves or events. The authenticated backup remains rejected
because its party/events checksums fail.
The saved-event adapter also maps C29-C41 group and per-creature reactions by
resolving the unique authenticated C04 and ACTIVE_GROUP owner at B.Location.
Per-creature ordinals must exist in the source group, and C.Ticks is preserved
for the C33-C36/C38-C41 union arms. Checksum-valid in-memory C32 rewrites verify
C29-C31 and active C33/C38 mappings; C29, C33, and C38 are dispatched through
M11 over 32 ticks. The authentic save itself contains C32/C37 but no C29-C31 or
per-creature event records.
M11 resume now rebuilds the action-lock owner/ordinal sidecars from an
authenticated pending C11 and the saved champion ActionIndex. A checksummed
C2/C3/C4 fixture verifies that the action stays locked until C11 dispatch and
then clears. Other Atari event families outside C01/C02, C05-C10, C11-C13, C20, C24/C25, C29-C41, C48/C49, C53, C60/C61, C65, C70-C75 and C77-C79
remain fail-closed; C11 duplicate-owner handling deliberately fails closed.
Atari C75 uses the authenticated C2 poison-event count and big-endian C3
Attack field; a synthetic M11 resume applies terminal poison damage and rejects
a mismatched C2 count transactionally.

2026-12-04 FM Towns F20 F0115 floor-item coverage: runtime drawing admits all
180 authenticated `DUNGEON.C` G0237 object-info rows through F20 `DUNVIEW.C`
G0209/M612 on D0C and center-lane D2C/D3C. The authentic F20E/F20J pixel
regression checks all rows in both D0C cells and performs 720 center renders
per edition across both depths and both center cells. It compares final source
pixels, C10 transparency, native bitmap dimensions, palette maps, scale,
flip flags, derived cache IDs and C2500 placement.

ReDMCSB `DUNVIEW.C` F0115 reads G0237's ObjectAspectIndex directly into G0209
(4927-4932); F0675 derives cache slots from the selected G0209 row. This fixes
the Apple row 27 derived offset from 56 to the source value 58 (D3C/D2C IDs
162/163). Green and Blue Magic Boxes retain offsets 130/164 (IDs 234/235 and
268/269). Only aspects with `FLIP_ON_RIGHT` use the mirrored cache ID +2 in
the right center cell. F20 D2C uses view square 3, zones 2514/2515, scale
20/32 and G0214; D3C uses square 0, zones 2502/2503, scale 16/32 and G0213.
`COORD.C:G3024_s_LayoutData09` supplies the zone anchors. F0675 reads native
bitmap dimensions from M100/M101 and applies M078; F0129 supplies the source
pixel sampling and palette conversion.

The focused real-media test passed against both original F20E and F20J
libraries. This proves these F0115 floor-item source paths; it does not prove
every live HoC pose, D1 or other depth routes, alcove contents, or display
parity across hardware. Those remain open and must not be inferred from this
bounded pixel corpus.

2026-12-04 A36 sound raw-index and channel-reuse follow-up: ReDMCSB
`DATA.C:G0060`/MEDIA719 assigns Amiga 3.6 effects to GRAPHICS.DAT indices
671–712, while the shared raw reader incorrectly capped the 0x8001 table at
the legacy Amiga count of 575. The bounded reader now derives its entry count
from the source header, bounds skipped entries by their packed byte counts,
and validates the complete table extent. The synthetic
transport regression reads index 671 and verifies F0709's quieter-pair
selection and wait-before-reuse behavior through SDL's dummy audio device.
F0502 ties continue to select pair 0 as in the source. The authentic-media
test also exercises three A36 sounds, but the A36 archive is not present in
this checkout, so that test skipped and
original-media playback remains unverified. A36's source clock still does
not establish Firestaff's 3,579,545 Hz conversion; verify it with authentic
playback evidence before changing that conversion.

2026-12-03 authentic M12 platform-launch matrix: original PC 3.4, FM Towns,
Atari ST 1.0/1.1/1.2 English/1.2 German/1.3 French, Amiga 2.0/3.6, and Apple
IIGS 2.0/2.1 packages passed their no-game-menu routes to an authentic first
runtime frame. The routes use `m12_main_menu_alternate_platform_runtime_real_media`
for PC, FM Towns, and Atari; `m12_main_menu_runtime_real_media` for Amiga 3.6;
`m12_main_menu_dm1_amiga20_runtime_real_media` for Amiga 2.0; and
`m12_main_menu_game_selection_real_media` for IIGS. Real-media CLI diagnostics
also passed for PC/FM Towns selection and source-paced PC/SWSH startup. These
checks use SDL dummy drivers and establish launch/runtime receipts only; they
do not establish native display, physical input, or visual parity.

2026-12-03 macOS Swedish scan-label recheck: an app-bundle-shaped test with
`Contents/MacOS/Firestaff`, `Contents/Resources`, and the packaged
`Contents/po/startup-menu.sv.po` loaded the saved `language_index = 1` without
`FIRESTAFF_LOCALE_DIR`. Direct `--game dm1 --platform pc --debug` startup on
the original DOS ZIP logged Swedish task labels and retained the authenticated
`pc34-en` handoff. This was an SDL-headless boot-probe in the macOS host's
bundle path layout, not a signed release-app window or hardware-display check.

2026-12-03 A36 Amiga audio timing remains unverified: the admitted M11 profile
uses PAL VBlank cadence, while `M11_Audio_PlayDm1Amiga36Sound` still converts
the authenticated sample periods with a fixed NTSC Paula clock. ReDMCSB
`SOUND.C:F0709` writes `ioa_Period = 72800 / samplePeriod`; confirm the
appropriate Paula clock for the original A36 owner with an authentic playback
trace before changing this path. Native NTSC/PAL selection and
channel/device timing remain open. In particular, ReDMCSB `SOUND.C:F0709`
waits for the selected stereo pair's finish before reuse, while Firestaff's
SDL path appends a new sample to that stream when both pairs are busy. This can
delay the newer sound behind the older queued clip and is not yet a `WaitIO`-
equivalent reuse path.

2026-12-03 authentic launcher recheck: `m12_main_menu_dm1_amiga_runtime_real_media`
selected the installed original Amiga 3.6 package from the no-game menu and
reached the first runtime. `test_dm1_v1_atari_st_10b_m12_no_game_menu_real_media.sh`
also passed with the original DMWeb Atari ST 1.0b STX extracted byte-for-byte
from its 7z archive into a temporary ZIP. The M12 route reached the authentic
runtime; the direct CLI route accepted the C200 input and exited on Back. Both
tests preserved their source archives. These are scripted SDL-headless launch
checks, not physical hardware or visual-parity evidence.

2026-11-26 ReDMCSB `SOUND.C:F0064/F0065` Amiga 3.6 effects now resolve the
original MEDIA719 sample rows from authenticated A36 GRAPHICS.DAT items,
resample source PCM with the Paula audio clock and ReDMCSB's `ioa_Period`
conversion (`72800 / Period`), compute MEDIA425 directional stereo volume,
and arbitrate two pending sounds by MEDIA746 volume class then native priority
before the loop flush. Startup F0195 requests are retained until A36
graphics bind and use that same owner. PAL/NTSC selection, audio.device's two
channel-pair timing across separate M11 calls and original runtime audio
captures remain open.

2026-11-26 ReDMCSB `GROUP.C:F0179/F0183` active-group sound handoff: F0179's
Couatl movement and Animated Armour requests now flow through staged F0003
map transitions and result-bearing group generator/deferred-F0267 arrivals.
At generator destinations, audible F0267 teleporter requests precede F0179
and F0185's generation buzz follows it, matching MOVESENS.C and GROUP.C
request order. The orchestrator and M11 transition callers consume those
TickResult emissions. Remaining work is authentic sound-priority/arbitration
evidence and edition metadata beyond I34. PC34/I34 initial F0195 sounds now
flow through F0882 to M11 after the authentic sound source is bound and before
title/entrance setup. M11 tick sound emissions now use the media-bound DM1
audio adapter, so Atari ST and supported legacy Amiga requests reach their
native GRAPHICS.DAT tables instead of the generic PC34 SND3 owner. PC34 remains
source-SND3-backed, and FM Towns retains its per-sample volume/arbitration path.
Amiga 3.6 now has its own MEDIA719/MEDIA746 source sound owner; this does not
change the IIGS lane or add sound ownership to other Amiga editions.
Startup F0195 sound receipts are now captured for I34, Atari ST and the
supported older Amiga formats after their sound source is bound. FM Towns
F0195 requests are retained during dungeon initialization and dispatched
through its per-sample volume/arbitration queue only after the selected native
EDM/JDM launcher receipt is admitted. IIGS keeps its separate sound owner.
Source-accurate per-edition priority/arbitration remains open for the other
editions, as do original runtime audio captures.

2026-11-01 ReDMCSB `COPYPRO1.C:F0079`: added a bounded helper for the Atari ST 68k-word scan (4E5E4E75), Amiga scan (4E5D4E75), and G14ED/G20E/G21E caller skip-table sum. It resolves a source JMP-absolute entry only inside an authenticated caller-owned code image and rejects truncated spans. The function remains partial because Firestaff has no source-protected save/load caller or authenticated executable-code owner; the ordinary PC34 native save path intentionally defines `NOCOPYPROTECTION`.

2026-11-03 ReDMCSB `BLITFILL.C:F0136` screen hatch: the PC34 M11 renderer matches the `VIDEODRV.C:F8155` VGA checker rule exactly (black at absolute pixels where `(x XOR y)&1` is zero; VGA ignores the color argument). The live action-icon hatch now selects caller-color source patterns for Amiga and FM Towns, matching Amiga G1100 and Towns EGB G4107 (`TOWNSSCR.C:53-67`) on supported DM1 and CSB profiles. Keep `PARTIAL`: EGA/Tandy, Atari ST, IIGS, other Amiga/Towns callers and other CSB platform branches still need source-specific runtime coverage. `COPYPRO3.C:F0137` is `MISSING`: Firestaff does not patch executable code with hidden launchers for fuzzy-sector copy protection.

2026-11-26 ReDMCSB `GRAPH21.C:F0914` fuzzy-sector analysis: hardened the
A20E/A31E adapter with null and explicit source/output capacity checks, and
added regressions for the exact source word ranges, early/late fuzzy-word
commits, and rejected inputs without state changes. The focused unit test
passes. Keep the copy-protection route `PARTIAL`: Firestaff does not yet attach
this analysis to the Atari ST runtime, model the protected floppy
re-read/event sequence, or execute the hidden code launcher
(`COPYPRO3.C:F0137`).

2026-11-26 ReDMCSB `COPYPRO1.C:F0079` focused regression: registered the
existing bounded helper as a CTest and covered source JMP-absolute resolution,
Atari ST `UNLK A6 / RTS`, Amiga `UNLK A5 / RTS`, caller-skip-table checksum,
and malformed/truncated inputs. The Release test passes. This verifies the
standalone checksum calculation only; no authenticated executable image or
production floppy/save-load caller is attached, so the callable route remains
`PARTIAL`.

2026-11-01 ReDMCSB `FLIPHORI.C:F0130`, `FLIPVERT.C:F0131`, `BLIT.C:F0132`, and `BLITMASK.C:F0133`: the ledger now maps bounded PC34 flip/blit primitives and the DM1 field-mask renderer as `PARTIAL`; packed source formats, generic mask semantics, and complete cross-platform callers remain open.

2026-11-01 ReDMCSB `BLTSHRNK.C:F0129`: the ledger now marks the bounded PC34 door-button, CSB shrink/palette, and FM Towns title sampling routes `PARTIAL`. The IIGS title's G20/G21 fixed-step sampling was implemented on 2026-11-27 (see the follow-up below); full per-edition pixel parity and the remaining platform routes stay open.

2026-11-01 ReDMCSB `DUNVIEW.C:F0113` teleporter field rendering: downgraded the
callable row to `PARTIAL`. Firestaff loads the authentic PC34 field and
projection-mask assets and fails closed when either is absent, but ReDMCSB
calls F0133 with `M005_RANDOM(2)` and `M003_RANDOM(32)` on each draw. Firestaff's
live M11 PC34 route now consumes those values from the DM1 master RNG, in
source order, after field and mask media are available. Its mask sampler now
consumes the sequential 16-pixel units from the source rectangle rather than
scaling the mask to the destination. The secondary viewport helper still needs
production phase-callback ownership. Indexed-pixel sampling does not reproduce
the source planar temporary-bitmap compositor, and edition-specific RNG and
bitmap behavior remain open.

2026-11-01 ReDMCSB `DUNVIEW.C:F0127/F0128`: the callable ledger now records the bounded PC34 D0C element/occlusion and per-square scheduler/viewport-order owners as `PARTIAL`; complete material rendering, overlay integration, and all-edition/platform behavior remain open.

2026-11-01 ReDMCSB `DUNVIEW.C:F0112/F0118-F0123/F0125` viewport dispatch: the ledger now marks the bounded PC34 ceiling-pit, CSB D3C/D2/D1, and DM1 D0/D1/D2 wall routes `PARTIAL`; full element ordering, cross-edition caller paths, and platform pixel/zone behavior remain open.

2026-11-01 ReDMCSB `DUNVIEW.C:F0099/F0116/F0117`: the ledger now marks the live row-flip and PC34 left/right square-dispatch routes `PARTIAL`; bitmap ownership and complete edition/platform dispatcher equivalence remain open.

2026-11-01 ReDMCSB `DUNVIEW.C:F0095` wall-set loading: the callable ledger now marks the active-map PC/I34 wall-set resolver as `PARTIAL`; Firestaff loads graphics lazily and does not reproduce each source edition's preload/cache sequence.

2026-11-01 ReDMCSB `STRING.C:F0090/F0091`: added a bounded F0091 helper matching the source `strchr` result, including NULL when searching for NUL; F0090 remains mapped within the source 16-bit length domain. Both remain partial pending production source-call-site integration and target ABI evidence.

2026-11-01 ReDMCSB `DEFS.H:F0082-F0088` runtime symbols: compiler-private Megamax long-arithmetic and structure helpers are now distinguished from game functions; `strcat`, `strcmp`, and `strcpy` map to Firestaff host libc on bounded valid-string inputs. Invalid memory, compiler ABI, and host-library edge behavior remain outside that mapping.

2026-11-01 ReDMCSB `COPYPRO1.C:F0079`: the Atari ST alias/callable row remains `MISSING` for production because Firestaff has no authenticated executable-code owner. A bounded checksum helper now covers the terminated Atari ST/Amiga routines and the G14ED/G20E/G21E skip-table route, but the source-protected save/load caller remains absent; see the 2026-11-26 focused-regression entry and keep overall status `PARTIAL`.

2026-11-01 ReDMCSB `IO.C:F0074-F0078` pointer drawing and visibility: the ledger now maps the host SDL cursor/event route rather than unrelated numeric hits. Firestaff relies on window-system cursor composition; source bitmap save/restore, Atari ST interrupt callbacks, and the paired redraw visibility protocol remain open.

2026-11-01 ReDMCSB `MOUSESET.C:F0066-F0071/F0073`: the callable ledger now maps host-pointer initialization, bounded arrow/hand/object state, champion-icon formation pickup/drop, and the PC34 screen-area suppression receipt. Source cursor bitmap rendering, Atari ST driver callbacks, platform-specific pointer save/restore, and exact pixel/caller behavior remain open.

2026-11-01 ReDMCSB `SOUND.C:F0061-F0065` audio path: the callable ledger now maps the bounded PSG amplitude table, DM1 sound-state/host initialization, source-sound request arbitration, and pending-event flushes instead of numeric-token collisions. Atari ST key-click/PSG register and Timer-A ownership, edition-specific queue behavior, playback timing, and platform audio-driver parity remain open.

# Firestaff TODO — DM1

2026-12-03 native macOS audio smoke on Apple M4: ran authentic DM1 PC 3.4
media through the M12 `--menu --game dm1 --platform pc` path with
`SDL_VIDEODRIVER=dummy` and the default SDL audio backend. The session reached
the first dungeon runtime. `--debug` authenticated the original SWSH sample
(`8e5c0295`), reported `queued=1`, and recorded the selector switch and two
door sound events; no SDL audio initialization or stream-open error appeared.
Because the host has no audio input or loopback device, this confirms that the
SDL playback stream opened and accepted the authentic sample, not that sound
was acoustically audible. It was an M4 Mac mini, not the reported M5 MacBook
Pro, and dummy video means it does not verify native display. A native output
capture on the reported M5 remains open.

2026-12-03 authentic first-encounter combat recheck: the original-media CTests
`m11_dm1_pc34_first_monster_combat_real`,
`m11_dm1_amiga20_first_monster_combat_real`,
`m11_dm1_atari_st_first_monster_combat_real`,
`m11_dm1_fmtowns_first_monster_combat_real`, and
`m11_dm1_amiga36_first_monster_combat_real` passed against the installed
original game archives. The Apple IIGS `m11_dm1_iigs_startup_real_media` test
also passed against its original software. The build's gameplay sources match
main at `4cf2e847`; the difference from the prior build revision `706d9a53`
is the CSB evidence note only. These bounded tests cover the first HoC combat
encounter and IIGS creature-damage route; they do not prove every combat action,
later campaign encounter, native input/audio, or visual parity.

2026-12-01 PC34 SWSH retrace timing: ReDMCSB `SWSH.C:F0022` waits on
`VIDEODRV.C:F8153_VIDRV_07_WaitVerticalBlank`, which polls the VGA status port
and runs at the PC34 VGA retrace cadence. Firestaff now schedules each I34E
SWSH wait against a rational 70 Hz source clock instead of treating every
blank as 20 ms; other shared-logo routes keep their 50 Hz PAL cadence. The
focused state-machine and PC34 startup gates pass, and the authentic-media
direct-launch regression reaches FIRES through TITLE and SELECTOR. The local
SDL dummy-driver log records 30 palette VBlanks at 70 Hz. This does not prove
physical VGA frame presentation or cross-monitor visual parity. The PC34 SWSH
path now extracts the original 4,232-byte unsigned I34E sample from the
SWOOSH executable, checks its source fingerprint, queues it
at its 6 kHz source rate, waits for playback to drain, and only then performs
the 120-VBlank handoff hold. An authentic-media dummy-audio regression checks
that this source was queued. PC audio-driver
waveform, mixing, and physical-device parity remain unverified. Atari ST keeps
its separate PSG-program path.

2026-12-01 IIGS startup backlog correction: the 2026-10-16 checklist below
predates the native G20/G21 installation, graphics, dungeon, metadata, runtime,
and launcher integration. Current code has separate native IIGS owners; the
authentic-media regressions cover direct CLI, AUTO platform selection, ZIP
wrapping, no-game M12 selection of both editions, the title and entrance
handoff, and first-runtime receipts. See
`tests/test_firestaff_iigs_cli_real_media.sh`,
`tests/test_m12_main_menu_game_selection_real_media.sh`, and the 2026-10-30
and 2026-11-01 entries below. The old startup checklist is superseded. The
2026-12-06 original-media test now pixel-checks all five D3 wall-ornament views
for IIGS 2.0 and 2.1, but complete IIGS campaign, audio-device, and visual
parity remain open.

2026-12-01 source-mouse direct CLI follow-up: authentic Atari ST English v1.2,
German v1.2 and French v1.3, plus Amiga 2.0 English, German and French, now
exercise fresh C200 mouse input at F0441, dungeon entry and direct-mode Return
to Menu exit. SDL dummy injection does not verify physical mouse delivery.
Other Amiga/Atari editions remain covered by their existing bounded CLI/M12
tests rather than this exact interactive route.

2026-11-01 ReDMCSB `TEXT.C:F0040/F0041` glyph printing: the callable ledger
now maps bounded source-font M11 name/damage/UI rendering and trailing-space
routes instead of unrelated numeric-token hits. General glyph-mask, bitmap,
coordinate, codepage, caller, and all-edition/platform pixel parity remain
open.

2026-11-01 ReDMCSB `TEXT.C:F0042-F0047` message-area functions: the ledger
now maps the bounded PC34 cursor, row clear/expiry, row advance, string, and
word-wrap counterparts. Their bitmap scroll/rendering, source fonts/codepages,
exact pixel layout, and all-edition/platform integration remain open.

2026-11-01 ReDMCSB Atari ST `F031-F039` aliases: the callable ledger now
links these aliases to the bounded DM1/CSB source counterparts for names,
object types/icons, leader-hand text, and slot-box rendering. Their Atari ST
runtime, authentic asset behavior, and ABI remain open, so the aliases are
`PARTIAL`.

2026-11-01 ReDMCSB `BASE.C:F0022` and `SWSH.C:F0022` delays: the ledger now
maps the source-gated PC34 VBlank admission plan and the swoosh hold timing
helpers instead of an unrelated Nexus number collision. Firestaff's swoosh
runtime uses millisecond estimates for source VBlank holds; frame-exact delay
and every edition/platform caller remain unverified.

2026-11-01 ReDMCSB `BASE.C:F0020/F0021` blitters: the full ledger now maps
the source-named viewport/screen blitters and bounded PC34 admission receipt
instead of unrelated Nexus numeric-token hits. Equivalent renderers exist,
but the generic helpers have no verified live M11 caller; edition-specific
video, transparency, screen-surface and Atari ST ABI behavior remain open.

2026-11-01 ReDMCSB Atari ST `F023-F030` math aliases: the callable ledger now
links these aliases to the bounded PC34 helpers for absolute value, signed
min/max/clamp, RNG and scaled product rather than unrelated numeric-token
hits. Each remains partial because Atari ST runtime ownership, ABI, and
source-specific RNG/overflow behavior are not proven.

2026-11-01 ReDMCSB `BASE.C:F0009/F0010` spaced writes: the callable ledger
now maps both shared Firestaff routines instead of unrelated Theron/Nexus
numeric-token hits. Positive-count byte and word strides have counterparts;
some ReDMCSB assembly paths wrap a zero count into 65,536 writes, unlike the
Firestaff C loops. Keep both functions and Atari ST aliases `PARTIAL` until
the target-platform count semantics and ABI are resolved.

2026-11-01 ReDMCSB `BASE.C:F0006` screen-box inversion: the callable ledger
now maps bounded Firestaff menu/champion-panel highlight overlays instead of
an unrelated DM2 phase-gate numeric hit. No general low-level equivalent to
ReDMCSB's inclusive source-screen rectangle bit inversion has been verified;
pixel format, edge semantics, and all edition/platform callers remain open.

2026-11-01 ReDMCSB `CLEARBYT.C:F0008` byte clear: the full ledger now maps
the numbered symbol to Firestaff's shared `memset` wrapper instead of an
unrelated menu-renderer numeric-token hit. Valid bounded clears have a
counterpart; source pointer/count widths, platform implementations, and ABI
behavior remain open, so the function and Atari ST alias are `PARTIAL`.

2026-11-01 ReDMCSB `COPYBYTE.C:F0007` byte copy: the full ledger now maps the
numbered symbol to Firestaff's shared `memmove` wrapper instead of a DM2
numeric-token collision. Positive-length overlapping copies have a bounded
counterpart; ReDMCSB's platform assembly, pointer/size domains, and ABI
semantics remain unverified, so both the named function and Atari ST alias are
`PARTIAL`.

2026-11-01 ReDMCSB `GAMELOOP.C:F0002` main loop: the callable inventory now
maps the bounded tick adapter and live M11 DM1 loop instead of an unrelated
DM2 numeric-token hit. They cover substantial per-tick source order, but the
complete edition-specific map replay, VBlank/input wait, UI/pointer refresh,
copy-protection watchdog, sound/damage ordering, platform drivers, and
infinite-loop behavior still require per-edition/platform comparison.

2026-11-01 ReDMCSB `NEWMAP.C:F0003` map transition: the callable inventory now
maps the exact M11 route through `F0003_WORLD_TransitionPartyMap_Compat`
instead of an unrelated DM2 numeric-token hit. The staged active-group removal,
party-map switch, and group re-addition cover the central
`GROUP.C:F0194/F0195` boundary. M11 now selects the destination
music track after its shared movement/teleporter handoff; stairs and post-move
transitions have separate track-selection paths. Rendering resolves active-map
graphics and palette. Caller ordering across every supported edition/platform
and ReDMCSB copy-protection event behavior remain unverified, so the source
routine and Atari ST alias are explicitly `PARTIAL`.

2026-11-01 ReDMCSB `INPUT.C:F1097-F1099` input-ring critical section: the
64-slot FIFO now uses a process-wide C11 atomic critical section around key
insert, read/advance, availability check, and discard/reset. This matches the
source `Forbid/Permit` boundary for the shared ring state while keeping its
source index and full-buffer behavior. The compatibility ring is not yet
proven as the live Amiga device interrupt owner or as the live M11 input route
across supported platforms; all three callable audit rows remain partial.

2026-11-01 ReDMCSB `DUNGEON.C:F0173/F0174` current-map gap: the active M11
renderer lazily resolves map data by party-map index and caches F0174 wall,
floor, and door ornament arrays from the DUNGEON.DAT metadata stream. It also
wires the party map's wall list to the F0174 G0267 alcove-list consumer during
render and click handling. The separate descriptor adapters model F0173's
core pointer/dimension/door/column refresh and F0174's allowed-creature and
ornament arrays, including the inscription ordinal, but they are not the live
transition owner. Runtime still reads descriptors directly and updates party
map state in separate movement code; it does not coordinate all F0173/F0174
state in one transition route. Both symbols remain partial across supported
editions/platforms. Existing focused assertions cover the isolated adapters;
CI is the verification path.
2026-11-01 Apple IIGS combat cross-check: the authentic `m11_dm1_iigs_startup_real_media`
run now passes both original IIGS 2.0 and 2.1 media through HoC recruitment,
first descent, native group activation, monster damage, and a repeated source-
timeline attack. The run exposed an overstrict DOC audio assertion: one
authentic floor-sensor move requests both a footstep and prioritized C01, so
the request count advances by two rather than exactly one. The check now pins
the newly triggered C01 pair and its full stereo volume; no game-data fixture
or gameplay behavior was changed. This covers monster attacks on IIGS, not
champion combat actions, HUD pixels, native audio output, or every encounter.

2026-12-02 IIGS test stability follow-up: repeated authentic-media runs exposed
two test-order assumptions rather than a runtime regression. The corridor BFS
now waits up to 128 source ticks for F0843's champion-specific movement
cooldown, and the repeated-monster-attack probe runs before the player's attack
can mutate the group or RNG. The floor-item ownership roundtrip also runs
before the live encounter, so a time-seeded monster cannot kill its active
champion during that independent object test. The complete IIGS 2.0/2.1 test
passed five consecutive runs against the original disk archive. No runtime
combat or object behavior changed; native hardware parity remains separate.

2026-11-01 ReDMCSB `DUNGEON.C:F0173` same-map behavior: both Firestaff
adapters preserve the source early return when the selected map is already
current. The metadata-aware adapter still lets F0174 refresh its separate
metadata caches; live transition ownership and platform parity remain open.
2026-11-01 Follow-up to ReDMCSB `DUNGEON.C:F0173/F0174`: source inspection
showed F0173 refreshes only core map pointers, dimensions, door info and
cumulative thing-column counts; F0174 owns allowed-creature and wall/floor/door
ornament metadata. The descriptor adapter now leaves those metadata pointers
untouched on F0173 and publishes them from F0174, including the inscription
ornament ordinal. The simpler dungeon-data adapter still lacks these caches,
and neither adapter owns a live transition caller, so both symbols remain
partial across supported editions/platforms. Existing focused assertions were
updated; CI is the verification path.

2026-11-01 Authentic PC34 save combat follow-up: `LOADSAVE.C:F0435` restores
live C04 behavior when rebuilding the transient active-group AI mirror. An
authentic DOSBox-X PC 3.4 save previously restored every active group as
WANDER even when the authentic C04 owner was ATTACK, APPROACH, or FLEE; this
prevented saved attackers from following source behavior. The focused bundle
test and authentic original-save combat/shield regression now pass, including
all 15 active groups and group 169 attacking. The shared importer is also
called by the Amiga save handoff, but this report has only been exercised with
the PC34 save. The authentic four-champion PC34 save now also passes a
rendered-frame check: `M11_GameView_Draw` matches every pixel in each of its
four icon rectangles to the corresponding authentic `GRAPHICS.DAT` strip, with
197 non-transparent pixels per champion. This did not
reproduce the reported missing champions under SDL's dummy video driver; the
user's exact save and physical display still need a capture if it recurs. The
Amiga path shares the importer but has no authentic Amiga save render check.
Expanded `--debug` HUD receipts identify top-row presentation or the exact
rejection stage.

2026-11-01 latest-release check for the reported PC combat/HUD symptoms: the
published v3.0.422 tag points to `995d524e`, before the PC34 save-AI fix in
`eb7638d59`, so that release does not include the restoration fix. On current
`main`, the local authentic PC34 `DMSAVE.DAT` resumed with `--debug` and
reported all four champions present/alive (`present-mask=0xf`) and
`reason=pc34-top-row-presented`. The authentic first-monster combat checks
passed for PC34, Amiga 2.0, Atari ST 1.2, FM Towns, and Amiga 3.6. The PC34
save/HUD trace used SDL's dummy display and a local original save; it does not
verify the user's exact save or physical display/input.

2026-11-01 DM1 Amiga 3.6 no-game M12 runtime retest at `93c644549`: the
local `m12_main_menu_runtime_real_media` test passed with
`FIRESTAFF_MAIN_MENU_GAME=dm1-amiga` (90.52 s) against the installed original
Amiga 3.6 archive. It selected the edition through the no-game launcher and
reached the first runtime receipt; the test confirmed the original archive
remained unchanged. This is SDL dummy-driver startup evidence, not native
display/input or complete Amiga gameplay parity.

2026-10-31 ReDMCSB `OBJECT.C:F0031` IIGS M564 name-table route: native
startup now reads `GRAPHICS.GAME` raw record 556 and sends the MEDIA060
high-bit-terminated stream through the 199-entry object-name parser before
inventory labels. Verify against authentic G14ED/G20E/G21E media and confirm
the names are visible in the IIGS runtime; full-table and runtime evidence are
still missing. This closes only the missing code path, not IIGS or DM1
function/platform parity.

2026-10-31 ReDMCSB `OBJECT.C:F0036` IIGS extraction: the IIGS draw path now
selects one of seven authenticated 256x32 icon strips, extracts the selected
16x16 row-major pixel block into a destination buffer, and blits it. This
matches the bounded IIGS extraction behavior, but authentic icon-pixel
comparison and equivalent callable behavior on the other supported editions
and platforms remain unverified.

2026-10-31 ReDMCSB `OBJECT.C:F0036` icon-range boundary: the PC34 icon-zone
resolver and F0036 atlas gate now reject indices outside the seven source banks
(0..223), including 224, rather than calculating a phantom graphic #49. The
boundary regressions cover index 0, the last valid icon, the first invalid
icon, and negative input. This hardens the PC34 mapping; authentic IIGS icon
comparison and the other edition/platform extraction paths remain open.

2026-10-31 ReDMCSB `BASE.C:F0023-F0030` helpers: the callable inventory
maps signed absolute value, minimum, maximum, inclusive clamp, the F0027 LCG
and its F0028/F0029 bit extracts, plus bounded F0030 scaled products to narrow
PC34 helpers and source lines. F0028/F0029 use HORIZCNT on Apple IIGS. Global
seed ownership, call order, the IIGS hardware branches, general unsigned
overflow behavior in F0030, and runtime-owner use still need mapping for every
other supported DM1 edition/platform. This does not close the all-platform
source-function requirement.

2026-10-31 HoC PC34 real-media viewport material smoke check:
`m11_dm1_hoc_real_mirror_viewport_material` passed against the installed
original DOS 3.4 archive. It verifies a bounded real-game mirror/viewport
material route; it does not establish complete HoC wall-material, movement,
or platform parity.

2026-10-31 ReDMCSB F0275 reverted empty-hand wall objects: `OBJECT.C:F0032`
returns `C0xFFFF_ICON_NONE` (`-1`) for `THING_NONE`, and `MOVESENS.C:1412-1414`
compares that type with `Sensor.Data` before applying `RevertEffect`. DM1's
F0723 predicate already preserves the comparison; its focused regression now
checks reverted C003/C004 triggers with an empty hand and confirms C004
consumes no nonexistent object. The PC34 M11 owner now unlinks a successfully
triggered non-head C017 sensor; its C080 regression also verifies head retention
through live square Thing chains. ReDMCSB `MOVESENS.C:1415-1427` compiles that
unlink under MEDIA009 and MEDIA529. The source's MEDIA009 set includes the
supported S10-S21, G14/G20/G21, and A20-A22 editions; MEDIA529 includes I34,
A31/A36, F31, and their supported language variants. MEDIA508 is the separate
F20/X30/P20 set and does not contain I34. The C017 behavior is therefore
source-applicable to the documented Firestaff DM1/CSB lanes, while current
M11 integration evidence is PC34-only. Other F0275 routes, platform runtime
coverage, and end-to-end original-media sensor outcomes remain open.

2026-10-31 ReDMCSB F0271 interleaved sensor cells: `MOVESENS.C:1100-1148`
continues through the contiguous sensor Thing run while selecting the last
sensor matching the requested cell. Source comparison confirmed the existing
adapter follows this rule. A direct F0271 regression now covers cell order
0,1,0 followed by an object and checks decoded and raw `Next` links; this is
test coverage of existing behavior, not a production fix, and the F0267
interleaved runtime path remains unverified. Other event paths,
editions/platforms, and original-media sensor outcomes remain open.

2026-10-31 PC34 player-damage regression: on TRV2, the isolated `main`
build's `m11_dm1_pc34_first_monster_combat_real` passed against the installed
original PC 3.4 archive (4.28 s). The test follows the original HoC route to
group 169, selects PUNCH through the ordinary action menu, retries only along
the real cooldown/menu path when the source RNG misses, and requires the
authentic group's HP to decrease. Both original-media runs reported
`playerDamage=1`; the same test observed the original group's movement and
attacks. Its shield comparison also reduced the measured natural attack damage
from 24 HP to 0 HP. This confirms the current PC34 code can damage the first
monster; it does not reproduce physical M5 input or prove every combat action.
The test binary was built from `e27138ce`; current `main` (`45ebef84`) adds
only Nexus files since that build, so DM1 combat code is unchanged.

2026-10-31 M12 main-menu startup matrix: all ten selected real-media tests
passed against the installed original DM1 archives: DM1-only, PC, FM Towns
with PC media also installed, Atari ST 1.0, 1.1, 1.2 English, 1.2 German,
1.3 French, Amiga 3.6, and Amiga 2.0. The checks reached the selected runtime
through the no-game menu, including editions that require a platform/edition
choice. These are SDL dummy-display startup and handoff checks; they do not
prove native display, physical input, audio, gameplay, or visual parity. The
DM1, CSB, and DM2 source files were unchanged between the tested executable's
build revision and current `main` (`06689246`).

2026-10-31 ReDMCSB F0116/F0117 D3L/D3R review: the existing PC3.4 gates
cover bounded scheduler, wall/ornament, door, pit/stairs, floor-ornament,
thing-order, and field slices, including the D3R side-door button. The source
functions also combine edition-specific bitmap/material selection, alcove
early returns, and teleporter visibility rules. Keep the callable-symbol
inventory rows open until the complete dispatch behavior is compared across
supported DM1 editions and platforms; these PC3.4 slices do not establish
whole-function parity.

2026-10-30 ReDMCSB F0035 leader-hand name clear: M11's shared DM1/CSB V1
leader-hand name renderer now invokes the source-mapped F0035 C017 black-fill
adapter before the F0034 name draw. ReDMCSB `OBJECT.C:274-286` clears the same
source-owned region; the focused adapter regression covers C017 and black
dispatch, while original-asset capture and edition-specific rendering remain
open. This is one narrow runtime integration, not proof of complete DM1 or
CSB function/platform parity.

2026-10-30 PC34 M12 startup route recheck: the authentic
`m12_main_menu_dm1-pc_runtime_real_media` test passed. Selecting DM1 → PC from
the no-game menu reached the PC34 first runtime, and the test confirmed that
the original archive remained unchanged. This verifies the scripted SDL
menu-to-runtime path; native display, audio and physical input remain
unverified. The same recheck passed
`m12_main_menu_dm1-atari-st_runtime_real_media` against the original Atari
archive, with the same headless-display and physical-input boundary.

2026-10-30 Apple IIGS floor-item drop recovery: the authentic G20/G21 first-
descent test exposed a map-1 square whose Thing-list bit was set while its
existing compact SFT row contained `THING_ENDOFLIST`. `F0514_DUNGEON_LinkThingToList_Compat`
now reuses that row as the new head rather than rejecting a valid drop or
inserting a duplicate row. ReDMCSB `DUNGEON.C:F0163` confirms the flagged-
square route resolves its current head with `F0161`; the recovery is bounded
to the existing validated row and leaves column counts unchanged. The focused
F0514/F0515 test and `m11_dm1_iigs_startup_real_media` both pass; the latter
verifies the original torch drops, is recovered from the floor, and returns to
its champion hand with one owner. This closes that interaction gap only; other
IIGS gameplay and visual parity remain open. `--debug` now reports one
action-scoped floor-drop receipt with the source, map square, Thing ID, compact
SFT row, list flag, and head before/after; the trace is gated by the CLI debug
flag and emits nothing during ordinary play.

2026-10-30 PC34 multilingual Save Browser admission: ReDMCSB
`FILENAME.C` MEDIA733_I34M/F0745 resolves `DMSAVE~.DAT/.BAK` to `DMSAVEF`
for French and `DMSAVEG` for German. M12 now admits these four basenames as
DM1 candidates, while its normal parser and load gate still reject invalid
bytes. The focused test checks candidate visibility/rejection and, when the
local authentic PC34 `DMSAVE.DAT` corpus save is installed, exercises its
unchanged bytes under all four names. This verifies filename routing with
authentic save contents, not language-specific F/G save payloads; those
original saves are not currently available locally.

2026-10-30 X68000 raw map access step: ReDMCSB `LOADSAVE.C:2161-2163`
constructs each map as column pointers advanced by `Height+1`, while
`DUNGEON.C F0151` returns the byte at an in-bounds `(MapX, MapY)` coordinate.
The authentic X30J parser now exposes bounded accessors for column-major
square bytes, the four trailing map metadata arrays in `F0174` order, and the
initial party location bit fields documented by `DEFS.H:998`. The original
cracked HDM real-media test checks every square and metadata item across all 14
maps and confirms start `(1,3)`, facing south. This is source-layout/import
coverage only; no X68000 runtime, rendering, input, or M12 launch path is
provided. Remaining work includes source-typed thing-list decoding and the
runtime/resource launch route; do not advertise X68000 support yet.
`FirestaffX68kDungeonDat_DecodeSquare` exposes the source-defined upper-three-bit
square type and lower-five-bit flags (`DEFS.H:1001-1036`); the authentic-media
test checks that split on every square in all 14 maps. The bounded
`FirestaffX68kDungeonDat_GetSquareFirstThing` now follows ReDMCSB F0160/F0161:
the stored per-column SFT count plus earlier list-present squares in the same
column, with BE16 decoding. The original-media test independently recomputes
every head across all 14 maps, compares every head word to the raw table, and
checks non-sentinel type/index references against authentic typed-record
counts. `FirestaffX68kDungeonDat_GetThingNext` reads the common BE16
`GENERIC.Next` field verified against every original typed record, and the
real-media gate traverses every square-owned list to `0xFFFE` with a bound
against cycles and invalid refs. ReDMCSB's `MAP.A.Width` is stored as
`cell_count-1`; the parser's width is already a cell count, so the serialized
column base is the sum of parser widths. Group/container `Slot` ownership
lists now have a bounded accessor for GROUP and CONTAINER records only; the
real-media gate verifies all such fields and traverses 30 owner lists
containing 68 items. Projectile `Slot` is excluded because it is not an
ownership list. Payload-field decoding, full inventory semantics, runtime
behavior, and X68000 launch support remain open.

2026-10-30 startup/platform audit: the local original-media inventory includes
`Game,Dungeon_Master,JP,X68000,Software.7z` (X68000 Japanese v3.0 cracked HDM,
the separately labeled non-working original HDM, and a save-disk HDM) and
`Game,Dungeon_Master,Super_NES,Software.7z` (EU v1.0, JP v1.0/v1.1, and US
v1.0 ROMs). These files remain in the external user-data directory and are not
tracked by Git. Firestaff has no SNES architecture/asset route; X68000 is
classified as unsupported and deliberately omitted from the M12 platform
picker. Direct CLI and `--menu` requests for `--platform x68000` and `snes`
both fail before scanning, as expected for the current implementation. The
existing X68000 classifier and FTL handoff unit tests pass, but they only prove
media-boundary parsing, not resource import or startup. On 2026-10-30, the
cracked HDM was extracted only into ignored `build/test-scratch`; the real-media
`firestaff_x68k_media_receipt_real_corpus` passed 1/1 and
`firestaff_x68k_ftl_handoff_real_corpus` passed 11/11 invariants against that
image. The receipts confirm full-disk classification and two parseable
embedded FTL modules, but do not extract their resources or establish startup.
Complete platform support still needs authentic X68000 resource/runtime
integration and a SNES ROM/resource-owner route; do not infer support from the
archive contents.

2026-10-30 X68000 media import step: `firestaff_x68k_hdm` now reads the
documented DM1 2DHD FAT12-like root directory and bounded cluster chains from
the original HDM in memory. `firestaff_x68k_hdm_real_media` passed against the
cracked original archive, validated all ten root entries and regular-file
chains, matched extracted `SWOOSH` byte-for-byte with ReDMCSB `X30J/SWOOSH`,
and confirmed the original `GRAPHICS.DAT` header plus the known `SWOOSH` and
`FTLCODE` disk offsets. The same real-media test now parses all 562 X30J
`GRAPHICS.DAT` format-1 metadata spans using the big-endian header/tables and
ReDMCSB offset rule. It writes no game data to disk. Graphic item
decoding now has an X30J-specific IMG1 route: Greatstone SCK 1.5.1's bundled
`dm_x68k_gd.map` classifies 539 of the 562 records as images (IDs 0-532, 538,
548, 558-561); 21 are SND4, one TXT2, and one FNT1. The Firestaff decoder's
indexed pixels match all 539 SCK BMP outputs exactly. The real-media CTest
checks the complete indexed-pixel fingerprint and rejects non-image records.
This map differs from an older DMWeb note that reports 536 IMG1 plus three
COD2 records; keep the map/version provenance explicit and resolve that
discrepancy before generalizing to other X68000 revisions. Palette composition,
rendering, audio, input, and M12/runtime launch support remain open.
The new read-only X30J dungeon metadata parser validates the raw 44-byte
header, 14 map descriptors, typed-data section spans, and raw map extent from
the original HDM. All 14 per-map grid and metadata spans fit and meet their
following offsets exactly; the original has no trailing checksum. The parser
rejects the compressed `0x8104` wrapper and validates an optional X30J
byte-sum checksum when present. It does not decode map squares or connect to a
platform launch route, so X68000 runtime support remains unsupported.

The four local SNES ROMs were also streamed directly from the original 7z
archive without saving their contents. Each has a valid `DUNGEON MASTER`
LoROM header and checksum/complement pair; the four distinct SHA-256 values were verified by an in-memory audit and remain outside Git. Greatstone's SCK
supports extracting original SNES ROMs and their dungeon resource; obtaining
the extractor/mapfile or the real exported resource is the next data-boundary
step. No current Firestaff reader is proven compatible with that SNES
`dungeon.dat`, and the PC34 reader must not be assumed compatible.

2026-10-29 X68000 real-media FTL checksum receipt: the cracked usable
X68000 HDM staged under ignored `build/test-scratch/x68k-fresh/` parses as
two embedded FTL modules at byte offsets 73,728 (`0x12000`) and 460,800
(`0x70800`). The probe verifies matching common-header, BSS, and DATA
checksums for both and records both CODE checksum outcomes: `0d15` matches on
the first; the second has stored `63e6` versus calculated `6405`. A read-only
comparison with local `Reference/Original/X30J/FTLCODE` confirms its CODE sum
is `63e6` and exactly 11 bytes in the cracked module differ from it, explaining
the mismatch as crack-modified code. Neither CODE payload has the documented
`0x5223` signature, so this is not evidence for the `0x5223` decoder. It also
does not extract assets, execute 68k code, or establish X68000 launch support.
Still needed: a matching-format authentic corpus for 0x5223 verification and
X68000 resource/runtime work.

2026-10-29 original-media regression recheck: `m11_dm1_pc34_first_monster_combat_real`
passed (1.83 seconds) against the authentic PC34 archive. It verifies the
covered HoC-to-first-monster route, repeated PUNCH action and creature damage;
it does not prove every attack type, encounter or DM1 platform. The broader
gameplay parity work remains open.

2026-10-28: The real-media localized startup-debug regression now has a
parameterized test shared by DM1, CSB, and DM2. Its DM1 PC34 case passes for
explicit Swedish and the saved Swedish language profile, checking both scan
task labels, authentic edition selection, and the boot-probe boundary. This
covers startup localization only, not full DM1/platform parity.

2026-10-29 selected-archive return-to-menu regression: the authentic PC34
archive now passes direct-file CLI selection through the M12 launch, reaches
the original first runtime, returns to the launcher, and proves that the
surrounding collection is rescanned with DM1, CSB, and DM2 available. The
isolated test stages the original archive under its unchanged retail filename
and checks the inferred `data` root. This verifies the tested PC34 path only;
it does not establish native presentation or broader launcher/game parity.

2026-10-29 authentic PC34 selector-Resume test data: an original PC34
`DMSAVE.DAT` is available in the local Firestaff save corpus outside the Git
repository. Its adjacent provenance record identifies the original PC34 DOS
session and records 48,561 bytes with FNV-1a `80a50d66`, matching the file.
Set `FIRESTAFF_DM1_PC34_AUTHENTIC_SAVE` to this save when running
`dm1_v1_pc34_native_cli_boot`; the test then compares direct `--save` startup
with I34E selector Resume and checks that the saved party pose is restored.
On current `main` `4a121981`, the trv2 build passed
`ctest --test-dir <build> -R '^dm1_v1_pc34_native_cli_boot$'` 1/1 in 774.15
seconds with the authentic save enabled. Direct `--save` and I34E selector
Resume restored the same party pose and bounded game tick, and the test
verified that the save bytes were unchanged. This proves the tested DOS PC34
CLI and selector Resume paths; it does not establish Resume parity for other
DM1 platforms or physical mouse/keyboard delivery.

The same current build passed `test_m12_main_menu_game_selection_real_media.sh`
with an isolated data root containing only the original DM1, CSB and DM2 FM
Towns archives. Keyboard, keyboard-leaf and mouse selection reached each
game's authentic runtime, and default `.firestaff/data` discovery launched
each game. Nexus and Theron were intentionally absent from this test root;
their platform paths remain outside this DM1/CSB/DM2 verification.

2026-10-28 PC34 binary-analysis tooling check: the original DOS 3.4 `DM.EXE`
is LZEXE 0.91-packed. The `yeager/pcrecomp` tools successfully unpack it with
`tools/drm/unlzexe.py`; `tools/disasm/decode16.py --resident` decodes its
17,680-byte resident image. The same path decodes the authentic `FIRES`,
`EGA`, `VGA`, `TANDY`, `ANIM`, and `IBMIO` modules. On `FIRES`, the
Borland-oriented large-model helper clipped the data tail at file offset
`0x275CE`; its heuristic map resolved 2,417/2,421 far calls and 939/940 near
calls. ReDMCSB `DM.C`'s `MEDIA707_I34E_I34M` launcher identifies the module
roles: it verifies the video driver, `IBMIO`, and `FIRES`, then executes the
selected driver with the I/O and game modules. The matching messages and
module names in the authentic binary confirm that `DM.EXE` is the setup
launcher and `FIRES` is the main game module. This gives a useful starting
call graph for comparing the game module with ReDMCSB and Firestaff, but does
not identify behavior by itself. Treat
`tools/disasm/analyze.py` as a rough aid only: its analyzer and report are
Civilization-specific, it labels the binary as Civilization, and its
heuristic function boundaries are not verified DM1 symbols. Any address used
to guide a Firestaff change must first be mapped to DM1 behavior or source.
2026-10-28 first-monster timing test correction: ReDMCSB `GROUP.C` shows
that C37 selects attack behavior and schedules the per-creature C38 event
(`GROUP.C:2099-2127`); C38 performs the later attack attempt
(`GROUP.C:2335ff`). The shared Amiga/Atari/FMTowns test had treated the C37
transition as if damage had already landed. It now waits for an emitted
creature attack that also lowers champion HP. The authentic PC34, Amiga 2.0,
Atari ST 1.2, FM Towns, and Amiga 3.6 combat tests all pass with that source
timeline. This corrects the test's timing assumption; it changes no game
logic and verifies only the covered first-monster encounter.

The current `v3.0.419` Firestaff binary also passed
`tests/test_dm1_v1_pc34_native_cli_boot.sh` against the authentic PC34 archive:
the auto-platform CLI, Original menu, title interruption, optional-SWSH
fallback, selector Enter/Resume/Quit inputs, and the native input/runtime
matrix all passed. The source timing receipt measured 53 title frames and 32
selector-door steps. Headless SDL confirms source routing and scripted input;
it does not establish native-display or physical-input parity.
The same `v3.0.419` binary passed
`tests/test_m12_main_menu_game_selection_real_media.sh` against the complete
authentic local collection. Keyboard and mouse selected each of the five
game cards and reached each owner's original runtime handoff. The default
`~/.firestaff/data` root independently launched DM1, CSB, DM2, Nexus and
Theron; the archive-backed cases also retained source hashes. The matrix
covers the staged editions selected by this collection, not every supported
edition/platform pair, and uses SDL dummy rather than physical input.
The same binary passed `tests/test_firestaff_cli_startup_diagnostics_real_media.sh`:
debug startup receipts, FM Towns defaults, invalid/unsupported platform
handling, authentic media resolution, and fallback selection passed. The
optional DM2 Macintosh subsection was skipped because that diagnostics script
expects an archive format not provided by the installed `.sit` container.
The separate `dm2_v1_mac_extracted_native_cli_boot` test passed against the
authentic extracted Macintosh English files through both direct CLI and M12
startup. These startup checks use headless SDL and do not establish
native-display parity.

2026-10-28 DM1 Amiga 2.0 archive recheck against the current local corpus:
`~/.firestaff/data/dm1/Dungeon-Master_Amiga_EN_Version-20.zip` has SHA-256
`f2b76bb9a818590ee84db37e4bbb5fa84ce0fb93e3f2135807b70c0545fb6ec9` and
contains the retail, alternate, and two save-disk ZIP/ADF sets. A fresh local
`firestaff` build launched its exact nested retail ADF from both direct CLI and
M12. The direct probe reported the authenticated Amiga 2.0 English graphics
MD5 `6a2f135b53c2220f0251fa103e2a6e7e`, `phase=dm1-runtime`, and
`levelLoaded=1`. `test_dm1_v1_amiga_v20_archive_cli_boot.sh` passed against this
original archive, including CLI resume, M12 New Game and Quick Resume, SWSH,
F0437 title timing, F0441 door cadence, and a real movement input; the test
confirmed the source archive hash was unchanged. The in-memory
`test_dm1_v1_amiga_graphics_dat` also passes all 116 assertions after its save
test initializes the Amiga big-endian target profile.

The earlier TRV2 result is a different archive copy: SHA-256
`6977b1042769c0f6ea22cb42fa7308ed609242dc0eeebd1e00d68660bdb37e2b`. Its
scan and CLI failures were not reproduced against the current local copy, so
they are not evidence that the current corpus cannot launch. Keep the TRV2
copy-specific result open for a separate recheck rather than treating it as
the status of this verified local route. No original media was modified.

2026-10-28 authentic PC34 wall-ornament offset regression: the lazy M11
ornament cache recomputed the raw-map byte offset from live SFT and Thing
counts. PC34 startup reserves additional runtime pool entries, so these counts
no longer describe the original `DUNGEON.DAT`; later map tables were read from
unrelated bytes. The dungeon loaders now retain the source raw-map offset
before pool reservation, and `m11_dm1_hoc_wall_material_receipt_pc34` compares
every original PC34 map wall-ornament table against its authenticated archive
bytes after the live pools have grown. The real-media regression passes,
including presentation of all ordinary HoC wall ornaments. This verifies the
source-selected material and visible original pixels, but does not prove
matched native palette/composition or close the reported black-hole concern.

2026-10-28 authentic PC34 HoC pressure plate perspective coverage: the
`m11_dm1_pc34_first_monster_combat_real` original-media probe now checks the
same map-0 plate `(6,9)` from normal movement poses `(7,9)`, `(8,9)` and
`(9,9)`, facing west at D1C/D2C/D3C. Against the installed DOS 3.4 archive,
all three routes resolve authentic square-pad entries 0396/0394/0392. The
regression compares each final indexed frame with only the sensor ornament
suppressed, reads the authentic PC34 presentation palette, and requires every
changed pixel to lie within its G0206 floor zone with RGB L1 difference >=60.
Observed minimum contrast is 108 at all three depths. This resolves the
missing/low-contrast renderer contribution against the supplied PC34 palette;
a matched DOSBox-X/original-game capture is still needed for pixel parity.

2026-10-28 Amiga demo media availability correction: the authentic demo
archive is now present at `~/.firestaff/data/dm1/dm-amiga-demo-en.zip`.
`unzip -t` reports no archive errors. Its `graphics.dat` and `DemoDun.dat`
members have MD5s `491ca939f9abb33ceeb26619b841fe91` and
`78848e1a2d3d5a11e5954deb8c7b772b`, matching the preserved original files
under `amiga-demo-v20-sgt/DungeonMaster/`. The archive-availability statement
in the 2026-10-27 matrix below is stale. The CTest
`dm1_v1_amiga_demo_archive_cli_boot` covers direct CLI, the M12 route and
unchanged original-media checks. On 2026-10-28, the current `firestaff`
executable passed the test against this archive: direct CLI and M12 startup
selected the demo edition and loaded its first level; extracted loose files
also passed direct and menu routes, and original archive/member hashes were
unchanged. SDL dummy verifies these source launch and handoff paths, not native
display, physical input, complete demo gameplay or visual parity.

2026-10-27 authentic cross-platform CLI startup matrix: the current-source
real-media CLI cases passed for PC34 (including the nested archive), DOS
English/French, Atari ST 1.0a/1.0b/1.1/1.2/German/French, Amiga HD/2.0/2.0
German/2.0 French/2.1-2.2 English/3.6, and FM Towns. The three Amiga 2.0
language tests initially skipped because their media-probe helper had not been
built; after building that helper, all three passed against the original
Amiga archive. The Amiga demo case was unverified at that time because its
archive was not staged. SDL dummy verifies these launch and source-handoff paths,
not native display or physical input parity.

2026-10-31 Atari ST 1.2 German no-game M12 route: the current-source
`m12_main_menu_dm1-atari-st-12-de_runtime_real_media` CTest passed in 91.23
seconds against `Dungeon-Master_Atari-ST_DE_Version-12.zip`. It selected the
authenticated `st12-de` owner, reached the first Hall runtime with the source
startup handoff and first-frame receipts, and verified the archive remained
unchanged. SDL dummy does not establish native display or physical-input
parity.

The matching French v1.3 no-game route,
`m12_main_menu_dm1-atari-st-13_runtime_real_media`, also passed on the same
current-source build in 91.26 seconds against
`Dungeon-Master_Atari-ST_FR_Version-13.zip`. It reached the first Hall runtime
and verified the original archive remained unchanged. This verifies the
named M12 route only; native display and physical-input parity remain open.

2026-10-28 authentic Amiga 2.0 menu pacing retest: the updated
`dm1_v1_amiga_v20_archive_cli_boot` passed against the installed original
ZIP -> ZIP -> ADF preservation archive using the fast-dev build. It covers
normal and saved CLI boots, source movement, the M12 Amiga card/menu handoff,
Quick Resume at the authenticated saved pose, title/SWSH quit paths, all 18
F0437 zoom deadlines, and F0441 door cadence before reaching the first runtime
frame. Giving each menu input 20 M12 frames prevents scripted input bursts
from crossing the native presentation phases. This is original-media SDL
coverage, not native display or physical-input parity.

2026-10-27 FM Towns AUTO discovery with a repacked ZIP: the authentic
`Dungeon-Master_FM-Towns_JA-EN.zip` on the external data disk contains the
original BIN/CUE media and authentic language-specific graphics/world hashes,
but its outer MD5 differs from the published ZIP. When renamed beside an
authentic Apple IIGS image, AUTO selected IIGS because the repacked 322,760,817
byte ZIP was not admitted by the bounded renamed-container search. The scanner
now recognizes this ZIP identity and still gates launch on the exact inner
`GRAPHICS.DAT` and `DUNGEON.DAT` hashes. The authentic IIGS G20/G21 plus Towns
mixed-media CLI regression passes, including Towns AUTO selection; the original
IIGS archive remains unchanged. This covers the known ZIP repack and does not
claim arbitrary FM Towns container formats.

2026-10-26 F20 status hand slots: the DM1 FM Towns top row now renders
ready/action hand frames into COORD.C C211..C218 from the original C033/C034/
C035 graphics, using F0291's one-pixel border expansion and C12 transparency.
F0038's 16x16 object icon is drawn opaquely from the authenticated icon atlas;
unknown frame/icon material remains fail-closed. The authentic F20E/F20J
real-media test checks all eight native hand zones and frame/icon pixels for
empty, wounded, acting and Apple-held examples. Focused Towns and PC34 hand
slot tests pass. This closes the missing top-row hand-slot layer only; it does
not establish complete Towns HUD or visual parity.

2026-10-26 F20 champion mirror placement: the shared mirror host receipt used
PC34's front-wall portrait destination (96,35) for authenticated Towns runs.
ReDMCSB DUNVIEW.C:3913-3928 instead sends the C026 atlas through F0635/M635
C733; the authentic F20E/F20J COORD.C geometry is (0,19) for a 32x29 portrait.
The Towns mirror route now keeps the source-validated C026 crop but replaces
only the destination with C733 before drawing and publishing its presentation
receipt. The FMTowns real-media geometry audit verifies both editions' native
C026/C208 zones. This fixes placement source parity for the front-wall mirror;
it does not prove captured pixel identity or complete viewport parity.

2026-10-26 F20 champion names and status bars: the DM1 FM Towns HUD now draws
non-selected champion names
from the original M653 picture-library font (asset 557) into
COORD.C C159..C162 using F0635 C163..C166 geometry. It follows CHAMDRAW.C
F0292's centered six-pixel cells, dark-gray name fields, gold leader name, and
light-gray non-leader/dead names; the inventory champion remains named in its
source viewport route. F0287 now paints health, stamina and mana into native
C195..C206 zones with G0046 champion colors, C12 empty rows and source
rounding. Geometry and bar-pixel tests cover both F20E and F20J, including the
23x5 four-character C163 text extent, all 12 bar zones, empty, partial, minimum
positive, and full/over-maximum values. Action-hand icons and original-frame
comparison remain open, so this does not establish full HUD or visual parity.

2026-12-07 ReDMCSB CHAMDRAW.C F0287/F0289/F0290 platform audit: F0287 has a
live M11 PC34 receipt/render path and a separate F20 Towns zone renderer.
Those do not cover the MEDIA009 planar 10.10 ceil-height implementation
(CHAMDRAW.C:141-154), nor source-specific Atari ST, Amiga, or IIGS bar drawing
and caller integration. F0289/F0290 currently format and draw the PC34
inventory champion's health/stamina/mana values through the source M653 font;
ReDMCSB also has a distinct MEDIA009 direct F0052 route at x=55 and
y=116/124/132, selected under the statistics attribute. Implement and verify
the corresponding route per supported edition/platform, including the
source-specific stamina conversion and zone order, before marking these
functions complete. Original runtime captures and authentic-media checks are
still needed for visual parity.

2026-10-26 FM Towns F20 wall ornaments: replaced the PC C696 ornament path
for authenticated Towns gameplay with the original ReDMCSB F20 data model.
The runtime now resolves G0194 coordinate sets, native bitmap pairs from base
121, F20's 13 wall-view zones, source flips, D3/D2 palette maps, and scale 16/20
against COORD.C G3026 records 1004..1107. English and Japanese G3026 tables
are kept separately for their different unreadable-inscription anchors. The
real-media graphics gate checked all 60 ornaments across all 13 views against
both original DATA/GRAPHICS.DAT and JDATA/GRAPHICS.DAT; the HoC alcove-item
runtime gate also confirmed presented ornaments use F20 bitmap ids and scales.
This closes the incorrect PC bitmap/layout reuse for DM1 FM Towns wall
ornaments, including mirror backing. It does not prove complete Towns HUD or
viewport parity, or pixel identity to a native emulator; other F20 viewport
and HUD layers remain to be checked against original media.

2026-10-25 authentic PC 3.4 CLI/menu retest: the complete
`test_dm1_v1_pc34_native_cli_boot.sh` matrix passed against the installed
original DOS 3.4 archive and the original Atari ST dungeon used as a wrong-
edition control. It verified clean quit during SWSH and I34E title, rejection
of PC graphics paired only with Atari dungeon data, correct PC dungeon choice
when both editions are present, and the mixed-data-root PC34 AUTO menu route.
Direct and bare `--game dm1` startup reached runtime; the no-game menu ran the
authentic 53-frame title and 32-step selector before its HoC handoff. The
authenticated HoC route recruited the original C127 champion and reached the
first runtime movement, while 1920x1080 scripted menu clicks and debug/FPS
receipts also passed. The supporting Atari STX decoder verified the original
wrong-edition DUNGEON.DAT. SDL dummy video/audio verifies these source and
handoff paths, not native display, physical mouse delivery, audio output, or
visual parity. The test inputs do not use the numeric-keypad script aliases
removed from the current main-loop parser after the local v3.0.412 build.

2026-10-26 user-reported PC34 native-view defects: Entrance doors appear to
open too quickly; walking backward toward stairs can hang; alcoves and wall
torches render as identical black holes; inscriptions are barely legible; and
floor trap doors are invisible. The supplied native screenshot also shows
striped floor-apple pixels and overlapping `APPLE` text over the dungeon
viewport. Reproduced the exact original PC34 archive and rebuilt the current
source. Focused authentic-media CTests passed for inscription font/stale-state
rendering, HoC wall material/torch receipt, and floor-pit viewport capture;
they prove selected source material and destination pixels, not the reported
native presented frame or full pixel parity.
On 2026-10-28, a Swedish catalog regression exposed that Original mode was
replacing the authentic PC34 TextString with a translation and procedural
U+00C4 glyph even though the original M648 font and source text were present.
Original now renders the decoded DUNGEON.DAT text through M648; translated
inscriptions remain available in Modern mode. Rebuilt and ran
`m11_dm1_all_visible_inscription_stale_state_pc34` against the authentic DOS
PC 3.4 archive with the Swedish catalog loaded: all 56 visible poses matched
the original M648 raster in Original mode, and the Modern translation check
passed. This restores original-mode source fidelity but does not measure
subjective readability or compare a matched original-game frame. Current PC34
F0438 code requests
55 ms after each of its 31 visible door frames (about 1.71 s total before any
host scheduling overrun), using the documented fast-loop correction rather
than the raw one-VBlank interval. This is a requested minimum cadence, not a
measured native interval; no paired native timing capture yet distinguishes
that entrance from I34E's separate 32-step selector door. Added
`m11_dm1_hoc_stair_torch_pc34` to send the normal
M11 backward-movement input from the authentic HoC corridor at (4,15) onto
the original stairs at (3,15); the PC34 archive confirms those tile types,
and GitHub Actions compiled and linked the test on Linux, macOS and Windows.
2026-12-02 PC34 door timing follow-up: the local `--debug` run against the
original DOS 3.4 ZIP recorded all 32 I34E `SELECTOR.C:F8360` frames at
16-17 ms intervals (531 ms from the animation epoch to the final frame).
ReDMCSB `SELECTOR.C:F8353` waits for one VGA retrace after each four-pixel
step; Firestaff models this with a rational 70 Hz deadline. The complete
`dm1_v1_pc34_native_cli_boot` real-media test now asserts all 32 ordered frames
and rejects intervals below the source retrace. The local run used SDL's
dummy video driver and cannot establish the reported MacBook Pro M5's physical
presentation timing or compare perceived speed with the original executable;
keep that native timing report open until a paired capture exists.
On 2026-10-26 the test target was built and run locally against the installed
original `Dungeon-Master_DOS_EN.zip`; its ordinary M11 backward input entered
the authentic stairs and next level, and the original torch remained equipped
and lit level one. This does not reproduce the reported hang in that tested
M11 route, but it does not rule out a native-window/event-loop or frame
presentation hang. Rebuilt and reran `m11_dm1_hoc_stair_torch_pc34` on
2026-10-28 against the authentic PC 3.4 archive; the same source-input stair
transition and carried light passed. Capture the reported native run and
matching DOSBox-X original pose, then audit the route-specific frame timer,
F0115/F0107 asset composition, C10 glyph raster/palette, F0128 stairs
dispatch and frame ownership before changing any mapping. On 2026-11-03,
`m11_dm1_hoc_stair_torch_atari_st`, `m11_dm1_hoc_stair_torch_amiga20`, and
`m11_dm1_hoc_stair_torch_fmtowns` all passed against the installed original
archives. Each test recruits an authentic C127 champion, picks up and equips
the HoC torch, descends the original stairs, and checks the destination light
result. The backward-stairs hang was not reproduced in these M11 routes; the
tests use SDL dummy drivers and do not rule out a native window/event-loop
hang or verify mirror/HUD pixels. See the
[DM1 HoC stair-torch coverage](docs/parity/DM1_HOC_STAIR_TORCH_COVERAGE.md).
Use the
[DMWeb PC DOS Level 00 map](http://dmweb.free.fr/games/dungeon-master/solutions/maps-christophef/level-00/)
for Hall of Champions: its inscription list places “Hall Of Champions” at
(08,04) and “Vi Altar Of Rebirth” at (04,17). Level 01 is a separate map and
must not be used to locate those HoC features. The [GreatStone PC 3.4
GRAPHICS.DAT index](http://greatstone.free.fr/dm/db_data/dm_pc_34/graphics.dat/graphics.dat.html)
labels 0258 as the wall-text font; 0261/0262 and 0265/0266 as square and
arched alcoves; 0335/0336 and 0351/0352 as empty and full torch holders; and
0049–0057 and 0058–0063 as visible and invisible floor-pit views. Those IDs
were checked against the installed original PC 3.4 `DATA/GRAPHICS.DAT` (713
entries): Firestaff's GRAPHICS.DAT reader extracted the listed entries,
including 0258 at 288x8, 0261/0262 at 16x48 and 90x56, 0265/0266 at 28x48
and 96x56, and the torch-holder pairs at 20x40/24x54 and 24x48/24x53. The
PC34 wall-ornament selector derives the bank from `259 + 2 * globalIndex`
(`src/dm1/dm1_v1_wall_ornament_pc34_compat.c`); the renderer then loads that
graphic and applies C696 zones, palette, transparency and scale
(`src/engine/m11_game_view.c`). This verifies resource presence and the
candidate ID relationship, not the pixels Firestaff presents for the HoC
state. For the reported HoC floor pressure plate, GreatStone separately labels
0391–0396 square pressure pads, 0409–0414 round pressure plates, and 0427–0432
tiny pressure pads; all 18 entries also decode from the original archive. The
HoC square-pad route is specifically anchored in `src/engine/m11_game_view.c`:
the PC34 floor bank starts at 385 with six perspective variants per type, so
global floor-ornament index 1 at D1C (increment 5) selects graphic 396
(62x21). The native-clipped fallback exists because the source G0206 D1C zone
is 64x25, larger than that original bitmap. This identifies the authentic
asset and intended selector. On 2026-10-28, the current-tree
`test_m11_dm1_pc34_first_monster_combat_real` probe was built and run through
its shield-layer wrapper against the original DOS PC 3.4 archive. It passed
twice: authentic map 0 plate `(6,9)`, viewed from `(7,9,d3)`, had sensor
ornament ordinal 4, resolved through the authentic map table to global floor
ornament index 1, and selected original GRAPHICS.DAT entry 0396 for D1C. The
test asserts that ID and that suppressing only the sensor's ornament changes
the indexed viewport hash. This proves source selection and a change to indexed
framebuffer pixels in that tested approach; it does not check final RGB
presentation, plate contrast, or matched original-game appearance. Capture
matched original/Firestaff Level 00 frames before closing the visual report.
Keep pressure-pad graphics distinct from floor-pit graphics 0049–0063; do not substitute generated assets.

The same-day `test_m11_dm1_hoc_wall_material_receipt_pc34` run against the
original archive also passed: it compares cached wall selectors across every
PC34 map with wall ornaments to the original `DUNGEON.DAT`, then renders every
ordinary HoC wall-ornament ordinal. It also verifies the stair torch's
original `GRAPHICS.DAT` pixels, pickup/equip and light through the real stairs
transition. This verifies source-backed selection and visible source pixels,
but not unique appearance in a matched native palette/composition. Keep the
reported “same black hole” alcove/torch concern open until a matched original
and Firestaff capture settles the remaining visual gap.

2026-10-25 Apple IIGS mouth interaction: ReDMCSB PANEL.C F0349:1824-1850
allows water/waterskin icons with charges and original potion Things when the
mouth bit is present in AllowedSlots. Firestaff's IIGS-specific click gate only
admitted food, so it rejected those source-valid hand items before the shared
live transaction could apply the original water, potion and flask-retention
rules. The gate now admits valid original potions and charged water flasks,
while retaining the existing original-food metadata check. The real-media test
recruits and moves through HoC, picks up the original water flask at map 0
(4,15), then verifies the mouth action increases water by 800 up to 2048,
decrements one charge, and retains unique hand ownership. IIGS 2.0 and 2.1
real-media CTest passes. Authentic potion discovery-to-use remains untested;
this does not establish complete IIGS gameplay or visual parity.

2026-10-24 PC34 held-object cursor stripe regression:
`M11_GameView_DrawLeaderHandCursor` read an unmasked low nibble for odd
columns. Transparent color C therefore became 0xCC and was written to the
framebuffer as vertical stripes. The cursor now masks the low nibble, and
`m11_dm1_real_object_names` checks every F0702 cursor pixel for all 605 valid
original item Things in the installed PC34 DUNGEON.DAT against their real icon
atlas over a rendered full game frame, including the HoC apple. It also checks
the apple again after the source floor-item drop/pickup route. The real-media
test passes and the captured apple cursor is clean. The shared packed-cursor
route is fixed; independent original-media checks on other editions remain
outstanding.

2026-10-24 PC34 wall-item coverage audit: the authentic-media alcove test used
to return as soon as it found a floor item, before scanning later dungeon
maps for wall-alcove items. It now scans the full original campaign before
using that fallback. The installed PC34 corpus has no wall square containing
both an alcove ornament sensor and an item Thing, so this test still verifies
only the authentic floor-item interaction on PC34. The separate
`m11_dm1_hoc_wall_material_receipt_pc34` test passes and verifies the original
HoC stair torch's GRAPHICS.DAT provenance, host render receipt, pickup/equip,
and light-carry route; it does not prove pixel parity for alcoves, inscriptions,
buttons, or other wall objects. A PC34 original-versus-Firestaff capture set
for those reported wall defects remains open.

2026-10-24 Amiga 3.6 first-monster combat coverage:
The authentic-media CTest `m11_dm1_amiga36_first_monster_combat_real` now
drives the Amiga 3.6 owner through its normal M12 launch, HoC route, first
creature attack, champion damage, PUNCH damage, and a later source-timeline
attack. It passed against the installed original Amiga 3.6 ZIP. The shared
combat matrix also passed PC34, Amiga 2.0, Atari ST 1.2, and FM Towns in the
same configured build. The Amiga 3.6 case deliberately does not assert the
older Amiga MEDIA009 wall-bitmap mapping. SDL dummy execution verifies these
source-backed runtime routes, not native display/input or full game parity.

2026-10-24 DM1 cross-platform startup and combat regression retest:
The configured CTest build passed five authentic-media tests: Atari ST and
FM Towns CLI startup, plus first-monster combat on Amiga 2.0, Atari ST 1.2,
and FM Towns. The separate PC34 native CLI regression also passed, including
the `--debug` checks for pointer actions, champion selection, health changes,
and full-redraw performance counters. These SDL dummy runs verify the named
source-backed routes and diagnostics only; they do not establish native
display/input or complete edition and campaign parity.

2026-10-23 PC34 HoC champion-switch retest:
`m11_dm1_hoc_c127_resurrect_reincarnate_full_pc34` passed against the
installed original PC34 archive. After recruiting two champions through the
authentic HoC mirror route, the test clicks their real C012/C013 name rows and
checks live leader changes in both directions. Its same original-world route
also covers resurrection, reincarnation, and quicksave/resume. This confirms
the tested PC34 input/runtime path; it does not verify native mouse delivery
or visual parity.

2026-10-23 current-source first-monster combat retest:
`m11_dm1_pc34_first_monster_combat_real`,
`m11_dm1_amiga20_first_monster_combat_real`,
`m11_dm1_atari_st_first_monster_combat_real`, and
`m11_dm1_fmtowns_first_monster_combat_real` passed 4/4 against the installed
authentic PC 3.4, Amiga 2.0, Atari ST 1.2, and FM Towns archives. This
revalidates the covered startup-to-first-monster combat routes on the current
source. The tests use SDL dummy video/audio and do not establish native input,
display, or visual parity.

2026-10-23 Atari ST 1.0b potion coverage: added the authentic-media CTest
`dm1_atari_st_10b_consumables_real` using the original 1.0b GRAPHICS.DAT
identity from the installed Atari preservation archive. It exercises the
existing M11 mouth-consumption and active-hand paths against original dungeon
potion records, as the 1.0a and 1.1 cases do. CMake registers all three early
edition cases, and the focused F0348 unit regression passes for 1.0a, 1.0b,
1.1, and 1.2. On 2026-10-24, `dm1_atari_st_10b_consumables_real` passed in
51.77 seconds from the configured build against the installed original Atari
preservation archive. This closes the integrated 1.0b consumable route for
that test scenario; it does not establish full edition or campaign parity.

2026-10-24 early Atari consumables follow-up: after rebuilding the stale local
`test_dm1_atari_names_real` target from the current source, both
`dm1_atari_st_10a_consumables_real` and
`dm1_atari_st_11_consumables_real` passed against the installed original Atari
preservation archive (51.60 and 52.12 seconds). The 1.0a test explicitly binds
its original STX graphics member so the same archive's automation-disk MSA
cannot supply the selected graphics identity. These results verify the tested
M564/name and potion interactions for the three covered early editions; they
do not establish full edition or campaign parity.

2026-10-24 early Atari startup and inventory retest: the configured current
build passed `dm1_v1_atari_st_10a_archive_cli_boot`,
`dm1_v1_atari_st_10b_archive_cli_boot`, and
`dm1_v1_atari_st_11_archive_cli_boot` against the installed original
preservation archive. Each exercised its authenticated version through the
archive-backed CLI startup/menu route. In the same CTest selection,
`dm1_atari_st_10a_consumables_real`, `dm1_atari_st_10b_consumables_real`, and
`dm1_atari_st_11_consumables_real` all passed. The six tests completed 6/6 in
484.48 seconds. SDL dummy startup checks establish the exercised source and
menu handoff, not native display or complete campaign parity.

2026-10-23 PC34 HoC stair-torch CTest wiring: `m11_dm1_hoc_wall_material_receipt_pc34`
now receives the configured original PC34 archive and returns CTest's skip
code when the archive is absent. Its previous configuration omitted the media
path, allowing an empty-input pass. The rebuilt test passed against the
installed original archive and verified wall-art provenance, C080 pickup,
C508 equip, the F0364 stairs route, and F0337 light level 100 on map 1. Source
reference: ReDMCSB `CLIKVIEW.C:F0373` (78-128, pickup into leader hand),
`CLIKVIEW.C:F0376` (409-415, platform hit zones),
`CLIKMENU.C:F0364` (124-145, stair transition), and `PANEL.C:F0337`
(329-432, torch-derived palette level). The source route and media are now
covered by the actual CTest invocation; pixel parity is outside this test.

2026-10-23 PC34 wrong-edition startup rejection: the authentic PC 3.4
GRAPHICS.DAT paired only with an authentic Atari ST 1.2 DUNGEON.DAT is now
covered through both the no-game startup menu scan and direct `--game dm1`
CLI. The menu reports `dm1:no`; direct PC launch reports the game unavailable
and emits no DM1 READY receipt. The existing mixed-media case still verifies
that a matching PC dungeon is selected when both originals are present. This
verifies edition-pair admission only, not other editions' rejection matrices.

2026-10-22 PC34 chest shutdown input coverage: the authentic DOS 3.4 real
object corpus now closes each original chest through the ordinary inventory
toggle, then checks that all visible residents remain in the original
container chain. The current-source test passed with 43 original residents;
the same run also checked 976 original object records. This covers the
inventory-toggle route only. Other chest shutdown routes and owner transitions
on additional DM1 editions still need original-media coverage.

2026-10-22 current-source original-media startup/menu retest: the focused
CTest selection `^(dm1_v1_pc34_native_cli_boot|dm1_v1_atari_st_archive_cli_boot|dm1_v1_amiga_v20_archive_cli_boot|dm1_v1_fmtowns_archive_cli_boot|dm1_v1_m12_auto_multi_platform_menu|m12_main_menu_game_selection_real_media|m12_main_menu_runtime_real_media)$`
passed 7/7. It exercised direct PC34, Atari ST, Amiga 2.0 and FM Towns
launches, DM1 AUTO selection from a mixed-media collection, and no-game menu
selection/runtime handoff for DM1, CSB and DM2. The separate IIGS startup and
five-edition first-monster combat real-media tests also pass. These SDL dummy
routes establish the tested startup and gameplay transitions only; native
display/input, visual parity, every edition and full-campaign support remain
unverified.

2026-10-22 Atari ST F0348 action-hand route: `M11_GameView_UseItem` built a
second champion-consumable state without carrying the authenticated graphics
identity, so stat potions used from a champion's hand fell back to PC34 rules.
It now selects the same Atari 1.0/1.1/1.2 profile as the mouth-click route.
Real-media tests exercise both input paths with original stat-potion records
from Atari ST 1.0a, 1.1 and 1.2, and assert the boot graphics hash used by the
runtime. All three edition routes and the focused consumable unit test pass.
The Atari 1.0a regression binds its exact STX member because the enclosing
preservation archive also contains a separate automation-disk MSA with the
same graphics identity. These are authenticated runtime transactions; natural
campaign potion discovery/use across every Atari revision remains unverified.

2026-10-22 PC34 held-object cursor hotspot: ReDMCSB IO.C F0702 registers the
18x18 object pointer with hotspot (8,8) at the IODRV_09 call (2184-2185).
Firestaff had placed the software cursor with a vertical offset of 6; it now
uses the source hotspot. The authentic PC34 leader-hand test asserts the
rendered cursor reaches pointerY-8 and passes against the installed archive.
This corrects cursor placement only; the striped held-object appearance,
reported viewport defects, and other DM1 editions remain open.

2026-10-22 Atari ST F0348 potion-stat rules: M12-authenticated original
GRAPHICS.DAT identities now select the edition's ReDMCSB PANEL.C:1695-1741
behavior. Atari 1.0a/1.0b use the original 255 cap without diminishing gains;
1.1 uses strict 120/180 thresholds and cap 250; 1.2+ keeps the 120/150 and
170 rules. The live M11 mouth transaction supplies the selected graphics MD5
to the consumable calculation. The rule selector now explicitly covers all 20
DM1 GRAPHICS.DAT/GRAPHICS.GAME identities in the checksum catalog, including
PC-98 2.0a/2.0b and X68000 as MEDIA240 editions; the focused regression checks
every MEDIA240 identity as well as the Atari threshold and cap cases. A
natural Atari 1.0/1.1 campaign route from potion discovery to
use remains unverified; authenticated real-media runtime transactions now
cover both mouth-click and active-hand potion use. This does not claim complete
early-edition gameplay parity.

2026-10-22 IIGS functional-route retest: `m11_dm1_iigs_startup_real_media`
passed against the installed original IIGS software archive. Its real-media
route exercises the C080 door button, naturally routed movement and champion
recruitment, first descent, a living creature approaching and damaging the
party, inventory transactions, and a torch floor/hand roundtrip. This is
functional evidence for that IIGS campaign route; it does not verify visual
parity, every IIGS edition, or full-campaign behavior.

2026-10-22 original-media startup matrix: `dm1_v1_pc34_native_cli_boot`,
`dm1_v1_atari_st_archive_cli_boot`, `dm1_v1_amiga_v20_archive_cli_boot`, and
`dm1_v1_fmtowns_archive_cli_boot` all passed against their installed original
archives. Together with the IIGS real-media route above, this verifies the
tested first-start and selected gameplay transitions on PC 3.4, Atari ST 1.2,
Amiga 2.0, FM Towns, and the installed IIGS archive. The CLI/menu checks use
SDL dummy video/audio; they do not verify physical display, input, pixel
parity, or every supported edition.

2026-10-22 PC34 F0110 D1C door-button correction: the authenticated PC34
button graphic is 16x19 pixels, while ReDMCSB's D1C F0791 zone is 16x9.
F0791 clips the native bitmap to that zone; it does not shrink all 19 rows.
Firestaff now copies the top 16x9 source region for D1C, preserving C10
transparency. The real PC34 HoC test finds an original button door and checks
the final framebuffer against both the original graphic and a button-disabled
comparison: 13 visible pixels match and 127 C10 pixels leave the underlying
image unchanged. This verifies one DOS PC34 D1C route only; D3R and other DM1
editions remain unverified. The screenshot's other viewport, inscription,
item, alcove and pit issues remain open.

2026-10-22 PC34 F0129 distant door-button sampling: ReDMCSB
`BLTSHRNK.C:F0129_VIDEO_BlitShrinkWithPaletteChanges` selects the PC34
`MEDIA712_I34E` path, which calls F0720/F0721 with 6.6 source ratios and a
half-step starting phase. Firestaff's generic left-edge nearest-neighbour
sampler shifted source pixels in the reduced D2C and D3C button images. The
button renderer now uses the PC34 6.6 sampling sequence for D2C, D3C, and D3R
while leaving unrelated sprite scaling unchanged. The authentic PC34 HoC
framebuffer regression checks D2C and D3C pixels against that sequence and
verifies C10 transparency; both routes pass. D3R and original runtime pixel
comparison remain unverified, and this does not establish full door or
viewport parity.

2026-10-22 PC34 real item interaction coverage: the authentic PC34 archive
contains no wall-alcove item fixture for the existing alcove interaction
route, so that route previously skipped instead of exercising PC34. The test
now selects PC 3.4 explicitly and falls back to a naturally rendered original
floor item. It picks the item up, places it in a legal inventory slot, returns
it to the leader hand, and drops it back onto the floor exactly once; the
material receipt must identify C10 transparency. The PC34, Atari ST 1.2,
Amiga 2.0, and FM Towns real-media routes pass. IIGS 2.1 correctly skips
because its loaded original campaign has no wall-alcove or visible floor-item
fixture for this route. This covers item transactions in four editions, not
the reported wall-alcove image, held-item pixels, or visual parity.

2026-10-22 screenshot and framebuffer follow-up: the seven HoC PC screenshots
in `/Users/bosse/a/` show broken wall inscriptions and an apple floor object
with vertical background stripes; door and alcove visuals also need source
comparison. The authentic PC34 F0115 capture reaches the original item at map
1, party `(0,2,d1)`, graphics index 561. The open-pit capture finds 1,458
original pit pixels in the final indexed framebuffer with none occluded. These
tests confirm source material reaches the renderer, not that displayed pixels
match ReDMCSB. The screenshots do not establish a trapdoor-specific failure
pose. Still open: reproduce the affected positions from authentic PC34 map
data, compare output pixels against ReDMCSB, then extend the regressions to the
other DM1 editions. No visual-parity claim is made.

2026-10-22 DM1 edition interaction retest: authentic Atari ST 1.2, Amiga 2.0,
and FM Towns archives passed their real alcove-item pickup, inventory, and
drop tests. The IIGS alcove test skipped because the installed archive has no
source-owned alcove/item fixture for that interaction. These tests exercise
separate platform loaders and object-transfer behavior, not raster output;
they do not determine whether the reported graphic defects reproduce on those
editions.

2026-10-22 PC34 decoder check: ReDMCSB `IMAGE2.C` has a 32-pixel row-stride
branch for `MEDIA551` (F20E/F20J/F31E/F31J), but the DOS PC34 `I34E` build
uses the later `MEDIA707` IMG3 decoder with even-pixel stride. Firestaff's
loader also uses even-pixel stride, so the real 16x5 graphic 561 does not
establish a row-layout bug. The proposed 32-pixel fix was reverted before
commit. A new real-media regression checks graphic 561's decoded 80 pixels
against an independent `MEDIA707` reference decode (`FNV-1a c8072551`). This
rules out a mismatch in this asset's decoded pixels, but not other graphics or
later object/wall composition. Continue comparing IMG3 run handling and the
compositor against the `MEDIA707` branch. The screenshot defects and trapdoor
report remain open.

2026-10-22 F0115 test-scope correction: the floor-item pose captures graphic
561, which is 16x5 and is not the apple. ReDMCSB F7019/G0237 maps junk subtype
29 (apple) to graphic 526. The regression now checks this mapping and labels
the graphic-561 decoder check separately. It still does not render an apple
in the reported pose or establish the striped-background cause. Follow-up
coverage now renders the original HoC apple at map 0 `(2,11)`, removes it for
one comparison frame, and verifies all 79 C10-transparent pixels match the
underlying framebuffer. The isolated PC34 sprite blit preserves transparency;
the user's screenshot's bars may belong to the dungeon background or another
composition layer, which remains unverified.

2026-10-22 PC34 SDL-loop combat receipt: the current Firestaff app was run
with `--game dm1 --platform pc --debug`, the authentic DOS 3.4 archive, and
SDL's dummy video/audio drivers. The source HoC route reached map one's first
group; normal SDL clicks opened the action cell and selected its first row.
The app reported `ANFALL` / `SLAG UTFÖRT`, 3 damage, and total group health
48817→48814. A subsequent production-loop tick emitted a creature attack and
8 champion damage (party health 47→39). This verifies one PC34
encounter through the app's SDL event and tick loops; it does not establish
native M5 input/display/audio, creature movement while distant, other editions,
or full combat parity. `--debug` now logs DM1 attack, damage, movement, and
health receipts at pointer actions and combat ticks. No combat logic changed.

2026-10-21 DM1 PC34 repeated combat: the live C38 continuation passed
`is_attacking=1` to F0179 even when F0810 selected no new attack. That kept
ACTIVE_GROUP.Aspect's 0x80 attack latch set, so group #169 could remain in its
first attack state without attacking again. The M10 bridge now derives the
F0179 flag from the source behavior action, matching ReDMCSB GROUP.C:2344 and
2415. Authentic PC34, Amiga 2.0, Atari ST 1.2, FM Towns, and IIGS tests now
require a later attack from a still-living original group within 1,500 source
ticks after the first encounter; all five pass. The other editions use their
own authentic media and native runtime routes. This verifies repeated attack
events for the tested groups, not full combat balance or every creature
species. Reported wall, item, viewport, and animation defects remain open;
visual parity work is still deferred.

2026-10-21 Atari ST first-combat damage follow-up: the first authentic group
169 attack can miss, so the real-media regression now continues source ticks
until a later emitted attack lands or 4,000 ticks expire. Three consecutive
Atari ST v1.2 runs landed damage (12 HP in this deterministic route); Amiga
v2.0 and FM Towns still pass their independent authentic-media routes. This
proves a repeated natural hit for the tested Atari encounter, not full combat
damage or RNG parity.

2026-10-21 IIGS HoC door and monster regression: the native IIGS pointer
handler accepted mirror and inventory clicks but omitted the original C080
D1C door-button zone. ReDMCSB CLIKVIEW.C F0377 uses that source box to dispatch
the shared door toggle. IIGS now forwards clicks in that zone through the
existing source-owned C080 path. The real-media startup test follows the
original stair arrival through map one's corridor, clicks its authentic
button door, then derives a collision-aware route from the loaded IIGS map to
the nearest active creature. Against both authentic IIGS 2.0 and 2.1 images,
original group 169 attacks and party HP falls from 202 to 179. The IIGS real
media test passes after the change; PC34, Amiga 2.0 and Atari ST 1.2 first
monster controls also pass. This confirms native combat input and damage for
the tested route, not complete combat or viewport parity; visual checks remain
deferred. Original media stays outside Git.

2026-10-21 Apple IIGS startup follow-up: selected direct and M12 launches now
read the authenticated G20/G21 installation and play the native `C001`
`GRAPHICS.GAME` title raster through an 18-frame, nominal-60-Hz F0437 zoom
before opening the first world. The C001 frame and IIGS RGB4 zoom palette are
covered by `dm1_v1_iigs_graphics_real_media` against both original disk images.
The `dm1_v1_iigs_graphics_real_media` and `firestaff_iigs_cli_real_media`
CTest cases pass against both original disk images. The CLI test asserts title
frame 18 and F0437 completion precede `DM1 IIGS READY` for direct and M12
launches.
2026-11-27 follow-up: the zoom now uses ReDMCSB BLTSHRNK.C:F0129's
MEDIA351 G20/G21 fixed-point source-step calculation (10-bit quotient
promoted to 16.16, zero initial phase) for both axes. Its source-sampling
gap is closed at the algorithm level. A follow-up audit found that the live
M11 F0437 sequence also omitted F0437's DATA.C C001 PRESENTS crop
(source rows 137..152, screen rows 90..105) and MASTER crop (source rows
80..136, screen rows 118..174); both source rectangles are now composed in
the production intro around the 18 zoom blits. F0436 now applies the source's
16 one-register-step passes to the initial dark-blue palette, PRESENTS-to-white
palette, zoom palette, and final post-MASTER palette, at the admitted 60-Hz
host cadence, followed by F0437's extra post-fade VBlank. The exact palette
active on original hardware before F0437 and matched G20/G21 framebuffer
timing/pixels remain unverified. The F0441
entrance is implemented as a separate startup stage and is covered by the
authentic G20/G21 direct and M12 launch tests described below. Hardware
visual/input parity and complete native startup parity remain unverified.

2026-10-21 DM1 Quick Resume handoff: M12 passed Firestaff's own `FSM11QS1`
envelope to the original-save-only F0435 reader, so valid Firestaff saves
could not resume from the launcher. `M11_GameView_LoadDm1SavePath` now routes
that authenticated envelope through the world deserializer and hash check;
retail save files still use their existing F0435 readers. The quicksave path
also retains the open-chest reference in its runtime sidecar while F0334
flushes the container into the saved world. `test_m11_quick_resume_roundtrip`
passes with the authentic PC 3.4 archive for Firestaff and original PC34 save
flows. An older local Firestaff save deserialized but failed the current world
hash check and remains rejected; integrity checks were not relaxed.

2026-10-21 original-media CLI/menu regression matrix:
`dm1_v1_pc34_native_cli_boot`, `dm1_v1_atari_st_archive_cli_boot`,
`dm1_v1_amiga_v20_archive_cli_boot`, and `dm1_v1_fmtowns_archive_cli_boot`
passed 4/4 from the current source build. The tests used the installed original
PC 3.4, Atari ST 1.2, Amiga 2.0, and FM Towns archives and exercised their
covered direct and M12 launch routes. PC34 selector Resume input is covered,
but the local collection has no authentic PC34 save, so loading and restoring
one through that selector remains unverified. SDL dummy does not establish
native display, audio output, or physical input parity.

2026-10-21 original-edition startup follow-up:
`dm1_v1_atari_st_11_archive_cli_boot`, `dm1_v1_atari_st_10a_archive_cli_boot`,
`dm1_v1_atari_st_10b_archive_cli_boot`,
`dm1_v1_atari_st_de_archive_cli_boot`,
`dm1_v1_atari_st_fr_archive_cli_boot`,
`dm1_v1_amiga36_original_media_cli_boot`,
`dm1_v1_amiga20_french_archive_cli_boot`,
`dm1_v1_amiga20_german_archive_cli_boot`,
`dm1_v1_amiga22_german_archive_cli_boot`,
`dm1_v1_amiga21_22_english_archive_cli_boot`,
`dm1_v1_dos_en_archive_cli_boot`, `dm1_v1_dos_fr_zip_cli_boot`, and
`dm1_v1_pc34_nested_archive_cli_boot` passed against the installed original
archives. `firestaff_iigs_cli_real_media` and
`dm1_v1_iigs_startup_data_real_media` also passed against the original IIGS
software archive. These SDL dummy runs verify the named startup/metadata
routes, not native display, audio output, or physical input parity.

2026-10-21 no-game main-menu selection:
`test_m12_main_menu_game_selection_real_media` passed both keyboard and mouse
selection of DM1 from the no-game launcher, beginning with
`startup game=none mode=menu` and handing off to the authentic FM Towns
edition. The current-source `test_m12_main_menu_runtime_real_media` rerun also
reached DM1's first authentic HoC runtime from that no-game menu. The isolated
data root exposed only DM1, CSB and DM2 originals; both tests verified the
selected DM1 archive remained unchanged. SDL dummy output does not prove
native display, physical input, or audio parity.

2026-10-21 DM1 mixed-library platform-menu regression:
`dm1_v1_m12_auto_multi_platform_menu` passed against the installed original
FM Towns, PC 3.4, Atari ST 1.2, and Amiga 2.0 archives. It verified that AUTO
selects FM Towns by default, the M12 platform menu launches the chosen PC,
Atari ST, and Amiga edition, and keyboard selection from AUTO reaches PC 3.4.
The corresponding direct CLI launches also reached their authenticated first
runtime frame. This covers the tested start-menu and edition handoffs only;
SDL dummy does not prove native display, audio output, or physical input.

2026-10-21 Amiga HD/demo follow-up:
`dm1_v1_amiga_hd_archive_cli_boot` passed against the authentic Amiga HD ZIP.
At that time, `dm1_v1_amiga_demo_archive_cli_boot` skipped because the original
`dm-amiga-demo-en.zip` was not present in the local or external archive cache;
the installed Amiga software archive did not contain that demo package. No
substitute payload was created.

2026-10-30 Amiga demo startup retest: the original
`~/.firestaff/data/dm1/dm-amiga-demo-en.zip` is now installed. The
`dm1_v1_amiga_demo_archive_cli_boot` real-media test passed both when invoked
directly and as CTest (1/1, 15.98 seconds). It verifies the authenticated
demo GRAPHICS.DAT and DemoDun.dat hashes, direct CLI and M12 startup from the
archive and loose original files, and leaves the source archive unchanged.
This closes the demo startup verification gap for these paths, not native
display, physical input, audio, or complete Amiga parity.

2026-10-21 Atari outer-archive startup follow-up:
`dm1_v1_atari_st_outer_archive_cli_boot` passed against the authentic Atari ST
preservation ZIP. It exercised the nested ZIP/STX CLI route, the M12 platform
selection route, and a native movement probe at the expected first-Hall pose.
The test verified the outer archive remained the selected owner and that no
Amiga archive took over the launch.

2026-10-20 authentic DM1 PC-34 startup/Hall regression rerun:
`dm1_v1_pc34_native_cli_boot` passed with the installed DOS 3.4 ZIP. The
original-media run covered clean quit from the first I34E and SWSH frames,
ANIM/TITLE timing and selector-door progression, direct CLI and M12 launch,
Resume/Credits/Quit routes, Original and Modern HoC entry, and real mouse
recruitment plus champion switching 0→1→0. The full-redraw diagnostics also
reported frame rate, CPU/frame timing and explicit GPU availability. The
archive remained the source of the selected PC-34 graphics and dungeon. SDL
dummy video/audio does not verify native Mac input delivery, audible output,
or display parity.

2026-10-20 authentic Amiga 2.2 German startup:
`dm1_v1_amiga22_german_archive_cli_boot` passed against the original A22G disk
extracted from the installed 7z archive. Its 910,058-byte ADF remained
byte-identical through ZIP transport and startup. Direct
`--game dm1 --platform amiga` reached the authenticated runtime; both ZIP-backed
and direct-disk start-menu routes reached the first Hall frame at the expected
original pose. SDL dummy verifies these CLI/menu handoffs, not native display,
sound output or sustained campaign play.

2026-10-20 no-game startup scan: full collection admission is deferred until
the branded startup intro and its progress panel, so original archive checks
overlap that presentation. The launcher still waits for the complete scan
before accepting a game choice; direct `--game` startup remains synchronous so
its edition is authenticated before launch. A real-media close test confirms
that closing during the intro scan cancels before a game handoff. Two warm
cache no-game runs measured 12.252 and 12.048 seconds before this change; they
are not a cold-cache comparison. One full deferred scan reached 100% after
9.242 seconds with the local cache warm; this single run does not establish a
stable wall-time gain. Native display, input and scan responsiveness on macOS
remain unverified.

2026-10-20 PC34 selector timing diagnostic: ReDMCSB `SELECTOR.C` calls
`F8353_WaitVerticalBlank` once per `F8360` door frame, then calls
`F8323_WaitSoundPlayComplete` after the door loop. The original-media
`dm1_v1_pc34_native_cli_boot` run presented all 32 source-sized frames at
16–17 ms intervals and completed the visible animation in 518 ms with the
SDL dummy driver. It then waited 308 ms for the authentic SND3 switch/door
effects to drain, for an 826 ms total selector handoff. `--debug` now reports
door-animation time and post-animation audio wait separately; the regression
checks their sum and the 70 Hz source cadence. This matches the source ordering
and gives a more precise diagnosis of the reported roughly one-second
Entrance sequence. It does not establish native M4/M5 display or audible
timing; no animation cadence change is justified by the dummy-driver trace.

2026-10-21 current-source real-media launcher/rescan integration:
`return_to_menu_rescans_dm1_csb_dm2_real_media` passed its full `returns`
matrix on the current source, including DM1 PC34, FM Towns, Atari ST and Amiga
3.6 routes. Direct `--game dm1` exits after Return to Menu; menu-launched
sessions return to the launcher and rescan authentic DM1/CSB/DM2 availability.
This run completed in 1435.20 seconds with no test failures. The matrix does
not include IIGS, and its SDL dummy-driver runs verify the tested launch/input
transitions, not native display, audio or physical input parity.

2026-10-19 current-source PC34 HoC movement/champion-input retest:
`m11_dm1_hoc_c127_resurrect_reincarnate_full_pc34` passed against the
authentic PC34 archive. The real movement input route reaches a first C127,
recruits its champion, then follows a second BFS-derived route through M11
movement input to another original C127 and recruits again. The second mirror
is no longer reached by assigning the party pose directly. C013/C012 pointer
tests now click the actual top-row name boxes at y=3 and switch the active
champion 0→1→0. The test uses ReDMCSB-owned coordinates and original media;
SDL dummy input does not establish native M5 event delivery or HiDPI mapping.

2026-10-19 current-source PC34 combat recheck:
`m11_dm1_pc34_first_monster_combat_real` passed against the authentic DOS
archive. From the original HoC start, production movement reaches the first
map-one group; the original group moves into the forward cell and damages the
party, then a real pointer-driven PUNCH awards matching Ninja/Fight XP. A
repeat through the same original route verifies the live M11 body-shield
snapshot: the exact first attack falls from 28 HP damage to 17 with
`partyShieldDefense=100`. The test also confirms live F0309 capacity is used
after stamina and wound changes. This verifies that physical PC34 path, not
physical input, every combat type, or complete platform parity.

2026-10-21 user PC HoC screenshot follow-up: the seven screenshots
in `~/a` show a retained/overlapped title-selection image, unreadable wall
inscriptions, a wall button rendered as a hole, an item with vertical striping,
and an incorrect-looking door composition. Keep these as external evidence;
do not copy original game assets or user screenshots into the repository. The
current-source `m11_dm1_pc34_first_monster_combat_real` target was rebuilt and
rerun against the authentic DOS archive on this date; it still passes the
scripted first map-one encounter. The follow-up SDL-loop receipt above now
verifies one PC34 in-app attack and monster damage path, but does not reproduce
native M5 input/display/audio or creature movement while distant. Capture the
exact live map, creature, and idle/action sequence before changing the
source-owned F0209/F0207 route.

The authentic Amiga v2.0 first-monster test also passes on current source, and
`dm1_v1_legacy_graphics_real_corpus` passes against original Amiga v2.0 and FM
Towns media. Those checks cover one encounter and bitmap decoding, not the
reported viewport pixels. Reproduce each symptom with each platform's own
retail media before changing a shared path: Atari ST uses the MEDIA009 native
wall route, Amiga has its legacy-big-endian route, FM Towns has IMAGE2 assets,
and PC34 uses C696 zone composition. On 2026-10-21, the current-source PC34,
Amiga v2.0 and Atari ST v1.2 first-monster tests all passed against their
authentic archives. The shared legacy test now snapshots HP/attack time before
the 30-tick post-door wait; the prior assertion took its baseline after Amiga
and Atari had already processed the first attack. Amiga took damage in this
route. Atari entered the authentic attack behavior and recorded an attack
attempt, but that deterministic attempt missed. The regression now continues
the authentic Atari route until a later group-169 attack reduces party HP;
three consecutive runs pass. This proves a later natural hit, not source RNG
parity or the user's reported viewport pixels. Presented-frame coverage for
the reported symptoms remains unverified on all platforms.

2026-10-19 current-source DM1 M12 platform-card regression:
`dm1_v1_m12_auto_multi_platform_menu` passed in 90.07 seconds against the
installed originals. AUTO selected FM Towns; the tested M12 platform cards
launched PC34, Atari ST 1.2, Amiga 2.0 and FM Towns source routes. The SDL
dummy run verifies launcher handoffs and scripted runtime input, not native
display or physical input/audio behavior.

2026-10-19 current-source DM1 Atari ST original-media matrix:
`dm1_v1_atari_st_archive_cli_boot`, `dm1_v1_atari_st_11_archive_cli_boot`,
`dm1_v1_atari_st_10b_archive_cli_boot`,
`dm1_v1_atari_st_10a_archive_cli_boot`,
`dm1_v1_atari_st_de_archive_cli_boot` and
`dm1_v1_atari_st_fr_archive_cli_boot` passed 6/6 in 288.96 seconds. The
English 1.0a, 1.0b, 1.1 and 1.2, German 1.2, and French 1.3 packages reached
their authentic CLI/M12 startup routes with source-owned Hall/input checks.
SDL dummy output does not verify native Atari display, audio or physical
input parity.

2026-10-19 current-source original-media DM1 Amiga 3.6 startup retest:
`dm1_v1_amiga36_original_media_cli_boot` passed in 25.61 seconds with the
installed authentic Amiga 3.6 ZIP. It verified explicit German CLI startup
and M12 menu launch. The test does not establish native Amiga display, audio
or physical input parity.

2026-10-19 current-source original-media DM1 Atari ST startup retest:
`dm1_v1_atari_st_archive_cli_boot` passed in 80.41 seconds with the installed
authentic Atari ST 1.2 ZIP. The M12 route reached the dungeon and accepted
the scripted movement sequence before the final 500-frame runtime probe.
SDL dummy output does not verify native Atari display, audio or physical
input parity.

2026-10-19 current-source original-media DM1 FM Towns startup retest:
`dm1_v1_fmtowns_archive_cli_boot` passed in 278.45 seconds with the installed
authentic Japanese/English ZIP. It covered AUTO/explicit English and Japanese
CLI routes, M12 language/menu selection at 1920x1080, and a 720-frame V1
input/runtime probe. SDL dummy output does not verify native display, audio
or physical input parity.

2026-10-19 current-source original-media DM1 PC34 startup retest:
`dm1_v1_pc34_native_cli_boot` passed in 408.29 seconds with the installed
authentic DOS archive. It covered direct CLI, M12 startup, PC34 intro and
save-route checks, scripted keyboard/mouse input, V1/V2 presentation and
1920x1080 launch sizing. SDL dummy output does not verify native window
presentation, physical input latency or GPU behavior.

2026-10-18 Amiga 2.x startup retest: the original software archive passed
`test_dm1_v1_amiga21_22_english_archive_cli_boot.sh` for English 2.1 and 2.2,
including authenticated ADF, graphics, SWSH, dungeon, title and entrance
receipts, direct CLI startup and M12 handoff. Its German 2.2 disk passed
`test_dm1_v1_amiga22_german_archive_cli_boot.sh` through direct CLI, ZIP-backed
menu, and direct-disk menu routes. The headless tests establish the first
runtime pose, not full gameplay, physical audio or presentation parity.

2026-10-18 French DOS ZIP startup retest: the published arm64 binary passed
`test_dm1_v1_dos_fr_zip_cli_boot.sh` with the authentic repacked
`Dungeon-Master_DOS_FR_EUDATA.zip`. Direct CLI and M12 launch reached the
native IMG3 runtime and accepted a source-owned movement step. The original
RAR 2.0 wrapper remains unsupported; the repacked ZIP and extracted original
files are supported paths. SDL dummy output does not establish native display,
input-latency or audio parity.

2026-10-18 Amiga 3.6 startup retest: the published arm64 binary passed
`test_dm1_v1_amiga36_original_media_cli_boot.sh` against the authentic
`Dungeon-Master_Amiga_36.zip`. Direct CLI archive and discovered-directory
routes and the M12 handoff reached the first runtime pose. The test verified
the native C696 entrance zones, 64 two-pixel door steps and fifteen palette
steps. SDL dummy output does not establish original-emulator frame alignment,
native audio, full gameplay or display parity.

2026-10-18 Amiga 3.6 language startup: the original-media regression now also
starts the hash-verified French and German dungeon files through direct CLI
`--lang fr` / `--lang de`, M11 direct runtime handoff and the M12 menu. The
matching source-language graphics selection through G2004 was implemented
and checked against original records on 2026-10-19 (see the entry below).

2026-10-18 v3.0.386 original-media CLI/menu retest: `test_return_to_menu_rescans_dm1_csb_dm2_real_media.sh returns` passed the authentic DM1 PC, FM Towns, Atari ST and Amiga routes. The direct `--game dm1` route also exits after Return to Menu instead of reopening the launcher, and every tested return scan found DM1, CSB and DM2. `test_firestaff_cli_startup_diagnostics_real_media.sh` passed the FM Towns default-selection and original PC34/Towns title-cadence checks. These runs used the published arm64 binary with SDL dummy output; physical display, input latency and complete platform parity remain open.

2026-10-18 Apple IIGS startup retest: `test_firestaff_iigs_cli_real_media.sh`
passed for original G20E and G21E ProDOS media. Direct CLI reaches
`dm1-iigs-runtime` with the first world loaded and accepts the native keyboard
turn probe. M12 also reaches the same first-world handoff for each edition.
The original media archive hash is checked before and after. SDL dummy output
does not verify physical presentation; the title/entrance sequence and audible
DOC playback are still open.

2026-10-19 current-source Apple IIGS startup recheck: both
`firestaff_iigs_cli_real_media` and `m11_dm1_iigs_startup_real_media` passed
against the original G20E/G21E ProDOS media. Direct CLI and M12 startup covered
both editions; the native M11 input probe also stepped in the Hall. The source
archive hash remained unchanged. This confirms the existing first-world
handoff, not the unfinished IIGS intro, audible DOC playback or full campaign.

2026-10-20 PC34 I34E TITLE input ownership: ReDMCSB `ANIM.C:2113-2114`
checks `F0539_INPUT_Cconis` before allowing an interrupted frame, and PC34
`IO2.C:179-185` defines that call as keyboard-buffer presence. Firestaff now
ignores mouse clicks during the TITLE stream even on frames whose authentic
`BR` record permits a keyboard interrupt. The original-media
`dm1_v1_pc34_native_cli_boot` regression injects a click on the first frame,
asserts the 53-frame TITLE completes, and separately confirms an allowed
keyboard press still interrupts it. The complete PC34 CLI/M12/HoC input
matrix passed with the DOS retail ZIP. SDL dummy does not verify native Mac
mouse delivery or display parity.

2026-10-19 PC34 motion diagnostic retest:
`dm1_motion_present_diagnostics_real_media` passed against authentic DOS 3.4
media. On this host with SDL dummy output and `--debug-full-redraw`, the
20-second manual trace reached approximately 60 presented frames/s, 15–17%
CPU per core and 0.3–1.2 ms from completed source movement to Draw. The dummy
present call waited about 11–17 ms per frame; GPU use and physical scanout were
unavailable. ReDMCSB and Firestaff both bind movement to the source-controlled
tick/input loop. This does not explain the reported display lag on the user's
MacBook; native-display input-to-present timing and an original-executable
comparison remain open. No tick cadence change is justified by this evidence.

2026-10-19 Amiga 3.6 localized graphics: ReDMCSB `MEMORY.C:F0608` selects one
of ten G2004 source graphics by `G2000_Language`. The shared M11 asset loader
now applies the exact original English/French/German index table to both size
queries and loads after authentic A36 binding and before the first runtime
draw. The authentic A36 graphics test checks all ten source index mappings
and compares the seven bitmap records against their corresponding original
graphics for each language; the CLI test also checks the entrance record
remap during French/German startup. This closes the G2004 graphics-selection
gap, not translated text or visual parity.

2026-10-19 ReDMCSB DM1 timing-profile audit: `GAMELOOP.C:46-50` selects a
maximum count of 12 for the `MEDIA722` set, which includes PC34 (`I34E`/`I34M`)
and Amiga 3.6 (`A36M`). Amiga's `VBLANK.C:F0577` increments once per actual
PAL blank. Firestaff now configures A36M at 20 ms per blank and 12 blanks per
source tick, and its gameplay idle interval follows that 240 ms cadence (with
the existing speed multiplier applied). The focused cadence test checks the
239/240 ms boundary and speed scaling. PC34 remains a separate unresolved
path: `IO.C:F0782` adds `G2163_` to the wait count, `IO.C:3898` obtains that
increment from the PC IO driver callback, and `IBMIO.C:F8114` returns 3.
Its default IRQ path installs the callback from `IBMIO.C:F8117` and invokes
it from the timer handler while `G8028_` is zero, reaching the 12-count
threshold in four callbacks. PC34 now keeps this input-wait counter separate
from E0017's 20 ms display VBlank, adds three count units on each default
IBMIO BIOS/PIT callback, and gates the source game tick on the four callbacks.
The host's millisecond scheduler uses a nominal 55 ms callback (the source
period is 65,536 / 1,193,182 seconds, about 54.925 ms); the input-wait test
checks the 219/220 ms boundary and confirms independent 20 ms E0017 delivery.
The authentic PC34 first-monster harness also asserts that a direct M11
launch without a catalog hash receipt selects the PC34 timing profile.
This is a quantized source model, not a measured original-PC34 repeated-step
trace. Compare repeated-step traces against the original PC34 executable
before claiming movement-timing parity; the 60-FPS presentation diagnostic
does not measure game-tick rate.

2026-10-19 F0309/F0312 live capacity refresh: ReDMCSB `CHAMPION.C` F0312
calls F0309 while building every shield-strength contribution. Firestaff had
read the previous `maxLoad` cache in its M11 defender and orchestration paths;
it could therefore calculate with stale capacity after stamina, wounds,
strength or feet equipment changed. F0312 now derives capacity from the live
champion fields and authenticated feet icon, and M11 refreshes the cached
capacity at each completed DM1 source tick for every DM1 profile. ReDMCSB
`CHAMPION.C:F0306` also documents compiler-specific expression evaluation:
Megamax Atari and High-C FM Towns use the halved value in the second term;
PC34, Amiga 3.6 and IIGS use the original value there. Firestaff now selects
that formula by the active world profile in both the cache and F0312 paths.
The focused unit test checks both formula variants, and the original PC34 HoC
test changes the real champion's stamina and leg wound, verifies the live
F0312 result and post-tick cache, and retains natural first-monster movement,
damage and PUNCH XP checks. `DM1 READY` reports the selected F0306 operand
order, and the Amiga 3.6 original-media CLI matrix asserts the native profile
for its default, French and German starts. The original-media
`m11_dm1_source_f0306_real`
test also recruits an authentic Atari ST and FM Towns mirror champion, enters
the low-stamina branch, distinguishes the two F0306 formulas through F0312,
and verifies the idle-tick F0309 cache for both source profiles. IIGS runtime
formula coverage and authentic shield/throw scenarios remain open.

2026-10-15 offline-selection recovery: configured/selected path intent now
survives missing media and scanner recovery. The Settings path remains the
remembered preference; runtime access uses published scanner ownership.
Zero-ready, non-cancelled saved game-leaf scans may recover default media;
explicit selections and usable configured collections retain precedence.
Return-menu rescan retries reconnected directories, archives and virtual
locators by checking their outer container, without changing hash admission.
Actual OS volume unmount/reconnect and macOS privacy prompts remain integration
checks; task-owned filesystem absence/reconnect and original-media alias tests
cover the path/state contracts. Physical Retina and complete input latency
remain separate open work.

2026-10-15 startup scan feedback: deferred startup and return-menu scans now
finalize permission/no-data messages on the UI thread after completed work.
Pending, incomplete and cancelled scans do not publish dialogs. Authentic DM1
permission tests cover denial beside available media, restored access and
removing the last staged original-archive link. These use POSIX permission
bits; actual macOS privacy prompts remain a separate OS integration check.
Missing selected roots, archive paths and process-selected originals roots are
no longer recreated by no-data feedback. Only the built-in default root is
bootstrapped. The desktop CLI absence/default regression passes; actual OS
unmount/reconnect and mobile Documents paths remain separate integration checks.

2026-10-15 diagnostic hashing correction: lightweight trace/scriptwait metadata
and launch-scoped M12 host capture publication are implemented. Explicit full
capture requests still hash the current presented image. Capture proof is
cleared on launch/restart/return; dummy output cannot establish host proof.
Original-media tests preserve all RGBA bytes in five output sizes; a real
turn changes the explicit hash. Native Metal full-redraw measurement at
1920x1018 fell from about 90.5 percent to 31.7-32.1 percent of one CPU core,
with 62.5 rendered/presented fps and 4.14-4.21 ms average compose/present.
Physical Retina, GPU utilization and input-to-present latency remain open.

Movement stage diagnostics now identify completed source outcomes with a
per-session serial and optional performance-counter timestamp. --debug reports
source-outcome-to-Draw and successful Present-return timing for dequeued DM1
commands, with movement/turn/block flags. Fresh outcomes invalidate older draw
associations; retained-frame redraws do not duplicate the outcome report.
This timestamp is after the source/world effects, not at initial acceptance.

Full input latency remains open: retain one timestamp/identity through SDL
receipt, the pending host FIFO and actual source movement acceptance. Pointer
handling occurs inside m11_poll_menu_input before it returns. Do not equate
M11_GAME_INPUT_REDRAW with movement: inventory, cursor and resize also redraw.
Mark held samples and script dispatch separately from physical event receipt;
report blocked commands without attributing a later unrelated draw to them.
RecordPresentedFrame runs before Present and cannot prove host completion.
Successful Present return still does not establish physical scanout latency.

2026-10-15 HoC performance follow-up: precise host pacing reaches the
configured 62.5 full-redraw rate at 640x400 with original PC34 and dummy
output. Repeated-row reuse preserves every original-frame RGBA byte through
3840x2160. Before the diagnostic hashing correction above, native Cocoa
1920x1018 full-redraw CPU measured about 90.5 percent of one core. The applied renderer diagnostic confirms Metal and a 1x drawable
on this host; GPU utilization and physical Retina behavior remain unmeasured.
Measure remaining stage costs and received input, queue/accept, Draw and
successful Present-return timestamps. Existing dirty counters prove ordering
only. A GPU texture path must preserve capture dimensions and non-integer
sampling/hard edges. Ordinary V1 indexed HUD/TTF needs no high-resolution
RGBA overlay; the launcher's separate true-color text path must remain intact.

2026-10-15 secondary reference audit: ScummVM DM at
[`5eefba1a2cd412016e83a89eaae31376a95c9367`](https://github.com/scummvm/scummvm/tree/5eefba1a2cd412016e83a89eaae31376a95c9367/engines/dm)
is useful for Amiga 2.0 English and DOS 3.4 USA English comparisons;
its detector marks those editions as testing and Atari as unstable. It
provides no verification of our other edition owners. Follow-up checklist:

- Audit remaining material banks against `gfx.cpp:getGraphicIndex`
  (2026-2068): wall ornaments 121/259, floor ornaments 247/385 and door
  ornaments 303/441 are platform-specific bases. Verify against each
  owner's original metadata before changing a constant.
- Compare palette state transitions, including inventory return and darkness,
  with `gfx.cpp:drawViewport` (1952-2020): DOS VGA and Amiga palette switching
  are separate paths. Keep original program tables authoritative.
- Compare entrance background restoration with `dm.cpp:openEntranceDoors`
  (808-838). Its 31-step, four-pixel, delay(3) loop is a comparison case,
  not a universal timing rule for PC/Towns/A36. `DMEngine::delay` (242-248)
  approximates a vertical blank as 20 ms; do not replace original PC IRQ
  timing with this value.
- For the reported movement lag, compare input-to-compose ordering with
  `dm.cpp:gameloop` and `eventman.cpp:processCommandQueue/commandMoveParty`:
  accepted movement ends the input wait and the next loop composes the view.
  Native HiDPI/GPU latency still needs execution evidence.

Do not treat ScummVM screenshots as independent original-game proof. Its
DOS ornament route retains G0205 rather than native C696 for those draws,
its DOS portrait x88 differs from original C737's x96, and its shrink sampling
is not the source-verified PC Q6/early-native Q10 implementation. Preserve
our original-media oracles when comparing these paths. Detector MD5 values
cover a file prefix; they must not replace full-file authentication hashes.

2026-10-15 wall-ornament follow-up: PC34 native material selection and
C696 placement, plus early A20E/ST12 native bank/frame/palette routing,
pass independent original-data raster cases and the affected HoC replay.
Continue with native F20/A36 gameplay ornaments, early native door ornaments,
C127 backing for the other native owners and frame-aligned emulator comparisons.
These fixes do not close full viewport, native display or HiDPI verification.

2026-10-15 PC C127 follow-up: actual PC presentation now resolves its
native 48x43 backing through selected C696 without the former stretch or
D2 recolor. Retire the legacy shared front-mirror geometry/palette plan and
query API after other edition owners have their own verified adapters;
these compatibility tables are not authoritative PC presentation evidence.

2026-10-15 native-door audit: original ST graphic 558 matches the existing
G0196/G0207 mappings and both door palettes; the production native route
composes decorations before animation/cropping. No new decoder is justified
by that audit. Compare the Amiga metadata directly and broaden independent
decoration coverage before claiming all native door materials complete.

2026-10-15 F20 wall follow-up: native aliases, full-bitmap mirroring,
nine-wall C255 composition and JDM's y31 final C007 placement now pass
original-media pixel checks. Full Draw covers D0 and exposed D2L at the
authentic start and after one step, including both source program palettes.
Native viewport boundary and real mirror-edge clicks now pass; retain the
source F20 throw-zone audit separately. Keep other materials, inventory and frame-aligned
original-emulator comparisons open; this is not complete F20 viewport parity.

2026-10-15 early Amiga/Atari ornament follow-up: the lower-floor cyan/orange
rectangle is traced and corrected through bounded dungeon decompression
and native F0108 material routing. Original full-raster and actual-world
pixel checks pass. The same metadata fix restores wall/door ornament lists,
but door ornaments still require a native material source/pixel audit;
do not extend the floor result to full ornament or viewport parity.

2026-10-15 A36 C255 follow-up: all 30,464 original-media indexed pixels,
including outer and D0 walls, now pass an independent source-coordinate
oracle. Archive/directory CLI and M12 startup checks pass. Keep actual
gameplay viewport, audible output and original-emulator alignment separate
from this completed entrance-scene verification.

Completion scope: catalogue entries and authenticated files do not by
themselves prove complete platform support. Apple IIGS 2.0/2.1 reach the first
world through direct CLI and M12 start-menu launch using the original ProDOS
owners. The F0437 title and F0441 entrance are implemented and have
original-media startup coverage; their hardware visual parity, audible DOC
playback, and complete gameplay remain open. The tested startup routes do not
establish visual parity.
Sharp X68000 and SNES media archive names also exist locally; their content
and native runtime/startup gaps still need investigation. Do not infer playable
campaign support from file intake or claim all-platform support from this
bounded route.
PC-9821 support remains excluded by user instruction. Native Windows/Linux
and a physically active HiDPI display require separate execution evidence.

2026-10-15 PC34 near walls: source D0L/D0R callbacks and the unrelated
inventory poison-label fallback clear are corrected. Original full Draw
checks at (1,3,S) and after one real forward step verify both native wall
rectangles, source parity, complete VGA bank ownership and RGB palette.
Retain the first-view viewport follow-up: image0004's emulator pose is still
unproven. The exposed D2L discrepancy was traced to a native-PC guard excluding the
real catalogue route; both real startup routes now have original full Draw
coverage. The updated CLI start matches all 30,464 viewport RGB pixels in
image0004, but its emulator pose is still unproven. Keep actual original
pose and movement comparisons open; image equality alone is insufficient. Add
actual A36 D0 gameplay checks before extending this execution claim to
that edition. F20 HoC D0/D2L checks now pass as described above; remaining
materials still require verification. A20E/Atari passes do not establish full parity.

2026-10-15 A36 package ownership: desktop READY/preparation now require
same-owner authenticated graphics, VDEO.FTL and DUNGEON.DAT. Original bytes
for all three dungeon languages pass the explicit DUNGEON.DAT role; missing
or wrong drivers, another owner's driver and missing default files beside
DungeonF/G.dat fail admission. Implement and verify native language selection
from FILENAME.C (Dungeon~.dat) before admitting French/German-only filenames.
This package gate does not establish language routing or full visual parity.

2026-10-15 A36M entrance: the dedicated path now authenticates C696 and
same-owner VDEO.FTL, resolves the original door/viewport/transfer/button
zones, renders F0797's authored C255 scene, and uses the driver's fifteen
palette steps. Actual source widths and G2349=2 produce 64 opening frames,
not the previously assumed A20 count of 31. Original-pixel checks cover the
visible native C255 wall/ceiling/floor strips and all 65 closed/opening
pages. CLI archive, CLI directory and M12 captures agree at closed, first,
middle and final frames, with exact RGB4 channels. This does not establish
frame-aligned original-emulator parity, native audible output, or complete
runtime viewport/palette parity. Credits and Resume still need dedicated
interactive end-to-end evidence beyond the retained source control flow.

2026-10-15 native doors/stairs: A20E retail and Atari ST 1.2 now have 484
original-pixel material cases each for native stair/frame/door routing and
state clipping. The raw-square door-facing fix is shared across DM1; actual
PC34/A20E/ST12 original starts verify the differing square/animation axes.
A20E/ST12 command replays also reach the real stair view and operate the
button door after walking the original Hall. Extend execution coverage to
other catalogue editions and original-emulator pose comparisons. The cyan
rectangle in the stair capture was a floor item using the PC graphics bank,
not a champion portrait; the native F0115 correction now has original-pixel
and real Hall-walk coverage on A20E/ST12. Positive F0142 thrown-object
aspects now have native G0209/G0218/Y47 original-pixel coverage and real
champion-recruitment/waterskin-pickup/throw replays on both originals.
Native G0210 projectile selection and MEDIA720 PC34 kinetic-energy scaling
now reach the M11 viewport; unit coverage checks depth, maximum energy,
non-kinetic aspects and the two-unit scale floor. Original-media and
frame-aligned emulator comparison remain open. The actual A20E cast capture
still shows a separate cyan/orange rectangle over the
lower floor outside the corrected projectile: identify its owning draw
receipt before changing its material route. Atari's corresponding cast
capture does not show that rectangle. Complete native viewport parity
remains open.

2026-10-15 early Amiga/Atari runtime layers: original A20E background,
demo/Atari 1.2 native arrows, turn-button click strips and eleven MEDIA009
wall positions now have complete original-pixel regressions. Actual demo
and Atari dungeon captures show these layers. The bounded host cache
capability models native allocation ownership, not original hardware heap
accounting. Native A20E/ST12 door/stair material progress is recorded above;
verify other editions, remaining ornament routes, HUD interactions,
frame-aligned original captures and native audio. Early
Amiga base RGB4/copper-strip presentation is now original-data verified;
A36 external-driver bands and F0093 creature palette replacements remain
open. These targeted fixes do not complete all DM1 support.

2026-10-15 PC34 viewport followup: the specific D2 side-wall geometry and
fresh-key input delay have original-data/source evidence. These fixes do not
establish full viewport parity at every map/pose. The user clarified that
remaining wall artifacts and delayed wall presentation appear immediately
on entering the Hall of Champions, not only in distant D2 visibility. Keep
this first-view issue open and compare an authenticated matching original
pose; the earlier image0004 original capture has no proven map tuple. The
latest original-emulator capture attempt was blocked by active user input
and provides no new parity evidence. Debug performance: source redraws and compose costs are now counted, with an
original-media dummy SDL regression. A native M4/Cocoa PC34 initial-Hall
run reaches 60 source-draw/present FPS at density 1. HiDPI, other scenes and
platforms still require coverage; GPU utilization remains unavailable.

2026-10-15 repeated loose graphics: complete same-parent ownership is now
verified with original Amiga demo, Atari 1.2 English and PC34 English media,
including explicit orphan rejection beside a canonical original demo ZIP.
PC34 renamed original dungeon compatibility remains supported within the
selected graphics directory; duplicate aliases and unrelated subdirectories
are rejected. Other Atari/Amiga retail editions reuse existing catalog and
startup constraints but still need independent complete/orphan original-media
matrices. Amiga 3.6 and PC34 multilingual startup ownership need separate
source review. Detailed inventory rejection diagnostics and shared Amiga
startup metadata deduplication remain followups; no visual or audio parity
completion is claimed.

2026-10-15 PC34 loose startup: canonical and lowercase DATA/program spellings
now retain authenticated native TITLE and SELECTOR through CLI and M12,
including explicit graphics-file selection. Original-media HFSX tests reject
invalid/ambiguous local companions and unrelated parent fallback. Additional
retail editions, native Windows/Linux and display/audio parity remain open.

2026-12-04 PC34 ownership recheck against the original DOS ZIP found that the
invalid-native-dungeon guard had regressed to “missing,” allowing a renamed
valid world to bypass a present but wrong `DUNGEON.DAT`. The runtime now treats
that native-name/hash conflict as terminal while retaining renamed-world
support when the native name is absent. The focused conflict test and full
original-media CLI/menu startup matrix pass. Other PC34 runtime/gameplay
parity and platform matrices remain separate work.

2026-10-15 loose-file startup: the authentic Amiga demo now passes CLI and
M12 using the same original bytes as its ZIP regression. The old scanner-to-
runtime failure is fixed, including the exact graphics filename handoff.
The original demo now also passes mixed-case Swoosh lookup and ambiguous
Swoosh/swoosh rejection on a case-sensitive HFSX volume. Original A22G retail
GRAPHICS.DAT/Dungeon.dat/DM/Swoosh also reaches source startup and runtime.
Original Atari 1.2 now passes unique upper/lower dungeon names via CLI and
lowercase via M12, rejecting ambiguity. The same original Atari files now
also pass unscoped M12 AUTO through the complete source title/entrance and
continued first-Hall runtime; the former handoff-only smoke remains separate.
The earlier two-second launch failure is not attributed to a specific cause.
Renamed loose graphics now pass the
original demo directory/file CLI and M12 matrix; original A22G also passes
selected-file M12 with renamed graphics. Other retail editions, filename
extensions/layouts and native Windows/Linux still need coverage. These checks
do not establish display/audio parity.

2026-10-15 I34E archive selector routing is verified for uppercase ZIP names
and wrapper directories through CLI and M12. Lookup uses the admitted graphics
member and retains its container/prefix. The original-media regression requires
selector completion as well as runtime, preventing another silent skip.

2026-10-15 FM Towns wall routing: the current implementation now selects
native F20 wall graphics and layout-696 crops for front and side wall host
handoffs, rather than stretching the LCR compounds to PC34 dimensions.
The route/crop and title unit checks pass and the application builds.
The complete authentic FM Towns archive CLI/menu, EDM/JDM startup, input
matrices and Hall-of-Champions handoff regression passed.
An original-media 720-frame boot reaches a loaded level and a nonblank
presented viewport (700,000 nonblack pixels, five colours). Runtime pixel comparisons
and remaining zone-blit routes are still open; this is not a parity claim.

2026-10-15 PC34 nested-ZIP I34E title fix: when starting from the authentic
`Dungeon-Master_DOS_EN.zip`, Firestaff found `GRAPHICS.DAT` under
`dungeon-master/dmaster/DATA` but looked for `TITLE` only at the archive root.
It therefore skipped the original I34E title animation. Runtime now derives
the sibling `dungeon-master/dmaster/TITLE` member from the authenticated
graphics path. The real ZIP run loaded the 12,002-byte original and presented
53 frames/265 source VBlanks in 3,786 ms; the nested-ZIP regression passed.
This closes the title-file lookup gap for this archive layout, not full
cross-platform intro or viewport parity.

2026-10-15 PC entrance-door source-offset correction: ReDMCSB
`ENTRANCE.C:790-824` prepares left-door C002 frames with 4/8/12-pixel
source shifts before `F0438` adds its frame offset; the prepared right-door
C003 frame shift cancels `F0438`'s source offset. Firestaff samples raw C002/
C003, so its prior left/right offsets produced the wrong moving door strips.
`ENTRANCE_Compat_GetDoorAnimationStep` now maps the raw left source to
`4 * animationStep` and the right source to zero. The focused composite
regression passed and checks the step-5 offsets. This fixes the identified
asset-coordinate mismatch; it does not establish native display cadence,
physical-window smoothness, or full title/entrance parity.

2026-10-19 DM1 PC movement/input follow-up: the authentic PC34 CLI regression
now runs two HoC recruits through SDL_PushEvent and the ordinary main-loop
event pump. `--debug` records `(80,3)` switching active champion 0→1 and
`(10,3)` switching 1→0 after source-space mapping; the current-source test
passes against the installed original PC34 ZIP. The selector's synchronous
Enter wait uses its existing test hook, while every subsequent key and mouse
input traverses the production SDL queue. This closes automated event-loop
coverage, not physical M5 Retina input/display verification. The DM1 V1 main
loop intentionally advances the source world at the original 200 ms tick
(five ticks per second); this is not evidence of movement interpolation or
scanout latency. Profile a real accepted movement on the target PC before
changing the source-owned viewport cadence. Viewport wall raster and motion
parity against DOSBox-X remain incomplete.

The I34E direct `--game dm1 --platform pc` route now stops at the closed
selector until Enter/E or a click on its original Enter hitbox; M12 New Game
remains the explicit Enter action. Its door animation already advances one
source VGA retrace per four-pixel step. On a 60 Hz display the 32 frames take
about 0.53 s, while the modeled 70 Hz PC source takes 0.46 s. Do not add
presentation frames without a new original comparison. Verify the native
mouse hitbox and first dungeon frame against a same-pose PC34 capture. If the
reported fast animation is a different door, identify that route separately.

2026-10-15 PC34 first-view comparison: the authentic `DM.EXE` and `DATA`
files from the user's English PC34 ZIP were run in DOSBox-X and compared with
Firestaff direct launch using the same archive. Both captured C007 pages are
320x200; 57,911 of 64,000 pixels match exactly, including the palette and main
corridor geometry. The original executable did not emit its map tuple, so
same-position parity is not established; the remaining differences lie around
C007 wall/floor edges. This startup-view sample does not establish full
gameplay viewport parity. The user's saved `display_brightness = 50` scales
presented RGB channels to one half; repeating with an isolated default profile
at 100 produces the same RGB palette values as the original capture. Thus the
dark colors in the saved-profile run come from its display-brightness setting,
not a PC34 palette-table mismatch. No user settings were changed, and original
media/captures remain untracked.

2026-10-15 FM Towns C255 entrance raster correction: the authenticated F20
source crops were being composed into the same framebuffer that the PC34
geometry-order pass subsequently drew over using its inert zero page. The
geometry walk now renders into a separate private buffer, preserving the real
FM Towns crop composition for presentation. The regression test requires
nonzero source pixels to survive that pass. The targeted viewport test passes,
and an authentic FM Towns `--boot-probe --debug` run reached `dm1-runtime`
with the expected DATA/GRAPHICS.DAT hash and a valid C255 receipt
(`requested=loaded=0x0000c433`, no missing records, viewport hash
`0x4fa3b1e8`, distinct from an all-zero raster). This proves the source-backed
entrance raster is populated; FM Towns viewport image parity still requires a
frame-aligned comparison against the original. No game data or captures are
tracked.

2026-10-15 FM Towns viewport capture test audit: the opt-in visual smoke test
captured an ordinary five-second launch, so its BMP could still show the
launcher scanning at 0% and pass by counting pixels across the whole screen.
It now captures a frame only after the authentic boot probe reports
`phase=dm1-runtime`, `startupActive=0`, `levelLoaded=1`, and the expected
FM Towns asset hash. The pixel check is restricted to the source viewport
rectangle `(0,33,224,136)` from ReDMCSB `COORD.C`/`DEFS.H`. This proves that the
runtime viewport is populated with rendered F20 scenery; it is a smoke check,
not a pixel-parity result. The full authentic FM Towns CLI/menu regression
with this opt-in check is running on original data. No game media or captures
are tracked.

2026-10-15 I34E TITLE palette audit: ReDMCSB `ANIM.C F8292_` dispatches to
VGA `VIDEODRV.C F8230`, which stores each source PL channel as
`(channel << 2) + 3` in the DAC6 palette. Firestaff had passed source channel
bytes to its RGB6 renderer; the first correction added the shift but omitted
the VGA offset. The bounded TITLE parser now validates 4-bit channels and
applies the complete VGA conversion. The authentic PC34 TITLE parser test and
native PC34 CLI startup passed against the original archive, including the
complete title and selector handoff. Title pixel parity still needs a
frame-aligned reference capture; cadence, entrance smoothness, and PC34/FM
Towns runtime viewport parity remain open. No game data or captures are added
to Git.

2026-10-14 parity investigation using authentic DM1 media and ReDMCSB source:
the FM Towns F20 title scaler is now ported from `BLTSHRNK.C` F0129/F0720
(6-bit fixed-point steps, centre-sampled source pixels). The expanded 18-size
pixel recurrence test passes on the Mac mini M4. Installed original
`DATA/GRAPHICS.DAT` records 75/76 were manually verified as 224x70 floor and
224x29 ceiling; M11 had mirrored the Towns floor using PC34's 97-row rectangle
beginning at row 39. The viewport now queries the loaded Towns graphic
dimensions, checks the selected bitmap against its flip-buffer capacity, and
copies back only the flipped source height. The native Xcode-configured
`firestaff` target build and the targeted viewport source-lock test pass. An
original FM Towns runtime frame comparison is still required before visual
parity can be marked complete. The I34E startup audit also confirms its DOS
parent runs ANIM/TITLE and SELECTOR before FIRES. Firestaff's authentic I34E
title/selector Enter path has since been implemented and is covered by
`dm1_v1_pc34_native_cli_boot` (see the records below); the earlier C001/F0441
gap statement is historical. Interactive legacy selector choices and the
first-runtime viewport comparison remain open. Neither investigation has
established full cross-platform visual parity yet.

2026-10-14 startup interruption: closing the host window during the source
SWSH prelude previously looked like a corrupt launch, although the same event
after the title was already handled as a clean exit. M11 now carries the
prelude's quit result through the DM1 selected-launch transaction and exits
without opening TITLE or Entrance. Authentic PC 3.4 and Amiga 2.0 regressions
inject a close after the first SWSH frame and check that runtime never starts;
their existing title-close checks remain in place. These SDL dummy-driver
checks verify interruption handling and source order, not native window event
delivery or visual parity.

2026-10-14 FM Towns title interruption fix on the Mac mini M4: closing the
host window after the first authentic EDM title frame previously returned
the same truthy result as a completed title. The caller then continued into
Entrance and reported launch failure. The title helper now returns the
explicit quit command for close/escape events, and the caller follows the
same clean application-exit path as the Atari title route. Quit checks now
cover VBlank waits and the final MASTER hold as well as the zoom loop. The
authentic `dm1_v1_fmtowns_archive_cli_boot` regression passed in 279.14
seconds with original English/Japanese FM Towns media; its injected M12 quit
asserts `launchedEver=1`, `active=0`, no launch-failed trace, and no Entrance
frames. This SDL dummy-video/audio test verifies the launcher control flow,
not native Cocoa close delivery or display parity.

The same close-during-title contract now covers the authentic Amiga v2.0
F0437 C001 zoom. A M12 launch closed after its first rendered zoom frame used
the supplied ZIP → ZIP → ADF preservation image; the regression passed in
`dm1_v1_amiga_v20_archive_cli_boot` and asserted a clean process exit with no
F0441 Entrance frames or launch-failed message. The SDL dummy-video/audio
route verifies cancellation and handoff cleanup, not native window events or
visual parity on Amiga hardware.

2026-10-14 issue #13 mixed-media reproduction on the Mac mini M4: the current
main build scanned the full staged DM1 data root, including FM Towns, PC EN/FR,
Atari ST and Amiga editions. With `--game dm1 --platform pc`, it selected the
PC 3.4 English graphics from `dos_extract` and loaded that edition's matching
`DUNGEON.DAT`; the boot receipt reported `phase=dm1-runtime` and
`levelLoaded=1`. This does not reproduce the reporter's Linux v3.0.380 failure
or prove a release fix. Issue #13 remains closed; the reporter explicitly
asked not to reopen it. The French DOS ZIP menu regression also passed after
its scripted Enter presses were spaced across startup frames (45.04 seconds).
The PC34 CLI regression now also stages the authentic loose release under
`~/.firestaff/data/dm1/dos_extract` beside the original sibling ZIPs, then
starts with `--game dm1 --platform pc` and no `--data-dir`. It passed in
373.10 seconds and asserted the selected PC 3.4 `GRAPHICS.DAT`, matching
`DUNGEON.DAT`, PC handoff, and loaded runtime. This guards the mixed-media
discovery route but still does not reproduce the reporter's Linux release.

2026-10-14 current-main runtime retest on the Mac mini M4:
`dm1_v1_pc34_native_cli_boot` passed in 356.45 seconds using authentic PC 3.4
media. It confirmed direct `--game dm1`, clean-config AUTO/start-menu launch,
and runtime handoff when the optional SWSH logo is absent. The same run passed
the C001 title, C004 Entrance animation, Hall route and scripted input checks.
GitHub issue #13 remains closed; its latest reporter comment compares
3.0.361 with 3.0.362 and later, while this test covers current main. No
released build containing the optional-SWSH fix has been verified by the
reporter. This SDL dummy-video/audio run does not replace a native Linux run.

2026-10-14 issue #13 version comparison: ran the published Linux x86_64
AppImages for 3.0.361, 3.0.362 and 3.0.380 in an x86_64 container under QEMU
on the local ARM64 Mac mini M4. The authentic PC 3.4 English GRAPHICS.DAT and
DUNGEON.DAT pair starts on 3.0.361, but 3.0.362 and 3.0.380 reject the same
pair when the separate `SWOOSH` file is absent. All versions reach runtime
when the original `SWOOSH` is present. ReDMCSB `APPA.C:51-68` ignores the
`FTL_SWSH` load result and continues to `FTL_ANIM`; therefore the English
PC 3.4 logo is optional. Commit `25fec5d7c` began treating a missing logo as a
failed launch, and `e7119f2ed` later also hid PC 3.4 English from the catalogue
when it was absent. Firestaff now admits the authenticated English graphics
and proceeds to the real dungeon while logging the skipped logo. The same M4
boot probe with only the authentic graphics/dungeon pair reached
`phase=dm1-runtime` and `levelLoaded=1`. The full
`dm1_v1_pc34_native_cli_boot` CTest passes on the Mac mini M4 with the original
retail archive (359.57 seconds), including the loose-file, missing-SWOOSH,
title, Entrance, Hall and input routes.
This reproduces the release failure under x86_64 emulation; it does not replace
a native Linux run on the reporter's machine. The issue status has not changed.

2026-10-14 chest-close evidence audit: ReDMCSB `CHEST.C`
`F0334_INVENTORY_CloseChest` (lines 79–132) clears `G0426` and rebuilds the
container chain from the eight visible `G0425` entries; the `CHANGE8_09_FIX`
media branch also clears consumed `G0425` entries. The existing
`firestaff_dm1_v1_chest_action_hand_close_runtime_probe` loads the selected
DM1 runtime and original graphics, then calls `seed_records` to replace
container 0, junk 0 and the champion hand with a constructed chest/item before
exercising the pointer route. It verifies source-pixel rendering and command
dispatch, but it does not verify closing an actual original-dungeon container
or edition-specific Thing ownership. Keep chest shutdown across authentic
editions open until a real loaded container is opened, mutated, closed and
checked through the normal M11 loop.

2026-10-14 native Cocoa retest on the Mac mini M4 with authenticated FM Towns
media: bare `--game dm1 --debug` selected FM Towns under AUTO and completed all
20 title frames. The title trace used PRESENTS, DUNGEON+MASTER, then MASTER;
frame 19 appeared at 423 ms and the complete title transaction took 1,641 ms,
including the configured 1,200 ms readability hold. A separate native
`--platform fm-towns` run accepted Return, presented all 31 entrance-door
frames at 16–18 ms intervals, and reached the first runtime frame at map 0,
party `(1,3)`, direction 2. Cocoa reported 1900×998 and 1920×1018
window/drawable pairs across the two runs, so this does not verify Retina
HiDPI output. The palette phase and frame cadence match the source in this M4
run, but a timing trace alone does not rule out perceived judder or verify the
exact release the user tested. The reported visual issue remains open pending
frame-by-frame evidence from that route.

The same native M4 build also completed `--game dm1 --platform pc --debug`
using the authentic PC 3.4 loose `GRAPHICS.DAT` and matching `DUNGEON.DAT`
under the installed `dos_extract` tree. It completed all 23 C001 title steps
in 4,045 ms and reached the first runtime frame. This verifies that this M4
data layout does not reproduce issue #13; it does not reproduce the reporter's
Linux host or close that issue's reported failure.

2026-10-14 PC 3.4 title timing diagnostics: `--debug` now emits all 23
source-owned C001 title events with requested and observed waits, presentation
time, total elapsed time and fast-forward state. The authentic PC 3.4 M12
CLI/start-menu regression passed on the Mac mini M4; its normal title route
measured 4,036 ms, with a maximum measured SDL present call of 3 ms and no
fast-forward. This confirms the tested host did not race through the source
waits. It does not verify Cocoa/Retina presentation on the MacBook Pro M5 or
compare the complete title frame and palette against an original capture.

2026-10-14 I34E startup link audit: ReDMCSB's `Toolchains/IBM PC/Source/I34E.LNK`
contains 36 objects and ends with `STARTUP2.OBJ`; it contains neither a title
nor an entrance object. In `STARTUP2.C`, the F0437 call is guarded by
`MEDIA274`, which excludes I34E, and F0441 is guarded by `MEDIA279`, also
excluding I34E. The I34E-specific `MEDIA707` branch calls F0435 directly and
ends the program if loading fails. `ENTRANCE.C:1280-1281` includes `TITLE.C`
only for `MEDIA514`, which also excludes I34E. At the time of this audit,
Firestaff still played its PC34 C001 title and C004/door animation through the
generic DM1 handoff. The authenticated I34E direct-launch route has since been
implemented as described below. Retain F0437/F0441 only on editions whose
startup source calls them. The previously logged PC34 title/entrance captures
remain useful Firestaff runtime evidence, not evidence that the original I34E
startup shows those sequences.

2026-10-14 fresh Mac mini M4 startup rerun against original media:
`dm1_v1_pc34_native_cli_boot` and `dm1_macos_real_data_boot` passed 2/2.
The PC 3.4 route completed its CLI, menu, Hall of Champions and input coverage
in 355.13 seconds; the Mac-specific authenticated media probe passed in 4.15
seconds. The runtime binary was built from `67b4731ca`; `6dd486e3e` adds only
documentation. Dummy-video coverage does not verify a physical Retina window,
native input or visual parity.

2026-10-14 Mac mini M4 HiDPI input regression: the current build passed
`m11_display_aspect_present_rect` and
`dm1_v1_hidpi_entrance_command_scale_gate_pc34_compat`. These checks exercise
Retina 2x and mixed logical/drawable dimensions, scaled presentation edges,
and the DM1 Entrance command hit regions against drawable-space input. They
verify the coordinate transform and source hit gate with controlled geometry;
the Mac mini's live drawable is not 2x, so physical Retina input remains open.

2026-10-14 native Apple M4 profiling with the authenticated Amiga v2.0
`DMGAMEG.DAT` save measured two ordinary gameplay windows and two forced
full-redraw windows. Without `--debug-full-redraw`, the main loop ran at
56.5–57.2 loops/s against its 62.5 target, while source-tick gameplay
rendering was 4.99–5.00 frames/s at about five game ticks/s. Process CPU was
12.4–13.6% of one core; frame compose/present averaged 21.12–23.57 ms and
peaked at 28.41–28.74 ms. With `--debug-full-redraw`, the renderer sustained
61.03–61.11 presented frames/s, 61.0–61.1 loops/s, zero over-budget loops,
and 16.28 ms average compose/present at 102% of one core. GPU utilization is
unavailable from the current SDL diagnostics. The Cocoa window and drawable
were both 1900x998, so this run does not verify a Retina 2x drawable. The
ordinary-mode cadence matches ReDMCSB `GAMELOOP.C`
`F0002_MAIN_GameLoop_CPSDF`, which draws the dungeon once per game-loop turn
and waits for input across up to 10 VBlanks; `VBLANK.C`
`F0577_VerticalBlank_Handler_CPSDF` advances that counter at display refresh.
Thus the five rendered frames per second follow the original Amiga loop's
cadence, while `--debug-full-redraw` measures host presentation capacity rather
than the game's intended update cadence. This does not by itself rule out
delayed input or animation regressions. The
authentic Hall of Champions startup route then produced three stable full-
redraw windows at 60.23–60.29 frames/s and 64.9–65.2% of one core. Its first
window included synchronous startup and Entrance time, falsely reporting a
multi-second main-loop stall. Debug performance windows now reset after a
successful menu launch so active-game timings exclude that synchronous work.
The native mouse-driven Hall interaction remains unverified.

2026-10-14 M4 real-media startup retest: `scripts/test_dm1_macos_real_data_boot.sh`
passed the authenticated PC and FM Towns CLI boot probes on the locally built
binary. It uses SDL dummy video, so this proves the source/runtime handoff, not
native window presentation, input or audio.

2026-10-14 Mac mini M4 PC-34 full regression:
`test_dm1_v1_pc34_native_cli_boot.sh`
passed with the original DOS English archive. The suite exercised default-root
discovery, `--game dm1`, M12 launch, the full Hall of Champions input route and
the complete keyboard/mouse input matrix. Authentic C001 first/mid/full zoom
frames and C004 closed/first-door frames were all captured and differed as
expected; Original and Modern presentation checks and the full-redraw debug
probe also passed. The test's default-root launch budget is now 30 seconds so
media scanning and the source-owned SWSH/title sequence can finish before its
runtime receipt is checked; a separate first-frame menu probe now allows 10
seconds for that same synchronous startup.

2026-10-13 current `c880f066a` M4 retest: the authentic Amiga v2.0 English
ZIP -> ZIP -> ADF CLI/menu route passed, including save resume, all 18 ordered
F0437 zoom presents, five palette fades, the 50 Hz source deadlines, all 31
F0441 door frames and first runtime movement. The title took 1,780 ms; door
intervals were 40-42 ms. The authentic FM Towns ZIP CLI/menu test also passed
for English and Japanese, including platform default selection without
`--platform`, 20 ordered title frames, the 1,200 ms MASTER hold, the entrance
cadence, JDM menu selection and the movement matrix. A separate native Cocoa
`--game dm1` run without `--platform` selected FM Towns and presented all 20
source title frames with PRESENTS, DUNGEON+MASTER and MASTER palette phases;
the source title completed in 1,661 ms with the 1,200 ms hold. Cocoa reported
a 1,920x1,018 window and drawable. The native run stopped at the interactive
entrance and does not verify native input, full Retina scaling or pixel parity.

2026-10-13 Amiga A20 F0437 source-wait follow-up on the Mac mini M4:
ReDMCSB `TITLE.C F0437` waits one VBlank and then PAL beam line 152 before its
first zoom blit; after the 25-VBlank title hold it waits at viewport bottom
before the MASTER blit and again before the final palette fade. Firestaff now
models those source waits, schedules the first zoom at the PAL line-152 phase,
and keeps each subsequent zoom deadline 20 ms apart. `--debug` records all 18
source deadlines and host-present intervals. The authentic-media Amiga v2.0
English CLI/menu regression asserts all 18 ordered presents and their cadence;
Amiga v2.0 English, French and German plus English v2.1/v2.2 archive startup
regressions pass on the M4. These use SDL dummy video and model the source beam
phase; physical beam timing, native 60 Hz frame delivery, HiDPI and pixel
parity remain unverified.

2026-10-13 Amiga A20 title pacing on the Mac mini M4: ReDMCSB
`PALETTE.C F0436` (`MEDIA433`) waits for VBlank between its eight palette
steps, and `TITLE.C F0437` gates each zoom blit on the source frame. Firestaff
previously waited 20 ms after presenting each fade or zoom frame, which added
the host renderer's VSync wait to the source interval. These events now use
absolute 20 ms deadlines, so a completed host presentation counts toward the
50 Hz interval. The authentic nested ZIP → ADF Amiga v2.0 startup test passes
on the M4 and now requires all five palette fades, a 150 ms final fade and at
least 1,600 ms for the complete title. Its M4 SDL dummy-video run measured
367 ms for the zoom, 501 ms for the hold, 168 ms for the final fade, and
1,721 ms total; all 30 Amiga entrance-door frame intervals measured 40–44 ms.
An authentic-media native Cocoa run on the Mac mini M4 then completed all five
fades in 1,698 ms: 366 ms zoom, 500 ms hold and 166 ms final fade. Cocoa
reported a 1,900x998 window and drawable on a 1,920x1,080 desktop capture, so
this run does not verify HiDPI scaling or pixel parity. The dummy-video timing
and native run also do not prove beam-line 152 timing; those M4 presentation
checks remain open.

2026-10-13 Amiga A20 F0437 source audit: ReDMCSB `TITLE.C` compiles the
`MEDIA009`, `MEDIA137` and `MEDIA413` branches for A20. The source performs five
palette fades (lines 114, 132, 173, 199 and 249), including a dark-blue fade
and screen clear after PRESENTS before the title zoom. The prior three-fade
implementation incorrectly skipped that source transition and retained
PRESENTS under the zoom. Firestaff now carries the authentic final SWSH palette
and indexed image into F0437, then restores the five-fade order and clears.
The authentic Mac mini M4 M12 CLI regressions pass for Amiga v2.0 English,
French and German media, plus English v2.1 and v2.2 media. The v2.0 English
regression requires five fades and at least 1,320 ms of title timing. Native
frame-by-frame visual parity remains open.

The earlier three-fade timing baseline (source commit `678a2d1e8`, then
`4db596e1e`) measured 552 ms for the 18-step zoom, 500 ms for `Delay(25L)`,
237 ms for the final fade and 1,943 ms overall. Those measurements confirm the
implemented waits only; the source audit above shows that the 3-fade sequence
was incomplete and those measurements do not verify A20 fidelity.

2026-10-13 Amiga F0441 door cadence correction on the Mac mini M4: ReDMCSB
`ENTRANCE.C F0441:233-236` waits two VBlanks after each door blit. Firestaff's
Amiga route had a zero-millisecond delay for those 31 door steps. It now targets
the source's 40 ms interval, accounts for time spent presenting the frame, and
reports each interval under `--debug`. The authentic Amiga v2.0 CLI/menu test
passes with all 31 ordered frames at 40-43 ms and reaches the first runtime
frame. This test uses SDL's dummy video driver, so native M4 door-frame delivery
and visual parity remain unverified.

2026-10-13 current-main retest on the Mac mini M4, source commit `e7119f2ed`:
the authentic PC 3.4 CLI/start-menu regression passed. In addition, a native
Cocoa run using the original English FM Towns archive presented the title
zoom through frame 10/20 with the corrected `DUNGEON+MASTER` palette; the
native window/drawable were 1900x998. This single captured frame confirms the
current palette presentation, not HiDPI scaling or complete physical-display
parity. SDL-dummy startup routes do not verify physical input or audible
output.

2026-10-13 local startup matrix on the Mac mini M4 host, source commit
`22bc77676`: the locally built binary passed authentic DOS English, Atari ST
v1.2, Amiga HD and FM Towns CLI/start-menu regressions
(`dm1_v1_dos_en_archive_cli_boot`, `dm1_v1_atari_st_archive_cli_boot`,
`dm1_v1_amiga_hd_archive_cli_boot`, `dm1_v1_fmtowns_archive_cli_boot`). The
FM Towns test also exercised its 720-frame intro/input route. GitHub Actions
run `38352901234` passed all jobs on Ubuntu, macOS and Windows. These local
routes used SDL's dummy video/audio drivers; they do not verify the M4's native
Retina window, physical input, audio output or visual parity.

2026-10-13 extended original-media archive matrix on the Mac mini M4, source
commit `458bf820e`: six CTest routes passed: PC 3.4 direct and nested ZIP
layouts, Atari ST 1.1/1.0b/1.0a preservation archives, and Amiga v2.0. Both
PC 3.4 routes exercised the long native-menu/input and presentation contract;
the Atari and Amiga routes reached their first runtime handoffs. All used SDL
dummy video/audio and do not establish native-window parity or audible output.

2026-10-13 UAE-1ADF intake: `firestaff_amiga_adf_visit_ofs_files` now reads
bounded UAE-1ADF tables, standard 11-sector OFS tracks and raw MFM tracks via
the shared MFM scanner. Its sector-presence map rejects duplicate sectors and
never turns the absent A22G sector into a zero-filled filesystem block; file
headers, extensions and data pointers must resolve to present sectors. The new
`test_firestaff_amiga_uae1adf_real_media` CTest reads the original A22G member
directly from the supplied solid 7z and verifies all 12 root files plus the
original hashes and sizes for `GRAPHICS.DAT`, `Dungeon.dat`, `dm` and `swoosh`.
It passes on the Mac mini M4. A byte-preserving ZIP transport probe recognizes
the shared German graphics/dungeon files as `amiga20-de`, then fails its
runtime handoff because the disk's `swoosh` is the French A20F hash rather than
the German A20G hash. This probe established safe source-file recovery and
kept the edition-authentication gate intact; a later exact A22G startup profile
and its direct-CLI/menu routes are verified in the 2026-10-20 entry above. The
in-process 7z scanner examines nested Amiga ADF members and retains
`archive::disk::file` provenance. Discovery from the complete mixed
preservation archive alone still does not select a unique playable disk.

2026-10-12 FTL decompression bounds: ReDMCSB `DECOMPDU.C`
`F0455_FLOPPY_DecompressDungeon` establishes the MSB-first token grammar for
the shared dungeon stream. The bounded reader now rejects truncated prefixes,
indices and literals instead of manufacturing zero bits after EOF. The new
`dungeon_decompressor_ftl_bounds` check passes, and the authentic Amiga 2.0
French dungeon/world startup regression passes with the change. This validates
one shared data-decoding boundary; it does not close the remaining gameplay,
platform or viewport work below.

2026-10-12 debug performance telemetry: `--debug` now enables the existing
in-game FPS overlay and emits five-second measurements for process CPU time,
configured loop target, actual loop cadence/over-budget loops, game-specific
simulation ticks, and successful game-frame presentations. Frame-composition
plus SDL present-call duration is reported separately; SDL does not expose
GPU utilization, so the log explicitly reports it unavailable. The opt-in
`--debug-full-redraw` diagnostic renders every loop to measure sustained full
frame composition and presentation capacity. Source timing
and host rendering must be compared separately: ReDMCSB `GAMELOOP.C`
`F0002_MAIN_GameLoop_CPSDF` and `VBLANK.C`
`F0577_VerticalBlank_Handler_CPSDF` show the original input/VBlank-driven
loop. GPU percentage requires platform tooling. A full build remains pending
because trv2 is not resolvable from this host and its macOS linker cannot link
against the installed 27.0 SDK.

2026-10-12 v3.0.379 startup regression retest: the released macOS arm64
binary passed authenticated return-to-menu and all-five-game rescan checks
for DM1 PC, Atari ST v1.2 and Amiga 3.6. Direct `--game dm1` exit behavior
passed with original FM Towns media. CLI diagnostics passed for default
per-game data discovery, mixed PC/FM Towns/unsupported PC-98 media priority,
and the original FM Towns and PC intro cadence. These runs use SDL's dummy
video driver; native M5 Retina input and pixel parity remain unverified.

2026-10-11 local startup retest: authentic FM Towns, Atari ST v1.2, English
DOS, and Amiga v2.0 New Game routes reached their first runtime frame. The
Atari ST v1.2 full CLI/menu/input regression passed. The full Amiga v2.0
CLI/menu/save-resume/input regression also passed against the authentic
ZIP -> ZIP -> ADF game and save media on both the local v3.0.375 build and the
packaged v3.0.376 app. The original save restored map 0, party `(4,15)`,
direction 2, four champions, and tick 292 through direct CLI and M12 Quick
Resume. This does not verify native M5 Retina window/input behavior or full
visual parity. The published v3.0.376 Linux x86_64 AppImage passed both
direct `--game dm1 --platform pc` and M12 New Game with authentic PC 3.4
media in a Linux/amd64 userspace under QEMU on a local ARM64 kernel. The
runtime receipt reports `levelLoaded=1`, the DM1 startup handoff, and the
first HoC frame. A later mixed-installation regression exposed and fixed an
edition mismatch between PC34 graphics and an Atari dungeon in the same data
root. Native x86_64 hardware and physical mouse input remain unverified. The separate
Linux emulated full-regression physical-card click failed, while a fresh
current-source macOS build passed that same scripted pointer route.

2026-10-11 mixed-root M12 regression: the same installed DM1 data directory
contained authentic English FM Towns, PC 3.4, Atari ST v1.2, and Amiga 2.0
archives. The expanded `dm1_v1_m12_auto_multi_platform_menu` test verified
AUTO -> FM Towns and explicit M12 -> PC, Atari ST, and Amiga selections
through their source-owned first runtime frames. Each receipt matched its
edition's original GRAPHICS.DAT identity and expected startup pose. The test
uses SDL's dummy video driver and does not verify native Retina input or
visual parity.

2026-10-12 follow-up: the mixed-root M12 test now also starts with AUTO and
uses keyboard navigation to select the authentic PC 3.4 platform card without
`--platform`; the PC graphics identity and first runtime frame are asserted.
The complete local FM Towns, PC 3.4, Atari ST 1.2 and Amiga 2.0 matrix passes.
Issue #13's authentic PC 3.4 CLI/menu/input regression also passes on the
current main binary. Native M5 Retina and physical-input validation remain
open.

2026-10-12 PC 3.4 title interruption check: the released v3.0.380 macOS arm64
binary, with the authentic PC 3.4 ZIP and an isolated launcher config, handled
a host quit injected after the first rendered C001 frame. The application
exited with `launchedEver=1`, `active=0`, and no launch-failure diagnostic.
The PC 3.4 real-media regression now covers the same interruption path already
tested for Atari ST French v1.3. This SDL dummy-driver check does not validate
native window-close or physical-input behavior.

2026-10-14 issue #13 retest: the complete `dm1_v1_pc34_native_cli_boot` route
passed on the Mac mini M4 with the original PC 3.4 EN ZIP and Atari ST v1.2
STX media. The production STX decoder supplied the authentic Atari
`DUNGEON.DAT`; when that file was placed ahead of the PC 3.4 installation, the
PC startup still selected its matching dungeon and reached the first runtime
frame. Direct CLI, M12 New Game, and the default `~/.firestaff/data/dm1`
installation also reached runtime. The menu scripts now leave space for the
source-owned intro before checking the runtime receipt. These SDL dummy-driver
checks verify data binding and startup flow, not native M5 input or visual
parity.

- Extend the authenticated Amiga F0437/F0441 title and entrance routes to the
  remaining editions after establishing each edition's original
  GRAPHICS.DAT/SWSH identity pair. A20 English, French and German now authenticate
  their own paired media and reach runtime through the original C001 title,
  RGB4 palette stages, authored zoom steps, C002/C003 doors and C004 entrance.
  Real-media CLI and M12 tests cover all three A20 language editions. Amiga
  2.1 and 2.2 English now authenticate the same original GRAPHICS.DAT/SWSH
  pair and dungeon data, then complete F0437/F0441 and reach runtime through
  both CLI and M12. The source archive labels both ADF dumps "Original (Not
  working)"; coverage uses their original files in ZIP transport wrappers and
  does not claim bootable ADFs. The authentic Amiga demo ZIP now authenticates
  its A20ED SWSH and graphics pair, renders the original C001 title, validates
  C002/C003/C004 entrance assets, and reaches the first runtime frame in CLI
  and M12 flows. Native renderer/input timing on each supported desktop remains open;
  these tests do not establish pixel parity or HiDPI behavior. The original A22 German 910,058-byte UAE-1ADF now passes file and
  startup admission. The bounded reader retains sector-presence metadata;
  no missing raw-track sector is synthesized. CLI and M12 tests run F0437,
  F0441 and reach runtime with the unchanged original disk. The strengthened
  M12 regression requires an active loaded first Hall through both ZIP and
  direct UAE-1ADF, with exact selected-file provenance; an accepted launch
  transaction alone no longer satisfies its menu checks.
  The four-file gate binds graphics 0679e39da9dcc2e855cb33c6c64ddcb5,
  dungeon 59e332cf47852d5c7c88a9538f0adcea,
  dm e8fc5da52d69aa61b8b5ac7b2e294ebd and
  swoosh 1038138978975415571a878bb08f54be from the same selected volume.
  Legacy two-file admission still rejects this pair; modified dm and missing
  dungeon also reject. ReDMCSB TITLE.C MEDIA413 includes A22G. Native display,
  audio timing and executable-state parity remain unverified; the archive's
  "Original (Not working)" label is not a native-port incompatibility result.
  A36M intentionally
  skips F0437: STARTUP1/STARTUP2 enter
  F0441 without calling the A20 title routine. A36M's exact GRAPHICS.DAT hash
  now selects the source F0466 decoder, and authentic C002/C003/C004/C005/C011
  media passes the real-media receipt test. Its CLI and M12 regressions now
  verify entrance completion and the first runtime pose. The ordinary data
  directory scan now discovers its ZIP -> ADF package as well as direct archive
  selection; an isolated original-media root exercises the M12 route.
  C696 now owns C427/C429/C430/C431/C432/C435/C436, including the native
  asymmetric doors and C011 overlay. Original VDEO.FTL supplies the
  fifteen-step palette increments; native source widths and the two-pixel
  G2349 advance produce 64 two-VBlank opening steps. The original-media
  crop regression and CLI/M12 phase captures pass. Original-emulator
  frame alignment, interactive Credits/Resume evidence, native audible
  output and full runtime viewport/palette parity remain unverified.

- Diagnose the 2026-10-06 MacBook Pro M5 dungeon report before changing the
  shared SDL presentation path. The attached screenshot's dungeon pixels are
  closer to the local DM2 FM Towns runtime capture than to the separate DM1
  capture, but the screenshot has no runtime metadata and is not sufficient
  to identify the game, platform or edition. The surrounding conversation
  points to DM2, so it is weak evidence for a DM1 regression. A separate
  identified DM1 launch is needed. Pixel-run inspection
  finds an approximately 10-device-pixel nearest-neighbour grid in the
  attached viewport, which does not by itself establish a Retina scaling
  defect. Capture the selected platform, asset identity, party/map pose and
  presented 320x200 frame from a DM1 launch, then trace the source-owned scene
  materials and projection for that exact edition.

- Verify full PC/F20 title playback from authentic GRAPHICS.DAT C001 media
  across each supported desktop target, including HiDPI presentation and
  event interruption after a rendered frame. The runtime now blocks Entrance
  unless all 23 C001 source steps finish. The production M11 path now chooses
  C001 even when the separate canonical TITLE animation is available, and the
  authentic PC3.4 menu test records the selected source and all 23 completed
  steps plus the source-owned SWSH, TITLE, ENTRANCE and full-graphics handoff
  receipts. The public `--game dm1` CLI probe now requires the same phases and
  first HoC frame. The mixed original-media AUTO regression also checks bare
  `--game dm1` against authentic FM Towns and PC 3.4 archives, requiring the
  FM Towns asset and EDM program identities. The opt-in real-media capture
  stores post-present C001
  first/mid/full zoom frames, closed C004 Entrance and the first door-opening
  frame, with only nonblank/content-change checks; it does not establish pixel
  parity. Atari ST Escape/window-close during C001/Entrance now exits
  through the launcher loop instead of being reported as missing/corrupt media;
  its authentic French v1.3 M12 regression now injects a host quit after the first
  rendered C001 frame and confirms clean exit before gameplay, then verifies
  the ordinary M12-to-runtime route. Cross-desktop HiDPI and live
  renderer/event-fault coverage remain open.

- The FM Towns title zoom palette correction has been visually checked on a
  Mac mini M4: native Cocoa capture at source frame 10/20 shows the red title
  details with the combined C13_DUNGEON/C14_MASTER palette. The connected
  display reports 1920x1080 and the game drawable 1900x998, so Retina/HiDPI
  scaling remains unverified. The native frame timing and entrance cadence
  were measured again against the corrected source order below.

  2026-10-13 source-order correction: ReDMCSB `TITLE.C:385-400` waits before
  each of the 18 zoom blits, then twice before `TITLE_MASTER` and once after
  it. Firestaff had placed the loop waits after zoom frames 1-18, which skipped
  the VBlank between `PRESENTS` and the first zoom and added an extra VBlank
  after the final zoom. The wait helper now places 18 waits after frame 0-17,
  preserving the source's 18 zoom intervals and two-VBlank MASTER transition;
  the final MASTER VBlank remains separate. The focused title unit test passes
  with Xcode 26.5's SDK, and the real-media test script passes shell syntax.
  A 2026-10-13 native Cocoa run of source commit `c023857b0` on the Mac mini M4
  used the authentic English FM Towns archive. The 20 title frames reached
  frame 19 at 396 ms; the complete sequence took 1,615 ms including the
  configured 1,200 ms MASTER hold. Zoom-frame intervals were 19-20 ms and the
  two-VBlank MASTER transition was 37 ms. After native Return at the closed
  entrance, all 31 door frames were presented 16-18 ms apart and the source
  handoff reached map 0 at `(1,3)`, direction 2, with zero champions. The
  native drawable measured 1900x998, so this is not HiDPI or pixel-parity
  evidence. A debug FPS sample accumulated about 104 seconds while the app was
  backgrounded waiting for Return; its 0.6 loops/sec is not an active-game
  performance measurement. The extra 1,200 ms MASTER hold remains a host
  readability choice beyond the source's 350 ms of waits.

  2026-10-13 current-source M4 regression: after rebuilding commit `65f564ae7`
  with Xcode 26.5, `dm1_v1_fmtowns_archive_cli_boot` passed against the
  installed original English/Japanese FM Towns archive (240 seconds). The
  test checked all 20 title and 31 entrance-door frames, source wait counts,
  stable 60 Hz intervals, the two-VBlank MASTER transition and 1,200 ms hold,
  both language/program routes, and the first runtime frame from M12. This
  confirms the corrected source cadence on M4 under SDL's dummy driver; it
  does not validate native-window frame delivery, HiDPI or pixel parity.

- Continue reducing M12 idle CPU cost if it can be done without losing frame
  rate, animation or input response. The shared loop now counts the whole
  16 ms frame period, including VSync present, and the 1920x1080 backdrop is
  cached for alternating frames while controls continue to animate. On 2026-10-13
  the Mac mini M4 native Cocoa run measured 59.5–59.7 frames/sec at a 62.5
  target and 72.6% of one core in the debug process; its window/drawable were
  1900x998. HiDPI behavior still needs a Retina display. The same build on SDL's
  dummy driver measured 58.2–58.3 frames/sec at 65% of one core. A prior native
  v3.0.380 sample measured 44.8–47.1% of one core but did not measure cadence.
  GPU utilization is not available through this report.

- Reproduce and correct the remaining reported retail HoC interaction/viewport
  set as one source-locked pass: presented-frame evidence for object-bearing
  Eye scroll reads, Vi altar wall material, stairs occlusion, complete door
  composition, wall-torch placement, and held-item striping/loss on inventory
  placement. The HoC pressure plate at map 0 (6,9) uses its original 62x21
  bitmap clipped at native size to the 64x25 D1C zone. The authentic PC34
  regression now covers all three center distances and verifies the plate
  changes in-zone RGB using the original palette. A matched DOSBox-X frame is
  still needed for pixel parity. See `DONE-dm1.md`. The
  authentic PC 3.4 runtime regression follows normal movement and C127/C040
  recruitment to HoC (4,15), picks up the source WATER through a rendered C080
  mouse target, and places it in backpack slot 1. It then picks up scroll 0
  through C080 and
  holds Eye through separate production
  press/release calls. It now captures the presented C101 panel before,
  during and after Eye, matches opaque C023 source pixels and M653 text ink,
  and checks that the FOOD/WATER page returns unchanged after release. This
  proves the pickup-to-inventory and source-material presentation paths,
  but not DOS pixel parity or the other live combinations. Existing raw-format pointer, F0128
  scheduler, and individual material tests are necessary but do not prove
  these live combinations. Use an authenticated PC3.4 HoC route or a
  generated-in-original-runtime C13 save as the state driver; do not promote
  a hand-made save or substitute graphics from another platform. Capture the
  exact square/pose/input and compare source-order command receipts before
  changing a renderer or inventory transaction.

- Complete the validated original PC 3.4 same-state C127/C040 comparison
  against authentic DOS capture through a real pickup and inventory. The
  native PC3.4 regression now proves WATER pickup and backpack placement with
  production inputs, decodes Eye-held scroll text 33, and checks C023/M653
  Eye-held pixels, but the original-media capture route has not established
  native-vs-DOS
  inventory parity. A prior private capture set
  with three bit-identical Hall
  frames must not be used as source-modal proof. The separate private retail
  route visibly contains a C040 panel followed by C007 inventory state. A
  same-state native C040 measurement is now recorded, but it does not prove
  C007 or item-transaction parity. The historic retail hybrid
  route is mouse-mode launch (`DM -vv -sn -pm`), but `(260,84)` is the
  Resume row, not a verified Enter selection. Current DOSBox-X/Xvfb runs
  reproduce the keyboard Return handoff into the no-party Hall frame while
  source-space mouse-button transitions remain unproven.
  keypad-Enter (`0x001c`), an approximately eight-second door animation, and
  the 28-command `KP5/KP1/KP2/KP6` sequence before the C127 click `(112,83)`.
  Use the visibly distinct source C040 geometry to compare material/cadence
  to the same-state native frame, and then extend it through a real inventory
  interaction. The native PC 3.4 CLI regression now confirms one original
  C070 forward-arrow click moves the retail fresh party from `(1,3)` to
  `(1,4)`. A dedicated all-mouse Hall movement route remains desirable, but it
  must not replace the verified keypad sequence or be inferred from it. Keep
  raw captures operator-local under `.codex-scratch` and do not substitute a
  save, graphics, or a Firestaff-native result for this evidence.
  The authenticated route's recorded `(22,14)` click keeps the dungeon page
  visible in both the original capture and current native run; its historical
  `inventory` screenshot label is therefore not proof of a C017 transition.
  A later authenticated PC 3.4 route establishes C017 and a labelled
  empty-hand Eye hold after the C127/C040 recruit flow. The source Eye hit
  area `(20,53)` produces a verified held/released visual delta; the earlier
  `(24,77)` coordinate was a rejected cursor-only diagnostic. It does not
  establish a held object, an object-name/scroll read, or any
  pickup/placement result; those still require a real object-bearing route.
  A 2026-09-09 headless DOSBox 0.74 retry with
  the prior PC 3.4 stage reached the authentic Entrance screen but did not
  deliver its subsequent Hall keypad/mouse commands in either global or
  window-addressed X11 mode; its raw frames remain capture-health diagnostics
  only and must not be relabelled as C017. Reproduce this route in a DOSBox
  input environment that records the original command consumption before
  comparing C017 or pickup pixels.

- Add an original-media trace that covers F0205's G0395/G0396 half-pair owner
  through a same-tick map transition and slot reuse. The native transient
  source-slot implementation is covered by bounded C38 dispatch and lifecycle
  regressions, but has no authentic emulator trace yet.

- Validate the remaining attack-entry C32-C36 source decision tree. The raw
  active-group dispatcher already routes C32-C36 through F0179/F0208 and the
  clean group-timeline and creature-AI regression targets pass (2,609 checks);
  2026-12-04 review found and fixed the C33-C36 handoff's missing incoming
  C.Ticks addition to the F0179 deadline; the focused four-slot regression
  passes. The combined M10 C006 executable still reports its separate Lord
  Chaos/C37 assertion locally and needs follow-up against that test's baseline.
  do not duplicate that logic in a second runtime path. Audit C32's lack of
  an individual slot without reproducing an out-of-bounds Aspect[-1] read.
  F0179 now carries its PC3.4 Couatl movement and Animated Armour ongoing-
  attack sound gates through committed reaction/fanout dispatch
  (GROUP.C:242, 270-280). F0183 map-entry sound requests now enter the
  TickResult on staged F0003 transitions and result-bearing group generator
  and deferred-F0267 arrivals; the orchestrator and M11 transition callers
  consume those emissions. PC34/I34 startup world-load F0195 requests now
  reach M11 before title/entrance setup. Other-edition startup metadata and
  authentic sound-priority/arbitration captures remain open. Do not replace
  these with a generic audio effect.
  Remaining integration requirements:
  - Audit remaining attack-entry transitions beyond C31-C37 with their
    own deletion/delay rules. Obtain turning-pair
    and emulator-trace coverage beyond the four already-facing slots.
  - Obtain original traces for approach entry and zero-tick chained dispatch.
    Preserve off-map handling and the separate priority gap.

- Extend native-save coverage from a fresh F0195/F0180 C37 admission to an
  authenticated original-media save-and-resume route. The G0377 regression now
  verifies the exact source-shaped C37 case, unique C04 ownership through the
  square chain, GLOBAL_DATA/ACTIVE_GROUP round-trip, and rejection of an
  unauthenticated C36 reaction. Other runtime-generated C29-C41 events still
  require an imported C3/C4 receipt; audit their original union ownership
  individually before widening export. The staged French DOS save corpus is
  absent here, so the focused regression does not establish original-media
  save/resume parity.

- Complete F0183/F0180 admission fidelity beyond the implemented F0179 aspect/RNG
  initialization and successful staged RNG publication. Obtain original traces
  beyond the bounded multi-group scan-order and partial-admission rollback tests.
  Couatl/Animated Armour requests are now carried for I34 F0183 admissions;
  verify edition-specific metadata beyond I34 and original sound arbitration.
  ReDMCSB TIMELINE.C F0234:126-151 and the optimized PC34 FIRES routine
  require literal C4 heap/history semantics. The equal-type address clause
  does not require equal priority: two opposite comparisons can both be true.
  A descending-type/priority/address sort is therefore not an exact model.
  Original-program execution confirms that slot reuse can pop a newer
  lower-priority same-type event first. Preserve physical EVENT slots and
  F0236/F0237/F0238/F0239 mutations rather than rebuilding a sorted queue.
  The M11 queue now preserves those first two keys for C29-C41 events when
  authenticated: C37 admission and generated continuations attach
  255-MovementTicks where creature metadata is available, and original-save
  imports retain the native C29-C41 type in aux2 and priority in aux4. Its
  high-bit validity marker and priority byte fit the existing 44-byte event,
  so runtime serialization preserves them. For one known type, valid
  priorities precede unknown priorities; equal or unknown priorities keep
  stable insertion order. Reactions sort across untyped event slots, which
  retain their own order. This is a partial bridge, not complete scheduler parity:
  source-pool address and the non-strict heap history are not represented,
  and non-creature event families
  still need native type/priority mapping and source-backed coverage. Do not
  treat the seeded queue regression as proof of the complete admission
  sequence.

- Extend the new shared prior-square history to full original-runtime
  capture verification: compare consecutive live M11 wander moves and exact
  RNG with original execution and deferred
  removal/re-admission. Unadmitted legacy worlds still lack source history.
  Bounded C29/C37 two-move, staged map-transition rollback and lifecycle
  evidence is recorded in DONE-dm1.md; full original map-transition traces
  remain unverified.

- Extend F0412 RNG verification to M11's prevalidated XP/gate handoff and
  original execution traces. M10 XP/practice extraction is now corrected to
  BASE.C F0027's shifted sample; the shared multiplier matches BASE.C, not
  the distinct CEDT002 routine. The bounded fixtures and five original DOS
  media integrations do not establish complete cross-platform stream parity.

- Extend verification of newly allocated fixed drops through F0267's off-square source path.
  GROUP.C F0186:643 passes source X=-1; retain this distinction without relaxing
  source membership on `F0267_MOVE_MoveThingOnLoadedChain_Compat`.
  `test_csb_v1_f0267_loaded_chain_pc34_compat` now covers a synthetic
  teleporter-to-pit-to-stairs route with a landing sensor, two F0166 ordinary
  slots, three preserved bone reserves, two delayed remote events and exact
  F0186 RNG. Pair that case and the bounded direct-pit regression with
  original captures; synthetic route coverage does not establish
  original-media death behavior.
  Successful floor linking or event publication alone is not full move parity.
  Preserve failure ownership: the existing loaded-chain mover restores a
  failed destination link to its source, which is impossible for X=-1.
  A reserved-drop path must return the unlinked allocation to its caller
  without linking it to an invented source square. Audit destination sensor
  side effects on link failure before claiming transaction atomicity.
  Existing test owners to extend are `test_csb_v1_f0267_loaded_chain_pc34_compat`
  and `test_dm1_v1_f0267_local_sensor_rotation_pc34_compat`.
  Keep the complete reserve/RNG/publish operation shared by M10 and M11.
  Do not expose an unchecked
  public "fresh Thing" handle: the current ordinary-record validator accepts
  C05..C10 without checking raw ownership, and Next=END also describes existing
  floor/inventory tails. Keep source membership required on the existing public
  loaded-chain move API.

- Finish F0186 allocation/RNG ordering across runtime drop materializers.
  M10/M11/CSB use the streamed helper; M10 now routes object reservations
  through DUNGEON.C F0166, preserves the three junk records for champion bones,
  and applies I34E F0165's near-party and enabled-sensor exclusions when the
  ordinary pool is exhausted. Focused M10 world cases cover protected-pool
  exhaustion, eligible remote single-slot reclamation, raw/decoded
  ownership and exact F0186 RNG through a following draw. CSB drops share the
  F0190 caller RNG. The source-shaped C006 pit-death regression verifies that
  an exhausted pool does not reclaim its only candidate, which is both near
  the party and behind an enabled sensor; failed allocations skip cell draws.
  Still audit upstream RNG owners, nested sensor effects and original-emulator
  evidence. See `docs/parity/DM1_FIXED_DROP_ALLOCATION_ORDER.md`.

- Extend explosion F0191 verification to possession drops and original
  death-smoke captures across supported platforms.
  M10 F0188 now routes each group-slot possession through F0267 after that
  item's cell draw, preserving destination sensors and chained movement before
  the next draw. Its prepass now validates every raw ordinary-item record and
  Next link before the first RNG draw, avoiding a partial drop from a malformed
  later link. M10 and M11 route each item through F0267 in source order and
  retain a rejected item plus its unprocessed tail in `GROUP.Slot`; the shared
  F0267 entry also rechecks raw/decoded `Next` ownership for every slot Thing.
  ReDMCSB F0188/F0189 leaves the Slot head intact while retiring the group; both
  runtimes now preserve that state, and both clear the full C04 health array
  as F0189 requires. M10 and M11 now follow F0276's removal order: unlink the
  dead group before evaluating source-square sensors. An M10 regression now
  checks F0188's object-type floor-sensor trigger for a carried weapon, its
  raw/decoded destination chain, and the delayed remote pit event through the
  timeline owner. Full sensor-type/edition coverage and live checks for
  teleporter, pit, stairs, and other sensor destinations remain open; do not
  treat the source-ordered implementation as complete death-aftermath parity.
  Nonlethal RNG/raw writeback, survivor compaction, whole-group retirement
  and source C15/C25 smoke publication are verified in bounded fixtures;
  they do not establish full death aftermath or emulator parity.

- Pair source-projectile Fluxcage passage with original emulator captures.
  The raw C14/C15 RAM regression and F0219 source audit do not establish
  full endgame or cross-platform parity. Extend real Lord Chaos/fusion
  coverage beyond F0221 lookup and source-owner metadata checks.

- Complete projectile occupancy parity for destination squares and active
  group overlays. The F0176 selector currently receives decoded group cells
  and uses the normalized representation documented in
  `docs/parity/DM1_ACTIVE_GROUP_CELL_OWNERSHIP.md`. Resolve raw C04 byte-5
  ownership before introducing an active-index dereference. It also receives
  the decoded primary direction; verify F0145/F0147 active-map overrides with original
  captures. Source C14 landing occupancy is now deferred to the next event,
  using its raw source-square lookup rather than active AI rows. Expand
  timing verification to party landings, teleporter exits and original
  emulator traces; audit legacy host-only destination collision separately.

- Extend F0304 reachability analysis beyond ordinary defined PC 3.4 paths.
  The source bounds in `parity-evidence/dm1-pc34-xp-award-reachability.md`
  rule out scaled-word overflow for the examined normal PC 3.4 awards,
  even at format-maximum difficulty. BUG0_81's uninitialized damage path
  needs original binary evidence, not a deterministic invented oracle.
  Extend the verified original-media Mon Light difficulty-6 integration to
  original input/presentation captures and other casts/attacks; primitive
  word-width tests are not naturally occurring original fights.
  Extend source-edition XP arithmetic verification to authentic Amiga 3.6
  startup and original boundary traces. Unknown identities retain the legacy
  signed default; add explicitly evidenced edition mappings rather than
  inferring signedness from graphics format. Audit remaining standalone legacy
  helpers and maintain common policy for all live query/award consumers. See
  `docs/parity/DM1_SKILL_ACCUMULATOR_AUDIT.md` for implementation and evidence.

- Extend rune lifecycle verification to original DOS/FM Towns media and
  rendered symbol rows after fourth-rune wrap/recant. Atari/Amiga input
  and debit tests do not establish visual parity for every platform.

- Extend spell-panel parity beyond the tested DOS/Atari/Amiga static
  panels and six successful DOS light-cast cases. Verify failure frames,
  other spell types, rune wrap/recant transitions and same-tick serial
  replacement; retain distinct edition-specific rendering and evidence.
  Add FM Towns spell pixel tests with authentic C009-size admission and
  edition registry evidence (English EDM.EXP regions already documented).
  Japanese caster names require TEXT2.C F0952, not M653 ASCII glyphs;
  verify JP registry bytes and that text path separately. Do not classify
  little-endian FM Towns as early Amiga merely due to its legacy loader.
  Original emulator/input captures and complete all-platform HUD parity
  remain unproven. V2.2 retains its explicitly permitted alternative art.

- Confirm the cause of the intermittent no-output early exit in the French
  Atari original-media test observed on September 6. The current M11 runtime
  options initializer sets `menuRequested` to zero, and its nearby
  comment says leaving it uninitialized previously let bare `--game dm1`
  fall back to M12. This is a plausible match for the old incident, not a
  verified historical fix: `c61f5aa62` is the repository's imported root
  snapshot, so Git contains no prior version or corrective diff. Against the
  authentic French Atari ST 1.3 archive, the current direct CLI/M12/runtime
  CTest passed four consecutive times on 2026-10-13. Do not conflate this
  startup issue with the separate French Atari SND1 source-index-1 rejection.

- Verify all VI wound/power combinations; ten-retry exhaustion, individual
  wound bits on alternate UseItem and combined wounds on mouth are covered.
- Investigate intermittent French Atari SND1 source-index-1 rejection in
  original-audio setup, observed before the restorative tests. Full rerun
  passed; do not conflate this with a fixed failure or the no-output exit.

- Extend original-media combat parity beyond the current PC 3.4 live route.
  Its authentic first-door transition now runs NEWMAP.C F0003 on every DM1
  runtime platform, activating original map-1 group 169 and its C37 behavior
  event instead of leaving the later map without active groups. Group moves
  now synchronize the C04 next-Thing link to both the decoded owner and raw
  source record, allowing F0209 to authenticate and continue later C37/C38
  events. The PC34 test verifies that the real group approaches and damages
  the party, then uses production pointer input for PUNCH and checks equal
  Ninja/Fight XP awards against MENU.C and CHAMPION.C. Authentic Amiga v2.0
  now has a separate M12 launcher-route regression through Hall selection,
  the first-door transition and group 169's live attack, including player
  PUNCH and paired XP. Exact damage/RNG still needs an original executable
  capture. Atari ST v1.2's current-source first-monster route now passes with
  the authentic archive and proves attack behavior, but its one sampled attack
  misses. Equivalent FM Towns and IIGS attack routes were later covered by
  their real-media tests; those results do not establish complete combat
  parity.
  Extend startup sentinel proof to remaining
  editions and actual launcher UI routes; completed regression evidence is in
  DONE-dm1.md.
  English and German Atari ST 1.2, French Atari ST 1.3, and English Atari ST
  1.0a, 1.0b and 1.1 reach `dm1-runtime` through M12 with first-runtime
  receipts at `championCount=0`. All six Atari ST editions now follow the
  normal M12 route to authentic C127 ordinal 14, confirm its C040 choice, and
  accept a gameplay turn after the panel closes. Authentic-media checks cover
  English 1.0a, 1.0b, 1.1 and 1.2, German 1.2, and French 1.3; the PC 3.4
  choice and gameplay route is also verified. See DONE-dm1.md. The remaining
  gap below is proving the complete source-owned campaign-start transition,
  not Hall selection or immediate gameplay input.
- Verify the remaining Atari ST new-game campaign and sensor effects beyond
  the now-covered initial party placement, Champion Hall selection, and
  first-turn checks on the normal M12 route. German Atari ST 1.2 presents authentic
  source pixels through M12: ReDMCSB DEFS.H MEDIA020 binds floor/ceiling records
  75/76, and DATA.C's six Atari RGB3 dungeon palettes are installed in M11.
  A captured 320x200 first runtime frame has 17,773 nonblack pixels in six
  colours; this is a visible-frame smoke check, not visual parity. M12's first
  runtime receipt starts with `championCount=0`; its normal menu route then
  reaches the adjacent tile for C127 ordinal 14, opens its source candidate
  panel, confirms C040, and accepts a following gameplay turn on English v1.2,
  German v1.2, French v1.3 and English v1.0a, v1.0b and v1.1. The source-owned
  campaign-start transition remains open beyond its first runtime frame. The
  authentic English v1.2 M12 regression now asserts the ordinary launcher path
  crosses F0441/F0435/F0462 to `dm1-runtime`, with the source party at map 0,
  (1,3), facing south, `championCount=0`, and `dm1StartupHandoffExecuted=1`.
  The production M11 handoff calls its dedicated party-placement branch; the
  ordinary Thing-chain F0267 helper's rejection of PARTY/GROUP does not apply
  to that branch. Source-order reads of DUNGEON.DAT from all six authenticated
  Atari ST editions correct an earlier C04 claim: map 0 (1,3) is raw square
  `0xb0` in each, with an
  inactive C01 teleporter (`0x0441`) followed by two C008 party-possession
  sensors (`0x0e14`, `0x0e12`). Both sensors require item 27; the fresh party
  has no champions or hand object. ReDMCSB MOVESENS.C F0267 therefore does
  not teleport the party, and F0274/F0276 produce no remote sensor effect.
  The fresh-start receipt and party tuple now pass on all
  six authenticated Atari ST editions. The real-media M12 probe now records
  the production F0267 placement receipt and its F0276 sensor-effect count;
  all six editions reach map 0 (1,3) with zero applied startup sensor effects.
  The identical source chains explain the zero-effect startup receipts.
  Later campaign sensor effects still need original-runtime evidence before
  claiming complete startup behavior.
  M11 now preserves the source F0276 C003 party-floor-sensor gates: empty
  parties do not trigger it, and nonzero sensor data must match the party
  direction. F0276's C006 group-generator and C007 floor-creature sensors are
  skipped during party walk-on; the timed C006 generator event remains
  separately dispatched. Focused regressions cover these gates. The authentic
  M10's F0267 bridge maps raw C04..C15 Thing types into F0722's distinct
  PARTY/CREATURE/OBJECT/PROJECTILE source namespace, so group and object floor
  sensor predicates see the source class. M10 C004 also resolves the moving
  object's F0032 ObjectInfo type through the loaded raw Thing record, matching
  M11's per-kind subtype decoding for scrolls, containers, potions, weapons,
  armour, and junk. M10 F0276 now applies F0272 OnceOnly disabling before
  either local or remote dispatch and mutates both decoded sensor state and
  raw Type_Data. F0188 group-slot drops now retain audible F0276 hits through
  the M10 movement receipt and request C01 in M11. Local C10 results on this
  route now reach M11's source champion XP award path; rotation remains
  batch-owned by M10 F0271. M10's internal F0190/F0267 group-drop routes now
  apply C10 awards and publish audible C01 requests through the available
  tick result. Both routes replay audible/C10 receipts in F0276 source order.
  A full serialized sensor
  receipt buffer now reports overflow without suppressing F0268's event.
  The authentic English v1.2
  menu-to-HoC route passes after the changes, but does not verify every later sensor
  type/effect. Do not invent champions or
  treat the partial floor view as complete visual parity.
  ReDMCSB MOVESENS.C F0270's floor C10 local effect now reaches M11 as a
  typed local Steal-XP effect; the production WALK_ON consumer divides 300
  across the source champion count and awards each living champion through
  F0304. The object-change receipt now retains F0276's trigger cell (the
  changed Thing's packed cell on wall squares and CELL_ANY on floor squares),
  so CELL_ANY still divides 300 across the source champion count, while a
  cell-specific C10 awards all 300 only to the living G0411 leader. The
  leader receipt uses the runtime leader field restored independently from
  PANEL.C's G0423 inventory owner. The F0275 wall-click route now sends
  local C10 with its clicked cell through the same award path; wall sensor
  rotation remains on the separate F0271 batch receipt. These routes remain
  source-mapped but still need original-media sensor results. F0271's final
  CLEAR/TOGGLE rotation now reaches the shared chain mutator after each
  party F0276 batch. F0272 disables triggered OnceOnly sensors on the party
  and object-change routes and preserves raw Type_Data. The F0275 wall-click
  route now uses the same F0272 mutation, including its packed-byte update.
  OnceOnly behavior on other event paths and original-media sensor results
  remain open.
  ReDMCSB STARTUP1.C:162-174 runs F0441, retries F0435, then calls F0462 and
  places the party when `G0298_B_NewGame` is set. `DUNGEON.FTL` is only used by
  LOADSAVE.C's optional custom-dungeon path; its absence from standard STX
  disks does not block built-in new-game startup. The authenticated English
  v1.2 STX used by launch tests has only
  BOOTER, SWOOSH.IMG, START.PRG, GRAPHICS.DAT, START.PAK and DUNGEON.DAT in
  its root; the supplied German v1.2 and French v1.3 STX roots likewise
  contain no `DUNGEON.FTL`. Clean v1.0a/v1.0b and v1.1 STX roots were also
  verified without that campaign file. Atari ST 1.0b and 1.1 have authenticated
  `DUNGEON.DAT` admission and now recruit C127 ordinal 14 through normal M12
  input after their zero-champion first-runtime receipt. The matched v1.0a STX
  does the same after its existing M12 profile's
  `ebccb5f99c4437adcb34d9228b57eb6a` hash was added to M11. The Atari v1.0
  software archive also contains an authentic MSA Automation Disk whose root has
  `DMGAME.DAT` and `DMGAME.BAK`
  (47,710 bytes each). Both pass the original-save header checksum and classify
  as FormatID 1 / `ORIGINAL_DM1`. The primary `DMGAME.DAT` also authenticates
  all five F0435 save parts: 128-byte GLOBAL_DATA, 60 x 16-byte active groups,
  a 3,328-byte four-champion PARTY, 463 x 10-byte events and a 926-byte
  timeline. Its source state is four champions on map 2 at (11,14), facing
  direction 3. The Atari tail starts at byte 10,484 and is 37,226 bytes. Its
  big-endian F0434 header reports 14 maps, ornament seed 99, 12,366 raw-map
  bytes, 1,750 text words, 1,968 square-first-thing words, and the original
  thing counts. The 14 Atari map descriptors yield 412 cumulative columns;
  using the original thing-record widths, those sections account for exactly
  37,226 bytes. This structurally authenticates the v1.0 F0434 stream; this
  early edition has no appended F0422 dungeon checksum. The Atari runtime
  runtime adapter remains partial. The new read-only Atari F0435/F0434
  receipt authenticates all five primary-save parts, DM1 campaign identity,
  the saved party coordinate against its map dimensions, and the exact v1.0
  tail length. Passing the original save to
  admitted v1.2 STX yields the same zero-champion fresh start as no save. Keep
  this save as a verified source-part candidate, not a verified playable
  runtime; F0435/F0434/F0436 Atari save import remains separate from new-game
  campaign startup. Independent F0435 part checksum matches are 128-byte
  GLOBAL_DATA, 960-byte ACTIVE_GROUP, 3,328-byte PARTY, 4,630-byte EVENTS,
  and 926-byte TIMELINE (the Atari v1.0 EVENT record is 10 bytes). The
  local DMWeb Saved Game Files reference corroborates the 128-byte global
  block and field ordering; it describes shared DM/CSB variants and does not
  prove Atari FormatID 1 details, which remain source-locked to ReDMCSB
  `DEFS.H` and `LOADSAVE.C`. Greatstone SCK documentation confirms savegame
  extraction support but supplies no raw field semantics for this variant.
  authentic automation-disk MSA SHA256 is
  `b11ca8a124b574738a243fbeabc30567071e63e640b6289bc55315cc27c4d859`; its
  matched v1.0 retail STX SHA256 is
  `d9588480091d3aca753d86efedf0f2336871c817138a7eaf900d1afb4ed0f9ed`.
  Save hashes: DAT
  `728682a977fa49a8a3dd9e3afc77afb2a90e02604234edfc19b8495e937e0fa7`, BAK
  `ad009d608ae843ca3e014af2f5bb291ee9e76002824c5c1af6a12c0606aa3353`.
  The backup passes its header, GLOBAL_DATA, ACTIVE_GROUP, and TIMELINE
  checksums, but its PARTY and EVENTS checksums do not match; the Atari receipt
  rejects it at PARTY. Do not offer it as a playable fallback.
  ReDMCSB LOADSAVE.C F0435 reads FormatID 1 without platform or dungeon ID,
  authenticates the five parts, then reads the Atari F0434 tail; the legacy
  DM1 detection uses 14 maps and ornament seed 99. The existing Firestaff Amiga
  format-5 adapter is not interchangeable: Atari v1.0 uses different champion
  records and does not preserve the Amiga header metadata. Until the actual
  Atari tail, four champions and runtime queues all pass an Atari-specific
  transactional adapter, resume must fail closed rather than silently starting
  a fresh party. The F0434 body parser already exposes a big-endian tail entry
  point shared by Amiga saves (`F0505_DUNGEON_LoadTailBufferAmigaBE_Compat`),
  but its checksum-trailer requirement is incompatible with Atari v1.0's
  unchecksummed tail. A dedicated Atari byte materializer and tail decoder now
  validate the full F0435 receipt, parse the big-endian body without a trailer,
  and retain the exact source tail. The C0 receipt also exposes the bounded
  party pose, game clock, RNG seed, champion indices, event counters, and
  movement timers from the authenticated global block. A focused in-memory
  probe against the local nested save bytes matched those source fields. The
  data remain under `.firestaff/data/atari`; no BIOS or game media is tracked
  or uploaded. No emulator was started for the adapter implementation. The
  adapter is not joined to an M11 resume path.
  ReDMCSB `DEFS.H` defines Atari
  champion records as 800 bytes including 464-byte planar portraits, and
  `PORTRAIT.C:F0516` converts those portraits before the saved world is
  resumed. C1 ACTIVE_GROUP rows now have an Atari-specific materializer: it
  authenticates the part, validates sparse live rows against C0 counts, then
  maps them onto the materialized F0434 GROUP owners. A focused local save-disk
  run materialized four live groups. Atari C0/C1/C2 components now decode to
  runtime state. A source-shaped C3/C4 event table and heap materializer now
  authenticates the part checksums, event references, first-unused slot, and
  heap ordering. Semantic translation of saved event types into the runtime
  timeline and atomic M11 resume publication remain unimplemented.
  The Atari C2 reader now authenticates and decodes its source-shaped 800-byte
  records, 20 SKILL rows, 30 inventory slots, party info and planar portraits.
  ReDMCSB CHAMPION.C:F0303/F0304 maps skills 0..3 to the four base tracks and
  skills 4..19 to derived tracks whose experience also contributes to the
  base skill. C2 now seeds all 20 into the already serialized lifecycle skill
  rows, and F0516 planar portraits are converted to packed 4-bpp pixels.
  PARTY_INFO contains 24 Atari SCENT locations; the runtime scent capacity was
  raised to 24 and the Atari big-endian bitfield is decoded and validated
  against the loaded maps. Atari vital words remain signed in the receipt and
  are copied by their source bit pattern into runtime fields. C0/C2 party and
  source-shaped C3/C4 queue materialization are verified against the local
  authentic save, but neither is called by M11. C3 event semantics, M11
  transactional publication, and an end-to-end resume-and-play session remain
  required before Atari resume is playable.
  2026-12-03 local media audit: although the former Automation Disk image is
  still absent, the English preservation ZIP under `.firestaff/data/atari`
  contains two nested raw ST disks with identical `DMGAME.DAT` files. Reading
  the save members in memory (without extracting them) confirms the 47,710-byte
  FormatID 1 header, all five F0435 part checksums, and the 37,226-byte F0434
  tail layout. These saves have different hashes from the previously recorded
  Automation Disk pair; they are authentic structural evidence for the Atari
  adapter, but no runtime import or state round-trip has been verified.
- Obtain an original-runtime capture for C006 generated-group teleporter
  rotation before promoting this path as full parity. Local tests verify the
  raw C01 cross-map/multi-hop routes, source-chain preservation, and relative
  and absolute F0262 rotation of fresh C04 Cells/Direction before F0183
  creates ACTIVE_GROUP. The focused teleporter CTest passes, but this is not
  an original runtime capture. F0267 route rejection/removal now follows
  MOVESENS.C:656-663: F0187 handles only recorded moving-cell drops, then
  F0188 handles GROUP.Slot; it does not drop fixed possessions for every
  remaining C04 cell. The focused pit-death check passes with the matching
  single-creature RNG path. The focused teleporter and pit-death CTests, the
  F0214 ordinary-projectile focus, and the complete C006 executable pass on
  current main. Compare GROUP.C F0185:481-547, MOVESENS.C F0267:453-492,520-524
  and F0262:33-102 against original runtime; synthetic parity is not an
  original-media capture.
- When savegame work resumes, inspect the legacy lifecycle probe's A5/A6
  size expectations (208/872) and J4 all-fields-max serialization failure
  against magicMapRefresh and the serialization contract. It runs against
  original French DOS DUNGEON.DAT but is not a passing full probe. Keep
  this separate from runtime XP verification; serialization remains deferred.
- Extend F0412 evidence to final earned XP, low-wisdom failure trajectories,
  and non-potion low-skill effects. Successful restorative casts at skill 1
  now preserve the original practice/potion RNG sequence; the full failure
  and effect matrix is not yet proven.

- Establish edition-appropriate food-command clocks and presentation waits
  for paths not covered by the verified top-level I34E archive binding,
  including loose/nested packages and other platforms. See
  `parity-evidence/dm1-consumption-timing-audit.md`; source-edge and audio
  queue tests do not prove wall-clock or raster-phase parity.

- Verify swallow timing/output against emulator captures and load changes through actual
  pickup/equipment input and presentation feedback before claiming complete
  consumable parity. Extend the unchanged-skill assertion beyond antivenin.

- If early S1.0/S1.1 media are enabled, dispatch their distinct
  F0348 thresholds/caps rather than applying the PC3.4/S1.2+ rule.

- Verify the now-separated body/elemental shield layers through actual
  M10/M11 attacks with original YA and independently derived damage.
  See `parity-evidence/dm1-shield-damage-layer-audit.md`; primitive tests
  and consumable tests do not establish full combat parity.

- Verify original YA potion combat-defense integration;
  recipient shield gain, scheduled ownership and live C72 expiry now have
  real-media tests.

- Extend the inventory-open idle-tick regression to other damage sources,
  torch/status expiry and Modern presentation modes.

- Obtain original-runtime evidence for poison-triggered death after a map
  change with multiple surviving champions. The focused M11 source-lock test
  now schedules C75 on the former map, dispatches it after a party map change,
  and verifies the victim's F0319 cleanup while another champion keeps the
  party alive. Cross-map and surviving-party source behavior still needs an
  original-media runtime result.

- Extend death spell-input coverage to actual timeline dispatch;
  verify final-death UI and redraw against
  the original. Savegames remain deferred.

- Extend cross-owner consumption to original stat/healing/shield potions.
  Original antivenin cancellation and other-owner preservation are covered.
  Capped/uncapped waterskin depletion, empty rejection, hand retention and
  leader held weight pass on five editions. Check potion recipient stats,
  consumed Thing removal, event ownership and release behavior. On 2026-12-04
  M11 `UseItem` was corrected to read the selected inventory champion's hand
  while that DM1 panel is open, matching ReDMCSB `PANEL.C:F0349`'s G0423
  recipient independently from G0411. The source-lock regression passes with
  a nonleader owner and unchanged active leader; the authentic IIGS test now
  covers a nonleader potion recipient on the original mouth route, but its
  local runner skipped because only a nested ZIP disk-image archive is
  installed, not the required IIGS software `.7z` corpus. Cross-owner potion
  behavior therefore still needs an executed original-media runtime result.
  A follow-up audit of `DUNGEON.C:F0140` found no missing potion-load update:
  both mouth and `UseItem` finish through `m11_refresh_hash`, whose DM1 carried-
  load owner recomputes champion inventory plus G0411's mouse hand from raw
  source Things. The focused source-lock test now checks the water flask's
  weight-three to empty-flask weight-one result for both routes. The authentic
  IIGS test records the same two-point leader-load reduction while applying
  the KU effect to a nonleader, but that assertion remains unexecuted locally.

- Complete the broader regression of the now-enabled inventory/leader
  separation: full original-media corpus, application startup, Modern input,
  chest-restoring eye release, top-row highlights, death/revival and any
  remaining direct activeChampionIndex consumers. Verify cross-owner
  scroll/chest close/reopen sequences through normal input, not just explicit
  owner fixtures. Save persistence remains deferred.

- Verify leader/load transitions through actual death and resurrection,
  including a party with no living champions; controlled zero-health
  selection rejection does not cover the lifecycle.

- Extend load verification beyond floor-drop and second-champion isolation:
  Modern composed-HUD leader changes, cross-champion exchanges, full and partially emptied
  open chests, mutation rollback and weight-changing consumption/spells.
  Audit mutation paths that do not publish through m11_refresh_hash and
  compare platform-specific weight values against original media. The
  current load regression shares the F0140 weight decoder with the engine.

- Extend Atari/Amiga original-object coverage to occupied equipment and
  backpack exchanges and complete drag sequences. Independently verify
  source slot geometry and
  archive-to-normalized-dungeon decoding; those remain shared with the
  current empty-slot admission oracle.

- Verify FM Towns scroll baseline/line placement against its own
  F0341/F0644 paths and original layout data. PC3.4 and the tested
  Atari/Amiga editions now have source/data raster evidence; same-state
  emulator captures remain necessary for independent full-render parity.

Reviewed 2026-08-29. Only open work is listed here.

- Extend DM1 chest shutdown and owner-transition evidence beyond the original
  PC3.4 corpus. The authentic PC34 object corpus now closes each chest through
  the normal inventory toggle and verifies its original resident chain.

- Extend original-media inventory interaction verification to chest contents,
  scroll text/pixel equality and supported editions beyond PC3.4. Original
  PC3.4 scroll-eye panel routing and held-object preservation pass in both modes.
  The 611-record PC3.4 Original/V2.1 press/release corpus covers all 30 empty
  slots, a distinct admissible resident per occupied-slot swap, source-mask
  rejections and identity preservation, not complete
  inventory or pixel parity.

- Complete legacy gameplay sound parity. Atari now selects original SND1
  records through a source-locked event map and retained GRAPHICS.DAT bytes;
  verify live event timing,
  arbitration and PSG output against original captures. The authenticated
  English, German and French Atari real-media tests now run with SDL's dummy
  playback device and require every accepted event to add decoded original
  PCM to the device queue; the three known short records must leave the queue
  unchanged. A live food-swallow event also requires one queue increment in
  each tested edition. This proves bounded source-to-queue transport, not audible output,
  queue-drain timing, arbitration under overlapping events or PSG waveform
  parity. FM Towns local and M10 tick events now read F20 unsigned PCM from
  retained media; M10 emission distance attenuation and per-index same-tick
  arbitration pass against English/Japanese original media. Source-owned
  F20 creature attack sound requests now carry F0207's event coordinates
  through the same per-sample tick queue, including the miss branch. The
  EN/JA audio test uses original C04 groups and PCM but constructs F0064
  receipts and moves the party pose in memory; it does not prove a naturally
  scheduled live F0207 attack. Drive a real original-dungeon attack through
  M10/M11, then verify original F20 driver channel scheduling, event ordering
  across separate M11 calls in one game tick and physical M5 speaker output.
  F0207 also requests an attack sound in the Atari, Amiga and PC source
  branches; the newly forwarded M10 receipt follows that call, but its
  overlap/priority behavior on those transports still needs original-media
  verification.
  The PC 3.4 first-monster test now verifies F0195 activation, group movement,
  natural party damage through the C37/C38 sequence, and a player PUNCH with
  paired XP. It does not verify the exact F0207 sound ordinal or waveform.
  Its coordinates and recruitment sequence have not been verified for the FM
  Towns dungeon.
  The FM Towns EN/JA sound test instead
  relocates the party in memory and constructs F0064 receipts from an
  original C04 and PCM; it cannot establish a scheduled F0207 attack.
  Amiga local
  effects now read original signed PCM with the native period; verify
  PAL/NTSC selection, stereo distance volumes and two-pair channel arbitration.
  Consult SOUND.C MEDIA007/MEDIA413/MEDIA488 and each
  DATA.C sound table before reusing any CSB transport: CSB's later sound
  indices and sample maps are not interchangeable with DM1's. Preserve the
  current no-generated-marker behavior while adding authenticated sample
  and live dispatch tests. CDDA/title success does not prove effect playback.
  Capture original F0060/F0061 runtime RAM boundaries for Atari sound indices
  1, 12 and 16 (records 534, 544 and 546): the bounded SND1 decoder rejects
  these original EN/DE/FR streams as short. Record 534 declares 100 samples
  but its 37-byte nibble stream describes 99. Do not invent a final sample
  or read beyond the allocated record to make playback appear complete.
  Hatari 2.6.1 can mount the original English 1.2 ZIP/STX read-only and
  capture RAM/screens through a VBL breakpoint, but the ReDMCSB bundle's
  `tos.img` is EmuTOS (SHA256
  `5393932066f3199a6a653dfd1f1524bb52375ae0ad0831720743c2e015360a2b`).
  The ST/1 MiB run reaches an EmuTOS bus-error screen at PC `00e14aac`,
  not the game sound consumer. Do not admit that dump as gameplay evidence;
  establish a compatible reference boot before taking the SND1 trace. On the
  current macOS host, direct `hatari --help` and `hatari --version` invocations
  also abort in AppKit's `NSMenuBarPresentationInstance` registration before
  emulation starts; the crash report is host-launch evidence, not game runtime
  evidence. No TOS ROM was found in the staged game-data or mounted
  Firestaff-archive trees.

- Compare original Atari pixel captures after the corrected F0497/F0496
  decoder. English, German and French original-media name/all-record checks
  and native CLI/menu/input regressions pass, but are not pixel comparisons.

- Complete Japanese FM Towns M564 catalog translations and rendered-glyph
  verification. All 199 names now pass original-JDATA framing/index/UTF-8
  checks, but these checks do not prove translated inventory/hand-label pixels.

- Complete l10n coverage for every player-facing string in Original and
  Modern/Custom: remaining item/action/spell names and dialog,
  remaining ending text, and every retail sensor/timeline/scroll string. Object and
  action names, F0410/F0381 messages, sensor/timeline text, scroll text, and
  wall inscriptions now cross the DM1-domain presentation boundary. The wall
  path is real-PC3.4 gated through F0168/M648 and has a Swedish Unicode raster
  proof; it is no longer open work. PANEL.C F0351 skill-rank, base-class and
  statistic labels now cross the same DM1-domain boundary in both the live eye
  readout and source-font inventory panel, with Swedish catalog coverage. The
  two authentic PC3.4 F0446 victory messages now also translate after their
  non-prose A/B ordering key is removed and before the message-area publish.
  remaining catalogs and call sites need
  equivalent coverage gates. Decode selected retail bytes first and retain
  them as the stable msgid/fallback; key ambiguous dungeon text by media
  identity plus text index. Never modify or replace original data.
- Preserve the PC3.4 endgame's source clock end to end. ReDMCSB's VGA
  `M526_WaitVerticalBlank` is ~70 Hz; F0446 `Delay(780)`, the final
  `Delay(600)`, F0444 `Delay(300)`, and the 899-pass restart window now
  advance on a rational 70 Hz host clock rather than the 200 ms gameplay
  idle tick. Confirm sequence timing and presentation against an original
  executable capture; cross-platform endgame cadence remains unverified.
- Validate the completed F0128 source-order executor against authenticated
  same-state original captures. HoC sensor/material-plan checks pass with
  French DOS original data (24 directional portraits), but do not render
  pixels. The PC3.4 live pointer sweep separately selects all 24 mirrors
  in Original and V2.1; host window scaling and emulator comparisons remain
  to be verified. Missing-media
  skips must not be counted as completed original-data verification.
  The live
  scheduler validates and dispatches every source step; D3--D1 wall, ornament,
  door, both F0115 partitions and foreground material are callback-owned at
  their square-local boundaries, and the hand-written scheduler-span and broad
  primitive replay paths are gone. No remaining implementation item in this
  section should reintroduce a parallel renderer.
  F0125--F0127 D0 F0104/F0112/F0113 primitives have been migrated into the
  callback and their separate replay deleted, retaining the F0127 split around
  its F0115 Thing consumers. F0127's complete D0C F0115 item, projectile and
  restarted explosion transaction is now callback-owned before F0113; the
  former direct passes, including the source-invalid post-field explosion
  placement, are deleted. F0125/F0126 now consume their D0L/D0R F0115
  creature rows and following F0113 field steps in the same callback stream;
  D0L, D0R and D0C are dispatched as three explicitly targeted callback
  transactions, so D0L's field tail completes before D0R and D0R completes
  before D0C primitives begin instead of using a class-wide D0 replay;
  the unreachable broad D3--D1 stairs fallback has also been deleted, leaving
  each authenticated F0104 stairs step solely owned by its square callback;
  G2028-negative item/projectile routes remain correctly suppressed. Their
  restarted C15 passes now preserve effect-list order, centered/cell identity,
  party-relative cell rotation, and the exact item-696 C3029/C3030 and
  C3061--C3064 anchors. Move each remaining authenticated F0104/F0107/
  F0108/F0111/F0113/F0115 consumer into that callback in source order, then
  delete its replay rather than running both paths. Center-square
  and side-square F0115 routes now consume their authentic one-based
  cell-order word, including the `DOORPASS1 → F0111 → DOORPASS2` partition
  for real floor items, creature groups and projectiles. The final occlusion
  replay now completes D3/D2 outer lanes and D3--D1 normal side lanes one
  source square at a time. D3L2/D3R2 now consume their previously missing
  `DOORPASS1` before F0676/F0677's door occluder; D2L2/D2R2 remain the
  source-authentic no-Thing routes. Normal side and center `DOORPASS1` is
  likewise callback-owned between each route's wall/ornament envelope and
  F0111 door. The callback-owned foreground phase then retains the exact
  `MAIN`/`DOORPASS2`/F0113 order together with F0104/F0108/F0112 material.
  Door-front F0108 is no longer part of that post-door tail: it has its own
  callback phase before `DOORPASS1`, matching the source
  `F0108 → DOORPASS1 → frame → F0110 → F0111 → DOORPASS2` transaction and preventing
  pressure plates from repainting a completed door.
  F0104 wall material for D3--D1 is now callback-owned at each square's first
  scheduler step; the former outer/side/centre wall replay calls are deleted.
  F0107's admitted 13-row wall-ornament family is now callback-owned one
  projection at a time, including D1C's source-owned C346/C026 champion
  mirror consumer, and the old broad and mirror replay calls are deleted. The
  D1C Thieves Eye wall restore is also callback-owned at F0124's square-tail
  boundary after the complete D1C transaction and before F0125; its former
  direct post-scheduler draw is gone.
  D3--D1 normal C15 explosions are now restarted after packed-cell material
  inside every owning F0115 callback, including both door partitions around
  F0111; the once-per-frame global replay is no longer called.
  MEDIA720 D3L2/D3R2 F0107 is now callback-owned from the authentic PC 3.4
  item-696 layout records `C1004 + set*15 + {0,1}`. These are centered/top/
  bottom-aligned anchors resolved with the source bitmap dimensions, not
  inferred G0205 rectangles. Item 558 was ruled out byte-for-byte: its real
  record at `0x25eed` is a 38-byte 16x7 image, not layout data.
  F0111 door frames/panels/ornaments/masks are now callback-owned at the
  plan's explicit door step. F0110 is likewise callback-owned only on the
  four source routes that contain it: exceptional D3R and centre D3C/D2C/D1C.
  The former direct side/centre button replay is deleted. F0104 door frames
  now rasterize through their own preceding callback phase, including open
  doors and D3L2/D3R2, while F0111 owns panel composition only. Replace remaining work only
  with the corresponding
  F0116--F0124 operation, never with a
  host-generated panel or a substitute asset.
  F0111 now resolves a DOOR Thing's Type bit through the current map's real
  `DoorSet0`/`DoorSet1` values, fixing iron/Ra panels on retail maps whose
  sets are not 0/1. F0111 now also consumes the animated Ra door's single
  `M004_RANDOM(4)`, composes the ordinary ornament, D1C Thieves Eye and
  destroyed mask into a complete native temporary door bitmap, applies the
  whole-bitmap horizontal/vertical flip, and only then clips the current
  opening state. The same transaction now owns all eight side-door F0111
  routes, including the exceptional D3L2/D3R2 slices; the old independent
  ornament and destroyed-mask viewport overlays are no longer dispatched.
  The pass1055 closed-D1C comparison remains candidate evidence only. Its
  original pass513 record does not bind F0128 map X/Y/direction or prove an
  F0097-presented frame, so the measured 429/8,448 panel-pixel delta cannot be
  used as a renderer oracle. Obtain an authenticated original same-pose
  debugger capture first, then close any proven differences and add
  route-specific captures for animated Ra, ornament, D1C Thieves Eye,
  destroyed-mask and opening-state variants; do not hide divergence behind a
  tolerance or nearest-neighbour pose match.
- Complete D3L2/D3R2 F0115 material consumers. The live object route now
  consumes the original layout-696 C2500 rows 3/4 through the decoded source
  Thing and GRAPHICS.DAT, including the depth-3 cell gate and C10 blit. The
  scheduler's F0676/F0677 rear/front partitions now own that real object
  pass; they do not borrow ordinary D3L/D3R pane geometry. For creatures,
  MEDIA720 F0115 maps `C14_VIEW_SQUARE_D3L2`/`C15_VIEW_SQUARE_D3R2` through
  `G2033[14]`/`G2033[15]` to raw C3200 rows 3/4 (`DUNVIEW.C:373, 5211,
  5613-5617`). The native raw-C3200 plan now consumes those exact rows and
  rejects blank source coordinates; the same F0676/F0677 consumer draws
  C2900 through its source row and original cell partition. The existing
  helper for ordinary D3/D2/D1 side rows remains separate. What remains is
  capture-backed pixel comparison for those uncommon creature/projectile
  routes, not a host pane substitute.
- Obtain authentic C13-save and original capture corpus for remaining HoC,
  top-row and action routes; bind each to the PC 3.4 runtime before promotion.
  The first required C13 scenario is now identified: the HoC revive alcove
  followed by the immediately lower stair square containing a monster. Capture
  the original route through both poses, preserving the save's dungeon-tail
  owner, active group and event state; do not replace that state with a
  hand-authored Firestaff save.
  The supplied French DOS save pair proves its own backed F0435/F0433 route,
  including direct CLI and start-menu resume, bounded movement, and turns on
  map 5 with its four saved champions, but does not substitute for these
  route-specific captures. A checksum-valid synthetic C13 seed without the
  matching source-owned bones Thing is deliberately rejected at F0435. A
  synthetic fixture may be used only to drive the original runtime to the
  required location and produce a new real-format save; it must never be
  promoted as preservation evidence itself. A usable C13 corpus must
  therefore preserve both the event and its dungeontail owner.
- Extend real-media parity beyond bounded Atari ST and Amiga routes to native
  end-to-end gameplay, input and presentation evidence. FM Towns now has a
  real ZIP CLI/start-menu receipt through TMENU → EDM/JDM. The authenticated
  M12 Version tile is tested selecting JDM without a CLI language override.
  Also covered are the
  18-frame English title plan, source-decoded PRESENTS/DUNGEON/MASTER palette
  transactions, CDDA title track, and its input matrix. The stripped JDM path
  now has its own unique disassembly fingerprint, recovered geometry/data
  owners, real-media C12/C13/C14 palette binding, and a native checksumless
  F20J JDATA dungeon handoff that reaches `levelLoaded=1` directly from the
  retail ZIP. Independent seven-command English/Japanese input matrices now
  pass against each edition's graphics and executable fingerprints. An
  authentic gameplay capture is still required before visual
  parity beyond those startup routes can be claimed.
- Bind an authenticated Amiga gameplay RGB4 table to the native renderer.
  The original v2.0 `dm` producer is implemented and source-gated: its
  in-memory 68000 receipt copies the saved table to a working table, adjusts
  each RGB4 component by one or two toward the target, and invokes the Copper
  builder eight times. It deliberately accepts no fabricated palette. What
  remains is a route-specific original gameplay table/capture that identifies
  the active source and target tables; do not substitute the PC VGA palette.
  The supplied ordinary Amiga save disk is now receipted as an authentic
  `DMGAMEG.DAT` session, but it is format-5/Amiga-compatible save material,
  not a Copper-list or framebuffer capture; it cannot alone identify the
  palette table active at a particular gameplay frame.
- Obtain an authentic nonzero-C1 Amiga format-5 `DMGAMEG.DAT` sample to
  exercise the implemented source-owned ACTIVE_GROUP adapter and additional
  C3/C4 event families. The admitted v2.0 save is a zero-active-group/C53
  session; it proves the full in-memory C1 ownership boundary but cannot by
  itself validate a live group or a non-C53 event route.
- The supplied French DOS ZIP → `dungeon_master.exe` SFX package uses a
  non-solid RAR 2.0 (`unp_ver=0x14`) stream. Native RAR2 decoding is
  intentionally out of scope; the launcher reports it as unsupported rather
  than misreporting the supplied original data as missing.
- Bind V2.2 presentation only to reviewed original material/pixels. Existing
  placeholder or procedural art remains fixture-only.

## Deferred original-data corpus

- Capture original PC 3.4 overlays and cadence for the now implemented F0444
  champion-screen input transition into C3 `THE END` and C005 credits. The
  separate non-victory F0435 restart success/failure branches are now wired
  without host relaunch. The authentic `FIRES` executable statically confirms
  the 900-count pre-decremented input loop; Firestaff now models its 899
  queue/delay passes and falls through to C005 on timeout. Runtime parity still
  requires an authentic loadable save and a rejected/corrupt save in DOSBox,
  including restart success, restart failure restoration, and timeout cadence.
  The live victory path correctly disables restart.

The missing C13 save/capture corpus is deferred rather than a release blocker
for the native media paths currently under active work. When an
operator-supplied corpus becomes available, add its hashes and provenance,
then promote only the routes it directly proves. A fixture-derived save may
exercise the original runtime, but cannot by itself close the preservation
evidence gap.

2026-10-14 I34E DOS launcher/source correlation: ReDMCSB
`Toolchains/Common/Source/DM.C:689-695, 1029-1055, 1087-1112` confirms that
`DM.EXE` is the hardware/configuration launcher: it defaults the game child
to `FIRES`, selects `VGA`, `EGA`, or `TANDY`, and `execl`s the selected driver
with `IBMIO`, the game executable, and options. `MKII.BAT:95-115` builds
`DM.EXE` only from `DMASM.ASM` and `DM.C`; `SWOOSH`, `ANIM`, `SELECTOR`, and
`FIRES` are separate executable targets. Together with `I34E.LNK` and
`STARTUP2.C:1443-1453`, this confirms that I34E FIRES itself loads directly
through F0435 and does not call the shared F0437 title or F0441 entrance.
The parent process chain is in `IBMIO.C:2411-2418, 2559-2572`: IBMIO runs
`swoosh`, then `anim title -ah -as`, then `selector`; selecting Enter or
Resume launches the game executable passed in as its first argument. The
full source route is `DM.EXE` -> VGA -> IBMIO -> SWOOSH -> ANIM/TITLE ->
SELECTOR -> FIRES. `VIDEODRV.C:3856-3992` confirms VGA installs mode 13h and
executes the IBMIO child. The I34E `ANIM` player reads a named animation file
(`ANIM.C:1806-1918`), and `SELECTOR.C:866-1000` builds the entrance/menu view
from GRAPHICS.DAT and handles Enter/Resume/Quit itself. `SWSH.C:1783-2180`
implements the separate FTL logo animation. Firestaff now plays the standalone
I34E title and the selector Enter transition before FIRES; the authentic
`dm1_v1_pc34_native_cli_boot` test verifies this path against PC34 media. An
authentic DOSBox run from the extracted PC 3.4 distribution showed the same
program order. Captures are in local scratch only and do not claim an M5 or
release comparison. The selector already supports Resume, Credits/return,
Quit by keyboard/window close, and its source Quit hitbox; authenticated
original-media regression coverage now exercises keyboard Quit and the Quit
hitbox alongside the existing Resume and Credits routes. Compare the first
runtime viewport against the original DOS capture separately. The existing
C001/Entrance timing captures remain valid Firestaff measurements, but are
not original-I34E parity evidence.

2026-10-14 earlier status (superseded by the direct-launch implementation
below): the bounded LZEXE 0.91 decoder extracted the original embedded
224x136 selector preview from the canonical I34E `SELECTOR` executable (MD5
`165ae5438ce2686ae62f2fbb61f3e831`) and expanded its IMG3 pixels without
bundling game media. A local sanitizer harness verified all 30,464 palette
indices against checksum `00c6756a`; at that point extraction was not yet
connected to the presentation or F8360 door animation.

2026-10-14 F0097 palette correction: Firestaff now preserves the I34E VGA
viewport bank 16..31 and maps it through the selected `G8151`..`G8156` row;
the surrounding screen continues to use entries 0..15. The source-backed
F0097 pixel/palette tests and authentic PC34 CLI boot pass. This closes only
the palette-indexing mismatch. It does not establish that the viewport's
geometry, wall/floor asset selection, title startup, or entrance animation
matches I34E. Capture the same map, party position and facing from original
FIRES and Firestaff, then compare the 224x136 viewport before claiming those
routes as parity.

2026-10-14 I34E TITLE and direct-launch SELECTOR implementation: ReDMCSB `ANIM.C:1975-1980` initializes `-as`, `ANIM.C:2041-2093` handles EN/DL frame records, P8 and PL, and `ANIM.C:2125-2134` applies an ending clear only under `-ae`, while `-ah` retains the palette. The bounded Firestaff parser validates the authentic PC34 `TITLE` SHA-256, dimensions and frame records; it reuses the shared F8288 decoder and presents the source palette with a host timing model. Firestaff runs authenticated `SWOOSH -> ANIM TITLE` before the launcher menu. For direct `--game dm1`, it now also loads the hash-authenticated I34E `SELECTOR` executable and the already matched PC34 `GRAPHICS.DAT`, extracts the original embedded G8250 224x136 preview, applies the source `G8148_ENTRANCE` palette and composes GRAPHICS.DAT indices 4/2/3 using ReDMCSB `SELECTOR.C:F8360` at four pixels per source VBlank. Direct launch is the selector's Enter choice: the source-sized door sequence completes before the existing FIRES/runtime handoff; that route avoids the later C001/F0437 and F0441 transaction. A local authentic-media `--game dm1 --platform pc --debug` probe reports 53 TITLE frames, 32 selector frames, and then `handoff=pc-img3`/`runtime-entered`; the selector CTest validates the extracted preview hash and checks closed/first-open F8360 composition. This does not port interactive SELECTOR input, the R/Q/Credits choices, or button hover/click feedback. As of 2026-10-15, ReDMCSB `SELECTOR.C:934-935,1026-1034` source audio is wired too: Firestaff binds SND3 items 672/673 from the selected `GRAPHICS.DAT`, queues event 1 at Enter and event 2 on the source retrigger cadence, and waits for the final SFX stream to drain. The authentic CLI test checks both queued events. This audio integration still does not establish sound waveform or hardware timing parity. It also does not replace M12's interactive launcher boundary, prove all-platform startup parity, or establish retail-hardware visual parity. Capture and compare the same selector and first FIRES runtime frames against the original PC34 executable before making broader parity claims.

2026-10-14 I34E cadence and integration test: `SELECTOR.C F8353` reaches `VIDEODRV.C F8153`, which waits on VGA status port 0x3DA. The host loop follows the existing 70 Hz PC34 VGA retrace model with rational deadlines rather than the 18.2 Hz DOS tick. A media-gated app CTest verifies the complete direct-launch stage order when authentic PC34 files are available and is omitted when those files are absent.

2026-10-14 FM Towns Entrance micro-dungeon: ReDMCSB `ENTRANCE.C F0797` constructs transient map C255 as a 5x5 wall grid with a south-facing corridor at column 2 and source square 7 open at (1,2); `COORD.C G2067/G2068` places the 224x136 view at (0,33) for EDM and (0,31) for JDM. Firestaff draws that transient map immediately before the original door-frame sequence and changes only that aperture. The first implementation mistakenly read PC34 MEDIA720 records 78/79 and wall IDs 95/96/101/105/106 from the Towns archive. MEDIA020 instead maps floor/ceiling to records 75/76 and the requested wall compounds to records 86/87/88. The corrected receipt reports semantic renderer slots and source record masks; the final-binary archive CTest requires `requested=loaded=0x0000c433`, `source-records=0x00003803`, and no missing records for EDM and JDM. The standalone renderer test uses authentic F20 dimensions and rejects unrelated PC34 graphic IDs. This verifies source map setup, asset-family selection, bounded source-asset composition, and aperture placement, but does not compare rendered pixels to a Tsugaru or retail-hardware capture; broader DM1 FM Towns gameplay viewport parity remains open.

2026-10-14 PC34 M12 menu launch: the authentic startup transition now continues from the I34E `ANIM/TITLE` frames into the source-sized `SELECTOR` Enter door sequence when the M12 launcher accepts New Game. Direct and menu launches share that single selector transition before FIRES, and the preplayed-title marker is consumed at the launch boundary so a later choice of another edition cannot skip PC34's title. `dm1_v1_pc34_native_cli_boot` passed against the original PC34 ZIP: 53 title frames and source VBlanks, 32 selector steps at 70 Hz, captured first/middle/final title frames and closed/step-zero/middle/open selector frames, authenticated matching dungeon data, menu runtime and movement, and 1920x1080 HiDPI-scaled launch probes. The first selector step is deliberately identical to the closed image; the later source frames show progressive opening. Boot-probe mode skips visible startup animation and is checked only for edition/runtime selection. This does not implement interactive I34E selector choices or establish first-dungeon viewport parity against the original DOS executable.

2026-10-18 PC34 selector controls: ReDMCSB `SELECTOR.C` maps `R` and its Resume hitbox to command 3, independently of Enter's door animation. Firestaff now routes keyboard `R` and the authenticated selector Resume hitbox through its existing DM1 Quick Resume intent when a DM1 save is available; the source switch sound plays and the FIRES door sequence is skipped. The Quit button hitbox exits like the source `Q` command. The Credits hitbox loads original GRAPHICS.DAT item 5 with the source C06 palette, waits for a key or mouse event as F8327 does, then restores the closed selector. The extended `dm1_v1_pc34_native_cli_boot` test checks Resume selection and a Credits-return-then-Enter sequence against original PC34 media. Original-frame visual comparison remains open.

2026-10-19 PC34 Resume evidence boundary (historical; superseded by the 2026-10-29 test above): at that time `dm1_v1_pc34_native_cli_boot` used a deliberately missing `no-save.DAT` and only proved that keyboard `R` and the Resume hitbox selected Quick Resume. Authentic PC34 save loading and restored-pose parity were not yet tested. The 2026-10-29 rerun uses the original PC34 `DMSAVE.DAT` and verifies that direct `--save` and selector Resume restore the same party pose and bounded game tick without changing the save bytes. This closes that evidence gap for the tested DOS PC34 paths; other DM1 platforms and physical input remain unverified.

2026-10-15 I34E TITLE lifecycle correction: IBMIO G8102 (`IBMIO.C:2411-2418`) selects `title -ah -as`: ANIM's S flag erases before TITLE, E erases afterwards, and H retains the final palette (`ANIM.C:1880-1898,1974-1976,2127-2135`). The previous terminal wipe was incorrect. Frame timing remains open: PC34 uses raw EN/DL attributes, while the min-five branch at `ANIM.C:2044-2048` is PC98 and F2275 is FM Towns. IBMIO F8114 returns callback decrement 3; F8091 polling and the PIT interrupt path can invoke that callback (`IBMIO.C:671-672,1280-1290,1649-1650`). The TITLE scheduler now uses raw counters, callback decrement 3 and the default BIOS/PIT period (65536/1193182 seconds), resetting before decode and consuming callback boundaries during decode/presentation. Counter debt does not carry across EN/DL assignments. Its host phase starts at title-handler entry; the historical initial BIOS phase and original CPU decode duration remain unmeasured. The 64-chunk pre-erase is still a host presentation approximation. Calibrate against the authentic executable before claiming measured timing parity. There is no source-specified extra final hold or fade in this route.

### Implicit diagnostic archive admission (2026-10-15)

An original PC 3.4 ZIP in an isolated default originals root launches through
ordinary CLI startup, but the former implicit `--boot-probe` loose-only scan
rejected it with `game unavailable`. Diagnostic startup now uses the ordinary
bounded, hash-authenticated intake policy. The regression checks the exact
PC graphics MD5, archive member owner and loaded-level receipt, then verifies
ordinary startup and accepted movement for both offline folder and game-leaf
preferences. This admission check does not prove visual or physical display parity.

2026-10-15 folder-feedback follow-up: synchronous selection and asynchronous
completion now share one message policy. Empty selections retain installation
guidance; candidate-only and warning priorities retain their prior paths.
Both empty-directory regressions and authentic PC34 callback/persistence checks
pass. Native OS dialog presentation and candidate-only UI text still need their
own interaction evidence; callback tests do not establish physical dialog parity.

### Late folder-scan cancellation (2026-10-15)

UI cancellation now wins until the completed worker result is published, even
when its final progress callback ran before Cancel. A deterministic semaphore
regression verifies old selection, runtime source and saved config are retained;
the authentic PC34 variant also preserves playable availability. The interposed
thread-creation test runs on macOS/Linux and explicitly skips on Windows; add
equivalent native Windows execution evidence without relying on sleep timing.
The two full five-game corpus cases were not part of this scoped run.

2026-10-15 CI follow-up: Windows run 38804393070 failed
`dm1_v1_startup_intro_state_machine_gate` while creating a hardcoded `/tmp`
fixture directory. The task-local scratch replacement passes local CTest;
confirm its native Windows result in the next Actions run.

### Selected virtual graphics identity (2026-10-15)

DM1 virtual GRAPHICS.DAT is now authenticated on the exact consumed buffer,
so swapping a selected archive after scan cannot retain its previous graphics
identity. Original-only PC English/multilingual replacement regression passes;
Amiga 2.0 and Atari ST 1.2 still reach loaded probe states. Towns is a separate
unchanged path. Expand equivalent original-media stale-source checks to the
other loaders and native Windows staging; this does not establish full parity.

Explicit edition-selection follow-up (2026-10-15): original-media input tests
reproduced and now block unavailable Multilanguage selection without substituting
English. DM1/CSB/DM2 launch intents follow the gate's recovery policy. AUTO and
platform/version mismatch recovery remain; completed scans recover unavailable
saved editions before interaction. Deferred or cancelled scans must not infer
absence before inventory is known. Deferred original-media tests retain installed
Multilanguage and recover English only when the selected edition is absent.
Original-media pointer routes now cover CSB Amiga and DM2 DOS through the
platform and presentation cards: `csb_v1_amiga_adf_archive_cli_boot` and
`dm2_v1_dos_native_cli_boot` both pass on the installed data. Their scripted
mouse-only routes prove card selection and launch acceptance for those two
platforms, while keyboard routes separately cover runtime handoff. Pointer
selection across the remaining CSB/DM2 platform and language choices remains
open; menu-state fixtures alone do not establish those original-media routes.

### Loose selected graphics ownership (2026-10-15)

The selected loose graphics path now remains authoritative; changed or removed
files cannot silently choose a canonical sibling. Decoding consumes the same
buffer that passed its selected MD5 check. Already admitted virtual and loose
native buffers are reused, and rejected binding tears down the partial world.
Original English/multilingual canonical-replacement and renamed-file-removal
cases pass alongside positive starts. Keep negative Towns/native-edition and
Windows staging expansion open; broad platform/visual parity is not established.

### Native launcher rejection lifecycle (2026-10-15)

FM Towns native startup rejection now clears its already activated partial
world. A complete authentic English launcher starts; removing only the staged
TMENU.EXP link after scan rejects and leaves the state inactive. PC fresh-pool
allocation failure also tears down, but that allocation branch lacks fault
injection evidence. Native Windows symlink staging remains skipped.

Loose Towns inventory follow-up (2026-10-15): scan-time native receipt validation
now rejects incomplete English/Japanese source owners independently. When no
playable edition survives, existing required-file feedback lists the launcher
filenames. Valid Japanese/PC siblings remain available. Program reads use a
1 MiB per-file cap on the same open file; original supported native programs
pass. Virtual archive admission is unchanged and no per-frame I/O is added.
Duplicate native launcher owners are now searched in bounded, hash-matched
loose candidates before edition publication. A broken first copy no longer
hides a complete English copy; the authentic menu handoff and stale-source
rejection are covered. Cross-root fallback is also covered by
`dm1_v1_fmtowns_incomplete_root_fallback_real_media` on Linux with authentic
loose FM Towns files. Per-selected-edition diagnostics in mixed ready
collections and native Windows original-media staging remain open.
Missing/wrong-language dungeon ownership and recovery to a complete duplicate
now have authentic local coverage; both English and Japanese loose native
worlds start with their own buffer decoder.

2026-10-15 explicit Towns file selection: complete loose GRAPHICS.DAT requests
retain their exact owner; incomplete requested owners reject without selecting
a neighboring complete copy. Original-data scan and runtime assertions pass.
Explicit Towns missing-companion feedback now retains authenticated graphics
and identifies missing/wrong-language dungeon data or native programs; normal
menu input and both scan APIs have original-data coverage. Extend equivalent
feedback to other native owners and mixed-collection selected-edition failures.
Mixed loose Towns/PC34 English reports now refresh graphics
and dungeon provenance after incomplete native owners are removed. Both the
full inventory and selected-game scan have authentic EN→JP→PC coverage.
Final surviving loose-owner reports now also refresh Atari/Amiga dungeon
provenance. Original ST12 and A20 English cases pass beside rejected Towns
launchers through both scan APIs. Other native virtual-owner combinations and
native Windows original-media staging remain separate verification work.

2026-10-16 multilingual owner follow-up: original EUDATA regression tests
now prove exact selected-file ownership in both scan APIs, matching required
file provenance and runtime startup. Removing or replacing its standard
dungeon rejects without borrowing an English sibling. Same-directory renamed
original standard dungeons remain supported, as do explicitly supplied French
original dungeons with loose or virtual PC graphics. The subsequent PC language
routing and launcher-feedback entries below cover automatic French/German
selection. Language-only packages, other native owners' companion feedback and
native Windows original-media staging remain open; this is not full edition parity.

2026-10-16 ScummVM audit refresh: current master
`a3cf3746e44070528badfbdbb292edd9dd4e6340` has the same gfx.cpp blob as the
pinned audit above. DOS loadWallSet (3864-3909) skips offset 17 while publishing
the D3R2 buffer in the negative bitmap table. Its actual use depends on the
DOS layout route; no visible ScummVM defect was established. Firestaff's native
C10 maps to graphics 103 (86+17), consistent with original DUNVIEW.C
F0095:2153-2165. Preserve that original mapping. ScummVM's
setMultipleColorsInPalette (6108-6157) substitutes its dungeon palette for
G8175_CREAT_PAL, so native video-driver tables remain authoritative. Source
comparison found no newly proven Firestaff defect and did not execute ScummVM.

2026-10-16 native companion compatibility follow-up: original-data tests
reproduced scan admission of an incompatible PC34 dungeon beside ST12 graphics.
Loose and virtual native admission and retained runtime buffers now reject
the three known little-endian PC/Towns originals, sharing their exact identities.
ST12 and A20 English original startup, both scan APIs, all three loose foreign
replacements and restoration pass; explicit PC custom dungeon paths retain their
existing tests. Virtual ST12 own/PC/restored pairs and mixed ready-PC collections
also pass. Selected physical archives now exclude neighboring editions, including
late native preservation recovery after parent-directory scanning. Amiga demo,
A20 and A36 CLI probes retain their exact archive-owned dungeon reports; A20 also
passes a relative selected path. This does not establish arbitrary custom-format
validation or edition-exact compatibility for every native dungeon. Verify remaining
native owner combinations and archive-reader limits; native
Windows original-media staging remains open.

2026-10-16 duplicate virtual-owner follow-up: original ST12 ZIP copies reproduced
an incomplete first owner hiding a complete same-graphics installation. Bounded
container-aware candidate enumeration now selects a complete default owner,
including its startup companions, while explicit bad archive selections remain
terminal. Focused authentic-media coverage passes both scan APIs, exact graphics
and dungeon receipts, actual native runtime handoff, overflow without partial
results, and distinct same-hash members within a single ZIP. A20 without SWSH
is rejected; full original A20/A36/demo CLI probes load their worlds. This does
not establish every archive format/platform combination or visual parity.
Existing container/depth limits still apply. The later renamed-A20 follow-up
below extends generic ZIP/ZIP/OFS-ADF discovery; other disk formats remain
subject to their existing readers.

2026-10-16 late native admission follow-up: an incomplete canonical Amiga demo
could overwrite an already complete duplicate before final validation, hiding
that working installation again. Native Amiga admission now verifies full
same-owner startup completeness before changing any version or required-file
receipt. Authentic demo duplicate discovery, runtime handoff and explicit bad
source rejection pass both scan APIs. Demo coverage accepts the optional
FIRESTAFF_DM1_AMIGA_DEMO_ARCHIVE original-media path and does not depend on
Atari media being installed. Other native preservation shapes still need their
own original-media cases; this does not establish arbitrary archive parity.

2026-10-16 renamed A20 follow-up: the unchanged original retail archive failed
CLI startup under an arbitrary outer ZIP filename. Generic nested disk discovery
now routes ZIP/ZIP/ADF through the existing bounded OFS visitor, preserving all
actual container/member names. Both scan APIs discover an original archive alias
as an explicit file and through an isolated directory; all four handoffs load
its original world. Final focused CTests pass 2/2 (9.57 s), with demo original supplied
and no media skips. This covers the existing OFS decoder, not arbitrary Amiga
raw/MFM disks or multiple matching disk members within an inner ZIP.

2026-10-16 selected native missing-world feedback: original ST12 and A20
explicit loose graphics were incorrectly reported missing when their own dungeon
was absent. Unavailable DM1 scans now retain a separately authenticated selected
original graphics receipt after final launch gates, without restoring edition
rows or availability. Both APIs and ordinary menu input identify the missing
dungeon, and direct runtime remains blocked. Other missing native startup
companions, incompatible-world diagnostics and mixed-collection edition-specific
messages remain separate coverage gaps.

Source-audited next diagnostic cases (not yet original-media UI reproductions):
`m12_select_dm1_loose_file` clears incomplete native rows, after which
`m12_fill_required_files` may use the game-wide dungeon hash alternatives.
That list includes incompatible PC/Towns originals, so verify the selected
native sibling independently before publishing its dungeon receipt. An A20
world with missing SWSH also needs a dedicated startup-companion diagnostic;
otherwise both base roles may match while availability is correctly false and
the menu falls back to generic VERIFIED GAME DATA text. Preserve admission
and exact selected-source boundaries while fixing these reports.

2026-10-16 selected-owner role follow-up: authentic ST12/A20/A36 originals
now reproduce and cover incompatible PC/Towns dungeon diagnostics, independently
verified world receipts, and missing A20 SWSH/A36 VDEO.FTL. Default-world
identity and startup-companion readiness are separate shared checks; the report
reuses both without restoring availability or edition matches. Original-data
menu input identifies the actual missing role. Both scan APIs, explicit runtime
rejection, restored native starts and mixed surviving-owner reports pass. The
A22G `a22g-four-files` tuple now has original-media CLI and start-menu coverage;
source-reviewed alternate-tuple equivalence and its virtual-archive diagnostic
remain open.

2026-10-16 explicit archive diagnostic follow-up: selected unavailable DM1
archives now recover independently authenticated original graphics within that
exact physical owner and reuse the world/startup role checks. Authentic A20
without SWSH and ST12 with incompatible PC world cover both scan APIs, precise
same-owner receipts and ordinary menu refusal. Full ZIP scanning previously
cleared the more precise DM1 failure report after checking other games; it now
preserves only the bounded required-file rows through generic initialization,
without restoring versions, availability or runtime directories. Batch diagnostic
lookup chooses one graphics path per catalog hash; this does not prove complete
intra-archive duplicate diagnostics or directory-selected/mixed-edition messages.

2026-10-16 explicit ADF ownership: direct original Amiga 3.6 disk selection
previously launched a neighboring canonical Amiga 2.0 archive. DM1 intake now
keeps the selected OFS disk as its source root; shared CSB/DM2 per-game search
classification remains unchanged. Full file inventory retains the existing
per-game discovery paths and only accepts a selected container's own files.
Raw/MFM protection formats, every edition and complete visual parity remain
separate requirements; this change does not add a universal ADF decoder.

2026-10-16 PC multilingual language routing: ReDMCSB FILENAME.C F0745 and
STARTUP2.C select DUNGEONF.DAT/DUNGEONG.DAT for French/German. Runtime now
binds these choices to the selected multilingual graphics owner and validates
the retained original buffer against that language's complete-file hash.
The authentic French/German bodies omit a checksum trailer; the separate
bounded body reader follows LOADSAVE.C F0434's optional-checksum behavior
without relaxing generic save-tail validation. Language-only
packages now use an explicit EN/FR/DE scan policy carried into the result
snapshot. CLI overrides apply before the first scan; menu language changes
rescan the selected source asynchronously and reject stale-language results.
The same chosen-world policy controls admission, file reports and A36 runtime
preparation. Unspecified scanner calls retain the existing English policy.
Original-media coverage includes PCML/A36 French/German loose installations
without the standard world. Full language/platform coverage remains open.
Complete in-game translation and other multilingual platforms remain separate
work; this change targets original PC34 dungeon-language routing.

2026-10-16 PC multilingual launch feedback: a requested French/German world
is now revalidated at the launcher input and intent boundaries. Missing or
incorrect selected-language originals produce the existing localized missing-data
dialog naming only DUNGEONF.DAT/DUNGEONG.DAT. AUTO uses the actual chosen
edition rather than a stale saved version. The rendered launch gate remains
an inventory snapshot and performs no added language-file I/O. The subsequent
scan-policy fix above also covers language-only-package discovery.

2026-10-16 A36 original language worlds: CLI/menu language selection now
routes French/German to the selected Amiga 3.6 owner's DungeonF/DungeonG
compressed originals. Authenticate those exact retained bytes before native
decoding and retain their full declared decompressed lengths, as for the same
payloads in the earlier French/German releases. Original ADF, ZIP and loose
world startup are covered; wrong or missing language files reject without
borrowing English. Full source-language graphics selection via G2004 is now
implemented and covered by the Amiga 3.6 original-media graphics test above.
Explicit language inventory now admits supported originals without the
standard world, using the scan policy described above. These world-loading results do not establish full translated or visual parity.

2026-10-16 direct Atari ST disk coverage: the shared 1.0a/1.0b/1.1
original-media regression now selects an unwrapped uppercase-extension STX
beside an independent identical disk copy and its wrapped archive. CLI checks
require the expected graphics identity and loaded world; CLI and M12 loading
both require graphics and dungeon paths rooted in the explicitly selected disk.
The separate wrapped route retains interactive Hall of Champions, C127 selection
and movement checks. Direct original STX 1.0a/1.0b/1.1 now also complete the active Hall
startup, C127 ordinal-14 confirmation and subsequent movement through M12
(see DONE). The shared original-media regression runs both wrapped and raw
owners and retains exact provenance and original graphics hashes. Other
champions/routes and complete platform startup coverage remain open.

2026-10-16 startup-test scope correction: FIRESTAFF_FAIL_IF_NO_LAUNCH checks
whether a launch transaction was accepted, not whether the world finished
loading. An original PC34 SWSH interruption reports launchedEver=1, active=0,
levelLoaded=0 and exits normally even with that guard. A scan-time interruption
reports launchedEver=0 and a failing exit status for both CLI and menu. No
cleanup-guard defect was established; do not move it based on the earlier
short-duration observation. Functional startup proof must additionally require
a loaded world and its exact original graphics/dungeon provenance.

2026-10-16 language-scan cancellation: an interrupted language worker leaves
its previous inventory intact and preserves the requested language. The user
can now retry explicitly through Start; BACK and Update do not restart scans.
Quick Resume and Load return to their own views for the repeated action rather
than redirecting to New Game. Retry and the language snapshot gate apply only
to built-in DM1 catalogue entries. Worker creation failures use the existing
failure dialog with the original return view; allocation-failure injection and
native OS thread failures remain unexecuted integration cases.

2026-10-18 native Amiga launcher backup fallback: ReDMCSB LOADSAVE.C
F0435:2555-2584 opens the language-matched BAK when opening DAT fails, then
renames the backup over the primary at F0435:2901-2908. M11 and M12 now share
the matching DMGAME/DMGAMEF/DMGAMEG BAK path resolver. M12 offers Continue from
that sibling only when reading the configured DAT fails; an existing but
rejected DAT does not unlock the backup. Firestaff keeps original media
read-only and does not perform ReDMCSB's promotion rename. Authentic Amiga v2.0
tests verify the nested BAK is accepted by M11 and that M12 recognizes a
backup-only virtual disk made by changing only the primary file's directory
entry in an in-memory-derived ADF copy. Header, all five parts and dungeon-tail
authentication remain required. Other Amiga save formats and
nonzero-active-group corpus coverage remain open. Audit the PC multilingual
DMSAVEF/DMSAVEG browser filename variants against authentic saves separately.

2026-10-16 PC installation layout: original multilingual data under EUDATA
now authenticates the installation root's uniquely named SWOOSH. Both scan
APIs reject wrong original bytes, missing SWOOSH and arbitrary child directory
names; standalone original EUDATA transport behavior remains covered. Source:
FILENAME.C:45-51 and IBMIO.C G8102:2411-2413. Full desktop/platform coverage
remains open.

2026-10-16 CI handoff seed: launcher-option tests now explicitly exercise stale
English rejection followed by completed German snapshot admission. Production
language gates remain unchanged. Confirm the resulting Actions matrix before
claiming Windows/Linux/macOS execution of this corrected test.

2026-10-16 mixed-case Atari selection: full inventory now restores the selected
DM1 .StX owner rather than losing it after a same-hash neighboring disk wins
initial discovery. Original ST12 coverage checks both scanner APIs and ordinary
M12 initialization; actual ST11 full-menu startup reaches the first active Hall.
Mixed-case ST/MSA preservation inputs and other editions retain separate corpus
coverage requirements. Check the analogous CSB extension predicate during the
CSB phase; the DM1 reproduction does not establish CSB runtime behavior.

2026-10-16 Apple IIGS native intake: original G20E/G21E 800 KiB logical ProDOS
volumes now expose authenticated root/subdirectory files through raw PO, ZIP,
nested ZIP and native 7z APIs. No extraction/cache or new game admission follows.
The complete volume structure is checked before callbacks, and one reusable
buffer is reserved before delivery. Extended forks, DOS sector reordering and
2MG wrappers are outside the current reader. Windows execution still needs
original-media verification; CI compilation is a separate gate. Preflight has
bounded block/entry/depth/path counts but no cooperative cancellation callback.

2026-10-16 IIGS integration map (superseded): this entry recorded the intended
catalogue, same-volume ownership, GS runtime and metadata dispatch before those
owners were connected. Direct CLI and M12 startup for G20/G21 are now covered
by the authentic-media tests listed in the 2026-12-01 correction above. Native
audio-device behavior, remaining creature/projectile consumers, and complete
campaign/platform parity remain separate work.

2026-10-16 native GS audio source audit: SOUND.C F0062:767-791 and
F2189:809-856 use BE16 sample length plus signed 8-bit PCM, converted to
DOC unsigned bytes with zero remapped to one and a separate stop marker.
DATA.C:478-533 owns 34 event specs; later effects use records 563-574, while
538/548 are unused placeholders. Do not decode only the legacy 533-555 range
or borrow an Atari RLE/Paula/PIT cadence. F0060:933-1050 uses 15 stereo voice
pairs, native distance/master-volume quantization and DOC frequency increments.
This source audit predates the native audio owner below, which authenticates
the program tables and samples and implements stereo transport. Hardware
recording comparison remains open; other platforms' playback wrappers are not
native GS timing/voice substitutes.

2026-10-16 IIGS prerequisites (historical): same-disk installation ownership,
catalogue/CLI/M12 startup, game-view metadata, input, and native sound-request
owners were integrated and covered by later entries. The surviving gaps are
hardware audio-output verification, unbound source-specific consumers, and
complete campaign coverage. Installation candidate-overflow and allocation-
failure injection remain unverified.

2026-10-16 ScummVM source reconnaissance: PC and Amiga use distinct wall banks,
layout/clipping and palette handling. Check HoC material/parity and completed
composition/presentation against ReDMCSB before changing rendering. ScummVM's
20 ms VBlank assumption and altered command-queue cooldown semantics are not
cross-platform original timing evidence; no new runtime bug was proven by
this read-only comparison.

2026-10-16 native IIGS runtime integration audit (historical): the original
WORLD constructor and per-world GS creature profiles were subsequently wired
into native startup and runtime. Full GS CREATURE_INFO is 27x26 bytes at
original program offset 45084, MD5 a158c8dd19f97c8cd4a8b905ff5d0e6a (both
G20/G21). Scorpion Properties is 0x299B, versus PC 0x29AB. Fresh-pool G0236
values are shared with PC in the original source; compiler flags F0306/F0307
are both zero for GS. The remaining rendering, input, and audio consumers are
tracked by the later IIGS entries below.

2026-10-16 IIGS native gameplay profiles (historical): G0243 rows now bind per WORLD after
F0881 reset and before F0195 activation. Native-aware WORLD/M11 lookups,
compiler/skill flags, clone/reset/free and hash identity are implemented and
covered by targeted original tests/source review. No global platform switch.
All 27 defense, size and poison helper inputs exactly match GS originals;
these shared pure helpers can stay shared. The integration steps listed at
the time were completed in subsequent entries. Native audio-device parity and
complete campaign coverage remain separate. Save serialization of GS
profile/admission is deferred.
Full builds/sanitizers remain on trv2; the host name still fails to resolve,
so this batch used bounded local builds and local-original targeted checks.

2026-10-16 IIGS CLI/M12 first-world startup is now exercised for both original
editions, including native keyboard turns, HoC forward/back steps, idle and
restart. Both scan APIs and launch preparation keep all four files on the
selected ProDOS disk; wrong/incomplete owners fail closed. Native diagnostic
phase is dm1-iigs-runtime; title counters stay zero because no title ran.
This is not complete game/platform support. Next bind native champion/mirror,
mouse, inventory/spell/interaction paths and the remaining door/ornament/
creature/scene consumers; complete source intro/entrance and DOC playback.
Basic source floor/ceiling/walls and HUD are drawn, with visual parity deferred.
Do not promote this constructor/first-world proof to a complete IIGS campaign.

Additional source-discovery evidence: the FM Towns AUTO comparison passes
with its original archive basename beside an authentic IIGS disk. The same
original Towns archive linked as towns.zip was not detected in that mixed
root. Investigate renamed-archive discovery separately; do not claim the
canonical-name priority test proves arbitrary archive-name handling.

2026-10-16 follow-up: the original FM Towns ZIP is now discovered by its
whole-container fingerprint, including the existing large-original-file
hash admission. The mixed `towns.zip`/IIGS CLI regression passes and retains
FM Towns AUTO priority. Inner graphics/world authentication is unchanged.
Renamed repacked containers are not covered by that original fingerprint.

Native IIGS mirror selection, cancellation and resurrection now preserve
original equipment ownership and bind all twenty gameplay skill experiences
and seven lifecycle statistics. Both original editions exercise ELIJA through
ordinary HoC movement, without a synthetic champion or relocation. This is
partial recruitment coverage, not proof for all 24 champions.

2026-10-16 equipment follow-up: native F0299/F0301 bonuses and activation
are wired in original Thing order, including typed/raw object synchronization.
Real walks to ZED, CHANI and BORIS verify torch activation, Moonstone maximum
mana and Rabbit's Foot Luck through selection/cancel/accept and later ticks.
An actual original scroll verifies its source-defined opening/icon operation.
The 24 original mirror chains contain no scroll, Jewel Symal or Illumulet;
their recruitment activation branches lack original runtime coverage. Other
modifier branches and all remaining heroes also need authentic checks.
Native IIGS reincarnation/rename is now source-wired through F0281/F0282,
including the G20/G21 no-halving rules; original-media runtime coverage is
still outstanding. Remaining: full inventory/spell/interaction and scene
consumers, intro/entrance and audible DOC playback. Visual parity remains
deferred.

2026-10-16 first-descent follow-up: native movement/idle now uses the live
source movement queue, including floor effects and timeline dispatch. The
original HoC exit sensor opens its door; the real stairs reach map 1 with
all fifteen original C04 owners and native profiles. The existing F0194/F0195
transaction owns the map handoff; arrival events remain due on the following
tick. Native periodic effects retain 512-tick torch decay. Native Draw uses
the admitted F0337 light row from GS metadata, with interface colors separate.
Original-media checks distinguish a dimmer row from the old forced row 0.
The shared light admission now accepts bounded ordinary hand objects as zero
light and uses torch charge without an extra Lit condition, as F0337 does.
Remaining interaction, scene, intro and DOC gaps above are still open;
timeline-driven transfers and further levels need authentic runtime checks.

2026-10-16 ordinary IIGS inventory follow-up: native source tables now own
opening, hero switching and thirty body/backpack slots, with native icon banks
and source equipment removal/addition. Original torch/Moonstone/Rabbit's Foot
and occupied cross-champion swaps have runtime coverage. Inventory selection
must remain separate from leader ownership. Remaining: chest contents,
eye/mouth and consumption, native names/scroll text, reincarnation, rest and
all other interaction gaps. Savegame work remains deferred. Derived maxLoad
still needs source F0309 recomputation after strength/stamina/wound/Elven Boots
changes; these current gear cases do not prove that behavior. DOC playback,
intro/entrance and complete scene/campaign functionality remain unfinished.

2026-10-16 maximum-load correction: native IIGS now refreshes capacity
through the existing full F0309 routine, including original Elven Boots.
Both original LINFLAS recruitments and real inventory removal/re-equipment
prove 490/460/490 without changed champion or object fixtures. This closes
the stale-capacity/boots gap above. Runtime capacity under authentic wound,
stamina-depletion and strength-changing equipment scenarios still needs
coverage; these are not proved by the unhurt full-stamina LINFLAS case.

2026-10-16 native food follow-up: G0242 is decoded from offset 45068 in
both authenticated programs and checked over its full 16-byte original span.
Original SYRA Apple consumption is wired to the selected recipient with native
mouth frames and four presentation-gated Delay(8) waits. The host cadence is
an explicit nominal NTSC 60 Hz profile. Toolbox Reference Volume 1 pp.14-48/49
states that SetHeartBeat counts VBL interrupts; p.14-12 documents the machine's
50/60 selection, which these original game bytes do not select. PAL 50 Hz and
exact hardware-frequency validation remain open. A real-media test now covers
one charged-water-flask route and a controlled original-potion use. Natural
campaign access to potions, waterskin variants, the empty-hand food/water panel
and remaining chest/eye/interaction paths still need coverage.
Reference: https://mirrors.apple2.org.za/ftp.apple.asimov.net/documentation/programming/65816_gs/Apple%20IIGS%20Toolbox%20Reference%20Volume%201.pdf

2026-11-01 IIGS potion transaction: `m11_dm1_iigs_startup_real_media` finds
the original KU potion (type 7, power 128) in each authenticated campaign's
Thing lists, uses ordinary M11 pickup and the inventory mouth pointer, then
checks the ReDMCSB `PANEL.C:F0349:1863-1865` +8 strength effect, original
potion-to-empty-flask conversion, icon and single hand ownership for both 2.0
and 2.1. The test places the party on the original item square to isolate use;
it does not prove the campaign route or potion discovery. Other potion effects
and natural access remain unverified on IIGS.

2026-10-16 native audio follow-up: authenticated DOC bank, 15 stereo pairs,
64 KB source page allocator/eviction, rational scan clock and isolated SDL
transport are implemented. Native local/positioned/pending routing uses GS
sound IDs and original channel lookup. Both original editions verify complete
PCM against an independent scalar oracle, residency and ownership; SDL dummy
transport verifies format, volume, callback progress, pause/resume and teardown.
This closes the previously unbound DOC-backend gap for the wired requests.
Original party-enter audible floor sensor C01 now has a native request at its
triggering square; the Hall exit pressure plate is covered with original media.
Remaining: wall-click and WORLD object/group audible sensor receipts, original-
runtime projectile/creature sound scenarios and hardware recording comparisons.
The old host metallic/switch substitutes are deliberately not used for GS.
The native wall-bump path now uses F0286 and the WORLD pending combat/F0889
boundary in source order; original-media tests cover the living ELIJA collision.
Nominal clock 7159090 Hz and fixed host headroom remain explicit profiles.
Hardware reference: https://www.brutaldeluxe.fr/documentation/cortland/v4_13_EnsoniqDOC.pdf

2026-10-21 IIGS native entrance follow-up: after F0437 and opening the
selected G20/G21 world, Firestaff presents the original C004 entrance page
with C002/C003 closed doors, waits for a fresh mouse click in the native Enter
region, and runs the 31 F0438 door frames at nominal 60 Hz. F0439's inline
column-major C255 map is rendered from the selected original GRAPHICS.GAME
through the native IIGS wall/material compositor; the loaded campaign map and
party pose are restored immediately after rendering. Direct CLI and selected
M12 menu tests exercise both original editions and require the C255 route and
mouse click to dispatch C200 before the final frame. ReDMCSB IIGS ENTRANCE.C
F0439 constructs C255 inline; STARTEND.C F0797 is the equivalent helper used
by other builds and is not called on this path. Exact F0128 pixel parity,
native GS cadence, credits/bonus/resume commands, source audio sequencing,
and visual parity remain open. This is not a full IIGS entrance parity claim.

2026-10-21 IIGS ZIP launch verification: the original preservation Software.7z
is unpacked only by the test harness and its seven unchanged source disks are
repacked into a private ZIP. M11 admission, direct CLI boot probes, native
first-world ownership and restart/input checks pass from that ZIP with
external archive tools disabled. The user's original 7z remains byte-identical.
The built-in 7z reader does not enumerate this multi-member solid archive, so
runtime use of that exact 7z still requires the explicit external archive-tools
option; ZIP is the tested native route. Failure diagnostics now identify the
IIGS startup stage and selected owner when debug HUD tracing is enabled.

2026-10-21 first-encounter platform check: the authentic DM1 HoC route now
verifies first-door pointer activation, arrival at original group 169, native
creature attack behavior and player PUNCH experience on PC 3.4, Amiga 2.0,
Atari ST 1.2, FM Towns English and Apple IIGS 2.0/2.1. FM Towns uses its
authenticated ZIP through M12 and its own source graphics identity; the test
does not substitute Amiga or PC data. All five platform checks pass locally
against the installed original media. This closes the first-encounter combat
coverage gap for these editions, not complete campaign/runtime parity. Visual
parity and the other unresolved platform interactions remain separate work.

2026-10-21 melee damage assertion: first-encounter tests now compare the full
original group's HP before and after player PUNCH. Amiga and FM Towns can
legitimately miss the first attack while still producing the source-defined
reduced experience award, so their real pointer-driven action is repeated only
after its native cooldown until a hit is observed. The test fails if the action
cannot be repeated or no hit lands within 24 attempts. PC34's authenticated
first PUNCH currently hits and is checked directly. Four installed editions
pass this combat-damage check; this proves that damage can land in the tested
first encounter and does not prove complete combat parity.

2026-12-04 PC34 natural campaign prefix: a separate original-media regression
now kills the first mummy through the action menu without shield/stat edits,
then picks up the original Gold Key, consumes it at its C004 keyhole and walks
through the opened map1 (1,3) door. It verifies key ownership and raw/decoded
pool reclamation. Later key/puzzle routes and the next-level exit still need
continuous ordinary-input coverage; this is not a complete campaign run.

2026-10-22 PC34 HoC stair torch interaction: the original TORCH Thing at map
cell (3,14), beside the first stairs, is rendered from PC34 GRAPHICS.DAT and
can be collected through the real C080/C05 pointer route. The original C127
mirror route admits a champion before the authentic C013 storage sensor is
clicked; the same original Thing then moves into the leader hand and leaves
its wall cell. The C508 action-hand transaction equips it, after which the
original F0337 light calculation reports level 100 and palette row 0 on map 1.
The regression now uses the real PC34 stairs command from the original stairs
cell at (3,15), rather than assigning map 1 in the fixture, and verifies that
the same equipped torch provides light after the actual transition. This
confirms the route needed to carry light into the first dark level; it does not
establish complete gameplay parity.

2026-12-04 wall storage follow-up: the HoC torch now also returns to its
clicked C013 wall face and can be recovered with exactly one live owner.
PC34, Atari ST 1.2 and Amiga 2.0 pass with a controlled cell-0 hand reference,
followed by their existing equipment/stairs/light route. C016 insertion follows
the same source cell rule; later campaign exchanger interactions remain open.

2026-10-23 HoC stair torch cross-platform interaction: original-media M12 to
M11 regressions now cover Atari ST 1.2, Amiga 2.0, and FM Towns. They verify
the map-0 wall at (3,14), stairs at (3,15), ornament sensor 0x4c98, storage
sensor 0x4c07, and TORCH Thing 0x5463. Each test admits an original C127
champion, picks up the wall torch through C080, equips it in the action hand,
descends through the original stairs command, and requires positive F0337
light on map 1. All three CTests pass against the installed unchanged
archives. They establish interaction for these editions and do not assert
wall pixels.

The IIGS startup regression also covers both original 2.0 and 2.1 software.
After recruiting ELIJA and walking the authentic HoC corridor to the stair
wall, it verifies both sensors and Thing 0x5463, picks up the torch with a
viewport click, equips it through the native inventory route, and descends via
the original stairs command. F0337 reports positive light on map 1. The test
first reproduced the missing pickup: the native pointer handler only
forwarded the D1C door-button rectangle. It now routes left clicks within the
native viewport through C080, while inventory and champion controls keep
their native GS hit tables. Both IIGS editions pass. No IIGS wall-art
assertion is made. This still does not establish complete DM1 gameplay parity
across all platforms.

2026-10-24 PC34 debug event coverage: the authentic native SDL HoC regression
also requires `--debug` to report champion selection and pointer actions, plus
the source health change from the original resurrection route. This checks
that gameplay diagnostics include actions and health transitions in addition
to the existing five-second process CPU, RSS, virtual-memory, and frame
telemetry. It does not claim that every combat event is covered by this test.
2026-10-26 F20E/F20J top-row asset admission: the original Towns
`GRAPHICS.DAT` libraries contain the exact source-sized status box (graphic
8, 67x29), champion strip (28, 76x14), and three slot-state surfaces (33-35,
18x18) expected by the shared top-row renderer. The authentic-media graphics
test now checks these five dimensions and requires the shared top-row source
receipt to accept them in both DATA and JDATA. This rules out missing or
wrongly sized source assets as the reason for a blank F20 HUD;
runtime palette/font/material admission and final top-row composition still
need a source-backed F20 test before changing the renderer gate.

2026-10-26 FM Towns F20 HUD admission: the shared champion-panel material
receipt now admits the native F20E surfaces (including its 90x15 C032 and
43x7 C015) and the source-verified compact F20J C032 (53x17). The real-media
graphics test loads the FM Towns M653 directly from GRAPHICS.DAT asset 557
and checks both English and Japanese libraries. M11 now supplies the verified
F20 dungeon palette to the top-row consumer. Source-native F20 top-row zone
geometry and an original-frame pixel comparison remain open; this is not full
FM Towns HUD parity.

2026-10-26 F20 wall inscription font: ReDMCSB `DEFS.H` assigns
`M648_GRAPHIC_INSCRIPTION_FONT` to GRAPHICS.DAT index 120 for MEDIA020,
including F20E/F20J; PC34 assigns it to index 258. Authentic English and
Japanese F20 libraries confirm index 120 is 288x8, while index 258 is 62x21.
Firestaff previously requested PC34 index 258 unconditionally, so the native
F20 `F0107` inscription route could not admit its 288x8 M648 raster. The
renderer now selects index 120 for Towns, keeps the PC34 path at 258, and
skips PC-only G0202 wall patch admission because F20 draws into F0635's C1000
inscription zones directly. The real-media regression now checks both editions.
This verifies native font source selection, not full inscription pixel parity.

2026-10-26 F20 champion-HUD layout: a bounded resolver ports the relevant
COORD.C static F20 records and F0635 placement/clipping rules. The G3034
champion rows (150..218), G3038 portrait rows (110..116), and load rows
(553..555) are shared by
F20E/F20J; tests cover both editions. M11's DM1 Towns top-row failure/clear
path now uses F20 zone geometry for champion boxes, portraits and hand slots
instead of PC34 rectangles. The successful DM1 Towns path draws C028's four
19x14 party icons through C113..C116 and the selected inventory champion's
packed 32x29 portrait through C175..C178. The 2026-10-26 follow-up binds
non-selected champion names to M653 asset 557 and the C159/C163 F0635 zones,
and source-driven health/stamina/mana bars to C195..C206. Hand widgets remain
source-bound through C211..C218, F0291 frame materials and F0038 object-icon
materials; the 2026-10-27 original-media follow-up below verifies this bounded
route. F20 C028 backgrounds use DATA.C's fixed G0046 values; unlike
MEDIA720, F20 does not apply the invisibility palette remap. Pixel and
geometry tests cover F20E/F20J C028 and C175
placements. This is bounded core HUD work, not a fixed or parity-tested F20
HUD. Add an M11 framebuffer capture against the original game before claiming
visual parity.

2026-10-27 F20 hand-widget material follow-up: the DM1 Towns renderer now
draws source-resolved empty, wounded, acting and occupied hand slots in the
F20 champion zones. `test_m11_dm1_fmtowns_graphics_real_media` passes against
the installed original FM Towns archive; it checks C211..C218 zone geometry,
original 18x18 frame graphics 33/34/35, and the original Apple icon atlas
region for both English F20E and Japanese F20J. Its pixel composition check
does not capture the live M11 framebuffer or compare it with an original-game
frame. Hand-widget parity and full F20 HUD parity therefore remain open.

2026-10-30 Apple IIGS CLI and M12 startup retest: the authentic-media
`firestaff_iigs_cli_real_media` CTest passes for original G20 (2.0) and G21
(2.1) data. Its direct `--game dm1 --platform apple-iigs` boot probes reach
the active native dungeon runtime; the no-game launcher independently scans
and selects each original edition, runs its title and mouse-controlled
entrance, and reaches the same active runtime. The test also verifies the
source graphics digest and leaves the original PO payload unchanged. This
supersedes the 2026-10-16 notes that CLI/M12 IIGS startup integration was
still pending. SDL's dummy driver does not verify physical IIGS hardware,
native audio output, first active Hall movement, or visual parity.

2026-12-01 Apple IIGS split-root menu recovery: the no-game M12 route now has
an authentic-media regression for a first `FIRESTAFF_DATA` root containing only
the original Savedisk.po and a later `FIRESTAFF_ORIGINALS_DIR` root containing
the complete original Software.7z archive. Split-root G20 reaches the native
first dungeon frame; the existing single-root G20 and G21 routes also pass.
Archive and savedisk hashes are checked. This covers default-root recovery
through the IIGS menu; an explicit `--data-dir` remains scoped to the requested
root, and this result does not establish full IIGS campaign, physical-audio, or
visual parity.
# ReDMCSB F0906/F0907 — Amiga retail original-disk check

The ReDMCSB A20 startup path checks sector 11 for its release copyright;
MEDIA441 A20E/A20F/A21E builds fall back to F0907, which checks the boot-sector
checksum and compares copyright bytes including the embedded NUL. Firestaff
reads the raw ADF from direct and ZIP-to-ZIP archive paths before the SWSH intro
and validates these checks. The authentic A20E disk has a zero-filled sector
11 and passes the F0907 fallback. Unit tests reject short, malformed, and
tampered records; the real A20E graphics-media test and nested-archive CLI boot
regression pass. This covers the identified Amiga startup lane, not other
platforms' source-specific startup checks.

# ReDMCSB F0039 — slot-box icon index

The source-symbol inventory maps `OBJECT.C:515-526`
`F0039_OBJECT_GetIconIndexInSlotBox` to the Firestaff PC34 `G0030` table
adapter. The focused regression checks all 46 fixed entries, adapter
delegation, and invalid-index handling. ReDMCSB reads the current mutable
`G0030.IconIndex`; `F0038_OBJECT_DrawIconInSlotBox` updates that field before
its blit on supported DM1 media, and `F0295_CHAMPION_HasObjectIconInSlotBoxChanged`
uses it to decide whether action-hand icons must be redrawn. The adapter
historically read a constant PC34 mirror and had no live slot-icon state owner.
The 2026-11-26 integration below supersedes that implementation gap for the
active M11 session route; visual pixel parity and other edition rendering
remain separate open work.

2026-11-26 F0038/F0039 M11 cache integration: M11 owns the 46-entry G0030
`IconIndex` array for each active DM1 session. Before a full-frame redraw it
reconciles the values used by the composed status hands, selected inventory
owner's 30 slots, and open chest's eight slots. The status-hand projection
includes the inventory owner because M11 still draws that owner's status row;
it updates only for present, living champions, matching M11's visible
hand-box draw gate. PC34 and FM Towns status-hand, inventory, and chest icon
rendering then read the same entries through F0039; non-DM1 profiles retain
their prior fallback.
This is a full-frame cache projection using F0038 slot writes and F0296's
slot-box ranges. M11 still does not port F0295's changed-only filtering or
F0296's F0386 action-icon redraw cadence. Those redraw effects, other
edition/platform rendering, and matched original-frame icon pixels remain
open.

# ReDMCSB F0619 — slot-box border rectangle

`OBJECT.C:378-389` resolves the slot's ZoneIndex through F0618/F0635 and adds
the configured text margin on MEDIA508/MEDIA720. The shared
`redmcsb_f0619_get_slot_box_border` adapter now calls an edition-owned F0635
resolver and applies both source margin branches with checked rectangle bounds;
its focused regression covers those transformations. Platform-specific F0635
zone data/resolvers and live slot-border rendering remain unintegrated, so this
is partial coverage and does not establish F0619 parity across supported
editions.

2026-11-01 ReDMCSB `DUNGEON.C:F0173/F0174` M11 integration: stair, F0003
map-handoff, post-move, and rope-pit transitions now synchronize the live DM1
map owner; alcove, render, and click consumers also request source publication.
The source descriptor uses loaded square bytes,
map-column cumulative SFT data, the selected map's door sets, and authenticated
metadata bytes, then publishes it through the F0174 owner. The helper owns the
current/party map pointer and metadata snapshot when M11 enters a map or a
map-dependent consumer requests state. This
closes the adapter-only gap for the PC34-backed M11 path; other production map
owners and supported edition/platform bindings remain open, so both audit rows
stay partial.

2026-11-02 ReDMCSB `DUNGEON.C:F0174` fixed-buffer behavior: the descriptor adapter now copies wall, floor, and door ornament bytes into source-sized runtime storage (16, 16, and 17 bytes), then writes `C0_WALL_ORNAMENT_INSCRIPTION` at the wall ornament count. It rejects overflowing metadata before mutating F0173/F0174 state. Focused assertions check bytes, sentinel, and fail-closed behavior. Production edition/platform ownership remains open; F0173/F0174 stay partial.
2026-11-02 Apple IIGS 7z asset collection: hash collection from the authentic
`Game,Dungeon_Master,Apple_IIGS,Software.7z` archive now returns every sorted
ProDOS file owner after a cached solid-archive scan. The original IIGS
2.0/2.1 disks and nested ZIP ownership regressions pass. This validates media
discovery provenance; it does not establish full IIGS campaign or visual
parity.

2026-11-27 IIGS chest interaction follow-up: ReDMCSB COMMAND.C:135-136 G0449
C071 now enters the existing F0352 eye route, and COMMAND.C:160 C081 delegates
open-chest clicks to G0456:217-227. C058..C065 use the existing F0302/F0334
chest transaction; live C38..C45 contents are drawn from DATA.C:303-310 G0030
positions, and CHEST.C:43-48's C025 panel is drawn through DATA.C:314 G0032
with the DEFS.H:2086 C08 red transparency.
F0333's C144-to-C145 action-hand icon change is reflected while the chest is
open by hand. The metadata adapter reads the exact G0456 span from the
authenticated G20/G21 program owner. This closes the IIGS chest interaction
code-wiring gap; native runtime, visual, and complete campaign parity remain
unverified.

2026-11-27 Apple IIGS rest controls: C145 in the authenticated G0449 mouse
table enters the shared rest state. G20E/G21E wakes through a left click in
the G0450 viewport, a right click anywhere on screen, or Return through
COMMAND.C G0460 C146. Idle source ticks use F0331 recovery while resting and
skip movement dispatch. Escape freezes through G0460 C147 and unfreezes
through G0461 C148; a left or right click anywhere on screen also unfreezes
through G0451. Source clocks, food/VBlank timing, and idle ticks stop while
frozen. ReDMCSB COMMAND.C compiles the “WAKE UP” and “GAME FROZEN” F0649 text
calls only for MEDIA561/MEDIA736 editions, not G20E/G21E. M11 leaves the
native IIGS viewport blank in both states. A focused keyboard regression now
covers Return wake and Escape freeze/unfreeze; G0450/G0451 mouse boundaries
and the frozen idle-tick gate are also checked. Native runtime verification
remains outstanding.

2026-11-27 IIGS layout source recheck: `COORD.C F0641` loads layout graphic
696 only under MEDIA720, which excludes G20E/G21E. `TEXT.C F0649` and both
rest/freeze text call sites also exclude those IIGS editions. The earlier
inference from the 575-entry IIGS graphics header to a missing C006 layout
record was not relevant to this path: no IIGS F0649 call consumes C006 here.
Do not borrow PC34 layout geometry for IIGS rest/freeze rendering.

2026-11-27 IIGS rest tick correction: the first control wiring advanced
F0884/F0890 time without invoking M11's F0331 champion effects. The IIGS rest
idle path now runs the existing champion-time, creature-tick and death checks
after a successful idle tick, while keeping movement dispatch suppressed.
Original-media runtime verification remains outstanding.

2026-11-27 IIGS reincarnation follow-up: ReDMCSB REVIVE.C F0281:402-419,
515-687 and F0282:806-835 establish the G20/G21 C161 path: native name/title
entry, all 20 skill records cleared, and twelve M002_RANDOM(7) statistic
increments. MEDIA351 does not compile the later S20E vital-halving rules.
M11 now opens C027 with the authenticated GS font and routes rename text and
controls. The twelve statistic selections advance the shared LCG once per
`M002_RANDOM(7)` call. Original-media runtime verification remains outstanding,
so this does not prove full reincarnation or campaign parity.

2026-11-27 installed IIgs media identity follow-up: the local
`Dungeon-Master_Apple-IIgs_EN.zip` contains nested 2IMG disks, not the `.7z`
archive of `.po` members expected by `dm1_v1_iigs_dungeon_real_media.sh`.
CiderPress II exported the primary image's sector data without changing it;
its `DUNGEON.GAME` and `DUNGEON.BONUS` match the test's source MD5s, while its
`DUNGEON.MASTER` is 232,158 bytes with MD5 `3265c912344d847a628e8e27e481f17a`
(SHA-256 `46abaf65e3265cf305969b147abf322624762a823255ebf341c3f8d284d18107`).
The current metadata adapter only admits G20 `51b9d22c7418651ee49ad77f37c80a3c`
and G21 `eccc49e7b29ee233cfb10615e8ec86f3`, so this installed build cannot
be assigned either program profile from the current evidence. Do not weaken
its hash gate or count the locked real-media regression as passing; establish
the nested dump's provenance/version and compare its program-owned tables
before adding an authenticated variant or test route.

2026-11-27 IIGS nested-disk program comparison: the `[b][non boot]` member is
also a valid ProDOS image and contains a 232,158-byte `DUNGEON.MASTER` with
MD5 `49bc1f77956e03978521adfd23550ea5`. The primary and `[b]` programs differ
in 121 bytes across 25 ranges, but none of the six spans used for the current
source-owned metadata tables differs. This supports a shared table layout;
neither program matches the admitted G20/G21 executable hashes, so neither is
yet an authenticated runtime owner. The disassembly comparison is now
described with that limit in
`docs/reference/REDMCSB_MISSING_SOURCE_PATCH_REPORT.md`.

2026-11-27 IIGS reincarnation RNG follow-up: `DEFS.H:1` maps
`M002_RANDOM(7)` to F0027, whose `BASE.C:1694-1695` MEDIA202 branch includes
G20E/G21E. The HORIZCNT folds at `BASE.C:1731-1754` and `1779-1802` belong to
F0028/F0029 and are not used by reincarnation. The local primary-image
`DUNGEON.MASTER` OMF was extracted and disassembled; its version is not
authenticated by the current hash gate. Code bank 02 offset `$05A0` shows an
F0027-shaped `0xBB40E62D` LCG and `+11`
advance, while `$05F2`/`$0627` contain the separate HORIZCNT helpers. M11 now
uses `F0732_COMBAT_RngRandom_Compat` on its session RNG for each of the twelve
seven-way draws. This confirms algorithm and draw count; original-media
reincarnation input/runtime verification and exact global seed/call-order
parity remain outstanding. ReDMCSB BASE.C:164-167 declares the G20E/G21E
global in zero-initialized storage. STARTUP1.C:229-238 then calls
`ReadTimeHex` and stores its first two words to the RNG global; OMF offsets
`03/$C939-$C945` show those writes to `$0084/$0086`, which F0027 uses as its
32-bit state at `02/$05B2`. The IIgs time structure's first four bytes are
seconds, minutes, hours, and year since 1900. M11 now seeds the IIGS world
from those local-time fields and preserves seed zero through the native
world initializer without changing generic PC34 zero-to-one behavior. The
source F0280 candidate route's two `M003_RANDOM(256)` food/water draws at
REVIVE.C:184-185 are also present in Firestaff. Exact parity still requires
an original-media C161 run to compare all F0027 draws between startup,
F0280, and the final rename/accept action.

2026-12-01 Amiga 2.2 German direct-input route: the authentic original A22G
disk passed `tests/test_dm1_v1_amiga22_german_archive_cli_boot.sh`, including
the source-mouse helper's C200 entrance action, first dungeon runtime, and
direct-launch Back exit without rescanning/reopening the launcher. The test
keeps the original 910,058-byte disk unchanged and exercises the original ZIP
and raw ADF routes. Its clean no-game scan also selected the Amiga card and
reached the first Hall through the main M12 launcher; the launcher groups this
German owner under `amiga20-de`, while the authenticated startup receipt keeps
the distinct A22G tuple. These are headless input checks, not physical mouse
or full-edition parity evidence.

2026-12-01 Amiga 2.1/2.2 English direct-input routes: the existing
`tests/test_dm1_v1_amiga21_22_english_archive_cli_boot.sh` now exercises fresh
source mouse C200 at F0441 against both byte-verified original ADF images,
then reaches the first dungeon runtime and exits after Back without reopening
M12. Its authentic A21E/A22E receipt, direct CLI startup, and explicit-menu
startup checks all passed locally. This remains headless input evidence, not
physical mouse or full-edition parity evidence.

2026-12-01 Atari ST 1.0b direct-input route: the existing
`tests/test_dm1_v1_atari_st_10b_m12_no_game_menu_real_media.sh` now also runs
the C200 source-mouse direct CLI route against the original DMWeb STX, wrapped
with the byte-verified ZIP transport already used by the no-game menu test.
It reaches the first dungeon runtime and exits after Back without reopening
the launcher. Both first-run M12 and direct-input checks passed locally; this
is headless input evidence, not physical mouse or full-edition parity.

2026-12-01 Atari ST 1.1 source-input route: the authentic DMWeb STX now also
passes the shared C200 direct-start test in
`tests/test_dm1_v1_atari_st_11_archive_cli_boot.sh`. Its full real-media test
then passed the M12 C127/Hall handoff and live input route for both the
original archive owner and the selected raw STX owner. The new mouse check is
headless; physical input and full-edition parity remain open.

2026-12-01 Atari ST 1.0a direct-input route: the authentic English archive
owner now passes source mouse C200 at F0441 through the shared direct CLI
helper. `test_m12_main_menu_alternate_platform_runtime_real_media.sh`
(`dm1-atari-st`) also passed its no-game picker route to the first runtime
and the C200/Back direct exit. The ordinary M12 runtime capture and C200 input
check both used original 1.0a media; physical mouse and full-edition parity
remain open.

2026-12-04 DM1 F0115 render diagnostics: CLI `--debug` now emits one
deduplicated `dm1-render-item` line per visible object and game tick for the
floor C2500 and alcove C2548 lanes. Each line records map and party pose, Thing
and subtype, source row, graphics id and source-pixel hash, transparent-pixel
count, D2/D3 palette and scale, mirroring, destination rectangle, and before/
after destination hashes. The authentic PC34 real-media test passed and logged
the HoC apple as Thing `0x6892` at map 0 `(2,11)`, graphic 526, C2500 row 11,
with 79 transparent source pixels and 166 painted pixels. This confirms that
test pose's material path; the user's screenshot pose is still unidentified,
and the separate cyan hand-icon backgrounds need their own HUD trace.

2026-12-04 DM1 held-icon source trace: the authentic PC34 HoC party runtime
probe now compares a real floor weapon temporarily placed in champion 0's
action hand against the source GRAPHICS.DAT crop at the PC34 action-hand
destination, including ACTIDRAW.C's color-12-to-cyan mapping. The tested
weapon (Thing `0x5463`, icon 4, graphic 42) matched all 256 mapped pixels.
`--debug` also emits a bounded `dm1-render-icon` receipt with crop, palette,
destination hashes, and mapped-pixel mismatch count. This proves that tested
icon path; it does not identify the user's screenshot item or establish that
the dungeon floor-object stripe artifacts are resolved.

2026-12-04 floor-object stripe follow-up: the authentic PC34 HoC apple test
confirmed graphic 526's 79 transparent C10 pixels, 166 painted pixels, and no
framebuffer writes outside its sprite bounds; its source decode also matches
the MEDIA707 image record. `test_m11_dm1_real_object_names` passed all 605
original Things, including the apple. The Amiga 2.0 English F0115 oracle passed
900 full-raster floor, alcove, and projectile cases against native M558 data.
An A20E original-media runtime capture also draws the unmodified Thing `0x6892`
through live F0115 at map 0 `(1,11,E)`, square `(2,11)`, as graphic 388 in the
20×8 rectangle `(72,120)`, without synthesizing records. The separate Amiga
and Atari ST 1.2 original-media routes now use this controlled pose while
retaining the original map and Thing lists; both pass the same live F0115 item
receipt. The former 35-step “natural” route was invalid: its 28th move tried
to cross original tile `(5,9)`, whose `0x0099` door has no button, and supplied
no door-opening action. The `/Users/bosse/a` captures show wall texture and
inscription faults rather than a located floor-item frame. These results do
not reproduce the reported stripe artifact or prove it fixed on a natural
campaign route; keep the issue open until the affected item, pose, and render
pass are identified. ReDMCSB `DUNVIEW.C:F0115`, `F0675`, and
`BLTSHRNK.C:F0129` remain the behavior references.

2026-12-04 DM1 combat debug HP semantics: creature-attack receipts are emitted
before F0889 applies staged champion damage. Their `hpAfter == -1` value is an
internal pending sentinel; it is now logged as `hp=before->pending` instead of
looking like a negative HP result. The subsequent `champion-damaged` receipt
continues to report the actual HP transition. The authentic PC34 debug
provenance smoke test and combat-log compatibility test pass; a real interactive
monster-attack capture remains useful for checking the complete receipt pair.

2026-12-04 FM Towns floor pits: the live M11 F0128 pit pass now selects the
native F20E/F20J graphic family (49–62) and C696 zones 850–861 instead of
reusing PC34 graphic indices and rectangles. The route preserves the native
bitmap dimensions, C10 transparent color, F0635 left/center/right anchors,
and F0105's full-bitmap right-lane flip. In ReDMCSB `DUNVIEW.C:6748-6760`,
F20E/F20J's D3C case is explicitly marked `BUGX_XX` and uses the stairs-up
zone C801; the corrected renderer uses the matching D3C floor-pit record 851
from `COORD.C G3021` (also selected by the P20JB branch at DUNVIEW.C:6756).
The focused real-media test validates the complete F20 index/dimension and
zone table against the combined JA/EN disc archive, explicitly launches both
the F20E and F20J catalogue entries, and checks all 12 natural visible-pit
zones in the final framebuffer, including C861/D0R after HUD composition.
Three invisible center-depth graphics are also exercised through their source
flag. D0L/D0R F0104 pit steps are now consumed in their own D0 scheduler
transactions before F0115. The test uses C007's actual x=0 viewport origin;
the former x=48 expectation was PC-layout geometry and falsely hid D0R.
The PC34 real-media baseline still passes. PC34's authentic map-11 C003 plate
and hidden-pit fall now pass ordinary-input coverage from a controlled start
pose, including the F0154 map12 (5,16) landing and exactly 20 HP damage.
The natural campaign route to that pose, FM Towns natural invisible-pit routes,
and animation/camera-transition captures remain unverified.

2026-12-07 ReDMCSB Atari AES caller audit: 64 UTSTAES.C AES wrappers have
no caller anywhere else in the refreshed ReDMCSB Toolchains tree and are now
recorded as source-nonapplicable to DM1/CSB gameplay. F1535/F1536/F1577 via
F1525/F1526 map partially to SDL video init/shutdown and host-window metrics;
AES ids, VDI handles, and source-call timing remain open. F1578 selects arrow
mode 0; Firestaff's default desktop pointer maps the shape partially, without
an explicit cursor reset. Android/iOS pointer behavior
is not established. Atari `ANIM`, `SWITCH`, `HINTSCR`, `CEDTINCI`, and `IO.C`
callers still need source-specific host-route dispositions. This does not close
VDI rendering or the Atari hint/switch/animation feature paths.

2026-12-07 ReDMCSB VDI caller audit: 20 UTSTVDI2/UTSTVDI3 wrappers have no
caller anywhere else in the refreshed ReDMCSB Toolchains tree and are now
recorded as source-nonapplicable to DM1/CSB runtime. F1608/F1610/F1611 have
partial SDL host window/renderer initialization and shutdown counterparts;
VDI handles, device attributes, and Atari source-call lifecycle remain open.
F1617 has no caller outside its definition; HINTTEXT.C:8 is a segment comment,
so it is source-nonapplicable to DM1/CSB runtime. Atari hint/animation coverage
still needs direct mapping. F1578 maps partially to the default desktop arrow, and F1628/F1629 map
partially to M11 SDL cursor visibility; F1630-F1632 map partially to desktop SDL pointer
events; VDI query and callback-registration semantics remain open.

2026-12-07 cursor mapping follow-up: Firestaff M11 `m11_sync_source_object_cursor` maps desktop SDL cursor visibility to formation and held-item state, so ReDMCSB F1628/F1629 are now `PARTIAL`. F1578 is also `PARTIAL` because its source call selects the arrow while Firestaff relies on the desktop default pointer. Android/iOS pointer behavior is not established. ReDMCSB also uses the wrappers around screen updates (including a nesting counter), which has no Firestaff counterpart. F1630-F1632 map partially to desktop SDL pointer event dispatch; Firestaff does not establish VDI callback registration/current-state semantics, and Android/iOS touch is separate.

2026-12-07 ReDMCSB callable reachability audit: 32 rows explicitly labeled
`Unreferenced` have no caller outside their definitions/conditional variants in
the refreshed Toolchains tree. They are marked `SOURCE_NONAPPLICABLE` to DM1/CSB
runtime behavior; no feature-equivalence claim follows.

2026-12-07 FIO1 utility-disk cross-check: ReDMCSB F1327 checks Amiga
floppy insertion/change state and the volume label `FTL_CSB_Utility`; Firestaff
`csb_v1_save_disk_type` recognizes CSB utility/game/save types from the boot
serial. Keep F1327 `PARTIAL` until removable-drive and volume-label behavior
is mapped.
2026-12-07 PC34 F0115 floor-object resampling: scaled object pixels now follow
ReDMCSB `BLTSHRNK.C:F0129`'s truncated Q6 step and half-step accumulator,
apply the depth palette while deriving the bitmap, then mirror the derived
pixels as in `DUNVIEW.C:F0130`; C10 transparency remains at the destination
blit. The previous Q16 half-pixel bias selected different source columns and
rows for non-integer ratios. A pixel-level regression checks the exact 32-to-20
Q6 sample vector, the 32-to-16 control, post-scale flip, palette remapping,
clipping, and C10 preservation. The authentic PC34 media test also decodes
graphic 526 (19x13) and verifies its 11x8 D2 pixels against explicit F0129
sample positions and the original D2 palette. The focused compatibility test,
the real-media F0115 capture, and the `firestaff` target build pass. This does
not yet reproduce the user's exact screenshot item and pose or verify scaled
items on every DM1 platform; keep those reported artifacts open pending
platform-specific runtime captures.

2026-12-07 FM Towns F0115 alcove objects: the F20 renderer now uses its own
MEDIA508 route instead of the later I34 C2548/G2029 tables. ReDMCSB
`DUNVIEW.C:4824-4837, 4920-4990` selects C2540 plus `CoordinateSet * 7` and
the raw D3C/D2C/D1C view-square offsets 0/3/6. `COORD.C G3024_s_LayoutData09`
supplies the center/bottom anchors. F20 scales D3C at 16 with G0213, D2C at 20
with G0214, and draws D1C at native scale; the chest alcove image uses the
adjacent native graphic and derived cache offset +4. The FMTowns runtime path
resolves the live Thing and preserves the F20 pile-shift order. Original-media
pixel checks cover all 180 G0237 rows, both F20E/F20J libraries, all three
alcove depths, and both pile parities (2,160 renders); the live HoC alcove
pickup/place test passes for map 0 at (4,17), graphic 362, zone 2553. This
closes the F20/I34 source-table mismatch for alcove objects; executable-level
pixel comparison and all other F20 scenery remain open.


### Level 11 main-route continuation after Clockwise

The original-PC34 campaign now reaches map10 `(13,6)` through the opened
Solid Key passage; see DONE-dm1.md. Continue with the Cross Key branch and
ordinary down stair `(24,28)`. Reference/raw-data audit identifies Skeleton
Key `0x28a6` at `(25,4)` behind sensor143/fake wall `(24,4)`, Cross Key
`0x2879` at `(19,11)`, and its three C004 choice locks at `(17,11)`,
`(21,11)`, `(18,13)`. Also verify the carried Magnifier at eye sensor144
`(21,24)` and Ruby Key `0x28a7` at `(22,19)`. These later interactions are
reference findings, not yet joined original-media campaign evidence.

The subsequent original-media campaign now recovers Cross Key `0x2879`,
consumes it at the western lock, and reaches party plate `(10,25)` through
live route combat; see DONE-dm1.md. Continue through its door `(11,25)`,
then button doors `(10,27)` and `(16,30)` toward the ordinary exit. The
separate plate `(11,23)` targets door `(12,23)` and is not the first gate on
the western exit route. East/south choice branches and the optional
Magnifier/Ruby Key route still require joined runtime verification.

The subsequent joined original-PC34 run now crosses doors `(11,25)`,
`(10,27)` and `(16,30)`, defeats original Water Elemental150 with native
Lo Des Ew (580HP to zero, removed), and takes ordinary stair `(24,28)` to
map11 `(14,18,d0)` (Level 12). See DONE-dm1.md for scope and test cheats.
Continue the main campaign on Level 12. Level 11 alternative Cross Key
branches, Skeleton Key/Magnifier/Ruby Key detours and cheat removal remain
separate gaps; the western exit run does not close them.

The subsequent joined Level 12 campaign now defeats Materializers133/132
with ordinary Lo Des Ew, revisits plate `(12,25)` to close its actual four
pit targets `(10,26..29)`, and presses sensor381 at wall `(4,28)` from
`(4,29,d0)` to open Topaz room Door141 `(19,22)`. See DONE-dm1.md for
original-media proof and test-cheat limits. The subsequent recruited-party
probe also defeats Animated Armour54 and recovers original Topaz Key
`0x2897` (floor handle `0x6897`, object186); the subsequent native lock
run consumes it and enters door `(6,25)`. Later progression remains open. Previous notes identifying group133 as Oitu or
this plate's targets as `(15..16,11..12)` were incorrect.


### Late-game probe party setup correction

The Level 9 Ruster test branch used by the joined Level 10–12 probes
recruits authentic CHANI, then creates two empty placeholder companions
and stages the party on map8 with controlled Fire skill. Those placeholders
have overlapping default formation cells and no original equipment. These
runs therefore establish the documented original-data route/mechanisms
under controlled setup, not an uninterrupted native HoC campaign. Earlier
HP/mana/group125 caveats were incomplete without this setup limitation.
The Topaz-key continuation now recruits IAIDO and WUUF via original mirror
input, retains distinct native cells and original equipment, and rejects
overlapping living cells. It passed through Armour54 defeat and original
Topaz Key recovery; see DONE-dm1.md for controlled-start and survival cheats.
The separate HoC-start campaign now reaches Level13 without that staged
starting pose/skill; see DONE-dm1.md for its resource-assistance limits.

The subsequent native run defeats original Armour20 with IAIDO’s Katana
and recovers its original Emerald Key `0x2898` with exactly one owner.
The subsequent native run consumes that Emerald Key in sensor419, crosses
Door142 and recovers original Level12 RA Key `0x28a8` from its alcove using
rendered input. The next joined run verifies green sensor115 closing its
originally open fake wall, then the red C001 bank opening Door115, closing
Door117 and starting the original two-ticks-per-position pit cycle. The
subsequent run shares real inventory load, crosses the live pits, recovers
original Master Key `0x2913` and takes the ordinary northern exit to
Level13. The Ruby variant and the joined HoC-start route now also pass;
see DONE-dm1.md for their different starting conditions and resource assists.
The recorded assisted HoC-to-END replay at `e7e2975d2` passes;
see DONE-dm1.md and the current revalidation gap below.


### Normal balance and broader ending verification

The Zokathra live-tail allocation bug is fixed with baseline-failing and
post-fix passing regressions (see DONE-dm1.md). Full-pool F0165 recycling now
has constructed runtime/caller controls with real sensor effects. Original-media
recycling and a fresh complete campaign still need integrated evidence.

The continuous original-PC34 HoC route now completes the Amalgam,
complete-staff possession trap and original Red Dragon fight, then returns
through the real up-stair to map12 `(6,11,d3)`, tick74882. Complete Firestaff
`0x1450` and Axe `0x141e` are uniquely carried; base Firestaff `0x1467`
retains its Amalgam wall owner. See DONE-dm1.md for the passing replay and
resource assistance limits.

The recorded assisted English PC34 campaign continues from that state through
live Chaos, actual Fluxcage/Fuse, all 43 F0446 updates and full authenticated
900-frame/43-sound END playback. See DONE-dm1.md for the registered test,
receipt, resource assists and SDL dummy transport limits.

Remaining work: complete the route under normal food/water/stamina and
combat balance; compare physical presentation/audio and original-program
timing; verify other editions independently. The bounded test controller
must remain fail-closed when native movement or cage ownership is invalid.
Savegame work stays deferred.

Revalidate a complete HoC-to-END replay after the current source-correct door
orientation/obstruction-timing changes. Experimental normal run19 passes
the Rockpile, actual prisoner release and four-Worm transport, paid
antivenin, pit-barrier rest and Door58. It stops at tick29049 with all heroes
alive (HP31/43/40) and all four resident owners valid: Worm33 blocks the next
tactical lure waypoint while Worm36 is adjacent. Extend bounded alternative
waypoints rather than wait beside that creature or treat a lure preference as
an obligatory puzzle endpoint. The assisted rerun still stops in the Teowand
Worm bypass. Extend actual survival, recovery and route replanning rather
than restore incorrect door timing, seed NPC state or count an unreached
ending as passed. These negative results concern the current test controller;
they do not independently diagnose an engine combat-balance error.

Later continuous normal-resource attempts authenticate real damage to the resident
Worms but stop at tick28587 in a dead end with all heroes alive and the fighter
below the controller's stamina threshold. Diagnostics also exposed a controller
filter rejecting the already destroyed Door58 even though F0702 admits that
passage. The corrected filter and bounded escape planning need another real
run; no full-route or normal-balance completion is implied by these experiments.

`FIRESTAFF_TEST_DM1_NORMAL_RESOURCES=1` disables central test refills and
the two maximum-HP increases in the continuous Axe/Gem/Tomb route. The
first no-refill replay reaches Arena map7 `(2,11)` at tick31186 with
HP53/45/1; WUUF dies during the following approach at31189, and strict
survival/ending guards fail. Extend the controller's ordinary recovery and
combat tactics. This failed controller run does not establish an engine
balance defect or a completed unassisted campaign.

A current native PC34 normal-resource replay against the available local M11
build stops earlier at map1 `(20,22)`, tick4777, in the real Copper corridor
Mummy encounter. Splitting the Copper route's composite assertion identifies
`dm1copper_mummies` as the failing step. A second original-media diagnostic
shows IAIDO at HP0 on its fifth encounter turn, with Mummy6 still alive at
three-creature count0 and HP7/7/21. The preceding native receipt records a
12-point Mummy6 hit against IAIDO at tick4757 (HP34 to22); the remaining
damage sequence during the encounter still needs capture. Replan this
controller's retreat and healing before assigning an engine fault. The
earlier map3 records remain historical runs.

2026-12-20 follow-up: source-safe retreat before Vi and direct Katana use
carry the native normal-resource replay through Copper/fountain at tick5431
with HP62/48/40. Early Mummy9 trials after a rebase accidentally linked an
older test object; their apparent failures do not describe the current route.
With the correct test object, actual F0070 formation moves, paid Vi doses,
a bounded F0702-approved cooldown retreat and a real CHANI Fireball,
the original-media campaign passes the first map2 descent, central chest,
Matrix Gold, first exit lock and the finite Time resource trip. The latter
returns at tick9137 with six newly recovered food slices and live party.

The native PC34 timeline stores events in physical slots; generic
`timeline.events` is not a complete census. Using `F0731_TIMELINE_NativeSlotLookup_Compat`
for the source C37 re-entry, delayed Matrix events, and Cavern generator
checks advances the same replay through the original floor544 Trolin
allocation at tick9294. The generated group0 has one physical owner, type16,
count1, HP20, and a 960-tick generator cooldown. The next source audit found that `F0215_PROJECTILE_Delete` retains the old
`EventIndex` after freeing a C14, and a current-map C04 raw byte5 contains an
`ACTIVE_GROUP` source slot rather than the typed packed `cells` value.
Correcting those test assertions let the same genuine replay kill Mummy18,
pass the second guard, and reach the later Cavern Gold approach. It now stops
at tick10627, map2 `(18,28,W)`, when CHANI dies fighting the moving four-member
Trolin19 group after a real Vi dose raised her to HP54. Inspect the live
retreat and survival tactics; no full DM1 completion is claimed.

Later original-media normal-resource replays pass the four Gold exits, the
map3 arrival, its first supply floor, and its first Gold gate. The route then
passes the Wasp25 fight, both original button doors, and a paid Des Ew hit
that kills Ghost32 through native FF83, C15, and C25 events. A successful
Fireball command phase can restore one mana after the 13-mana payment, so the
test admits the native post-phase 11–13 mana decrease. Native physical C25
slots then prove Ghost32's type40 smoke attack sequence 110 → 70 → 30 and
complete retirement. The same replay picks up the unique original Teowand,
passes the west-food plate's native C05 and first-free two-Worm birth, retires
both generated Worms through the real Door57 timing, observes three actual
Rounds, and consumes the original ration with all champions alive. The
prisoner-release continuation and campaign ending remain unverified in this
normal-resource replay.

A later continuous original-media replay passes the normal-resource prisoner
release at tick25948. WUUF pays for finite Lo Vi doses before Door55; the
native door retires both generated Worms and yields five source-owned Rounds.
The original Throwing Star then kills prisoner38. Its C14 retires with the
source-retained EventIndex, seven native C05 effects fire, and all four
resident Worms move to their original release squares with unique owners and
preserved active-group slots. The post-release route toward the map4 stairs
still needs a survivable tactic around those living residents; no normal
resource map4 handoff or campaign ending is claimed.

A fresh local `m11_dm1_pc34_normal_prisoner_release_real` run on the current
main build reaches a live two-member Trolin group17 at map2 `(19,20)`,
tick10913, HP23. The first Fireball fails source spell validation. The
controller disengages at tick10972 with the group still alive. The original
failure there was a false test assertion: this profile uses the compact
timeline, where C04 raw byte5 retains packed `Cells` (11), while the test
mistakenly required the ACTIVE_GROUP source slot (12). The corrected census
passes that retreat and exposes the next genuine blocker: WUUF dies at
tick11071 while group17 remains alive at HP20. A separate diagnostic that
forced combat without disengagement reached the same death and was reverted.
Find a survivable normal-resource tactic for the moving guard; no map3
prisoner-release completion is established by this current replay. The older
prisoner-release evidence above comes from a different replay path.

A later continuous normal-resource replay now passes the existing
`m11_dm1_pc34_normal_map3_arrival_real` original-media checkpoint. It defeats
the required Creature Cavern and Time corridor blockers with ordinary input,
paid magic, carried Vi and live group ownership checks, then reaches map3
`(30,31,N)` at tick17913 with HP47/59/28 and the original Ra uniquely owned.
At map3 arrival food is -11/-68/-88 and WUUF stamina is zero despite water
1930/1898/1814. The second map1 resource trip recovered zero new original
Slices. The longer `m11_dm1_pc34_normal_prisoner_release_real` replay now
consumes the carried original Apple and rests through actual game ticks, then
reaches live Rockpile29 combat. It stops at tick18808 with IAIDO dead and
Rockpile29 alive. That earlier replay did not verify the first map3
resupply, prisoner release, later maps or ending.

A separate local tactical replay consumed the carried original Apple through
the native inventory and mouth UI at map3 arrival. WUUF's food rose from
-88 to 562, and ordinary rest raised his stamina from zero to 116 while all
three champions survived. The party reached Rockpile29, but the bounded
strike/retreat policy stopped with it alive at HP111; the fallback adjacent
melee then let IAIDO die at tick18839. That experiment was reverted. It proves
the Apple is usable and recovery can reach the Rockpile, but neither a safe
first resupply nor a prisoner release on this replay.

The separate normal-resource map3 Apple checkpoint now passes as a permanent
original-media test: the carried Apple gives WUUF +500 food, retires its native
owner, and a live REST recovers stamina to at least 100 at the arrival square.
The continuous prisoner-release controller now reuses the same verified Apple
and REST transaction, removing its unsupported all-champions-positive-food
precondition. An earlier first-supply route stopped at Rockpile29:
the bounded Katana kite left it at HP113, fallback spells/melee reduced it to
HP67, and IAIDO died at tick18808. The temporary movement diagnostics were
reverted; the continuous source-input path remains in the long replay.
This establishes a combat tactic gap, not an engine parity defect or a safe
food route.

The current normal-resource controller uses a stronger approach bias for
Rockpile29. The local original-media first-supply checkpoint passes at
`(24,31,W)` on tick18624 with all three champions alive, Rockpile29 alive
at HP76 with one physical owner, and the original Axe, empty waterskin and
consumed Cheese. The independent F0331 nutrition calculation now covers
negative food as well as healthy nutrition. The older prisoner replay then
stopped at TP33 at `(17,30,S)` on tick18905: its generic D1C center click
missed the original PC34 ornament material. A local C696/bitmap diagnostic
placed the actual TP33 hit zone at viewport `(105,63)` with size 12×28.
Using that rendered zone, the current replay passes the genuine TP33/HOLD104
transport, Gold287c storage pickup and gate return. The focused normal-resource
first-Gold checkpoint passes at `(23,30,E)` on tick18985 with all three
champions alive. The longer replay next loses WUUF during the live Worm and
Teowand route at `(30,23,E)` on tick19898; its native source movement gate
cannot finish with him dead. Investigate his food, stamina, damage and Worm
contact receipts before changing that controller. Prisoner release, later
maps and the ending remain open on this replay.

A read-only Rockpile tactic review and temporary live C04 occupancy trace
show why the earlier kite did not bypass it: the group stays at `(26,28)`
through early Katana hits, then vacates that square but occupies `(26,30)` or
`(27,30)` while the party circles `(27..30,29..30)`. That greedy score
never establishes a source-passable path to `(26,28)`; the trace was reverted.
Another isolated experiment rested WUUF to stamina400 before the route and
lost IAIDO even earlier, at tick18711. Longer initial REST is not a proven
solution. That attempt did not establish a safe first-supply route.
An earlier assisted original-media route reached the same first supply with
Rockpile29 alive at `(26,27)` HP132, so a northward vacancy is a genuine
observed route state. A temporary normal-resource probe instead waited at
`(26,29)` facing its original `(26,28)` position. Through tick18162 the
Rockpile never vacated; it struck IAIDO twice, killing him at tick18163.
Waiting adjacent for that northward move is not safe on this replay. The
diagnostic controller was reverted.

[PC34 route evidence](docs/dm1/dm1_pc34_level13_tomb_route_research.md) and
[DMWeb's Ian Clark walkthrough](http://dmweb.free.fr/games/dungeon-master/solutions/walkthrough-ian-clark/)
record the route and source contracts. Preserve original item lifetimes,
party and movement history when extending verification.

### Remaining timeline ownership and edition-capacity checks

Default legacy M11 scheduling does not provide native physical EVENT-slot/C4 heap history; the opt-in I34E NEWGAME backend does.
The explicit helper/backend now preserves MEDIA707 ordering, physical merges
and LIFO reuse. Native F0212 birth and C11 lifecycle component tests pass.
Current F0219 physical dispatch, checkpointed transitions and C25 slot reuse
now pass constructed runtime tests. Still-queued F0266/F0218 ownership,
source/destination group impacts and input-phase fault/clock gates also pass.
F0180 loaded-chain wandering, F0401 frightened cleanup and F0209 attack fanout
also pass physical-queue component tests. C01/C02/C05–C10 scheduling and
continuations, pending C14/C25 transport, F0190 cleanup and frontend fault
gates have component coverage. Native C12 damage graphics and actual M11
C13 altar input/dispatch and fresh C24 creation, expiry and GameWon retention
now pass the expanded normal cohort (59 passes and one media skip, separately
passed locally), plus ten focused ASan/UBSan checks. Pending moved C24
has explicit provenance. Non-GameWon historical expiry remains unsupported as
recorded below; GameWon retirement/reuse is covered by the newer FUSE/PIT
results in DONE-dm1.md. These component results do not change default startup.
For ordinary default startup, migrate remaining producers/consumers and bind
the pool before the first admitted PC34 event. Extend the runtime projectile
projection beyond 60:
original new-game allocation adds 60 to the initial C14 count (up to 1024),
so a custom dungeon with one initially free C14 has 61 allocatable records.
The factory DOS campaign has zero initial C14 records and therefore 60.
Original execution of the custom-dungeon counterexample remains unverified.
Also extend the explosion runtime projection: EXPLOSION_LIST_CAPACITY is 32,
while the factory fresh PC34 C15 pool expands to 50. A campaign that never
fills those records does not establish source allocation parity. Audit the
512-record native EVENT storage against permitted expanded custom counts;
never silently clamp source pools or restrict admission to the factory dungeon.
See [native timeline integration](docs/dm1/dm1_pc34_native_timeline_integration.md).
A corrected standalone helper alone does not close this runtime gap.

- Audit source-derived capacities for other editions and deferred save
  imports separately. PC34 fresh-pool capacity calculations have source
  evidence, but ordinary native admission before F0195 remains open;
  legacy import/export remains256.

#### Full C14 allocation, reclamation and physical fallback

The I34E source exhaustion path is now implemented with four passing
constructed component targets; original-media/edition integration remains open.
ReDMCSB 2021
`DUNGEON.C F0166:2122–2129` calls F0165 when no free C14 remains;
F0165 can retire a distant projectile and return its row. Only if allocation
still returns `THING_NONE` does `PROJEXPL.C F0212:62–69` use F0267 to drop a
physical associated Thing at the launch square/cell; Fontanel explosion
Things are not dropped. These paths already exist in ReDMCSB. Firestaff's
explicit context-aware runtime now performs the source scan and retirement;
its paid throw/shoot and physical launcher controls cover real fallback. The
standalone pool helper is not the complete allocator. The separate S12E zero-table
throw behavior does not establish I34 parity.

Distinguish confirmed C14 exhaustion after reclamation from timeline-full,
corrupt-owner and failed-link/publication rejection. Those failures must not
fabricate a floor drop. Existing native-birth full-pool tests use magical
`FF83`; the new F0165/caller controls add physical throw/shoot/launcher
exhaustion coverage. Retain the distinct timeline/corrupt-owner rejection
checks and verify original-media integration.

The new reclamation path has its own authenticated transaction: F0165:2019–2028 deletes
the queued EVENT first, unlinks C14, then calls F0215 and returns the row.
That is different from F0218 impact retirement, which deletes the EVENT last.
Do not fabricate an impact checkpoint for reclamation. Carry explicit outcomes
for free/reclaimed reservation, exhaustion after the source scan, admission
rejection and terminal fault; distinguish projectile creation, physical floor
drop and omitted Fontanel in callers. A full EVENT pool before reclamation may
become non-full when F0214 removes the reclaimed projectile's event.

### Transported Fluxcage expiry remains a separate parity gap

ReDMCSB 2021 `TIMELINE.C F0249:1444–1452` deliberately matches C25 only;
its BUG0_23 comment documents that C24 keeps its old coordinates when the
Fluxcage moves. Preserve the original C24 EVENT/runtime receipt, and carry
actual transport provenance through subsequent native ownership checks and
hashing. A temporary exception for only the current move is insufficient.
Do not authenticate an arbitrary C15 merely by finding it elsewhere.

With GameWon false, the C24 expiry path now preserves the stale-location
search and resulting destination link when the original square has a valid
nonempty chain. A focused control checks freed C15 slot reuse through that
link. An empty original square remains a separate BUG0_01 invalid-index case
and is fail-closed. Native save/export and full gameplay after alias reuse
remain unverified. Repositioning C24 or silently consuming it would hide the
original behavior.

GameWon is a separate source branch: it consumes C24 without unlinking or
freeing the field. That case, including a previously moved field, now has an
authenticated durable owner, hash/clone, slot-reuse and later transport tests.
It does not represent the historical GameWon-false dangling-link corruption.

### Deferred C60/C61 insertion and source representation evidence

The native physical audible-teleporter regression now checks C61 creation,
the exact detached C04 and EVENT fields, blocked retry and landing. Compact
and native paths pass. A full-pool C61 test also checks the terminal failure
after detachment without disturbing the unrelated EVENT. This is constructed
evidence, not original-binary parity. Continue edition-matched verification of
detached teleporter alias behavior and off-map arrival. Keep F0265's new event at
current GameTime+5 distinct from F0252's copied EVENT time+5.

The ReDMCSB detached-teleporter ACTIVE alias is statically documented in the
[source-gap report](docs/reference/REDMCSB_MISSING_SOURCE_PATCH_REPORT.md).
Original I34 execution has not established whether it is a historical bug or
a decompilation omission. Do not invent ACTIVE ownership or a different source
map to make the current host getters accept that path.

### Broad M11 probe baseline (2026-12-11)

The initial component comparison against isolated main `8c38eee60` produced
byte-identical 484/631 passed, 31 asset skips and 116 failures. After correcting
only the obsolete host-marker requirement in `INV_GV_07M`, the current probe
reports 485/631 passed, 31 skips and 115 failures. No other invariant changes.
`INV_GV_11` uses a side-panel stub and a fixture missing its direct graphics
path; `INV_GV_12` expects a separately drawn, disabled minimap. Replace these
with actual renderer/source-fixture evidence. Audit remaining expectations
against references before changing game logic or treating this as a complete
parity gate. Native startup and an asserted-native original campaign remain
open in the integration plan.

## Exact-pose original viewport parity still open (2026-12-14)

A local PC 3.4 DOSBox-X capture now has distinct first-view and right-turn
viewport crops. The 224×136 original and same-archive Firestaff crops have
identical color-class geometry at every pixel under one fixed palette
mapping, while their RGB values differ. The original source command queue,
party tuple and post-vblank presentation seam remain untraced, so neither
exact-pose parity nor a production palette defect is claimed. See the
[first-turn capture audit](docs/dm1/DM1_PC34_FIRST_TURN_CAPTURE_AUDIT.md).
Authenticate the source tuple and palette state before changing renderer
colors or promoting the screenshot comparison.

The DOSBox-X capture harness now generates the DM1 PC34 runbook profile and
uses a read-only mount by default. A local dry-run confirms those settings,
and the live comparison confirms the initial closed-door Entrance screen
against the freshly built current branch: 63,904/64,000 normalized pixels
match, with the remaining 96 pixels confined to the original host cursor.
The actual PC34 startup path now has a paired first Hall screenshot: its
224x136 viewport matches the original DOSBox-X post-Enter screenshot at
every RGB pixel. See the first-turn capture audit. The original internal
party tuple and subsequent command/presentation phase remain unauthenticated.
The first right-turn viewport also matches all 30,464 RGB pixels against an
original DOSBox-X right-turn click capture. A fresh first-forward capture
also matches all 30,464 viewport RGB pixels after the original forward-arrow
click. The original runtime tuple and
command dispatch are still untraced; authenticate them before claiming
exact-pose parity beyond these visually matched frames. Do not infer the
reported wall, door, inscription, alcove or item differences from initial-frame
parity or source-material receipts alone.

## Native C08 fixture admission

The square-transport component now admits the loaded group through the cold
F0196/F0195 producers for large piles, cyclic chains and party transport.
The C24 expiry assertion follows the source's original-square lookup.
The complete campaign and exact-pose viewport checks remain open above.

2026-12-20 original-media DM1 audit: eight mirror lifecycle variants and
focused graphic, mirror-equipment, door/button and pit-plate tests pass.
That does not establish exact rendered pixels for all 24 PC34 mirrors,
host-window scaling, every graphic asset in context, or all door and plate
interactions. One preinteraction champion mirror viewport now matches the
original DOS frame at all 30,464 RGB pixels; the other mirrors and mirror
interaction frames remain open.
The first mirror click now presents its candidate status row. The initial
held-button DOS capture lacked C040, so its viewport comparison was phase
mismatched. A later writable-stage capture has a distinct, visible original
C040 frame followed by resurrection and ordinary inventory frames; its raw
frame health gate passes. This permits same-phase C040 comparison.
Firestaff now draws candidate inventory slots beneath C040, clears the three
unavailable C017 controls, and places the saved portrait in the top status
box as `PANEL.C F0354` does. The original status portrait box matches all
928 RGB pixels. The candidate name was four rows too low in the prior
Firestaff frame and has been moved to the original C553 glyph row. A fresh
same-phase Firestaff C040 capture matches this original DOS frame at all
64,000 RGB pixels. This proves one candidate, pose and frame, not all C040
states or complete DM1 parity. A local
original-media diagnostic confirms
all four mirror-square objects are staged in the candidate inventory: source
things `a802`, `9827`, `9826` and `9828` occupy slots 1–4. The source
`CHAMDRAW.C F0291` empty-slot silhouettes, indexed by source slot order,
closed 209 of the final 210 pixel differences. Preserving C017's embedded
eye before the source eye-release event closed the last pixel. The C009 movement-arrow hatch
matches the tested original inventory frame at all 3,915 pixels. The first candidate now becomes leader
and magic caster as in `REVIVE.C F0280`; after `F0456` hatching, the remaining
right-side differences were closed by placing PC34 C093's C201 icon at
y=96 and trimming the space-padded spell-tab name before painting glyph
backgrounds. ReDMCSB `PANEL.C F0355` clears C568 because the DOS `-M`
show-music-state option is off; Firestaff now clears it independently of
audio playback. Compare other mirror candidates, phases, inventory contents
and animation cadence before extending the parity claim.
The confirmed DOS capture is retained locally under
`.codex-scratch/dm1-c040-recapture-followup-20261222/`; the matching
Firestaff frame is in `.codex-scratch/dm1-c040-exact-20261222/`.
Original media and screenshots remain outside the repository. Compare the
additional states against `image0004-raw.png` before claiming broader parity.
The immediately following source resurrection frame `image0005-raw.png`
also matches a fresh Firestaff capture at all 64,000 RGB pixels after
connecting `REVIVE.C F0282` to the source message area and correcting the
C211/C212 hand frame and icon origins. The matching local capture is in
`.codex-scratch/dm1-c040-panel-click-exact-20261222/`. This proves only
CHANI's one post-click pose and frame. Compare the next portrait-click frame,
other candidates and subsequent gameplay states separately.
The next original `image0006-raw.png` portrait-click frame exposes the
C103/C104 food/water bars. Correcting their PC34 viewport zones from the
host's `(112,67)/(112,90)` 67x5 rectangles to the observed
`(113,69)/(113,92)` anchors and six-row fills initially reduced the frame difference
from 1,284 to 114/64,000 RGB pixels. The corrected Firestaff capture is in
`.codex-scratch/dm1-c040-food-geometry-20261222/`. A temporary trace
confirmed Firestaff food 1684 and water 1534 at tick 29; both satisfy the
`REVIVE.C F0280` source range. The original captured bars have different
lengths, so this is not exact same-state parity. Match the original RNG and
source state before changing the bar value formula. Eight top-row pixels,
25 statistic pixels remain to be checked. `PANEL.C F0355` retains C017's
embedded eye before any eye press; preserving it in the normal inventory
closes the one other viewport pixel. The latest local frame is in
`.codex-scratch/dm1-c040-food-eye-20261222/` and differs at 113/64,000
pixels. Verify an actual F0352/F0353 eye press and release against original
DOS frames before extending that interaction claim.
The authenticated layout-696 records C103/C104 both inherit C102's 95x6
dimensions. Correcting the earlier inferred 100-pixel width to 95 reduces
the latest CHANI portrait-click difference to 101/64,000 pixels. The
local capture is in `.codex-scratch/dm1-c040-food-layout95-20261222/`.
The original food bar spans 82 pixels and Firestaff 83; the water bars span
85 and 79 respectively. The F0344/F0637 two-step integer truncation is
now implemented and checked at a boundary value; the traced CHANI values
are unaffected. Match RNG/state before tuning bar output to the captured
lengths or claiming full panel parity.
Two PC34 campaign plate continuations still fail at tick 1667,
map8 `(18,4,dir1)`, HP61: required chest `0x6405` is on floor `(19,3)`
instead of in the party inventory. A focused original-media tick trace shows
hero 0 has the chest before idle tick 1656->1657, then reaches zero HP while
the chest moves to floor `(19,3)` during that tick. The test-only refill runs
after the death and cannot undo the drop. ReDMCSB `CHAMPION.C:1530-1550`
`F0318_CHAMPION_DropAllObjects` and `:1560-1608`
`F0319_CHAMPION_Kill` specify this transfer; retained party membership does
not mean the hero survived. This fails before plate activation, so the plate
actuator is not implicated by this test. The fixture now recovers that chest
through ordinary floor input and
restores the earlier plate weight displaced during pickup; both focused
level-10 continuations pass. The unmodified resource route and complete
campaign remain open. The separate
Clockwise map10 creature obstruction is addressed in the focused level-13
entry route. Continue with the earlier plate fixture and full campaign.

PC 3.4 F0169 floor and wall arithmetic now follows the 16-bit source
width. Verify the resulting ornaments against an authenticated matching
original viewport pose before claiming pixel parity.

PC 3.4 teleporter field final-black transparency follows F0133. Verify the
complete field raster against a matched original frame.

Right-side PC 3.4 stairs now follow F0105 mirroring. Verify the complete
stair raster against a matched original frame.

Right-side PC 3.4 floor pits now follow F0105's source mirroring. Verify
their full composition against a matched original frame.

## PC34 map 9 continuation after the assisted native stair (2026-12-21)

The continuous normal-resource original-media route now reaches the
six-plate entry at map8 `(16,3,N)`, tick34593, HP20/19/13, by using one
source-paid WUUF Lo Vi after Door98 and walking directly from `(9,9,N)`.
The first plate is now verified: public drop of original item `0x2802`
onto `(18,3)` activates sensor261, launches a native fireball, and leaves
the party at `(17,4,E)`, tick34599, HP20/19/13, with unique item, chest
and Gem owners. A later focused normal-resource replay activates the
second plate `(18,4)` with distinct item `0x1827`, avoids its native
fireball by strafing north, and reaches `(17,3,E)` at tick34613,
HP20/19/13, with both plate items, chest and Gem uniquely owned.
The third plate `(19,3)` is also verified with distinct original item
`0x1810`; an immediate south strafe avoids its native fireball and leaves
the party at `(18,4,E)`, tick34628, HP20/19/13, with all five source
objects uniquely owned. The fourth plate `(19,4)` activates through
public pickup and reuse of the
source-owned second weight `0x1827`. The native fireball is avoided at
`(18,3,E)`, tick34646, HP20/19/13, with all five source objects uniquely
owned. Public pickup then reuses the third weight `0x1810` on the fifth
plate `(20,3)`, with native fireball avoidance at `(19,4,E)`, tick34662,
HP20/19/13; all five source objects remain uniquely owned. The sixth
plate then activates through public pickup and reuse of `0x1827` on
sensor260 `(20,4)`. West and north movement avoid its native fireball;
the party reaches `(18,3,E)`, tick34682, HP20/19/13, with all five source
objects uniquely owned. A later focused normal-resource replay uses
original carried item `0x282a` to cover the vacated third plate, waits
for native fireballs to retire, and crosses to `(21,3,E)` at tick34720,
HP20/19/13, with all six source objects uniquely owned. Continue toward
the northwest sensor and Skeleton Key from this verified field exit. The earlier
map9 reciprocal-return branch below remains a separate verified route.

A later focused normal-resource replay uses IAIDO's already prepared
unique Vi potion on CHANI and reaches `(9,0,W)` at tick34787, HP20/19/13.
One source-paid CHANI Lo Ful Ir reduces original group75 HP195 to 173,
with mana27 to 14 and all unique owners intact. Group75 remains at
`(7,0)`, adjacent to the next `(8,0)` step. A read-only survey at this
checkpoint finds live paths back to `(10,0)` and `(10,1)`, but the nearest
group is only two tiles away. CHANI has HP20, mana14, stamina0 and negative
food/water; IAIDO has HP19, mana1, stamina161 and carries the original Axe
`0x141e` and Bow `0x1424`; WUUF has HP13, mana3, stamina40. No food is
carried. An authenticated F0158 weapon audit finds no Bow ammunition
(class10), although IAIDO carries two Throwing Stars `0x144b` and `0x145d`
and one Rock `0x1475`. A focused public throw of source-owned `0x145d`
from `(9,0,W)` hits group75 for one native HP at T34792, leaving it at
172 HP and the party at HP20/19/13 with star, chest and Gem uniquely owned.
Safe REST remains unverified at nearest group distance2. A later focused
normal-resource replay instead retreats to `(10,1,W)` and waits five native
ticks for group75 to move `(7,0)` to `(7,1)` at T34800. Three guarded
public steps cross to `(8,0,W)` at T34807 with HP15/19/13, group75 HP172
and unique star/chest/Gem owners. At the verified `(8,0,W)` waypoint, group75 is at `(7,1)`: both
forward `(7,0)` and south `(8,1)` would be adjacent to it, while east
`(9,0)` retreats. The immediate public step toward the northwest sensor
therefore fails the distance-two safety gate. Wait for a further native
wander only with an HP-safe position, or use a source-paid tactic; no
normal-resource chamber entry is claimed from this checkpoint.
A separate bounded original-media wait from that same waypoint sampled eight
native ticks through T34814. Group75 stayed at `(7,1)`, party HP stayed
15/19/13, and the projected `(7,0)` step at T34815 remained distance one.
The guard made no unsafe input; star, chest and Gem kept unique owners.
This wait did not open the sensor route.
A separate bounded original-media public retreat trial from T34807 queued
movement during cooldown and reached `(9,0)` at T34810 with CHANI HP14,
then `(10,0)` at T34813 with HP13. Group75 remained `(7,1)` throughout.
A native hit at T34816 dropped CHANI to HP5, and the HP guard stopped
the trial; no further sensor approach was attempted.
A separate bounded direct route crosses west from `(8,0,W)` using two public forward inputs and reaches `(6,0,W)` at T34813 with HP13/19/13. The northwest sensor continuation beyond `(6,0)` remains unverified.
A bounded original-media planner probe at this waypoint finds a live route toward original sensor282 face `(3,2)`, but its first left/south step is adjacent to group75 `(7,1)`, so the guard issues no input. A west detour to `(5,0)` has no live planner path. A bounded original-media public LEFT input from `(6,0,W)` at T34813 did not move the party by T34819 while group75 stayed `(7,1)`; CHANI fell from HP13 to HP6. Do not treat an adjacent step as a resource-safe sensor continuation. Neither route proves a sensor approach; the guard position or resource balance must change.

A bounded full original-media resource trial extended the safe map7 upper-stair
REST before the pit from 160 ticks to 164, 168, 176, 184, or 192 ticks.
At 164–176 ticks, WUUF had 12 mana after REST instead of 11, and IAIDO
had 13 instead of 12. At 184–192 ticks, both had 13 and 14 respectively.
All five original pre-fall Vi doses remained paid, and the pit chest and
Door98 route remained reachable. The extra ticks changed movement cooldown
and fireball timing: 164 and 168 stopped at the fifth plate, 176 at the
fourth, and 184/192 required public gate waits to pass those plates but
then could not leave the sixth firing row safely. An idle before or after
the sixth drop killed CHANI in the 184-tick profile. These are resource
receipts, not a verified extra-mana northwest route. A future trial should
find a safe sixth-plate timing before spending the added mana at group75.

A read-only original-media survey at that field exit finds the corridor
waypoints `(10,2)`, `(10,1)` and `(10,0)` live-reachable, while `(9,0)`
and the northwest waypoint `(8,0)` are terrain-reachable but blocked in
the live graph. Original group75 stands at `(9,0)`, type5, HP195 at
tick34720. Test a bounded public approach or source-paid tactic from the
reachable corridor before claiming the northwest sensor route.

A separate continuous normal-resource original-media replay reaches map9
`(12,0,S)` with the unique original chest `0x2405` and Green Gem `0x2848`,
then returns through the reciprocal stair to map8 `(10,4,N)`. An isolated
one-dose Vi continuation reaches `(4,9,N)` alive at tick34649 with HP
`22/19/13`, but its live path to the six-plate entry `(16,3)` closes while
the terrain path remains open. After 32 native idle ticks, map8 groups 73
and 72 stand at `(9,12)` and `(14,9)` respectively; the entry remains
live-unreachable at tick34681, with HP and both unique object owners
unchanged. This identifies moving group occupancy on the approach as the
current normal-route blocker. A read-only planner calculation at that
same original-media tick finds the plate entry reachable when group 73
at `(9,12)` alone is treated as passable; treating any one of groups
70–72 or 74–77 as passable does not reopen it. Group 73 is therefore
the specific live route blocker at this instant. Test a bounded public
lure or source-paid combat against group 73 from a safely reachable
tile before attempting the six plates. Continue from the verified
reciprocal-return checkpoint without treating the Vi trial or graph
calculation as a plate entry proof.
An isolated bounded lure setup from `(4,9,N)` at tick34681 found no
live route to any of the nearby candidate approach squares `(8,11)`,
`(8,10)`, `(7,11)`, `(7,10)`, `(7,9)` or `(6,9)`. It therefore issued no
movement toward group 73 and did not verify a lure. A different reachable
staging square or source-paid ranged tactic still needs a public-input
trial.

The assisted original-media replay reaches map9 `(12,0,S)` through ordinary
map8 Door122/Door132 input and the original stair at tick32455. A later
isolated replay also obtains chest `0x2405` through the map7 upper pit,
extracts Green Gem `0x2848`, opens Door98, and reaches map9 at tick32525.
An opt-in replay returns from that native map9 arrival to map8 `(9,9,N)`
through the reciprocal stair and open Door98, then stores the Green Gem
with both original objects uniquely carried. A later assisted replay
reaches the six-plate approach at map8 `(16,3,E)` by public movement.
The first three plates at `(18,3)`, `(18,4)` and `(19,3)` accept
distinct carried original items and launch native fireballs while the
party escapes to the other row. The fourth, fifth and sixth plates at
`(19,4)`, `(20,3)` and `(20,4)` accept reclaimed weights without a source
CLEAR on removal. A later source-paid waterskin drop covers the vacated
upper plate and public movement crosses to `(21,3,E)` with HP intact.
The northwest waypoint `(8,0,E)` and sensor face `(3,2,E)` are now
reached through ordinary movement. A rendered click now activates
sensor282 and opens original fake wall `(2,1)`. The party reaches
northwest chamber `(1,1,E)` while live group74 uniquely carries the
Skeleton Key. Acquire that key and continue through the Skeleton Stair
toward Door74 and the RA Key from this live checkpoint without
controlled poses or new resource refills. Keep this assisted checkpoint
separate from the continuous normal-resource route, which has crossed
TP54 and still needs the map 5 handoff.

DM1 recently upgraded skill highlighting is checked with original DOS PC 3.4
media. Its UI capability is now bound independently of XP accumulation for
the admitted PC 3.4, Amiga 3.6, X68000 and PC-98 graphics identities.
ReDMCSB `CHAMPION.C F0304:981` also enables it for Amiga 3.1/3.3/3.5;
bind those editions after their package identities are admitted, and verify
level-up and eye-release presentation with original media beyond PC 3.4.

A separate direct-chamber continuation trial used the original PC34 archive,
native boot, the declared early combat assist, and the complete chest,
return, six-plate, field-exit, and northwest flag chain. Its live Door98
route closed at map8 `(10,4,N)`, tick44649, HP128/140/27, while the terrain
route remained open. The trial stopped before the chamber; it did not test
key combat or pickup. The earlier tick32806 chamber witness has no preserved
reproduction command in the checked-in documentation or available local logs,
so its exact profile must be recovered before extending that witness.

### Assisted PC34 northwest approach after Vexirk73 refuge (2026-12-22)

The bounded continuous original-media continuation described in DONE-dm1.md
reached the spent fireball field exit `(21,3,E)` at tick 44901 with explicit
early combat HP and later test-assisted combat resources. The northwest planner
initially found a live route, but ordinary movement stopped at map8 `(19,1,E)`
at tick 44910, HP102/122/5. Its live path then closed while terrain remained
passable. Group74, the original Skeleton Key carrier, stayed alive at `(0,0)`
with 50 HP; group75 stood at `(12,2)` with 195 HP. The unique original chest
and Green Gem remained owned once each. Find a bounded public-input way around
the moving group before claiming continuous chamber entry or key acquisition
from this refuge route. WUUF's 5 HP makes any lure or wait unsafe without an
explicitly verified resource tactic.

The exact command for the earlier tick32806 chamber witness is not preserved.
Two current original-PC34 replay attempts omitted `FIRESTAFF_TEST_DM1_NATIVE_BOOT`
and set `FIRESTAFF_TEST_DM1_EARLY_COMBAT_ASSIST=1`,
`FIRESTAFF_TEST_DM1_MANA_ASSIST=1`, and the `LEVEL9_CHEST_ROUTE`, `RETURN`,
six plate, field-exit, and northwest chamber endpoint flags. One also set
`FIRESTAFF_TEST_DM1_NORMAL_RESOURCES=1`. Both stopped at the map2 Creature
Cavern generator, at ticks 9249 and 10972 respectively, before reaching
map8. These failures do not invalidate the earlier chamber capture, but they
do not reproduce it or establish a continuous chamber-to-key route.

### Normal PC34 northwest food census (2026-12-22)

A temporary read-only census during the continuous original-media replay at
map8 `(6,0,W)`, tick34813, found original floor food junk types 29–36 at
`(1,7)` (four items), `(1,11)` (one item), and `(23,23)` (one item). The live
and terrain-only F0702 planners both found no route from this checkpoint to
any of those three tiles. The replay still passed its existing northwest
checkpoint, and the census code was removed. These floor items therefore do
not provide a demonstrated food refill for the current northwest approach;
earlier stair access or a different route would need separate verification.

A further read-only survey in two passing continuous normal-resource PC34
replays checked earlier authenticated poses. At the six-plate entry map8
`(16,3,N)`, tick34593, and after the native map9 stair and public reciprocal
return to map8 `(10,4,N)`, tick34617, live and group-ignored F0702 planning
found no route to any of `(23,23)`, `(1,7)`, or `(1,11)`. Both replays kept
exactly one owner each for the original chest and Green Gem. The six-plate
entry replay completed the northwest guarded crossing; the reciprocal return
replay completed its focused endpoint. The temporary survey code was removed.
Thus none of these three documented poses supplies a demonstrated floor-food
detour. Access from a different map9 stair or earlier map8 switch state remains
unverified; do not infer a pickup or nutrition gain from the floor census.

A read-only survey of the same authenticated map9 arrival shows that its `(12,0)` landing is enclosed in a seven-tile terrain component with no teleporter or switch. The other map9 up-stairs at `(16,12)`, `(18,22)`, and `(21,24)` lie outside it and cannot be reached by ordinary movement from that native landing, even with groups ignored. See `docs/dm1/dm1_pc34_map9_alternate_stair_food_survey.md`. A different map8 entry or topology change would need its own original-media route proof.

## Current-main normal-resource northwest replay gate (2026-12-22)

The focused flag chain is preserved in
`tests/profiles/dm1_pc34_normal_map8_nw_west.json`. Run it against a freshly
built `test_m11_dm1_pc34_campaign_first_key_real` with the original PC34 ZIP:

```sh
python3 tools/run_assisted_campaign.py \
  --binary /path/to/test_m11_dm1_pc34_campaign_first_key_real \
  --profile tests/profiles/dm1_pc34_normal_map8_nw_west.json \
  --archive "$HOME/.firestaff/data/dm1/Dungeon-Master_DOS_EN_Version-34.zip" \
  --workdir .codex-scratch/normal-map8-nw-west-runs
```

The 2026-12-22 upstream main checkout at `29666254b6` rebuilt this M11 target
incrementally in nine Ninja steps and ran the exact profile against the
original archive. It exited 1 at the map2 Creature Cavern generator/guard
frontier, tick10358, pose `(23,25,N)`, HP19/0/40. The generated group0
remained two creatures with first HP25; IAIDO died before the original Gold
and second exit lock. The test had passed the first actual map2 descent,
central chest, Matrix Gold and first exit lock. It never reached the map3
Teowand or map8 northwest assertions. A prior worktree replay recorded the
map8 `(6,0,W)` tick34813 checkpoint with the same flag chain, but that is
not a passing current-main result. Stabilize the actual map2 continuation
before using the later route receipt as an end-to-end regression.
## Broader Modern multi-creature admission

The source draw list and one-to-one C04 binding admit the original map1
`(2,19,W)` two-creature view. Extend authenticated static and ornament
coverage before admitting sensor-bearing views such as `(0,19,E)`; keep the
complete final creature mask check.

## Broader Modern multi-projectile coverage

The original PC34 Arrow/Dagger two-projectile view now passes CPU and GPU
ownership checks. Verify other simultaneous projectile types and poses before
claiming broad parity.

PC34 five-creature Modern ownership remains blocked. The source final-index
diagnostic distinguishes changed cutout pixels and later creature coverage,
but a matching palette index cannot prove that a later wall or object did not
write the same value. Capture write-level source provenance before using those
pixels as a rendering mask; then verify CPU and hidden OpenGL admission against
the original completed viewport. The current presenter stays fail closed.
The recorded 97-token public-input DOSBox-X Hall route produced four healthy
raw screenshots, but its final `d3_fast` label shows an open corridor and blue
side mirror, not an independently identified first-door view. A bounded map0
Firestaff pose scan, including the publicly recruited champion state, found
no exact 224×136 RGB match; the nearest static pose differed at 1,565 of
30,464 pixels. Capture the original guest pose and replay the intervening
live source commands before claiming door or side-ornament visual parity.
Only ignored local scratch contains the screenshots.

## Final source pixel writer identity

The F0107 opaque-store count confirms source ornament writes but cannot prove
which pixels survive later same-index F0128 writes. Add complete last-writer
instrumentation across wall, object, creature, projectile, floor item, and
post-pass blits before relaxing the sensor guard at `(0,19,E)`.

A public-input Firestaff replay of the same route reaches the matched Hall
start, mirror and recruited checkpoints, with one champion. Fresh DOSBox-X
bracket captures after route steps 77, 81 and 83 match the corresponding
Firestaff viewport outside the original 16×16 mouse cursor box. After the
step-85 `kp2` backward input, 1,694 pixels outside that box differ; a later
700 ms original wait produces the same frame. Firestaff records a move from
map0 `(9,7,N)` to `(9,8,N)` at that input. The original guest party tuple is
not captured, so this bracket does not establish whether the original input
was blocked/ignored or the original viewport differs at a shared pose. Obtain
the original tuple and command result before changing movement or rendering.
An isolated DOSBox debugger can pause retail PC34 DM.EXE. The previously
recorded party addresses belong to a separately built ReDMCSB FIRES binary,
so they cannot identify the retail state without an independently verified
address mapping.

Find a public PC34 source frame with a later-cell floor draw covering an
earlier creature or a cross-lane projectile overlap. The F0115 per-draw
sequence now handles these cases by final opaque writer, but T447 only proves
the floor-before-creature overlap and no projectile at that pose.

Bind the standalone procedural Modern Mummy anatomy mesh through a guarded
runtime host path, then compare actual original-PC34 Mummy poses and
animation. The current module has no presenter integration or parity claim.

## PC34 campaign replay build coherence

The checkpoint observations below came from retained libraries mixed with
individually rebuilt objects. Subsequent inspection found incompatible M11
and M10 layouts across those revisions. Treat the southern-grave, three-Iron,
timed Solid/Corn and map6 handoff results as provisional. Repeat the route
with all linked components built from one revision on the dedicated build host
before claiming current-source campaign parity. The route controllers remain
available for that verification.

## PC34 southern grave resource checkpoint

The normal-resource controller reserves 11 native mana for Des Ven before
spending 4 on Lo Vi. In a targeted original-media replay, the baseline stopped
at the southern grave recovery check at T31677. The reserve reached the actual
AND166 and third Iron282E at T31718. The subsequent three-Iron route stopped
at T31719 because its static corridor planner could not reach the first lock
from the live group configuration. No three-lock or campaign completion is
claimed. The comparison used the same retained libraries and individually
rebuilt current game-view and receipt-gate objects, with only the test
controller changed between runs. A full clean build remains necessary for
independent ABI validation.

## PC34 three-Iron passage

Prepare a paid Vi in the original flask before opening Door72, then drink
it through the inventory when the companion is critically wounded. The
normal-resource PC34 replay reached the southern grave at T31707, consumed
the three individually owned Iron keys at locks 202, 172 and 264, and crossed
their actual doors to map5 (25,12,N) at T31806. The next timed clock and
teleporter Solid-key route failed. Campaign completion remains unverified.
This targeted comparison used the retained libraries and individually rebuilt
current game-view and receipt-gate objects.

## PC34 timed Solid and Corn

The normal-resource original-media replay shares actual carried weight to
reach a two-tick step cadence, crosses both live pad windows and collects the
original Solid178 at T31854. The genuine Solid stops the clock and the
original Corn2890 feeds the exhausted fighter at T31887. The subsequent
western stair route encounters a fatal native attack at T31934. Map6
arrival and campaign completion remain unverified. This check uses retained
libraries with individually rebuilt current game-view and receipt-gate objects.

## PC34 normal-resource replay through map6

Recheck the east corridor with current libraries. The [provisional PC34
replay](docs/dm1/dm1_pc34_full_campaign.md#provisional-map3-vi-replay-after-prisoner-release)
passed the safe Vi checkpoint and found an exit before the T27993 poison
deadline. Investigate the retreat from (2,22) at T28058. Two ticks later
group 4 blocked the return from (1,22) and the remaining candidate at
(1,21) was unsafe with IAIDO at 17 HP. Recheck Boulder storage once
the stair route is reproducible. The T32094 observation below predates the storage changes
in `0554c23d00e` and the map8 arrival recorded in `76482b32e9d`.

### Historical PC34 map5 stair handoff

The normal-resource route heals through actual paid Vi, closes Door123,
uses bounded native REST, and reopens the door. The replay cast a genuine
Fireball on the western route and reached the original map6 down stair at
T32094, with five live map6 groups. The subsequent map6 Boulder storage
check failed against the changed carried inventory. Map7 arrival remains
unverified for this route. The targeted replay used retained libraries and
individually rebuilt current game-view and receipt-gate objects.

## Modern creature coverage

Verify every creature type and animation in live Modern gameplay, including
overlap and occlusion. Rounded source-derived volumes remain approximations.

## Modern floor item models

The chest, selected flasks, food, gems, coins, scroll, waterskin, compass,
rope, magical box and jewel amulets have source-bound models. Modern inventory
renders supported non-weapon identities. Floor weapons have models.
Animate the flames on the complete Firestaff and check mirrored
weapons and OpenGL. Verify
live overlaps with walls and creatures.
Champion status-hand slots now support verified inventory models.
Other held-item presentation and full inventory coverage remain open.
The floor copies of the scanned boots could follow G507 and G528 more
closely: the heel of the tipped boot points the other way.


## Modern authored mesh visibility

Authored creature and item meshes now use their geometry for silhouette
coverage. Later F0115 source writers still mask earlier meshes using the
full viewport visibility lane. CPU and offscreen GL tests cover transparent
source cutouts, later writer occlusion, and depth testing. Unregistered
items retain sprite rendering. Source-derived mummy volume experiments
continue to use their authenticated cutouts.


## Modern static surface reconstruction

Modern mode reconstructs source ornament pigment and optional surface detail
within the original owner boundaries. Wall-space normal and roughness maps
shade ornament surfaces. Source silhouettes and Original mode retain their
existing ownership. Further authored geometry for individual ornaments and
doors remains open.


## Modern food floor meshes

PC34 junk types 29–36 use authored apple, corn, bread, cheese, screamer
slice, worm round, drumstick and dragon steak meshes. Their source graphics
are G526, G527, G524, G525, G571, G570, G504 and G566 respectively. The
existing live Thing and graphic checks gate admission, and other junk types
retain their source sprite. Supported inventory models render in Modern.
Held-item presentation remains open. Regenerate the tables with
`python3 tools/bake_dm1_food.py` and verify them with `--check`.

## Modern gem surfaces

Check the [new inventory cut](docs/dm1/modern-object-visual-review.md#gem-display-revision)
under different lights. The facets remain opaque and the green shadow is
too dark. Compare piled and side-lane floor poses against G502, G559 and G560.
The [floor cut](docs/dm1/modern-object-visual-review.md#floor-gem-revision)
needs light transmission and cleaner reflection edges.

## Modern lighting integration

Verify distant and side [PC34 puddles](docs/dm1/modern_planar_water.md)
and views where items overlap the water or remain partly visible
at the viewport edge. Check other teleporter and item combinations
beyond the map 1 chest.
Classify eyes for additional creature meshes and review live depth of field. Measure
4K and 32:9 frame times and investigate outdoor sunlight and canopy support.
See [Modern lighting](docs/design/MODERN_3D_LIGHTING.md).
