# Partial Modern creature ownership

The progressive presenter can retain verified volumetric creatures when full
scene admission fails. It records the last opaque F0115 creature writer at each
source viewport pixel. Later tracked wall, door, ornament and object writes clear
that ownership. Each admitted mesh is bound to the source group, member,
directions and attack state. The visibility masks permit the union of admitted
creature and item pixels plus proven static surfaces. Actual mesh depth resolves
overlap. Unrepresented source pixels remain protected.

The final source color is checked against the projected creature receipt as an
additional guard. Unknown nearby Things, special terrain, overlays, receipt
overflow or inconsistent group data leave creatures on the source fallback.
The [map 8 spell checks](#centred-spell-projectiles) cover a shared
Original and Modern correction to projectile material selection.
The display GPU path accumulates temporal history while the camera and source
ownership remain stable. Camera cuts, scene-size changes, presenter changes
and GPU failures discard history. GPU failure rebuilds the scene on the CPU
without jitter.

The optional original-media test uses `FIRESTAFF_DM1_PC34_ARCHIVE`. It checks
source fallback pixels, stale frames, unsupported overlays and a four-member
group. The GL variant also checks a successful GPU presentation and forced CPU
fallback. These checks do not establish coverage for every map or overlay.

## Floor items in partial scenes

The same path records the last opaque F0115 floor-item writer separately from
creatures. A reviewed non-weapon item can use its existing volumetric mesh
when the live Thing, source graphic, square and final source color agree.
Later tracked writes clear the item ownership. Weapons and unreviewed items
retain the source presentation. Unknown nearby Things, special terrain,
projectiles and invalid receipts continue to fail closed.

The PC34 test also exercises a mixed four-creature and item scene at map 2
(28,11), facing west. The GL variant checks that both material classes
rasterize in the CPU renderer, then exercises GPU presentation and forced
CPU fallback. A separate weapon pose verifies that no weapon mesh is admitted.

## Closed door panels in partial scenes

A single centered, closed D1C–D3C panel may use the existing PC34 C696/F0635
panel bitmap and geometry when the source square, door Thing, graphic IDs and
every final F0111 panel pixel agree. Button rectangles remain on the source
lane. The panel overlay uses the shared CPU PBR shader after either CPU or GPU
scene presentation. This preserves the source frame and button while allowing
the panel to receive material lighting.

Door ornaments are composited from the current map’s PC34 ornament table
into the native panel before checking every final panel writer. An ornament
whose bitmap or final source pixels disagree remains on the source fallback.
The test also covers an ornamented panel at map 1 (5,13,E), ordinal 3.

Vertical door states 1–3 also use the verified F0635 zone placement and
source writer comparison. The test changes only the live square state of
original PC34 doors and verifies all three vertical positions on CPU and GPU.
Split-panel states remain on the source lane because the live compositor
comparison did not match in the tested pose.

Animated door sets, open/destroyed states, multiple nearby doors,
mixed objects and unsupported overlays remain on the source fallback. The PC34
test exercises D1C at map 1 (6,2,N) and D3C at map 3
(0,1,S), including GPU presentation, forced CPU fallback and an unsupported
overlay control. D2C uses the same source zone routine but lacks a separately
verified live pose in this test.

## Source-owned doors alongside meshes

A door button or ornament in the view no longer prevents independent creature
and floor-item meshes from being bound. The final ownership page excludes
door pixels and conservatively protected button rectangles. Unbound panels
remain on the source lane, and closed-panel admission retains its separate
bitmap verification. The PC34 test exercises an ornamented door and a
creature at map 5 (18,27,S), checking that the creature changes while the
door's source pixels remain unchanged. CPU, GPU and forced CPU fallback are
covered.

## 4K mixed encounter

Set `FIRESTAFF_PROGRESSIVE_TEST_4K=1` for the PC34 progressive GL test
with `FIRESTAFF_PROGRESSIVE_TEST_GPU=1`. The map 2 (28,11,W) check
compares the complete 3840×2400 GPU canvas after warm-up with and
without material readback. The 2688×1632 viewport uses the same
verified four-mummy and item ownership masks as the 4× check.

The test then enables the Thieves’ Eye admission guard on the same
source frame. It checks every protected pixel against the independently
expanded source image and requires visible RGB differences for both
creature and item materials when the meshes are active. This exercises
the compositor offscreen. Physical display performance remains unmeasured.


## Temporal antialiasing and velocity blur

The live progressive GPU presenter uses Halton jitter and a history weight of
0.85 by default. `FIRESTAFF_DM1_MODERN_TAA=0` disables temporal antialiasing.
Source-identified creature members can carry their previous pose into the
velocity buffer. Discrete party movement and turns are camera cuts, so they
do not create a shutter interval.

Depth-aware velocity blur defaults to strength 0.20. Set
`FIRESTAFF_DM1_MODERN_MOTION_BLUR` to a finite number from 0 to 1 to override
it. Zero disables blur. Invalid values retain the default. Camera jitter is
subtracted from velocity before blur, and the shader rejects invalid
reprojections and samples across depth or material boundaries. Source HUD
and fixed-grid door overlays remain outside the temporal resolve.

The original-media GL test checks the default, disabled and invalid blur
settings alongside temporal cuts and creature pose history. These checks do
not establish perceptual quality or hardware performance for every scene.

## Map 8 Vexirk profiles and casts

ReDMCSB DUNGEON.C F0147 lines 1303–1310 and DUNVIEW.C F0115 lines
5222, 5242–5244, 5299, 5321–5344 and 5529–5533 select a member's
direction, pose and reflection from ACTIVE_GROUP. A centred single
Vexirk has one candidate. The same ownership checks used for the Oitu
require a living GROUP, matching coordinates, one valid active slot
and the matching packed direction. The profile uses world facing.
A reflected frontal cast also reverses the local lateral axis.

The PC34 original-media test uses a mirror recruitment and controlled
party placements. At map 8 (22,25,E) group 0x103b turns and casts on
tick 4 with aspect 0x80. At (1,1,W) group 0x104a casts on tick 6 with
aspect 0xc0. Each route owns 907 G628 samples, then 1088 G627 samples,
then 1471 G630 samples. The indexed Original and Modern viewports agree.
Both full and progressive presentation restore the static background
beneath the original spell trails. Missing wall or floor light there
previously left dark square flecks after the mesh replaced the sprite.

### Map 8 pair 0x1049

The two Vexirks start at (5,7) with ACTIVE cells 0x01. The first
occupies the northeast quarter and the second the northwest. ReDMCSB
DUNVIEW.C F0115 lines 4826–4830, 5222–5242, 5299 and 5616–5627 and
GROUP.C F0176 lines 69–105 select the member *in each cell*. Centre
calls at lines 6813, 7356 and 7925 consume 0x3421 low nibble first,
visiting view cells 0, 1, 3 and 2. C14 uses set 0 of PC34 C696.
Its D1C anchors (zones 3240–3243) are (83,106), (141,106), (148,119)
and (76,119). D2C and D3C start at zones 3225 and 3200.

Each draw uses that member's two packed direction bits and aspect.
The compatibility direction field sometimes holds only the first
member's two bits. Both meshes use quarter-cell depth relative to
the square centre. With both members authenticated, the 3D depth
test resolves their overlap. The original sprite mask would otherwise
cut the nearer robe's old outline into the farther mesh.

The original-media test recruits Tiggy through the mirror and controls
party entry. Native idle updates supply the poses in the first table.
The (5,5,S) control places the camera in a wall to isolate the progressive
presenter. The movement checks below start on corridor squares. These
are local encounters without a campaign walk or emulator comparison. The indexed Original and Modern
viewports agree in these cases. The tests reconstruct the final writer
page from the projected opaque samples and check each visible colour.

| Camera | Tick | Graphics in draw order | Earlier pixels covered |
| --- | --- | --- | --- |
| (5,6,S) | 3 | G630 mirrored, G630 | 0 |
| (5,6,S) | 7 | G627, G630 | 0 |
| (4,7,E) | 1 | G628 mirrored, G628 mirrored | 404 |
| (4,7,E) | 2 | G627, G628 mirrored | 482 |
| (4,7,E) | 5 | G627, G630 | 728 |
| (4,8,N) | 2 | G629, G628 mirrored (member 1 first) | 0 |
| (5,5,S) | 1 | G847, G847 | 0 |
| (4,9,N) | 2 | G851, G849 mirrored | 0 |
| (4,10,N) | 2 | G850, G848 mirrored | 0 |

The D1 views use the full host presenter. D2 south uses progressive
composition and rejects changed direction, aspect, invalid cells or
a missing active slot after the source draw. The GL callback verifies
both poses, quarter-cell depths, restored backgrounds and masks.
The D3C rear and profile own 203 and 169 samples at depth 3.25.

### Centred casts while backing away

On map 8, enter (4,7,E) and step back on update 4, or enter (4,8,N)
and step back on updates 15 and 20. The initial idle update counts as
one. All other updates use native idle ticks. Both members choose their
own attack and mirror bits. Member 0 draws first looking east, member
1 looking north. The GL callback checks the poses in member order.

| Camera | Update | Draw order | Visible samples | First draw covered |
| --- | --- | --- | --- | --- |
| (3,7,E) | 5 | G847, G853 mirrored | 125, 637 | 338 |
| (3,7,E) | 6 | G853, G853 mirrored | 310, 637 | 327 |
| (4,9,N) | 17 | G847, G853 | 463, 637 | 0 |
| (4,9,N) | 19 | G853 mirrored, G853 | 637, 637 | 0 |
| (4,10,N) | 20 | G852 mirrored, G852 | 281, 281 | 0 |
| (4,10,N) | 21 | G852 mirrored, G846 | 281, 203 | 0 |

From (3,7,E), door 132 at (7,12) lies four squares forward and five
to the right. ReDMCSB DUNVIEW.C lines 8466–8475 dispatch F0115 at
D4L, D4R and D4C. There is no door button pass at that depth.
The original-media test disables the button and redraws Original. All
224×136 indices agree. The test restores the button before drawing Modern.

The full host now accepts an isolated closed door on that outer D4
diagonal only with current static, wall, floor, creature and projectile
receipts, a verified schedule, no button callback and no F0115 slot.
The existing distant door material pass uses the same schedule. The CPU
and GL tests check image detail inside the indexed creature silhouettes.
An open-door control after the source draw restores the indexed fallback.

### Centred spell projectiles

ReDMCSB DUNGEON.C F0142 lines 1178–1201 maps C14 Slot 0xff80
(fireball) to G0210 aspect 10 and 0xff83 (harm non-material) to
aspect 11. DUNVIEW.C F0115 lines 5668–5721 selects C2900 by cell
and scales the bitmap by kinetic energy. Both tokens were incorrectly
rejected by the F0140 inventory weight check. Original and Modern now
use the loaded G482 and G483 bitmaps for these two tokens in D1C and D2C.
The raw and decoded C14, moving event, active slot and square chain
must agree. No projectile is added to the world.

The PC34 spell path uses G2027 physical depth and G2028 row separately
(DUNVIEW.C lines 372–373 and 4807). G0215 uses index
`2 * depth - (cell >> 1)`. F0025 in BASE.C lines 1640–1649 returns
the greater argument, so the scale in DUNVIEW.C line 5721 uses
`max(96, energy + 1)`. The old compatibility plan took the smaller
value. Its centre-lane caller also supplied zero-based depth.

F0675 applies M078 to the mounted pixel dimensions. C696 zones
2920–2923, 2932–2935, 2940 and 2943 have type 7 and parent 4 in
`data/zones_h_reconstruction.json`. COORD.C F0635 lines 2355–2357
aligns the bottom row and rounds half the width up. STARTUP2.C
lines 827–830 assigns G0214 to scale index 4. The test samples the
mounted bitmaps independently using F0129's centred 6.6 steps,
including transparent C10, and checks the exact indexed colours.

The first row uses the original east-facing approach without the
backstep. Each shot follows both creature draws. Overlap counts show
how many earlier creature samples the spell replaces.

| Camera | Update | Draw order | Opaque samples | Overlap |
| --- | --- | --- | --- | --- |
| (4,7,E) | 5 | G482 | 58 | 0 |
| (3,7,E) | 5 | G482 | 21 | 0 |
| (3,7,E) | 6 | G483, G482 | 3, 30 | 1, 1 |
| (4,9,N) | 17 | G482 | 21 | 0 |
| (4,9,N) | 19 | G483, G482 | 3, 58 | 0, 0 |
| (4,10,N) | 20 | G483, G482 | 2, 30 | 0, 7 |
| (4,10,N) | 21 | G483, G482 | 3, 58 | 1, 0 |

The full host keeps the verified final spell samples at their original
palette values. The progressive check covers the last six rows only.
It requires the centred 0x1049 pair, one or two independently owned
shots travelling toward the party, no item draws, no interleaving and
no mutual projectile overlap. The mask protects those source pixels
from the creature meshes and participates in the temporal history key.

The original-media test compares Original and Modern viewport indices,
both projected spell records and all 16 output samples per spell pixel
on CPU and GL. A changed raw slot, movement event, cell, caster or
source colour rejects progressive replacement. Corrupting the fireball
record before an Original draw leaves just G483. These checks use the
compact runtime timeline. Native save timelines and retail emulator
comparison remain unverified.

### Spell passing on the right

Use the same controlled entry at (4,8,N) on map 8. Backstep on update
15 and strafe left on update 20 to (3,9,N). Idle for two more updates.
D2R draws the pair in member order 0 then 1. D1R visits cells 0 and
3 in order 0x0041 (DUNVIEW.C line 7691). G2028 excludes D0R at
F0115 line 5668. Slot 0 carries a fireball beside the party and then
behind it throughout these checks.

| Update | Slot 1 square and cell | G483 zone | Viewport host rectangle | Opaque samples |
| --- | --- | --- | --- | --- |
| 20 | (4,8), 0 | 2940 | (195,80), 3×1 | 3 |
| 21 | (4,8), 3 | 2943 | (217,79), 5×2 | 3 |
| 22 | (4,9), 0 | None | None | 0 |

The test verifies that both projectiles remain live at update 22.
The progressive path admits a single D1R harm non-material projectile
in front of this D2R pair. Both hosts check the 4× colour output on
CPU and GL. The new projection applies to the two reviewed PC34 spells.
CSB and other projectile materials keep their existing compatibility path.

### Clipping and foreground walls for 0x1049

The English PC34 C696 records in `data/zones_h_reconstruction.json`
use type 7 with parent 4 (the 224×136 viewport). ReDMCSB COORD.C
F0635 lines 2355–2357 centres with half the bitmap width rounded up
and includes the bottom row. Lines 2390–2409 intersect the rectangle
with the viewport. DUNVIEW.C F0791 lines 3424–3433 take the opposite
end of the bitmap before mirroring. The draw receipt keeps the original
asset width as well as the actual crop. The mesh remains centred on the
original projection.

F0115 receives 0x0032 at D1L and 0x0041 at D1R (DUNVIEW.C lines
7523 and 7691). Only the two inner cells can draw. D2L and D2R use
0x3421 and 0x4312 (lines 7018 and 7211). At D1R on the first tick
only member 1 draws. A later wall then covers its entire robe. Modern
checks the final writer for every opaque sample before using the mesh.
The off-map two-robe asset control has no active group and exercises a
different code path.

| Camera | Native setup after controlled entry | PC34 result | Modern result |
| --- | --- | --- | --- |
| (4,8,N) | First tick | Wall covers all 1,090 G629 samples | No mesh |
| (6,6,W) | First tick | Wall covers 907 and 574 G628 samples | No meshes |
| (3,8,N) | Two ticks at (4,8,N), strafe left | G629 at x=175, 49 of 64 columns, 1,090 samples | One mesh |
| (3,9,N) | Two ticks at (4,9,N), strafe left | Mirrored G849 at x=213, 11 of 21 columns, 259 samples, plus 463 G851 samples | Two meshes |
| (3,8,E) | First tick | Mirrored G849 at x=0, 14 of 21 columns, 261 samples | One mesh |
| (4,10,N) | Enter (3,9,N), strafe right on tick 14, backstep on tick 19 | G850 at x=21, 168 of 203 samples visible, mirrored G848 at x=56, 169 visible | Two meshes |
| (4,10,N) | First tick, no movement | Walls at (5,8) and (5,9) hide D3R before F0115 | No draw or mesh |

The last two views use the same camera. With the movement sequence,
the pair moves from (5,7) to (4,7) and then to (3,7). DUNVIEW.C line
6476 dispatches D3L in 0x3421 order. C696 zones 3205–3208 place
member 1 in the rear view at (35,68) and member 0 in profile at
(63,68). The nearer wall covers 35 G850 samples. The renderer verifies
that each viewport pixel belongs to a surface or a final creature draw.
It uses the wall draw order to hide the mesh behind the wall, including
the parts that extend beyond the original robe's silhouette.

The progressive scene check also examines squares outside F0128
(DUNVIEW.C lines 8466–8542). The D2L view includes sensor 515 at
(8,13), five squares forward and five right. This C003 corridor sensor
has no ornament. D3L includes bare stairs at (10,5) and an open pit at
(9,6), also outside the plan. Each lacks an F0115 slot. Negative controls
change the sensor type or set the Thing-list bit on either remote tile
after capture and verify that no meshes bind.

The controls exercise both progressive composition and the game host on
CPU and GL. The positive D3L result uses progressive composition.

### A clear view of 0x1049 on the right at distance three

The starting corridor has stairs at (10,5), which the pair cannot use
(GROUP.C F0202 lines 1495–1502). To give the pair a route out, the
original-media test recruits Tiggy and starts from a controlled map 8
entry at (6,12,E). It clicks the original button at (170,80) on door 132
at (7,12). The door opens fully three updates later. The test uses
ordinary movement and idle updates from the click onward.

| Updates after the click | Input or observed movement |
| --- | --- |
| 5, 10 | Walk forward twice to (8,12,E) |
| 15, 16, 21 | Turn left and back up twice to (8,14,N) |
| 26, 31, 36 | Strafe left and back up twice to (7,16,N) |
| 191, 203 | The pair crosses (7,12) and reaches (8,12) while wandering |
| 214 | The pair sees the party and switches to approach at (8,12), directions 0x09 |
| 215 | The next group event moves the pair to (8,13), directions 0x0a |

In the I34E real-media replay, the C37 event at update 203 scheduled
the next behavior check eleven ticks later. At update 214 the group
could see the party at distance five but was off both the party's row
and its column. GROUP.C F0209 lines 2099–2106 and 2135–2140 set C7,
record the target and increment the next event time. Lines 2451–2463
schedule C37. The approach move follows on the next update (lines
2244–2248 and 2260–2268). The test checks both states separately.

DUNVIEW.C line 6618 passes 0x4312 to F0115 at D3R. Lines 5616–5627
use C696 zones 3210–3213. The back-right anchor (181,67) is one pixel
above the back-left anchor (157,68). Packed directions 0x0a put both
members facing south. G846 draws at (167,80) and (143,81) each retain
203 opaque samples. Both meshes appear on the right at depth 3.25.
The test repeats the route and casts Um Ful through the rune panel.
Tiggy spends nine mana, magical light reaches 33 and the palette changes
from 5 to 3. The indexed draw geometry stays the same.

At (8,13) the unornamented C003 sensor 515 must lead directly to
0x1049 with no floor decoration or visible footprints. C001 sensor 252
at (9,11) and bare stairs at (11,11) are five squares forward, outside
F0128. Changing sensor 515's type or adding an ornament to sensor 252
after capture prevents progressive mesh binding. The fully blocked
(4,10,N) control still produces no draw.

These checks use the PC34 game files and native game input after map
entry. A full campaign approach, an emulator comparison, a partially
hidden D3R pair, nonzero positional aspect offsets and additional groups
sharing this view remain unverified.
