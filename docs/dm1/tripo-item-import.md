# Modern floor item imports

The static GLB importer supports PC34 Thing type and subtype identities.

```sh
python3 tools/import_dm1_tripo_glb.py input.glb item_5_05.h --item-type 5 --item-subtype 5 --triangles 1200 --weld-seams
```

The same bounds, embedded texture rules and Y-up normalization described in
[creature imports](tripo-creature-import.md) apply. Keep private media and
generated assets out of Git until their distribution rights have been reviewed.

Register the generated `dm1_tripo_item_5_05_import` in
`src/engine/dm1_modern_item_catalog.c` for the matching type and subtype.
The chest is registered as type 9, subtype 0. Unregistered or invalid imports
retain the original sprite presentation.

The Modern floor path matches the live Thing, its source graphic, square and
cell to an authenticated F0115 receipt. The mesh faces the source camera to
match the original front-facing item graphic. CPU and GL share the imported
mesh and material samples. The progressive scene uses the combined mask
of admitted draws and static surfaces so that depth testing can resolve
overlapping meshes. Other source writers retain their original pixels.
Inventory, held items, alcove variants and projectiles have separate paths.

## Chest provenance

The supplied Tripo GLB has SHA256
`cffe33453f386739bccf0bcde8892565257130ffd99d7f1a60ffe44095e54d00`.
The offline reducer produced 3,000 triangles and 1,498 welded positions with
SHA256 `0e990ad091d11dce1da2a2d0c9a2bda93ca59fe71d9a85143102e5502b00c380`.
The static importer samples the base color and metallic-roughness textures.
The source normal map is not imported. The model has a dark rail behind the
chest in top views. Source cutout masking limits its visible extent in Modern.

## Apple and cheese placement

G526 contains a 15×13 apple inside a 19×13 bitmap. Its black stem at
(8, 0) extends one row above the colored fruit. G525 contains a 25×15
cheese wheel inside a 29×15 bitmap. The four rightmost columns of each
bitmap contain shadow and transparency. Modern uses the body width for
the mesh and preserves the full rectangle for F0115 visibility checks.
The side view uses the same 25×15 cheese proportions at the cell center.

The original PC34 checks face south from map 2 at (27, 8) for the apple
and east from (26, 19) for the cheese. The four-mummy encounter at
(28, 11) facing west also exercises the cheese under overlapping writers.

## Armour beside Oitu profiles

ReDMCSB DUNVIEW.C F0115 draws keyed items at line 5109 before the
creature draw at lines 5598–5627. When a creature shares the view, the
renderer can restore the captured static surface at a surviving item
pixel if the admitted item made both the first and final opaque writes.
This leaves the original writer and pickup maps intact. The cheese in
the four-mummy view exposes five wall and fourteen floor samples.

On row 13 the G654 Oitu checks can admit G580 and G551 from C2500
when remote sensors rule out the usual floor checks. This route requires
every creature draw and excludes the F0108 ornament strip. G0209 lists
G580 without a flip at line 1505. Its toes point right in the native
graphic, so the shared Boots of Speed mesh needs one reflection before
applying the source flip on the floor. The inventory and cursor keep their own pose.

The controlled PC34 checks temporarily remove Thing 0x183a from (24,14)
on map 11, compare the revealed indices and restore the original list
and frame. Facing east from (22,13) and (23,13) recovers 216 and 330
floor samples. The D0 wall covers the toes in the first view. The
viewport clips the pair in the second, retaining the original projected
width. Facing west from (25,13) and (26,13) recovers 353 and 166 samples.
The G551 helmet at (23,13) has 200 surviving writes from (22,13) and
16 from (25,13). These checks exercise the original media in the game
view with controlled party positions.

### Boots of Speed at distance

ReDMCSB DUNVIEW.C F0115 selects G0213 for the D3 palette at scales
14/32 and 12/32. In G580 the white upper uses color 15, which G0213
remaps to grey 13. The gold trim uses 11 and keeps that index. The
Modern renderer uses the ratio between colors 13 and 15 at the active
G9010 VGA light level, raised to 2.2 for linear color. That factor
darkens the neutral upper and sole without changing the gold material,
surface roughness or reflections. It is an interpretation of the
distance palette. Nearer pairs, inventory and cursor models retain
their existing finishes.

A controlled map 11 check at (26,13) west uses 14/32 scale. At LIGHT5
the 81 visible pixels with index 13 are black. The mesh still reflects
some light. In a separate diagnostic the party's magical light was set
to 99, 75, 50, 25, 1 and 0 to exercise all six F0337 levels. Mean red
on the upper of the left boot fell from 99 through 91, 79, 62 and 40
to 21 on CPU and OpenGL, measured at x=182–192, y=409–419 on the
1280×800 canvas. At LIGHT5 the same sample previously averaged 141.

## Flasks beside the map 11 floor ornament

ReDMCSB DUNVIEW.C F0127 at line 8294 draws D0C after the other squares.
F0115 at lines 4923–4929 and 5004–5109 uses G2028 row 11 and an unscaled
C2500 image for the two cells in front of the party. Modern projects the
mesh at the front edge of the party square, half a square from the camera.
This is a presentation choice that keeps the original screen rectangle
in front of D1 and avoids projecting from the camera centre.

The renderer checks the remote F0108 ornament and preserves its visible
pixels. The nearer G654 Oitu and static surfaces must cover all 1,092
opaque samples of G901. Every visible item pixel must expose a captured
G78 floor sample. A stale flask colour rejects the item meshes while
keeping G654. In the east view the D0 wall covers 16 of the 150 opaque
G551 helmet pixels. The helmet mesh respects that cut.

The original PC34 CPU and OpenGL checks use controlled party positions.
Facing east at (21,12) shows the red G567 flask and G551 helmet.
Facing west at (27,12) shows the green G566 flask. Fixed lighting tests
check the flask colours, floor contacts and wall edge. With the native
map palette, the test recruits Tiggy through the mirror and enters map
11 via F0003. Left clicks at (160,155) and (68,155) pick up Things
0xa034 and 0xe035 respectively. Each pickup reveals all 173 captured
floor indices and hands the flask to the F0702 cursor.

### Oitus after pickup

At tick 2 both Oitus face the party. ReDMCSB DUNVIEW.C G0219 at
line 1648 selects coordinate set 1. F0115 at lines 5616–5627 uses
C3200 rows 7 and 8 for the side lanes and row 6 for the centre.
F0128 at lines 8525–8542 draws the side before the centre and the
D0 walls last. The renderer verifies every opaque source sample
against these draws and the F0104 wall order. The D3L2 Oitu uses
G2033 row 3. It remains hidden and casts no shadow.

| PC34 side draw | Visible | Behind centre | Behind wall |
| --- | ---: | ---: | ---: |
| East tick 2 G653 | 1,717 | 823 | 69 |
| West tick 2 mirrored G653 | 1,728 | 793 | 88 |
| West tick 7 mirrored G653 | 1,503 | 1,018 | 88 |
| West tick 9 G654 | 1,439 | 1,080 | 33 |

All 2,609 centre samples survive at pickup. The G656 strike then
covers 3,501 samples. Modern projects the side mesh at
the distance to the diagonal square, √2, while retaining its C3200
rectangle. At equal depths the side leg crossed the centre feeler.
In the fixed-light CPU and OpenGL checks, an 8×8 sample over the
feeler has mean red 27–30, compared with 144–157 at equal depth.
Stale centre colour or a dead group rejects the formation.

### The G656 strike

