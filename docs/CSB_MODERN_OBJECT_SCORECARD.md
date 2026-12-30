# CSB Modern object quality scorecard

The Modern viewport calls 101 object geometry builders. The 121 measured
packets cover 80 regular and 41 distant variants, including both chest
orientations, lit and unlit torches, all eight food subtypes at both
distances and three subtypes each for coins and gems. The packets contain
179,506 triangles in total. This counts shared geometry each time a
separate builder or variant emits it. A packet is the model before
placement. Its name is the builder name without the CSB prefix or build
suffix. A number after a dot is the subtype or chest mirror flag.

**109 packets pass all four structural checks.** The baseline table below
leaves formal visual scores pending. A separate [provisional catalog
review](#provisional-catalog-review) covers all 121 packets. A measured
40/40 earns no overall rating by itself.
The corn cob has 3,226 unpaired edge uses, the most in this set. Both
chest variants have 93 triangles with weak or reversed normal alignment.
Check these areas in a rendered view before deciding whether to edit the
models. Separate surfaces, overlapping shells and quantization can all
affect edge counts.

The original F31E/J floor-object test decodes 180 object mappings per
edition. Several mappings share a shape or change only a texture. These
counts cannot be subtracted to deduce missing objects. The inventory
excludes palette-only changes, the original sprite fallback, environmental
geometry, graphics selectors, projectile transforms and
[creatures](CSB_MODERN_FIGURE_SCORECARD.md). The measurements do not check
which builder a specific dungeon record selects or how it looks in play.

## Models shared with Dungeon Master

Chaos Strikes Back draws the same native floor graphics as Dungeon Master.
65 of the 86 graphics (498 to 583) now use DM1 Modern's scanned models, on
the floor, in flight and on alcove shelves. The chest, compass, keys, cheese
and magnifier use DM1's other models with their wear. `csb_v22_gl_scan.c`
paints the vertex colours into one small page for each model. This scene has
no clear surfaces, so flasks get a shine, a drink and a darker empty part. A
burning torch is the scanned torch with a small fire like those of the
spells. The packets measured here remain for the other graphics, such as
coins, gems and necklaces, and for thrown weapons whose graphic depends on
the direction of flight.

The [DM1 scores](dm1/modern-object-quality.md) (62 to 72 of 100) belong to
that renderer. The models have been compared with the older CSB ones in one
corridor of the FM Towns game, at one and two squares and in flight. They
have no separate CSB score. This camera looks at the floor from a lower
angle, so the models are deeper and lower than in DM1. A large shield next
to a wall is still cut by it, as before.

## Reproduce

Use the Linux OpenGL test configuration with Python available. The
measurement executable needs no graphics context. Keep the report inputs
and original media in a private work directory outside the source tree.

```sh
cmake --build "$BUILD" --target csb_v22_object_measure test_csb_v22_shared_items -j1
"$BUILD/csb_v22_object_measure" > "$WORK/objects.tsv"
python3 tools/csb_quality/object_score.py "$WORK/objects.tsv"
ctest --test-dir "$BUILD" -R '^csb_v22_(object_(measure|score)|shared_items)$' --output-on-failure -j2
```

The Python inventory compares the measurement rows against the builder
symbols in `src/csb_gpu/csb_v22_gl_viewport.c`, including function pointers.
Update the variant ranges and the C enumeration when changing the dispatch.
A missing or duplicate row fails the check. Refresh the table after asset
changes. Do not reuse reviews after geometry, material or renderer changes.

## Scoring

The first three measurements use the figure rubric. Object edge pairing
takes the five points reserved for creature motion in that rubric.

- Geometry earns 15 points times the fraction of triangles with cross
  product length above 1e-10 in a packet spanning over 0.0001 on each axis.
- UV earns 10 points times the fraction of corners inside the unit square
  with tolerance 0.00001. Constant palette coordinates are valid here.
- Normals earn 10 points times the fraction of lengths in [0.85, 1.15]
  times the fraction of solid triangles whose average normal has dot
  product above 0.1 with the unit face normal.
- Edge pairing earns 5 points times the fraction of directed edge uses
  with exactly one opposite partner. Round positions to one millionth
  of a scene unit and ignore UV and shading splits. Collapsed edges
  fail this check. Pairing alone cannot establish watertightness.

For a reviewed total, pass `--reviews "$WORK/reviews.json"`. Use an object
keyed by packet name. Each value needs a nonempty `reviewer`, an ISO
`date`, specific `notes`, two distinct local evidence files named by
`original` and `modern` relative to the review file, and four integer
ratings from 0 to 5. The script records both SHA-256 digests and each
rating. A reviewer must verify the image contents, viewpoint, active
palette, distance and asset revision.

Use the figure scale for `detail` (15 points), `reference` (20),
`material` (15) and `photoreal` (10). Compare contours, proportions,
recognizable features and colors with the original. Check material
response and plausible depth from multiple views at the intended scale.
Reserve 5 for fully supported results. Leave an entry absent when a
criterion cannot be assessed. The table then shows Pending and omits the
overall score.

## Provisional catalog review

The provisional ratings in `tools/csb_quality/object_provisional.tsv` are
a visual assessment of controlled Modern GL catalog views against decoded
F31 floor sprites. They cover all 121 packets, with scores from 0 to 4
for each visual criterion. The scores are estimates from two views and
one lighting setup. The notes describe the most visible features or defects.
They do not certify the full material, gameplay or photorealism criteria.
No packet has a final visual score or a certified 100/100.

The capture tool uses the measured builders, viewport texture builders and
material bands, the F31 base palette, the source-derived environment and
the Modern GL renderer. It frames and rotates each object for inspection on
a source floor patch. This is a catalog view, not a game camera or a
placement test. The original sprite and the 3D views have different
projection conventions. The chest mirror variants share the closed floor
sprite, and the lit torch uses the unlit source sprite as a reference.
Subtype-dependent items use the representative subtype recorded in
`references.tsv`. The catalog does not cover all palette states, lighting
directions, flight poses, or in-game distances. Firestaff and lit torch
use fixed emission without their local light. Confirm any suspected defect
in the real viewport before changing an asset.

The initial review used source revision `15dcb165c9`. Reassess the relevant
rows after changes to builders, materials, renderer, or source mapping.
The E and J original-media captures matched byte for byte with their base
palettes in the software GL check. Other palette states were not checked.
The capture tool never runs in CTest. Its PPMs contain game material and
must remain outside Git.

```sh
cmake --build "$BUILD" --target csb_v22_object_measure csb_v22_object_capture -j1
mkdir -p "$WORK/en"
"$BUILD/csb_v22_object_measure" > "$WORK/objects.tsv"
# GRAPHICS and EXE must be the matching local F31 edition.
"$BUILD/csb_v22_object_capture" "$GRAPHICS" "$EXE" "$WORK/en"
python3 tools/csb_quality/object_capture_sheets.py "$WORK/en" "$WORK/sheets"
python3 tools/csb_quality/object_provisional.py "$WORK/objects.tsv" \
    --captures "$WORK/en" > "$WORK/provisional.md" 2> "$WORK/hashes.tsv"
```

The capture requires an OpenGL 3.3 context and SDL video. The sheet helper
requires Pillow. The hash output identifies each original and both Modern
views. A different driver can change the rendered pixels. Scores remain
provisional until a reviewer checks the actual viewport under multiple
lights and compares matching poses. Use the formal review procedure above
only when that evidence is available.

## Stone and torch palette correction

F31E/J G575 contains neutral stone inks 0, 1, 2 and 13, with ink 10
transparent. G534 contains a brown shaft and a neutral head, also masked
with ink 10. The Modern materials now use those color families. Stone
uses a continuous noise height field for normal and roughness variation.
The torch uses lengthwise wood grain and a separate wrapped head surface.
These relief fields and the lit flame are inferred.

The original-media test checks both sprites and the executable DAC
palette against the generated textures. Controlled software GL catalog
captures show the corrected colors in both poses. This does not establish
natural placement, close-up quality, or a final visual score.

## Chest material refresh

G498 uses brown panel inks and bright gold fittings. The shared mesh's
linear color values now sample the CSB palette ramp with a lifted wood
response. The upper ramp uses metallic shading, while the wood receives
filtered, world-space grain and roughness variation. The reduced mesh
uses the same color and roughness ranges.

The focused original-media test checks G498, the F31E/J DAC palette and
the generated wood and gold ranges. The GL probe checks the grain
projection and rejects invalid settings. Both editions passed. All
363 controlled object captures matched between editions on the local
software GL setup. The chest still shows angular corner highlights
and needs close inspection in natural gameplay.

## Baseline

| Packet | Triangles | Flat or degenerate | UV outside | Nonunit | Misaligned | Unpaired uses | Measured /40 | Visual /60 | Total /100 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| shared_food.30 | 4820 | 0 | 0 | 0 | 0 | 3226 | 38.885 | Pending | — |
| f31_coin.8 | 800 | 0 | 0 | 0 | 0 | 320 | 39.333 | Pending | — |
| f31_coin.7 | 940 | 0 | 0 | 0 | 0 | 320 | 39.433 | Pending | — |
| f31_coin.6 | 1304 | 0 | 0 | 0 | 0 | 320 | 39.591 | Pending | — |
| iron_helmet | 948 | 0 | 0 | 0 | 0 | 192 | 39.662 | Pending | — |
| shared_chest.0 | 3000 | 0 | 0 | 0 | 93 | 24 | 39.677 | Pending | — |
| shared_chest.1 | 3000 | 0 | 0 | 0 | 93 | 24 | 39.677 | Pending | — |
| f31_waterskin | 2048 | 0 | 0 | 0 | 0 | 384 | 39.688 | Pending | — |
| shared_food.29 | 2900 | 0 | 0 | 0 | 0 | 260 | 39.851 | Pending | — |
| shared_food.35 | 2968 | 0 | 0 | 0 | 0 | 220 | 39.876 | Pending | — |
| f31_flask | 1944 | 0 | 0 | 0 | 0 | 96 | 39.918 | Pending | — |
| complete_staff | 1536 | 0 | 0 | 0 | 0 | 52 | 39.944 | Pending | — |
| amulet | 1840 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| arrow | 1992 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| ashes | 1456 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| axe | 1988 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| blue_box | 1224 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| bones | 2020 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| boots | 864 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| boulder | 160 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| bow | 1944 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| choker | 1400 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| closed_helmet | 980 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| compass | 1024 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| corbum | 720 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| crossbow | 1700 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| dagger | 1636 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| dart | 1972 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| dawn_mirror | 1960 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_arrow | 1076 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_ashes | 1052 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_axe | 1088 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_bones | 1388 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_bow | 1248 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_chest.0 | 672 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_chest.1 | 672 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_choker | 976 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_corbum | 480 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_crossbow | 1140 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_dagger | 960 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_dart | 976 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_dawn_mirror | 1100 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_dragon_spit | 992 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_flamitt | 1240 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_food.29 | 736 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_food.30 | 704 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_food.31 | 936 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_food.32 | 864 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_food.33 | 608 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_food.34 | 768 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_food.35 | 918 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_food.36 | 880 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_horn | 1412 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_lock_picks | 736 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_moonstone | 992 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_pendant | 1272 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_rock | 728 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_rope | 1324 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_round_potion | 768 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_sceptre | 1332 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_serpent_staff | 1328 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_slayer | 976 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_staff | 984 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_stick | 960 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_stone_club | 960 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_sword | 1056 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_throwing_star | 960 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_vorpal_blade | 1412 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_waterskin | 968 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| distant_wood_club | 1088 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| dragon_spit | 1628 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| firestaff | 1000 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| flamitt | 1896 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| golden_halter | 1368 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| green_box | 1400 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| horn | 1940 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| jeweled_crown | 1560 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| key | 420 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| leather_jerkin | 1084 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| leather_sandals | 496 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| lock_picks | 1240 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| mace | 1968 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| magnifier | 1936 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| mail_aketon | 500 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| moonstone | 1476 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| morningstar | 940 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| pendant | 1972 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| plate_cuirass | 1388 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| plate_gauntlets | 1016 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| plate_greaves | 760 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| rabbit_foot | 1776 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| ring | 1720 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| rock | 1544 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| rope | 1988 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| round_shield | 1952 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| sceptre | 1896 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| serpent_staff | 1868 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| shared_food.31 | 2376 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| shared_food.32 | 4184 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| shared_food.33 | 6272 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| shared_food.34 | 5888 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| shared_food.36 | 3328 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| shared_gem.26 | 336 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| shared_gem.27 | 336 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| shared_gem.28 | 336 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| shared_round_potion | 2048 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| shared_scroll | 2004 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| slayer | 1888 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| staff | 1960 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| stick | 2008 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| stone_club | 1836 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| sword | 2004 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| throwing_star | 2000 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| torch | 812 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| torch_lit | 920 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| upright_boots | 912 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| vorpal_blade | 1940 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| wand | 1916 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| wood_club | 2036 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| wooden_shield | 1044 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
| woven_robe | 572 | 0 | 0 | 0 | 0 | 0 | 40.000 | Pending | — |