ReDMCSB DUNVIEW.C F0115 reads the active group, its direction and
the selected member's aspect at lines 5222, 5242 and 5299. Lines
5321–5344 choose side and back images first. When neither applies,
aspect bit 0x80 selects the attack image if GraphicInfo includes 0x20.
The Oitu has both side and back images, so the attack follows G653,
G654 and G655 in the archive.

In the west approach, two Oitus face the party at tick 7. Group
0x10ae has aspect 0x8f and attacks. Group 0x10af has aspect 0x47
and keeps G653. At tick 9 the first has aspect 0xb8 and the second
turns to G654. The host attack cue timer stays at zero. Using that
timer missed both strikes in the indexed view.

The corrected D1 selector checks the unique live group, its square,
direction and centred single-member placement. The PC34 test compares
the entire 224×136 indexed viewport in Original and Modern at both
ticks. Clearing the attack bit after capture rejects the stale Modern
mesh. Drawing again with only the type-wide cue set leaves both Oitus
out of the attack pose. These controls temporarily change presentation
inputs and restore them before continuing the native route.

### Distant Oitu turns

ReDMCSB DUNGEON.C F0147 at lines 1303–1310 reads active directions
on the party map. DUNVIEW.C F0115 at lines 5222 and 5242–5244 reads
the selected member. For a single centred Oitu the host checks the
source slot and packed direction against the active owner at that
square. The stored GROUP direction can lag behind a turn.

At tick 2 of the controlled map 11 approaches the stored direction
is south for all three distant Oitus below. The live directions
select different images. Original and Modern produce matching
indexed viewports. These views retain the indexed creatures.

| Party | Lane | Active direction | Image | Visible | Behind actors | Behind wall |
| --- | --- | --- | --- | ---: | ---: | ---: |
| (23,13) east | D2R | West | G899 front | 602 | 546 | 0 |
| (26,13) west | D3L | East | G898 front | 0 | 216 | 289 |
| (26,13) west | D2L | West | G903 rear | 587 | 533 | 0 |

Invalidating a source slot in the test restores the stored profile.
Controlled attack-bit changes then select G905 and G904. The west
pickup route also selects the correct hidden D3L2 rear G902 through
tick 7 and side G900 on ticks 8 and 9. Its final displayed pixels
remain unchanged.

### Oitu reflection

DUNVIEW.C F0115 line 5242 takes party direction minus member
direction. Lines 5384–5385 and 5524–5533 reflect side images at
delta 1. The front and attack images use the member’s 0x40 bit,
and G899 has the special D2 front flip. The rear stays unreflected.
These rules apply to the authenticated single Oitu on the party map.
Without an active owner, the existing stored-group fallback remains.

Before pickup, the frontmost G654 fork is on the right in the east
approach and on the left in the west approach. In each view the D0C
flask neck covers six of its 2,552 samples. F0127 draws the flask
after the D1 creature. The item receipt records that previous writer
and restores the six G78 indices only if both draws are admitted.
A stack, a door or an intervening overlay cannot claim that capture.

The tests compare Original and Modern indexed viewports on both
approaches. They check the fork location, the mixed west front poses,
the turn and the attack on CPU and OpenGL. Changing only the 0x40
bit in a control rejects the old attack receipt and reverses the
entire G656 projection. Clearing that bit on G899 retains its D2
flip. A changed reflection also starts a fresh mesh pose history.

## Long-neck flasks

ReDMCSB DUNGEON.C G0237 lines 89–98 and 103 select G501 for potion
subtypes 6–15 (including the water flask) and G579 for the empty flask
of subtype 20. DUNVIEW.C G0209 lines 1426 and 1504 and F0115 lines
4927–4941 describe the source graphics and their selection. The two PC34
16×18 graphics have a 12×18 flask outline. The neck occupies columns 4–7
on rows 4–8, including a transparent gap, and the shoulder starts at row 9.

The CSB F31 G501 model in `src/csb_gpu/csb_v22_gl_potion.c` already
has the matching body width, neck and stopper. Both games link the same
32-sided procedural model. DM1 indexes its rings once and adjusts the
shoulder and lip heights for PC34, correcting the normals with the same
scale. The filled flask has a polished blue body and the empty flask has
pale grey glass. No Tripo generation is needed.

For a single visible model, the clear necks and the empty body can transmit
light from the floor. The CPU and OpenGL paths use the floor luminance
saved before F0115 and a diffuse lighting estimate for the stone.

A stack can transmit the actual shaded color of an earlier item. The
progressive renderer requires every draw to have a visible C2500 floor
mesh, no creature draws and a successful restoration of the pre-F0115
surface. The last draw must be G501 or G579 and overlap an earlier
source rectangle. Before drawing that flask, both renderers save the
linear HDR color inside its source rectangle plus one texel on each
side for mesh projection and camera jitter. OpenGL copies that region
on the GPU at each sample resolution. The flask can use only the same
sample at an eligible floor pixel. The visibility mask and depth test
still decide which surface is in front.

Both paths use a Schlick approximation with 4% normal-incidence
reflectance at each of four air/glass interfaces. Transmission peaks
at about 59% at normal incidence. The renderer reduces the diffuse
contribution and keeps the GGX reflection. This supports one layer
of tinted transmission without bending rays. The stopper, bright rim,
liquid, inventory icons and earlier models in a stack stay opaque.
Depth, motion and the original visibility mask are unchanged.

The PC34 checks face east on map 4 at (8, 3) for the Ku potion 0xe013
and on map 3 at (2, 18) for the empty flask 0x2004. The first chest
also shows an empty flask 0x2003 in C544.

For a floor stack without creatures, every visible draw must have an
admitted model and every draw must remain at least partly visible.
The compositor restores static indices captured before the first
opaque F0115 write at each pixel. This removes old shadows from floor
lighting while retaining the final writer mask and pointer targets.
A missing model or fully obscured draw disables this restoration.

The PC34 input check recruits TIGGY at her mirror and uses controlled
map approaches. It clicks G501, G579 and G567 on the floor, opens the
inventory with the right button and places each item in a backpack slot.
After two drops at (120, 133) on map 7 the two long-neck flasks share
47 opaque source pixels at 27/32 scale, including six shadow pixels.
F0115 starts each pile independently, so the adjacent red flask leaves
the two projected origins at (145, 131) and (143, 132).
The check compares the saved floor color with the original indexed
frame and the 4×4 rendered floor patch at (155, 136) before and after
the drops. At (145, 142) the empty flask transmits the blue potion.
Both CPU and OpenGL check the blue contribution in the dim room and
under fixed lighting. This is a controlled original-media render.
The glass shading is a Modern effect.

## Green and red flasks

PC34 potion subtypes 0–5 use G566. Its first row is transparent and the
remaining 16×17 outline matches G567 after palette substitution. The
green finish shares the existing flask geometry and grey stopper. The
source shadow is excluded. No second Tripo generation is required for
this matching shape.

PC34 bomb subtypes 16–19 in the potion table share graphic G567. Their Modern floor mesh is a
smooth rotational interpretation of the colored flask and grey stopper.
The black right and bottom pixels in G567 represent a cast shadow and are
excluded from the bottle profile.

The floor renderer fits the mesh to the 12×16 colored bounds at (0, 1)
for G566 and (0, 0) for G567. It scales that offset with the projected
sprite and reverses the horizontal offset when F0129 mirrors the image.
The full F0115 rectangle still determines source visibility and draw order.
The original-media regression looks south on map 7 at (30, 20) for two
red bottles and map 11 at (27, 11) for one green bottle.

The supplied Tripo study was rejected because its full-resolution geometry
contained stepped pixel extrusions and the cast shadow. The deterministic
profile is generated with the following command.

```sh
python3 tools/bake_dm1_red_potion.py
python3 tools/bake_dm1_red_potion.py --check
```

The opaque renderer approximates red liquid and tinted glass with a polished
red surface, a dark meniscus and a metallic grey stopper. It does not provide
physical transmission or refraction. The regular live Thing, graphic, draw
order and occlusion checks still own admission. Projectile presentation retains its existing path.

## The Hellion and Pendant Feral

DUNGEON.C G0237:248–249 assigns both necklaces to aspect 59.
DUNVIEW.C G0209:1482 and F0115:4922–4933 select G558, a 16×7
black cord with three red pixels at the upper right. G045 icon
123 shows a black cord with a pale setting around a single red stone.
Icon 124 shows a grey cord with two red points in a black mount.

The Bob source reuses the folded CSB cord and bezel from c26421425e.
The raised crossings, mount profile, thickness and minimum red intensity
are inferred. The two open chains follow G045. Bob 1.3.1 verified
closed meshes with 1,972 triangles on the floor, 1,156 for the Hellion
and 1,016 for Pendant Feral.

```sh
python3 tools/bob/export_dm1_pendant.py --work-dir build-pendant \
  --output src/engine/dm1_modern_pendant_mesh.inc
bob inspect build-pendant/pendant.obj
bob inspect build-pendant/hellion.obj
bob inspect build-pendant/feral.obj
```

The focused CPU and OpenGL replay recruits Tiggy and places the party
on map 8 at (18,25,N) with magical light set to 99. G558 draws at
(147,157). Both loops remained visible after placing the back of the
cord on the source plane. At 1280×800 the renderers produced 508 and
505 black samples respectively, with 67 red samples each. F0373 took
Thing 0x68a4 into the leader's hand with icon 124. Separate controlled
backpack checks use this record and the map 12 Hellion 0x2873.

A second CPU and OpenGL replay recruits Tiggy and sets (18,1,S)
on map 12 with magical light 99. Sensor 0x0d39 links The Hellion
before weapon 0x1456. DUNVIEW.C F0115:4821–4824,4868–4869,5178
updates the C04 pickup target as each object draws. CLIKVIEW.C
F0373:117–125 takes the last drawn item. Stowing the weapon exposes
G558 at (107,86) in C2561. The alcove keeps its original bitmap.

CLIKVIEW.C F0377:452–478 checks both party-square drop zones
before the wall. Dropping The Hellion while facing the alcove draws
one G558 floor mesh at (60,157) in C2500. Picking up 0xa873 retains
icon 123 in the hand and then backpack slot 2. Both renderers showed
121 red samples there. This uses native clicks at a controlled pose
and does not test the campaign route to the alcove.

## Moonstone

ReDMCSB DUNGEON.C G0237:247 assigns JUNK 39 to aspect 58 and
icon 122. DUNVIEW.C G0209:1481 and F0115:4922–4933 select G557.
The PC34 16×8 floor image folds the chain into two loops with the
stone at lower left. G045 icon 122 shows the same green stone in a
vertical setting on an open chain. Both use palette entries 6 and 7
for the stone and 15 for the bright metal.

The Bob scene reuses the folded chain and bezel profiles from the CSB
Moonstone in afe0cc7323. The second pose traces the open chain of the
PC34 icon. Depth and reflectance are inferred. An emissive material
term keeps the narrow folded chain and gem visible in their own shadow.
Bob 1.3.1 found both meshes closed. The floor mesh has 744 vertices and
1,476 triangles. The display mesh has 432 vertices and 852 triangles.

```sh
python3 tools/bob/export_dm1_moonstone.py --work-dir build-moonstone \
  --output src/engine/dm1_modern_moonstone_mesh.inc
bob inspect build-moonstone/moonstone.obj
bob inspect build-moonstone/moonstone_icon.obj
```

The focused PC34 replay uses ordinary movement and clicks to recruit
Chani. It checks icon 122 in her neck slot, removes the necklace and
checks the F0702 pointer before dropping it in the left D0C cell via
F0374. The original Thing 0xa802 draws G557 at (60,156) and remains
available for pickup. At 1280×800 the CPU and OpenGL runs each counted
130 green and 660 white floor samples. The separate map 9 instance
and distant projections have not been verified.

## Mirror of Dawn

ReDMCSB DUNGEON.C G0237:252 and OBJECT.C F0033:147–213 associate
JUNK 44 with icon 134. DUNVIEW.C G0209:1487 and F0115:4922–4933
select aspect 64 and G563. The 30×13 floor image has a blue oval
and cyan inlay. The 16×16 icon has a rounder white face crossed by
a grey reflection. Treating the blue oval as the back of the mirror
is an interpretation. The relief and material response are inferred.

The Bob scene adapts the CSB Mirror of Dawn from 0aa578717d. The
[display controls](../../tools/bob/dm1_dawn_mirror.pipe) broaden the pane,
deepen the lower lip and bend the grip below the collar. Icon 134 uses
a separate raised stripe. The G563 arrays remain byte-identical.
The pane and raised inlay
are separate closed pieces. Bob 1.3.1 verified both exports with
1,072 vertices and 2,128 triangles each.

```sh
python3 tools/bob/export_dm1_dawn_mirror.py --work-dir build-dawn \
  --output src/engine/dm1_modern_dawn_mirror_mesh.inc
bob inspect build-dawn/dawn_mirror.obj
bob inspect build-dawn/dawn_icon.obj
```

The focused CPU and OpenGL test recruits Tiggy and places the party at
(7,19,N) on map 4. The original 0x2895 is picked up via F0373 from
its native image because part of the footprint lacks G78 ownership.
A controlled move to (9,13,N) in the Hall allows F0374 to drop the
same item on bare floor. The single model at (53,151) produced over
2,000 blue samples and 100 cyan samples at 1280×800 on both paths.
A second pickup verified the F0702 pointer and backpack icon 134.
This test does not traverse the teleporter.

The inventory comparison uses the 64 × 64 slot at 4×. The
`treasure_pickup_check` test measures intersection over union between
the nearest-neighbour PC34 mask and rendered samples. The blue, cyan
and pane probes use RGB thresholds. The grip probe counts cyan from
source row 10 down, where four of the ten cyan pixels belong to the
handle. The other six mark glints around the rim.

| Icon 134 region | Before | Revised |
| --- | ---: | ---: |
| Silhouette | 84.3% | 86.3% |
| Blue | 43.3% | 47.5% |
| Cyan | 1.0% | 17.9% |
| White and grey pane | 78.9% | 80.2% |
| Cyan grip | 2.4% | 35.0% |

Both CPU and GL host runs use the same CPU inventory renderer.
The old mesh failed the new silhouette threshold. The revised mesh
still misses cyan rim glints. Bob reports a small gap between the
pane and handle, which meet the surrounding frame separately.
The diagonal reflection is fixed and does not sample the room.

## Corbamite

ReDMCSB DUNGEON.C G0237:255,259 and DUNVIEW.C G0209:1497 select
the same 16×15 G573 image for Corbamite and Zokathra. OBJECT.C
F0033:147–213 gives them different icons. Corbamite uses the red
crystal in icon 138. Zokathra keeps its yellow and white icon 197.

The editable Bob scene adapts the CSB Corbum model from 8dd5988bc7.
Its broad face follows G573. The red, yellow and brown facets and
the nine cyan sparks follow PC34 palette entries 8, 11, 5 and 4.
The thickness, glow, face colors and the use of this same shape
for the held stone are inferred. Icon 138 has a different spark layout.

```sh
python3 tools/bob/export_dm1_corbamite.py --work-dir build-corbamite \
  --output src/engine/dm1_modern_corbamite_mesh.inc
bob inspect build-corbamite/corbamite.obj
```

Bob 1.3.1 verified closed geometry. The export has 720 triangles and
1,728 positions including the split facet normals. The controlled PC34
test recruits Tiggy and places the party on map 8 at (2,1,E).
The original Thing 0x284f lies at (3,1). CPU and OpenGL each drew
one mesh at (71,133) in the 13×13 source rectangle. At 1280×800
the color check counted 568 red, 380 yellow and 94 cyan samples.
F0373 picked up the stone. The F0702 pointer and backpack checks
used the original 16×15 visible bounds, preserving the indexed frame.
The icon renderer uses the same CPU cache on both presentation paths.

## Champion inventory

In Modern mode the English PC 3.4 inventory can display the reviewed
non-weapon models inside the champion's C507–C536 slots. A successful
F0038 icon draw records the Thing, owner, slot, tick, icon and 16×16
indexed crop. The compositor checks the live raw object and compares
the entire crop with the final frame. A nearby pointer, a changed pixel,
an open chest icon or a stale receipt leaves the source icon in place.

A chest opened in the action hand uses C537–C544 and the current G0425
slot array. F0333 keeps gaps visible after pickup until F0334 relinks
the contents. Each thumbnail requires the recorded chest to still own
the action hand, visible panel and slot array. Eye inspection keeps
the source presentation. The cursor and action menu are unchanged.
The Modern status strip uses a separate layout that omits the original
F0291 hand frames, so it has no source hand icon to replace.

The CPU item renderer isolates material 13 under fixed neutral lighting
in a 448×272 view. The render thread caches up to 16 isolated models
at 192×192 and fits each to the source icon's non-C12 bounds. Output
slots span 64×64 at 4× and 192×192 at 12×. The 4× and 6× paths take
four samples per output pixel. Larger scales use one cached sample.
The source slot coordinates and mouse targets stay unchanged.

## Textured floor weapons

`tools/import_dm1_weapon_glb.py` turns a textured weapon GLB into a floor
mesh. It needs numpy, scipy, Pillow and fast-simplification.

```sh
python3 tools/import_dm1_weapon_glb.py torch-plain.glb 534 src/engine/dm1_modern_weapon_g534.inc
```

The tool reduces the model to 5,000 triangles. It then averages nearby
samples of the detailed surface into each vertex: base colour, roughness,
metalness and the normal with the normal map applied. Its table fits each
model to the native G5xx rectangle, so the output holds native pixels. The
side view of the source faces up on the floor, except for the Eye of Time
and Crossbow, which show their top view. The table can also flatten a model,
mirror it, bend its long axis, thicken it or tint it. Use `--triangles 3700` for G581, because
the tool adds its flames.

| Graphic | Weapon | Source triangles | Plain GLB SHA256 | Outline overlap |
| --- | --- | ---: | --- | ---: |
| G510 | Staff | 20,886 | `8dd2799d1616a2a9bf6ed09ff58af5e3ae4283f93bb09efd10f0ae7ae7902b35` | 96% |
| G512 | Axe | 18,816 | `2ca207e6f30de9122e69ca1eacb38c2e3b79b5263fca767c895190dfb2cfeb0c` | 83% |
| G513 | Bow | 38,652 | `d0b2248c976b4f74171f5ea670d5daa315a6b8997f52a0c2f1167ee3c68a038c` | 50% |
| G515 | Arrow | 55,822 | `18bea0b9abfbee621c2490d7c5764959f490f90cd3c28059add338a4cfbbf073` | 71% |
| G516 | Dagger | 12,838 | `6cf8e038a8ee85cd93e2e2b0d4ae5ccf469bef948be6ecb26e789a728e75dc38` | 70% |
| G520 | Mace | 48,668 | `beb8f8b24ca586d230b1c496007649316b545a2c6bfd7d986eb272483e852302` | 67% |
| G529 | Sceptre of Lyf | 42,284 | `4560187fbc062fae9e0e9fcfc07534fc0efe488dc34b96d20d7d542b8b5c90eb` | 72% |
| G530 | Wand | 21,708 | `7c91edc005d711ef777975bbc845f191fe3523b7a6772a42365448bcee38afbc` | 57% |
| G531 | Dragon Spit | 17,230 | `864ddcccdf38a7f4903c6717e59bd3bf0f926ae7df88676fc42148c9b03289ba` | 87% |
| G532 | Morning Star | 92,732 | `8b520cf0e07770b37977faf528ba0aa189b8a632c7d33133112c4a7eecbd373e` | 51% |
| G534 | Torch | 30,016 | `165d91d8a57504b8cf4f4a61ce99406e4b19af18c1ab7d9800e2b8c532a7b393` | 75% |
| G536 | Flamitt | 83,906 | `f37ea160ee95bac388729b2ab19705b58f162a42031ac0d8b0b887d2d68d81e8` | 79% |
| G537 | Eye of Time | 18,376 | `881a2be58e4c70196d3a1a77e0d06671639817cc95667e0735d1eb180408b709` | 62% |
| G538 | Firestaff | 61,240 | `9b071720feea873ed219456f6b69a539dfa36326dfde755ea1a196e321007fc1` | 56% |
| G541 | Vorpal Blade | 18,624 | `fd99b645195d99eb754cec15972b8b97bffdce252942510f5a1033a671b250db` | 53% |
| G542 | Club | 10,438 | `915e706c16b23d5dbfc16ffe11445703c84d7ae61643a77366187c3f4a0cc631` | 86% |
| G543 | Stone Club | 62,790 | `9cf99a27260b4d0b458a20b87d4b5cba974f9fdedb7d00dff8274cec3b87b56b` | 88% |
| G544 | Crossbow | 19,378 | `7f447dcd8b81e670e5a690dc4caee6c0701cf1c1f1ff5b4d84bd7978494451e3` | 70% |
| G545 | Slayer | 75,732 | `e027bf41d62f66718c22e62bf5164f9ee21fc1bc4ad7c31490c82708e3d18e2c` | 65% |
| G546 | Rock | 189,316 | `a1a7d23ceba17fcfa01e2291a6e0ed9def8cea80e93fe376d2c2e7c94c18018e` | 92% |
| G547 | Poison Dart | 589,102 | `b63ea61bc9ed791fa69816e8c83be0b8485f1e051651f7aa94909c47d89541f0` | 85% |
| G548 | Throwing Star | 52,690 | `3253b1454e748e0ebb764a826467374eb2fdac9a6e4a00cf0da35c4eac3066a1` | 71% |
| G549 | Stick | 16,762 | `3a689513dfead06432eff2042eac92bc1ce2bea0ee88f4594195db458edd56f3` | 55% |
| G550 | The Conduit | 50,774 | `7f9813f4d0cb7ebe3d71333eccb5087b4781c2ff252487355ee609462e30e1f2` | 66% |
| G564 | Horn of Fear | 22,770 | `26dea51d2bcc2457546c77697a3d2a99adf59b3df7a9e2fea4a46cc61a14a429` | 75% |
| G581 | Complete Firestaff | 55,998 | `6f8defbfa7356be3395ac494722d7383a204a67be5a74eee38cbf2987b80b7a4` | 66% |

Tripo made the models with HD v3.5 from rendered reference pictures, one
attempt each. No original graphics were uploaded. Claude rendered the
references, and Claude Opus 5.6 fitted and reviewed the models. The GLB
files are not in Git.

- The Sword came out far too thick, so its height is cut to a quarter.
- The Eye of Time and Wand are thickened so that they show at game size.
- The Wand came out almost black and is tinted to the brown of the original.
- The complete Firestaff gets glowing flames from the tool. They do not move.
- The Bow is flattened and its greenish string recoloured.
- Tripo made two rods for Dragon Spit. Only one is used.
- The Horn of Fear is mirrored so that it arches like the original.
- The Morning Star chain hangs in one curve where the original has an S.

## Textured floor armour

The same tool places armour from its `POSED` table. Each entry turns the
model with a yaw, pitch and roll, scales the turned axes and moves it onto
the native graphic. A pair of boots uses one boot of the source twice, in the
two poses of the graphic. The tool also casts rays from each vertex and
darkens the parts that little light can reach, such as the insides of boots.

```sh
python3 tools/import_dm1_weapon_glb.py torso-plate-plain.glb 519 src/engine/dm1_modern_armour_g519.inc
```

| Graphic | Armour | Source triangles | Plain GLB SHA256 | Outline overlap |
| --- | --- | ---: | --- | ---: |
| G507, G528 | Leather and suede boots | 49,376 | `d4d5a449cf1b3bfc965a70724823909cf7f964739fd676898dfdb73a6c20f116` | 76% |
| G519 | Torso plates | 47,746 | `3953a88f83bcfbfcde0455abee3a9fcf31cdd0a9621d70baf7751b3cf066c054` | 82% |
| G551 | Closed helmets | 48,934 | `7de1d4a66d7a4dd5311d1a67dbad0a764e89d033be8a8c77f6536189e4f85a8a` | 85% |
| G556 | Elven boots | 47,534 | `b3ba13519d132200adf3841076f550758fe5b749765781cef7d329dd8134f77d` | 86% |

The overlap for G556 leaves out the cast shadow of the native graphic. Tripo
made these models with HD v3.5 from rendered reference pictures, one attempt
each. Claude Opus 5.6 fitted and reviewed them. The GLB files are not in Git.

## Textured floor food, waterskin and mail

The same table holds more objects from Tripo, made the same way. `arch` bends
a straight model along its length, and `tone` corrects its colours without
touching grey metal and rope. `vivid` raises the limit for what counts as
grey, so that only the gold cap of the rabbit's foot is toned, not its fur.

| Graphic | Object | Source triangles | Plain GLB SHA256 | Outline overlap |
| --- | --- | ---: | --- | ---: |
| G504 | Drumstick | 49,936 | `bd6879ba0526bac09caecdd6fbf1468afd0bd180ba73213035f7d63f1f40a592` | 88% |
| G505 | Waterskin | 49,402 | `c384f543643bb5986cf4c9a459091235e27f8d292249d8cacb88c74c1c8089d3` | 77% |
| G518 | Folded mail | 49,680 | `c13152e4548d806fabc938c0e961df8fa8fc60235d5908d90d0e52e4cb01bdc5` | 82% |
| G524 | Bread | 49,056 | `0e213f67c70e795f975bf4a956df2a3ac3268c54e3d1b2b8bce18762d8bbcd2c` | 95% |
| G526 | Apple | 49,226 | `552c36a578df474d62390a2e752dc72c4660f0dc845b962c1b9148c1f464f87b` | 94% |
| G527 | Corn | 49,498 | `903b5cc7c7600ddbf437c0c253c8a9d9dc6f725c763172a21085eaf1b8158d3b` | 72% |
| G580 | Boots of Speed | 49,734 | `678693a112d24caddc7e56b065357a7eb674bfa088d27cfa1d9ba7dc0b9269ec` | 86% |

The overlap leaves out the cast shadows of the native graphics. It was measured
on a 1,500-triangle version during fitting. Claude Opus 5.6 fitted and reviewed
the models.

## Textured floor clothes, flasks, shields and other objects

The same table holds 24 more floor graphics made from 19 Tripo models. Tripo
made these from text descriptions alone, one attempt each. `cloth` dyes grey
cloth and glass, `cork` paints a flask stopper, `steel` and `polish` give plate
armour a metal finish, `mirror` flips a model and `part` keeps one half of a
pair. The boxes, flasks and garments share a source and differ in colour. The
flask roles in `dm1_modern_weapons.c` keep the necks clear.

| Graphic | Object | Source | Outline overlap |
| --- | --- | --- | ---: |
| G500 | Scroll | `parchment-scroll` | 89% |
| G501 | Blue flask | `tall-flask` | 77% |
| G506 | Elven garments | `folded-cloth` | 83% |
| G508 | Bezerker Helm | `fur-helmet` | 82% |
| G509 | Large shields | `wide-shield` | 91% |
| G521 | Leg plates | `leg-plates` | 77% |
| G522 | Folded hides | `folded-hide` | 85% |
| G523 | White garments | `folded-cloth` | 87% |
| G540 | Bones | `bone-heap` | 54% |
| G552 | Crowns | `jewel-crown` | 92% |
| G553 | Small shields | `round-shield` | 98% |
| G554 | Sandals | `sandals` | 78% and 74% |
| G555 | Foot plates | `foot-plates` | 50% |
| G562 | Green magic box | `jewel-box` | 94% |
| G565 | Dragon Steak | `raw-steak` | 86% |
| G566 | Green potions | `round-flask` | 85% |
| G567 | Red potions | `round-flask` | 85% |
| G568 | Blue garments | `folded-cloth` | 83% |
| G569 | Worm Round | `worm-slice` | 96% |
| G570 | Screamer Slice | `fungus-slice` | 96% |
| G571 | Rope | `rope-coil` | 83% |
| G578 | Blue magic box | `jewel-box` | 94% |
| G579 | Empty flask | `tall-flask` | 55% |
| G583 | Halter | `gold-halter` | 61% |

| Source | Source triangles | Plain GLB SHA256 |
| --- | ---: | --- |
| `folded-cloth` | 49,200 | `823e7c46ade19ca3afd81585f867a2eab7f280e32ff02b66f8df64048c0b5706` |
| `folded-hide` | 47,888 | `70a32b48cf0286e3dbf510334014585dca6bb4537764ce4b21db86d3e805f294` |
| `fur-helmet` | 48,798 | `ca48869fffc2c077218108512ae70f610594cca4a76b28846d856babc7808939` |
| `wide-shield` | 49,622 | `81fab0e2adbcdacb7d71e562e7ab18b83802b00c3b8caebbe3206122349fe1cf` |
| `round-shield` | 48,056 | `3c7a5b5804b2d0e159d44b9bf13527bb79f5a739f5dfebea2144f192cf1a8b46` |
| `leg-plates` | 48,420 | `31501f34d8c425a1db0c03e8fb204bf0ec1657ddef3c5f5acc285a51d567fb9b` |
| `foot-plates` | 48,172 | `4050c307a49aaa4d659e73b91dc37bbf5ef5ce0b508860983ff4986ebf25b340` |
| `sandals` | 48,700 | `bd2984d38135f49fad88af39042758457ab0b17da443f745760ae08758b1a7b5` |
| `bone-heap` | 48,934 | `f3fd85a444c999fb7911f6a3e7b3675322bd3a06699c2a7f059974d6a7db272e` |
| `gold-halter` | 49,840 | `1c6f92595eea7cf303ed71566464fda457ef97c5a87097f3a23df41ec3e4c012` |
| `jewel-crown` | 49,588 | `5f57539eb3bed7ca6321141cfa464214ad3775817eb9e111beeb7f608dce9810` |
| `round-flask` | 47,808 | `e1687befb7ba014d47f6fc9c74dbdf96ac4ebe3be7619fd2e6c78eff6ab0ecfb` |
| `tall-flask` | 49,672 | `171a72505c0c64d895a3426b00dcdfd0f560d66d29cd966086a24448d82ac8cb` |
| `worm-slice` | 48,236 | `ac0a22b86c2cb53e1a66a7d208718343ad4bb900f6a6be721d63c89bb573c817` |
| `fungus-slice` | 49,364 | `9e22e8f219e3f5b4600cbeb7f6f28b0c5570bf5256cd6042f236707042c19063` |
| `raw-steak` | 49,020 | `2a5c0f53d6e58e3b766e82d15c36ccab575b11ad64fab0a917c37475e9b358c1` |
| `rope-coil` | 46,986 | `3c050eecd83ad7e99d60c41a8bfde8925208034a201ff8b34b6b88511d2aabd0` |
| `jewel-box` | 42,496 | `5ed6f0a1e8fc0ea4419643df15fddf1a6c240b41b465983a8f2fe1692642f6c7` |
| `parchment-scroll` | 48,382 | `9f4085b5b838b912eda2be4b5b929c3b94d765aa71e626704b4b5bcb408ec656` |

The overlap was measured on a 1,500-triangle version during fitting. Claude
Opus 5.6 fitted and reviewed the models. The GLB files are not in Git.

## Chest, keys, coins, jewellery and the longsword

Seventeen more Tripo models, made from text descriptions alone with one attempt
each, replace older authored shapes, and the first sword, mirror and ore.

| Graphic | Source | Source triangles | Plain GLB SHA256 | Outline overlap |
| --- | --- | ---: | --- | ---: |
| G498 | `chest` | 43,090 | `6a727ee5762b0e2e1e7f23c0f70438a81fec39ba840bcf9fc6ebeabc8ede20fc` | 88% |
| G503 | `coin` | 48,324 | `b96d60575e97be592037ffeda64c199ea51d8fe9d89f8933f44307eb53db7931` | 83% |
| G511 | `longsword` | 49,894 | `895a22046d6ae2a67bfba70326acb3fcb1c723c0ff6a5f8644e9382a71ad32a2` | 77% |
| G514 | `gold-necklace` | 49,110 | `4d4f1826a751eef276353e45eddd28256d366240d23877122af75a237dffca96` | outline |
| G517 | `iron-key` | 49,914 | `7982ec67c1d6f3050fee023de9bf5d4a479bb6756f2360b073e9beaa4419c34b` | 58% |
| G525 | `cheese` | 48,452 | `b7f8f601c5b60b7392c325dca25f8b11d0cf84398a34fe8a0b5ea90fc616f385` | 94% |
| G533 | `compass` | 49,484 | `25ca68e30bcde9238eb367d2670c18fafeb98d145d4797192cb04a009081fb00` | 65% |
| G557 | `moonstone-necklace` | 48,604 | `27a3fb22a7ad881b049aa8a16902274ba5bc2dd167d1fa8b556eb0ced7ee44c0` | outline |
| G558 | `cord-pendant` | 49,842 | `394b512102427284d1fa4a1005baaa0b5c5676aca042ac91a5633ae12d9fe57e` | outline |
| G561 | `gold-key` | 49,596 | `9b5fae82ec38f5bcd5e6809cfbc4d10ef55e2dab20852094f524c2f83e8bed9f` | 69% |
| G563 | `dawn-mirror` | 48,530 | `1460d0cc402305c11afe623dc02bb7b9e395d57857ee88cf0e745e1ea84c7c11` | 69% |
| G572 | `rabbit-foot` | 49,792 | `c1dc53a9a0c9d6c1a2e29fcb75cab906e23e06fa6f1135bd565f025ac39a4885` | 75% |
| G573 | `ore-lump` | 49,734 | `dfdd735159e3615e498f5f3bbf69f848fd3d3c2ca0c0a75822fa763299476417` | 88% |
| G574 | `choker` | 49,494 | `79c7fca6005ae4046bac7eef4f0a19738a8b2017afd5cd541b5686666e0f8dde` | 59% |
| G575 | `boulder` | 49,534 | `523c18e5e11834caf68d8a673623aaad46422aeb9e398f272c3970b98a15e328` | 69% |
| G577 | `magnifier` | 49,216 | `0a688d273cd835b3dbfc78c938da0ac6b3bac99b3f10aff1eedf00c5c3499f31` | 79% |

G539 and G576 have no scans. The bought ash heap looked like a piece of fur, and
the old lock picks were a shapeless lump.
[make_dm1_floor_models.py](../../tools/make_dm1_floor_models.py) shapes a heap
with two crests and a rolled leather case, and writes them as GLB files for the
same two tools. Bake them with `--triangles 5000`.

The overlap leaves out the cast shadows of the native graphics. It was measured
on a 1,500-triangle version during fitting. Claude Opus 5.6 fitted and reviewed
the models.

## Textured floor clothes, flasks, shields and other objects

The same table holds 24 more floor graphics made from 19 Tripo models. Tripo
made these from text descriptions alone, one attempt each. `cloth` dyes grey
cloth and glass, `cork` paints a flask stopper, `steel` and `polish` give plate
armour a metal finish, `mirror` flips a model and `part` keeps one half of a
pair. The boxes, flasks and garments share a source and differ in colour. The
flask roles in `dm1_modern_weapons.c` keep the necks clear.

| Graphic | Object | Source | Outline overlap |
| --- | --- | --- | ---: |
| G500 | Scroll | `parchment-scroll` | 89% |
| G501 | Blue flask | `tall-flask` | 77% |
| G506 | Elven garments | `folded-cloth` | 83% |
| G508 | Bezerker Helm | `fur-helmet` | 82% |
| G509 | Large shields | `wide-shield` | 91% |
| G521 | Leg plates | `leg-plates` | 77% |
| G522 | Folded hides | `folded-hide` | 85% |
| G523 | White garments | `folded-cloth` | 87% |
| G540 | Bones | `bone-heap` | 54% |
| G552 | Crowns | `jewel-crown` | 92% |
| G553 | Small shields | `round-shield` | 98% |
| G554 | Sandals | `sandals` | 78% and 74% |
| G555 | Foot plates | `foot-plates` | 50% |
| G562 | Green magic box | `jewel-box` | 94% |
| G565 | Dragon Steak | `raw-steak` | 86% |
| G566 | Green potions | `round-flask` | 85% |
| G567 | Red potions | `round-flask` | 85% |
| G568 | Blue garments | `folded-cloth` | 83% |
| G569 | Worm Round | `worm-slice` | 96% |
| G570 | Screamer Slice | `fungus-slice` | 96% |
| G571 | Rope | `rope-coil` | 83% |
| G578 | Blue magic box | `jewel-box` | 94% |
| G579 | Empty flask | `tall-flask` | 55% |
| G583 | Halter | `gold-halter` | 61% |

| Source | Source triangles | Plain GLB SHA256 |
| --- | ---: | --- |
| `folded-cloth` | 49,200 | `823e7c46ade19ca3afd81585f867a2eab7f280e32ff02b66f8df64048c0b5706` |
| `folded-hide` | 47,888 | `70a32b48cf0286e3dbf510334014585dca6bb4537764ce4b21db86d3e805f294` |
| `fur-helmet` | 48,798 | `ca48869fffc2c077218108512ae70f610594cca4a76b28846d856babc7808939` |
| `wide-shield` | 49,622 | `81fab0e2adbcdacb7d71e562e7ab18b83802b00c3b8caebbe3206122349fe1cf` |
| `round-shield` | 48,056 | `3c7a5b5804b2d0e159d44b9bf13527bb79f5a739f5dfebea2144f192cf1a8b46` |
| `leg-plates` | 48,420 | `31501f34d8c425a1db0c03e8fb204bf0ec1657ddef3c5f5acc285a51d567fb9b` |
| `foot-plates` | 48,172 | `4050c307a49aaa4d659e73b91dc37bbf5ef5ce0b508860983ff4986ebf25b340` |
| `sandals` | 48,700 | `bd2984d38135f49fad88af39042758457ab0b17da443f745760ae08758b1a7b5` |
| `bone-heap` | 48,934 | `f3fd85a444c999fb7911f6a3e7b3675322bd3a06699c2a7f059974d6a7db272e` |
| `gold-halter` | 49,840 | `1c6f92595eea7cf303ed71566464fda457ef97c5a87097f3a23df41ec3e4c012` |
| `jewel-crown` | 49,588 | `5f57539eb3bed7ca6321141cfa464214ad3775817eb9e111beeb7f608dce9810` |
| `round-flask` | 47,808 | `e1687befb7ba014d47f6fc9c74dbdf96ac4ebe3be7619fd2e6c78eff6ab0ecfb` |
| `tall-flask` | 49,672 | `171a72505c0c64d895a3426b00dcdfd0f560d66d29cd966086a24448d82ac8cb` |
| `worm-slice` | 48,236 | `ac0a22b86c2cb53e1a66a7d208718343ad4bb900f6a6be721d63c89bb573c817` |
| `fungus-slice` | 49,364 | `9e22e8f219e3f5b4600cbeb7f6f28b0c5570bf5256cd6042f236707042c19063` |
| `raw-steak` | 49,020 | `2a5c0f53d6e58e3b766e82d15c36ccab575b11ad64fab0a917c37475e9b358c1` |
| `rope-coil` | 46,986 | `3c050eecd83ad7e99d60c41a8bfde8925208034a201ff8b34b6b88511d2aabd0` |
| `jewel-box` | 42,496 | `5ed6f0a1e8fc0ea4419643df15fddf1a6c240b41b465983a8f2fe1692642f6c7` |
| `parchment-scroll` | 48,382 | `9f4085b5b838b912eda2be4b5b929c3b94d765aa71e626704b4b5bcb408ec656` |

The overlap was measured on a 1,500-triangle version during fitting. Claude
Opus 5.6 fitted and reviewed the models. The GLB files are not in Git.

## Chest, keys, coins, jewellery and the longsword

Seventeen more Tripo models, made from text descriptions alone with one attempt
each, replace older authored shapes, and the first sword, mirror and ore.

| Graphic | Source | Source triangles | Plain GLB SHA256 | Outline overlap |
| --- | --- | ---: | --- | ---: |
| G498 | `chest` | 43,090 | `6a727ee5762b0e2e1e7f23c0f70438a81fec39ba840bcf9fc6ebeabc8ede20fc` | 88% |
| G503 | `coin` | 48,324 | `b96d60575e97be592037ffeda64c199ea51d8fe9d89f8933f44307eb53db7931` | 83% |
| G511 | `longsword` | 49,894 | `895a22046d6ae2a67bfba70326acb3fcb1c723c0ff6a5f8644e9382a71ad32a2` | 77% |
| G514 | `gold-necklace` | 49,110 | `4d4f1826a751eef276353e45eddd28256d366240d23877122af75a237dffca96` | outline |
| G517 | `iron-key` | 49,914 | `7982ec67c1d6f3050fee023de9bf5d4a479bb6756f2360b073e9beaa4419c34b` | 58% |
| G525 | `cheese` | 48,452 | `b7f8f601c5b60b7392c325dca25f8b11d0cf84398a34fe8a0b5ea90fc616f385` | 94% |
| G533 | `compass` | 49,484 | `25ca68e30bcde9238eb367d2670c18fafeb98d145d4797192cb04a009081fb00` | 65% |
| G557 | `moonstone-necklace` | 48,604 | `27a3fb22a7ad881b049aa8a16902274ba5bc2dd167d1fa8b556eb0ced7ee44c0` | outline |
| G558 | `cord-pendant` | 49,842 | `394b512102427284d1fa4a1005baaa0b5c5676aca042ac91a5633ae12d9fe57e` | outline |
| G561 | `gold-key` | 49,596 | `9b5fae82ec38f5bcd5e6809cfbc4d10ef55e2dab20852094f524c2f83e8bed9f` | 69% |
| G563 | `dawn-mirror` | 48,530 | `1460d0cc402305c11afe623dc02bb7b9e395d57857ee88cf0e745e1ea84c7c11` | 69% |
| G572 | `rabbit-foot` | 49,792 | `c1dc53a9a0c9d6c1a2e29fcb75cab906e23e06fa6f1135bd565f025ac39a4885` | 75% |
| G573 | `ore-lump` | 49,734 | `dfdd735159e3615e498f5f3bbf69f848fd3d3c2ca0c0a75822fa763299476417` | 88% |
| G574 | `choker` | 49,494 | `79c7fca6005ae4046bac7eef4f0a19738a8b2017afd5cd541b5686666e0f8dde` | 59% |
| G575 | `boulder` | 49,534 | `523c18e5e11834caf68d8a673623aaad46422aeb9e398f272c3970b98a15e328` | 69% |
| G577 | `magnifier` | 49,216 | `0a688d273cd835b3dbfc78c938da0ac6b3bac99b3f10aff1eedf00c5c3499f31` | 79% |

G539 has no scan. The bought heap looked like a piece of fur, so
[make_dm1_ash_heap.py](../../tools/make_dm1_ash_heap.py) shapes a height field
with two crests and writes it as a GLB for the same two tools. Bake it with
`--triangles 5000`.

The overlap leaves out cast shadows. The three necklaces are fine chains, whose
pixels can't be compared, so they only follow the width of the native picture
and the place of the pendant. They lie deeper on the floor than the picture
shows, or the chains would look pressed flat.

G503 shows the copper and the gold coin alike. `COPPER` in
`dm1_modern_weapons.c` gives the copper coin its own hue, and G582 uses the same
coin in silver. The swords of G511 share the longsword, also while they fly.
CSB Modern and DM2 Modern draw the same models. Claude Opus 5.6 fitted and
reviewed them. The GLB files are not in Git.

## Fine surfaces

A mesh of 5,000 triangles has room for about 2,500 colours, which looks soft
up close. `tools/bake_dm1_item_skin.py` keeps the rest of the source's
surface in maps for the OpenGL renderers of DM1 and CSB Modern:

```sh
python3 tools/bake_dm1_item_skin.py axe-plain.glb 512 \
    src/engine/dm1_modern_weapon_g512.inc assets-v2/items/skins
```

It also needs xatlas. It repeats the reduction above and stops if the result
differs from the mesh in `src/engine`, because the maps only fit the mesh they were
made for. The mesh does not change. xatlas lays its triangles out on a page
of 1,024 texels, and each texel looks up the nearest source surface that faces
the same way.

The colour map holds the ratio between that surface and the colour that the
vertices already give. All dyes, tones and palettes of the game therefore
still apply. The relief map holds the slopes and the change in roughness.
`include/dm1_modern_creature_skin.h` describes the files.

- DM1 Modern puts four items in one slot of the creatures' texture array, so
  it needs no further texture unit. `ITEM_SKIN_U` marks such corners.
- CSB Modern's camera is close to the floor. `round_thing` in
  `src/csb_gpu/csb_v22_gl_scan.c` gives round and upright things back the solid
  shape that the fit to their picture took from them. `keep_in_square` in
  `csb_v22_gl_viewport.c` moves long things out of the wall beside them.
- CSB draws a green snake for G550. `tools/make_csb_serpent_staff.py` makes it
  without a Tripo model. Its scales are vertex colours.
- CSB Modern paints its page of 512 texels from the maps. An item of both
  metal and other parts gets two pages side by side, since the shader finds metal by
  the quarter of the page.
- Flasks keep their vertex colours, because they are drawn as glass. So do the
  flames of the complete Firestaff, and in CSB all of it.
- An empty `FIRESTAFF_ITEM_SKINS` turns the maps off, and another value names
  a directory to try new files.

`dm1_modern_item_skins` checks that every file fits its mesh. The maps were
baked and reviewed by Claude Opus 5.6.

## Pictures of carried items

Hands, backpack, chest and the pointer show a picture of each object in DM1, CSB
and Theron's Quest Modern. There are 192, one
per 16x16 object icon that the games use, named by icon number in `assets-v2/items/pictures`. The games share the numbers.
Each is 192x192 with a clear background.

[render_dm1_item_pictures.py](../../tools/render_dm1_item_pictures.py) renders
them with Blender's Cycles (`pip install bpy`) from the Tripo models. Keys,
rings, gems and the sling are shaped in the script. The `PICTURES` table gives
each icon its model, view, turn and the box it fills in the original icon, so
things keep the place and lean that players know. States that the original
tells apart look different here too: a torch burns down, a charged weapon
glows, a flask shows its rune and the compass needle points the right way.

    python tools/render_dm1_item_pictures.py GLB_DIR OUT_DIR [ICON...]

Eighteen of the models (shirts, trousers, boots, helmets, a shield and a
scroll) were ordered for these pictures. The floor still uses the earlier ones.

- [m11_modern_item_pictures.c](../../src/engine/m11_modern_item_pictures.c)
  loads a picture when it is first shown. Without the file, the lit original
  icon from [m11_modern_icon.c](../../src/engine/m11_modern_icon.c) is used.
- An empty `FIRESTAFF_ITEM_PICTURES` turns them off, and another value names a
  directory to try new files.
- `m11_modern_icon` checks that every icon has its own picture and that the CSB
  page and pointer show it. `m11_csb_modern_hud_real` draws a filled page and
  needs the original game. `m11_dm1_modern_hud_real` compares the page's
  arrangement with Original and runs without the pictures.
- The poses were judged by eye, original icon beside picture. They have no
  silhouette score.

Dungeon Master II has 288 icons for about 190 things. Those that look as in
Dungeon Master share its picture (`same_as_dm1` in the loader). The others are
named `dm2-CATEGORY-TYPE-FRAME.png`, with the categories weapons, clothes,
scrolls, potions, containers and other things from 0, and come from
[render_dm2_item_pictures.py](../../tools/render_dm2_item_pictures.py), which
takes the same arguments. A frame without a picture shows the one before it.
Eight models (sack, quiver, scarab, tankard, bat, jicama, scythe and brown
mushroom) were ordered for it. The debug map and the meteor metal keep their
icons.

Eight objects exist only in Theron's Quest and are named `theron-ICON.png`,
from [render_theron_item_pictures.py](../../tools/render_theron_item_pictures.py).
Taza's armor and Shield Defiant are modelled in that script, the rest reuses
DM1's models.

## Pictures on the page

The eye, the mouth, a champion's empty places with and without bandages, the
movement arrows and the small buttons (music, disk, sleep, close) also have
pictures, `page-*.png` in the same directory. They stand exactly where the
original parts stand. [paint_modern_page_pictures.py](../../tools/paint_modern_page_pictures.py)
paints them from formulas; no model and no original pixel is used.

    python tools/paint_modern_page_pictures.py assets-v2/items/pictures

- [m11_modern_page_pictures.c](../../src/engine/m11_modern_page_pictures.c)
  recognises a part on the finished 320x200 page by the pattern of equal and
  different neighbours in a 16x16 window. Colors and place do not matter, so
  one entry covers every palette, and a pressed arrow with its colors
  exchanged. `m11_modern_page_patterns.inc` holds only a 64-bit number per
  pattern.
- A part that differs by a single pixel is not recognised and stays enlarged.
  The patterns come from DM1 PC 3.4 and CSB FM Towns, English and Japanese. The
  other editions have not been looked at. To add one, take the number from
  `m11_modern_page_pattern` for its window.
- The arrows are grey and take the page's color, also when they are greyed out.
- The weapon on an attack button is the picture of the carried thing, made dark.
  The game tells its place with `m11_modern_page_note_shape`. A button that is
  greyed out after a blow is dimmed evenly instead of dotted.
- Dungeon Master II has its own set: `page-board-*` for the wooden movement
  buttons, `page-framed-*` for the small ones, a brown eye and a pale mouth.
  The outlines of empty places are DM1's, drawn over the stone like the carried
  things. The renderer tells where a hand button stands through
  `dm2_v1_viewport_hand_board_drawn`, and its object is the carried picture
  without colors. Checked with DM2 for PC, English. Movement buttons stay
  enlarged while the party sleeps, since the grey overlay changes the pattern.
- An empty `FIRESTAFF_ITEM_PICTURES` turns these off too.
- `m11_modern_page_pictures` checks recognition with an invented pattern, and
  that every known pattern has its picture.

- `page-champion-N` are the marching champions seen from above, facing up,
  right, down and left. Cloth and shield are pure grey and take the champion's
  color. They are looked for at their four places only (`list_marchers`).
- Dungeon Master II's party board is not recognised but noted by the renderer
  as it draws (`DM2_V1_SquadBoard`): `page-squad-ground-N` for the six kinds of
  ground, `page-squad-champion-N` for the four directions in the champion's own
  color, and `page-squad-bubble-*` and `page-squad-card-*` for the corners. The
  noted pixels must still be on the page, so a sleeping party, or the light of
  a spell around a champion, keeps the enlarged original.
- The slanting blue lines between the places are drawn as straight lines
  (`list_line`), when the page shows a champion.

The lettering is not a picture. `src/engine/m11_modern_page_text.c` finds
letters on the finished page by the game's own font, five pixels by six at
every sixth pixel, in any color. The scaler then draws lines between their
pixels instead of enlarging them, with the shadow that Dungeon Master II puts
below them, and fills the ground behind from what lies around. A line counts
from three letters, two large ones, or one on a single color, such as a rune.
Japanese letters have no such grid; they are taken from the places where the
page writes them, if nothing solid is drawn there. The words FOOD and WATER are
pictures, `page-word-*`, in the page's own colors. Everything else, such as the
same words in other languages, is enlarged as before. Checked with DM1 for PC, CSB for FM Towns in both
languages and DM2 for PC. `FIRESTAFF_MODERN_TEXT=0` turns it off.
