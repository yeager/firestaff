# Modern DM1 ultrawide presentation

## Side views

DM1 Modern fills the space beside the original canvas at 21:9 and 32:9.
The canvas, its HUD and the pointer mapping stay as they are. The bands
continue the central camera and show walls, floors, pits, stairs, doors,
open fake walls, and every creature and floor item that has a Modern
model. Creatures take their cell and direction from ReDMCSB F0145 and
F0147, and their pose from the F0115 image selection. Levitating
creatures use the height of their G0224 coordinate set.

With the carved stone the bands also show wall fittings, alcoves, wall
texts, mirrors, spells, explosions, thrown things, floor ornaments,
the magic footprints (F0108), teleporter fields, stairs and objects in
alcoves. They leave out items without a Modern model. Doors show their own D1
panel at the height or width of their state, and their button on the right jamb
(F0110). A creature or an item hides the field or the bars behind it, and the
bars stand in front of what is behind them. In the lanes to the left the near wall hides that jamb. The source has no
image beyond the 224-pixel viewport, so none of this can be compared with
an original frame.

[Carved stone](modern_carved_stone.md) uses one camera for the main view
and the bands, so blocks and joints continue across the edge. Stairs and
alcoves have [real depth](modern_carved_stone.md#stairs-and-alcoves-with-real-depth)
in both. With the older materials, the band
ceiling takes its brightness from the central picture. The band floor uses
the world stone texture, so its joints do not line up with the central
floor, whose relief comes from the original floor graphic.

`FIRESTAFF_DM1_MODERN_SIDE_FILL=0` restores the earlier strict walk. It
draws the bands only when everything in them is on the reviewed list
described below, and it remains the reference for the source comparisons.
`test_m11_dm1_modern_side_fill_real` checks the filled bands on all maps.
The sections below describe the strict walk.

## Coverage limits

A bounded PC34 source census before invisible Hall record support checked four
facings from corridor and bare closed-pit squares on maps 0, 1, 7 and 11. It excluded
starting squares occupied by groups and evaluated the full-width source gate
at 1× after drawing each indexed view. Of 6,588 controlled poses, 2,826
(42.9%) passed. Map results were 127/548, 972/1,872, 515/2,304 and
1,212/1,864 respectively.

The first rejection was a group in 809 poses, a teleporter in 735, an item
in 592, a wall sensor in 460 and a door in 334. Other first rejections
included floor sensors, text, pits and stairs. A first rejection does not
establish that removing it would admit the pose. These counts describe
controlled source checks without game ticks or AI activation. They do not
measure reachable gameplay, cropped-display coverage or GPU presentation.

After admitting [invisible Hall records](#invisible-hall-records), the
same census passed 2,855 of 6,588 poses (43.3%). Map 0 rose from 127 to
156 of 548. All other results were unchanged. The 257 first rejections
at invisible corridor records translated into 29 additional clear views.

Checking [items outside the view](#items-outside-the-view) added another
40 poses. The same four maps now pass 156, 1,004, 520 and 1,215 poses
respectively (2,895 of 6,588, or 43.9%). No previously accepted pose
changed eligibility.

The optional 32:9 Modern presentation also supports intermediate drawable
ratios above 8:5. It crops the outer edges of the 32:9 world view without
stretching the projection. Displays wider than 32:9 retain outer bars.
It retains the original central viewport,
HUD and input mapping. Separate world-only bands are drawn on either side.
A source-map ray walk accepts ordinary corridors with one reviewed floor
item, one verified group, one hidden wall fitting, one bare closed
fake wall, up to four closed pits, up to two clear teleporter squares
or unmarked floor sensors as described below. The Hall also allows
up to four invisible champion records in plain corridors. Supported groups
include a lone Rockpile, Ghost, Mummy or Vexirk, a lone Demon in profile,
a lone Ruster in profile or from behind, one or two Screamers, and the
map 8 Vexirk pair. Additional Things, visible projectiles, doors and
unsupported terrain retain the fitted central canvas.

## Terrain outside a cropped view

The intermediate layout uses the same source rectangles for visibility
and drawing. The renderer rounds each outer edge outwards and retains
one extra texture column for SDL linear filtering. A bare open pit
(`0x48`) or stairs (`0x60`, `0x64`, `0x68`, `0x6c`) can lie beyond
that margin without forcing the fitted central view. The ray walk still
checks every Thing across both complete bands. A mesh can extend beyond
its square. No object or creature is removed based on the crop.

The PC34 tests compare each original view with a scene copy in which
a wall blocks the hidden square. The counts below are changed samples
at matching ray centres on 712 × 200 CPU and 2136 × 600 OpenGL images.
Neither side changed inside its padded crop. The central 1280 × 800
image was byte-identical with and without the side pass.

| Drawable | Map and pose | Hidden square | CPU changes | GL changes | Both |
| --- | --- | --- | ---: | ---: | ---: |
| 800 × 450 | 1 (6,27,E) | Stairs (6,26) | 24,979 | 24,984 | 24,979 |
| 1066 × 450 | 2 (11,1,S) | Pit (15,3) | 3,209 | 3,304 | 3,173 |
| 1200 × 450 | 12 (12,16,N) | Pit (19,13) | 3,719 | 3,720 | 3,719 |

The first two squares lie beyond the left edge. Map 12 puts the pit
beyond the right edge. For that distant pit only, the control uses a
white wall. Its silhouette count requires a change of at least eight
RGB levels in one channel to separate it from small differences on
the distant floor. Both padded bands still require exact RGB equality.

At 1600 × 450 all three poses retain the fitted central canvas.
At 1036 × 450 the left crop starts at column 376.85 of the 3× texture.
Column 375 still intersects the stair. At 1309 × 450 the right edge
falls at column 1941.33 and column 1942 intersects the map 12 pit.
The extra filtering margin rejects both views. Removing the margin on
either side failed the corresponding regression.

A queued crop belongs to the validated drawable and central rectangle.
If either changes before presentation, SDL skips the bands for that
frame. The resize test queues a 2560 × 1080 layout, widens it to
2880 × 1080 and verifies the central image and empty bands. Queuing
the same texture revision for the new layout restores the sides.

## Closed pits

ReDMCSB `DUNGEON.C` F0172 lines 2628–2650 treats a closed pit as
ordinary floor and skips random ornaments. Footprints can still appear.
The PC34 side pass accepts up to four bare covers (`0x40` or `0x44`)
without footprints or other special features. It checks each cover
before reusing a frame. The same F0112 ceiling test as the central
view checks the level above via F0154. An opening on either level,
a Thing list or a stale grid keeps the fitted central view.

The original-media test starts at controlled poses. It compares each
cover against an obstructed copy of the scene at matching ray centres
on a 712 × 200 CPU image and a 2136 × 600 OpenGL image. Changes stayed
in the expected band. Enabling the sides preserved all 1280 × 800
central pixels.

| Map and pose | Blocked square | Band | CPU changes | GL changes | Both |
| --- | --- | --- | ---: | ---: | ---: |
| 7 (8,16,N) | (10,15) | Right | 36,074 | 36,117 | 35,969 |
| 7 (21,16,S) | (21,17) | Left | 14,200 | 14,386 | 14,200 |
| 7 (20,17,E) | (21,17) | Left | 14,129 | 14,137 | 14,123 |
| 11 (9,26,N) | (10,26) | Right | 39,200 | 39,200 | 39,200 |
| 11 (9,27,E) | (10,26) | Left | 39,107 | 39,117 | 39,067 |
| 11 (9,27,E) | (10,28) | Right | 38,684 | 38,685 | 38,593 |

A right strafe from (9,26,N) onto the first cover retains the sides.
A separate route recruits Chani and starts at (11,26,W) on map 11.
Back up and strafe right onto the pressure plate at (12,25). Its four
C003 sensors open the row at (10,26–29), changing `0x44` to `0x4c`.
Strafe left and step forward to return to the original pose. The
side view now falls back. This route uses normal input after placement.
Separate in-memory negative controls open each cover individually,
add a footprint or a Thing flag, and simulate a ceiling hole above
map 7 at map 6 (25,21).

### One cover and one unmarked sensor

F0172 lines 2665–2682 checks the corridor sensor separately from
the cover. A single bare `0x40` pit can share the side views with one
unmarked C003 party plate or C006 group generator. Both squares must
still be clear floor in the current grid. An additional sensor, a
visible ornament or another Thing on a checked ray restores the
fitted centre. This check also runs before reusing a cached view.

The map 7 test recruits Chani and places the party at (21,16,S).
The side rays see the covered pit at (21,17) and generator `0x0cf1`
at (24,20). Step forward onto the cover to expose both sensor squares
and suppress the bands. Turn twice to face north. Only the plate
at (20,17) remains in the side view. Strafe left onto that plate
(`0x0cf5`) and turn right. The generator has deactivated and group
`0x10b6` has appeared outside the checked rays. The view at (20,17,E)
still shows the cover. Back up, then walk forward to the same pose.
The pit now reads `0x48` and the old scene cannot be reused. All movement
after placement uses ordinary input. Separate controls change the
sensor ornament and cached floor class in memory.

## Teleporters without a visible field

ReDMCSB `DUNGEON.C` F0172 lines 2684–2689 shows a corridor when
either the teleporter’s open flag or its visible flag is clear. The
jump to T0172029 skips random floor decorations but allows footprints.
The side pass accepts the two measured square values below with a
single teleporter record. A visible field, a following Thing in either
the compact or decoded chain, a footprint or the camera on that square
keeps the fitted central view.

The test compares each original corridor against a copy of the scene
with a wall blocking that square. The counts measure changed samples
at matching ray centres on a 712 × 200 CPU image and a 2136 × 600
OpenGL image. Changes stayed in the expected band. The 1280 × 800
central canvas was byte-identical with and without side views.

| Map and pose | Teleporter | Square | Side | CPU | OpenGL | Both |
| --- | --- | --- | --- | --- | --- | --- |
| 1 (18,22,N) | 0x412 | 0xb8 | Left | 14122 | 14131 | 14088 |
| 2 (2,4,N) | 0x418 | 0xb8 | Right | 38786 | 38782 | 38680 |
| 3 (23,16,N) | 0x46a | 0xb4 | Left | 14161 | 14156 | 14130 |
| 9 (7,9,N) | 0x472 | 0xb8 | Right | 39199 | 39199 | 39199 |

From these controlled starts the original movement commands still
follow `MOVESENS.C` F0267 lines 476–535. A right strafe on map 2
turns the party east on (3,4). The same command on map 9 moves the
party to (14,12), facing north. A forward step on maps 1 and 3
enters the adjacent square without moving the party elsewhere.

### Two invisible teleporters

Two separate 0xb8 squares can occur in the same view. Both must have
distinct single teleporter records. The test blocks each square alone
in a copy of the scene and measures the changed samples as above.
The map 4 squares lie one behind the other in the right band.

| Map and pose | Teleporter | Square position | Side | CPU | OpenGL | Both |
| --- | --- | --- | --- | --- | --- | --- |
| 2 (4,4,N) | 0x418 | (3,4) | Left | 24859 | 24876 | 24781 |
| 2 (4,4,N) | 0x47f | (5,4) | Right | 38786 | 38782 | 38680 |
| 4 (23,17,N) | 0x447 | (24,17) | Right | 39193 | 39195 | 39193 |
| 4 (23,17,N) | 0x446 | (24,16) | Right | 39125 | 39143 | 39081 |
| 9 (7,10,E) | 0x472 | (8,9) | Left | 24935 | 24929 | 24921 |
| 9 (7,10,E) | 0x471 | (8,11) | Right | 37991 | 37985 | 37785 |

A right strafe from the map 2 start reaches (5,4,S). Two steps
forward and two right turns from the map 4 start bring a third
teleporter at (24,15) into view. That case, a duplicate record,
a visible field or a closed member keeps the fitted central view.

## Closed fake walls

PC34 uses a solid wall for a closed fake wall even when the party
can walk through it. In ReDMCSB `DUNGEON.C` F0172 lines 2651–2664,
the closed case jumps to line 2566, skipping random wall decoration.
An explicit fitting could still be visible. Side rays therefore stop
at one closed fake wall only when it has no Thing list, no reserved
flag and the scene grid agrees with the source. Thieves’ Eye, an
open wall or a camera inside the wall keeps the fitted view.

A separate unmarked plate can share the view. F0172 lines 2665–2682
checks its sensor chain independently of the wall. The measured cases
have one C003 party sensor, a pair of C003s on the same square, or a
single C006 generator. A group, visible mark, extra sensor square or
mismatched grid restores the fitted view.

The original-media test uses seven controlled poses. It checks the
central viewport’s effective wall classification and confirms that
enabling the side views preserves the 1280 × 800 centre byte for byte.
To measure occlusion it removes the wall in a separate rendering grid
and counts the changed side pixels. The CPU renders 712 × 200 and
OpenGL renders 2136 × 600, sampled at the same ray centres. No samples
changed in the opposite band.

| Map and pose | Wall | Square | Side | CPU | OpenGL | Both |
| --- | --- | --- | --- | --- | --- | --- |
| 1 (14,30,N) | (14,29) | 0xc0 | Left | 14160 | 14162 | 14140 |
| 2 (7,8,S) | (7,9) | 0xc1 | Left | 13425 | 13439 | 13341 |
| 2 (29,24,E) | (29,25) | 0xc8 | Right | 38490 | 38485 | 38404 |
| 3 (8,18,S) | (7,18) | 0xc9 | Right | 39199 | 39198 | 39198 |
| 3 (7,17,E) | (7,18) | 0xc9 | Right | 39200 | 39200 | 39200 |
| 5 (29,17,W) | (29,16) | 0xc0 | Right | 38845 | 38862 | 38624 |
| 10 (24,2,W) | (24,3) | 0xc0 | Left | 25000 | 25000 | 25000 |

On map 3 a right strafe enters the imaginary wall at (7,18).
The side pass rejects that position and accepts (8,18) again after
a left strafe. On map 1 separate negative controls open the wall
or remove it from the rendering grid after caching the closed view.

The final three views include the map 3 linked party sensors at (7,16),
the map 5 generator under the party at (29,17), and the map 10 pressure
plate at (23,1). The map 10 test recruits Chani and sets the controlled
start at (24,2,W). Strafe right and step forward. Sensor 0x0C8E fires
once, disabling itself and opening the wall at (24,3) from 0xc0 to 0xc4.
See `MOVESENS.C` F0276 line 1674 and `TIMELINE.C` F0242 lines 820–868.
Back up and strafe left to return to the same viewpoint. The side pass
rejects the cached closed scene without changing the map or the sensor.

## Floor catalog and source dimensions

The side pass reads the compact Thing subtype and verifies it against
the decoded object. ReDMCSB `DUNGEON.C` F0141 lines 1136–1162 and
G0237 lines 79–259 select the aspect. `DUNVIEW.C` G0209 lines 1423–1508
and F0115 lines 4854–4863 identify the native floor graphic. The PC34
archive supplies its dimensions. The checked floor catalog supplies
the model, including the shared chain for the Gem of Ages and the
two key finishes for all sixteen key rows.

The original game has no side viewport. The extra view centres the
physical model on the Thing’s quarter square and uses the reviewed
body dimensions at one cell distance. For example, the scroll occupies
32 × 7 of its 39 × 8 image. Its cast shadow contributes no body width.
No central sprite rectangle is synthesized. Each graphic family needs
a reviewed fit, and the renderer must agree with the source wall grid
along every side ray. Multiple items, stale records, unreviewed fits
and a central floor draw suppress the side pass.

DUNVIEW.C F0115 line 5191 follows DUNGEON.C F0159 lines 1664–1676
until the link is 0xfffe. The compact and decoded next links must both
end the list for a single side model. The six visible catalog checks
temporarily point only the decoded link at another PC34 key after
rendering. They then restore it and change only the compact link to
0xffff. Each change must suppress the bands. Restoring both records
must admit the same view. The three G503 views exercise the same
decoded-link guard with a second coin. These checks do not render a pile.

These controlled PC34 viewpoints retain the original Things. At
2136 × 600, every CPU item sample changed in the OpenGL comparison
against the same scene without its item. The 1280 × 800 centre was
byte-identical with and without the side pass. Neither the central
canvas nor the opposite band contained any changed item pixels.

| Map and pose | Thing | Item | Graphic | Side | CPU samples |
| --- | --- | --- | --- | --- | --- |
| 1 (9,2,W) | 0xe813 | Gold Key | G561 | Left | 147 |
| 2 (26,19,W) | 0x2821 | Gold Key | G561 | Right | 159 |
| 3 (1,19,N) | 0x2004 | Empty Flask | G579 | Right | 1273 |
| 4 (22,25,E) | 0xe83c | Gem of Ages | G514 | Right | 117 |
| 5 (21,2,W) | 0xe88f | Solid Key | G517 | Left | 147 |
| 8 (9,22,S) | 0x9c0d | Scroll | G500 | Left | 1415 |

The CPU uses the normal and roughness maps of material 4 for mesh
detail. OpenGL used to require a central visibility mask to sample
those maps. A lateral floor mesh uses material 13 and has no such
mask. The shader now recognizes that case independently of masked
meshes. This is a Modern surface treatment of the original items.

In the map 1 Gold Key comparison, all 147 CPU and OpenGL item samples
coincided before the fix. Disabling mesh detail had no effect in
OpenGL. With the fix, disabling detail changed 60 samples on map 1
and 37 on map 2. At normal detail strength the sum of absolute RGB
differences from CPU dropped from 478 to 286 on map 1. Map 2 totalled
147. Both passed the existing mean error bound of one byte per channel.

Map 1 (10,2,S) has two central draws. Map 9 (17,1,E) has a G577
Magnifier whose fit requires the D1C rectangle. Both retain the
fitted central canvas. The map 10 cache test changes a Drumstick
to Cheese in memory and rejects a mismatch between its compact and
decoded records before allowing the consistent change.

## Items outside the view

A ray can enter a floor square while missing its occupied quarter.
For a single reviewed item nearer than one square, the side pass checks
the entire mesh against the widest 32:9 projection. The renderer fits
all untilted vertices inside a horizontal circle of radius half the
model width. The circle must be wholly behind the camera or wholly
in front of the near plane and beyond an outer edge by an extra pixel
at base resolution. Neither intermediate crops nor adaptive scale
narrow this test. The lateral pass disables primitive contact shadows.

Both Thing links must end and the source square must be an unmarked
corridor without footprints. The original central draw and grid
guards still apply. The test transforms each vertex independently for
the following original PC34 items.

| Map and pose | Thing | Item | Position |
| --- | --- | --- | --- |
| 1 (4,20,E) | 0x186B | Buckler | Beyond left edge |
| 1 (3,31,N) | 0x2400 | Chest | Beyond left edge |
| 1 (2,9,S) | 0x280F | Key | Behind camera |
| 7 (16,27,E) | 0xE8E8 | Coin | Behind camera |
| 11 (18,29,W) | 0x28A2 | Drumstick | Beyond right edge |

For the three forward items, adding the model back to the scene
produced zero CPU item samples and a byte-identical OpenGL image.
Both rear items had every vertex behind the camera. The CPU mesh
renderer rejects geometry behind its near plane, so these two checks
use the transformed vertices directly. The centre stayed unchanged
in all five poses.

At (3,20,E) on map 1, the Buckler has 3,150 CPU samples in the left
band. Walk forward to (4,20,E) and the model leaves the frame.
Strafe left to (4,19,E) and its bound intersects the view, requiring
fallback. Back up and strafe right to recover the original Buckler.
The same route rejects a stale wall grid and a changed Thing link.

## Basinet behind a wall

The PC34 Basinet on map 3 is Thing 0x5859 in the northeast quarter
of (18,2). ReDMCSB `DUNGEON.C` G0237 line 177 maps armour subtype
27 to icon 98 and aspect 9. `DUNVIEW.C` G0209 line 1433 selects
G508 without reflection. The side pass reuses the central model’s
24 × 20 fit within the 32 × 20 graphic. Three other helmets share
G508 and remain outside this exception.

The original-media check starts at the controlled pose (15,4,N) and
uses ordinary movement commands. Each step retains the same central
pixels with and without the side pass. The last column is a CPU control
that removes (17,2) only from a copy of the rendering grid. The counts
use a 2136 × 600 side render.

| Commands | Pose | CPU helmet pixels | Also changed on OpenGL | Without wall |
| --- | --- | --- | --- | --- |
| Start | (15,4,N) | 0 | 0 | 742 |
| Turn right, step forward | (16,4,E) | 310 | 310 | 633 |
| Step forward, strafe left | (17,3,E) | 1091 | 1091 | 2248 |
| Strafe right, turn left | (17,4,N) | Central D2R only | No side mesh | — |
| Turn right, strafe left | (17,3,E) | 1091 | 1091 | 2248 |

The D2R receipt places G508 at (210,103). The side pass submits no
duplicate. A separate 3840 × 1080 SDL readback at (17,3,E) showed the
Basinet partly behind the left wall and preserved the 1728 × 1080 center.

## SAR and gold coins

PC34 uses G503 for both coins. ReDMCSB `DUNGEON.C` G0237 lines
214–216 give SAR and gold the same aspect 4, with distinct icons
125 and 127. `DUNVIEW.C` G0209 line 1428 selects G503 without
reflection. Only the eight coin columns of the 10 × 4 image contribute
to the estimated width. The clear column and cast shadow are excluded.
The central and lateral passes share the existing metal finishes and
floor model. Silver uses G582 and remains outside this exception.

The original-media test compares a 2136 × 600 OpenGL render against
a CPU render at the same resolution for these small objects.

| Map | Controlled pose | Coin | Square | CPU coin pixels also changed in OpenGL |
| --- | --- | --- | --- | --- |
| 1 | (28,21,E) | SAR 0x280A | (30,19) | 51 of 51 |
| 3 | (8,10,E) | Gold 0x2838 | (10,8) | 51 of 51 |
| 13 | (10,9,W) | SAR 0xE889 | (9,10) | 130 of 130 |

All three appear on the left. On map 13 a left strafe brings the
same coin into the original central draw at (78,129). A right strafe
restores the side view. A separate SDL readback at 3840 × 1080 at
the starting position preserved every central pixel and filled both
previously black margins.

## Buckler in the side views

The PC34 Buckler on map 1 is Thing 0x186B in the northwest quarter of
(5,18). ReDMCSB `DUNGEON.C` G0237 line 178 maps armour subtype 28 to
icon 105 and aspect 54. `DUNVIEW.C` G0209 line 1478 selects G553
without the right-side reflection flag. The other shields that share
G553 remain outside this exception.

The side pass uses the existing floor model at (5.25,18.25). Its size
comes from the 57 × 23 graphic at one square, with the same correction
for the rim and grip as the central model. There is no PC34 sprite
outside the native viewport. The side view estimates its projection
from the actual quarter square and requires a matching wall grid.

At controlled map 1 positions (1,21,E) and (3,20,E), the Buckler
appears on the left. At (6,20,W) it appears on the right. A right
turn from there transfers the same item to the original PC34 D2L draw
at (−2,101). A left turn restores the side view. The test checks the
source icon, dimensions, direction, floor contact and absence of
central changes. In a separate 3840 × 1080 SDL readback at (6,20,W),
both margins rendered and the 1728 × 1080 center stayed byte-identical.

## Invisible Hall records

PC34 stores champion details in invisible C002 text records in Hall
corridors. ReDMCSB `DUNGEON.C` F0172 lines 2665–2682 skips these records
when selecting floor ornaments. Wall inscriptions follow a different
branch at lines 2576–2593. `MOVESENS.C` lines 1630–1632 handles party
entry messages and `TIMELINE.C` F0245 lines 949–959 can change visibility.
The side pass neither decodes messages nor changes those events.

On map 0 the side rays may cross up to four distinct plain `0x30`
corridors, each with a single cell-zero text record in the champion
catalog. Both compact and decoded records must be invisible, end the
chain and agree on the text offset. Every square must still be clear
floor without footprints. The random ornament flag, a visible message,
other Things or a stale grid prevent reuse. A wall inscription never
qualifies as a corridor record.

The original-media test walks from (1,3,S) using ordinary inputs. Each
row continues from the previous one. Digits 1 and 3 strafe left and
right, 2 and 5 move back and forward, and 4 and 6 turn left and right.
For each pose the centre remains byte-identical at 1280 × 800.
Blocking one indicated floor square in a test grid changed these
matching CPU and OpenGL samples, all in the intended band.

| Pose | Input | Records | Blocked square | Band | CPU | OpenGL | Both |
| --- | --- | ---: | --- | --- | ---: | ---: | ---: |
| (7,10,E) | `5555111222221151151555553354` | 1 | (7,9) | Left | 24,997 | 24,998 | 24,995 |
| (8,13,N) | `33534` | 2 | (7,13) | Left | 24,999 | 25,012 | 24,999 |
| Same | | 2 | (9,13) | Right | 39,200 | 39,199 | 39,199 |
| (12,13,E) | `322335356` | 4 | (13,12) | Left | 14,200 | 14,200 | 14,200 |
| Same | | 4 | (13,14) | Right | 39,191 | 39,192 | 39,187 |
| (12,10,N) | `5511112234` | 3 | (11,10) | Left | 25,000 | 25,027 | 25,000 |

Continue with `53335555551` to (14,3,N). The side pass falls back.
The ordinary mirror and recruitment clicks at (112,83) and (130,115)
select mirror ordinal 5 and add one champion.

## Hidden wall fittings

ReDMCSB `DUNGEON.C` F0172 lines 2568–2621 select a wall ornament by
the sensor's cell relative to the party direction. For PC34, a C127
portrait also requires the front wall. The side pass accepts a single
C001 or C004 fitting or C127 portrait when the camera is strictly
behind the plane of the decorated face. That face remains hidden at
every sampling scale. The opposite face and neighboring faces show
the ordinary solid wall.

The compact and decoded sensor records must agree. The wall byte must
be 0x10, indicating a Thing list without random ornament flags. A
second Thing on the wall, an exposed fitting, Thieves' Eye or a mismatch between
the source wall and the rendered grid prevents this exception.

The original-media regression compares four PC34 fixtures from both
sides. It also reverses only the sensor cell at each hidden pose and
checks that the same camera then loses the side view.

| Map | Wall | Sensor | Decorated face | Ornament |
| --- | --- | --- | --- | --- |
| 0 | (5,13) | 0x4C0E | East | 10, portrait 23 |
| 1 | (2,12) | 0x8C05 | South | 12 |
| 5 | (25,3) | 0x0DD3 | North | 13 |
| 11 | (3,26) | 0xCDA6 | West | 8 |

At the controlled Hall position (4,13,E), a left turn followed by
two right turns moves the blank west face between the two side views.
At (4,13,N), 3840 × 1080 SDL readback filled both 1056-pixel margins
and preserved every pixel of the 1728 × 1080 center.

### A hidden fitting and an unmarked floor sensor

F0172 checks each wall face separately from the floor ornament.
The side pass accepts only two combinations with one sensor on each
square. A hidden C001 fitting can share the view with an unmarked
C003 party plate. A hidden C004 fitting can share it with an unmarked
C006 generator. Both squares must match the current grid. No other
special terrain or Thing is allowed on these rays.

The PC34 test recruits Chani before controlled placement. On map 2,
strafe left from (23,28,S) onto the generator at (24,28). The plain
back of the wall moves from the left band into the right. On map 11,
step forward from (22,8,N) onto the plate and turn left. In both
cases the test uses normal input after placement. Map 9 has a
separate stationary check. Each pose preserves all 1280 × 800 centre
pixels. Removing only the wall in a test grid changed these samples
at matching CPU and OpenGL ray centres.

| Map and pose | Wall | Floor | Band | CPU | OpenGL | Both |
| --- | --- | --- | --- | ---: | ---: | ---: |
| 2 (23,28,S) | 0x8C0C | 0x0E21 | Left | 13,434 | 13,429 | 13,335 |
| 2 (24,28,S) | 0x8C0C | 0x0E21 | Right | 39,199 | 39,200 | 39,199 |
| 9 (25,28,W) | 0xCD22 | 0x0DD9 | Left | 24,970 | 24,980 | 24,953 |
| 11 (22,8,N) | 0x0C73 | 0x0DD7 | Left | 14,143 | 14,135 | 14,097 |
| 11 (22,7,W) | 0x0C73 | 0x0DD7 | Left | 14,199 | 14,199 | 14,199 |

Separate controls turn the fitting towards the camera, add a floor
ornament, switch the floor sensor type or change either grid class.
Each rejects the cached view. Turning the fitting on a wall directly
ahead exposes ordinal 5 on map 2 and ordinal 14 on map 11.

## Unmarked party sensors

PC34 C003 party sensors and C006 group generators can trigger gameplay
without drawing a plate. In ReDMCSB `DUNGEON.C` F0172 lines 2665–2682 the sensor overwrites
the random ornament selection even when its own ordinal is zero. Lines
2716–2721 can add footprints. `DUNVIEW.C` F0108 lines 3959–3962 has no
floor image to draw when both are absent.

The side pass accepts up to two sensors on one or two corridor squares,
or three C003 party sensors on one square. Three records cannot include
a generator. Both compact and decoded records must agree on type,
zero ornament and successor. Repeated rays through the same chain count
it once. Each render request checks the chains again. ReDMCSB
`TIMELINE.C` F0245 lines 964–974 can add a group at a generator.
A group, object, fourth sensor, visible mark, wall mismatch or active
Thieves' Eye keeps the fitted central view. The sensors retain their
ordinary gameplay behavior.

The original-media check starts at a controlled map 1 pose (26,27,N).
The party strafes right onto sensor 0x0C09 at (27,27), then left again.
The original square byte 0x38 allows a random ornament, and F0172 selects
zero. Both CPU and OpenGL retain the central image. At 3840 × 1080 the
SDL readback changed both 1056-pixel margins and preserved all 1728 × 1080
center pixels in the starting pose.

Additional original-media controls start at four positions.

- On map 2 at (24,27,E), the side view includes generator 0x0E21 at
  (24,28). After a right strafe, group 0x1032 occupies (24,27) and
  prevents the side pass.
- On map 3 at (4,14,E), strafing right and left changes which sensor
  lies under the party. Both 0x0E1D and 0x0C77 stay unmarked.
- On map 3 at (7,17,N), both party sensors 0x0C7E and 0x0C7C are on
  (7,16). Marking either record or adding a generator rejects the side view.
- On map 12 at (18,14,W), Chani strafes right onto the plate at (18,13)
  and returns. Its chain is 0x0DFE → 0x0DFD → 0x0DFC. F0172 selects no
  ornament at any of the three steps. From (12,16,N), the same plate
  is checked even when the pit at (19,13) is cropped away. A mark or
  generator in any position, or a fourth unmarked sensor, rejects a
  previously cached view.

## Side resolution and fallbacks

The independent OpenGL adapter requests the smallest integer multiple of
712 × 200 that covers the drawable height, up to 11×. It does not share
the central viewport's temporal history. The middle of this side texture
is never displayed. On the GPU, the renderer skips those columns and the ones
beyond the display edge, apart from a margin of twelve source columns for bloom, contact
shadows and filtering. At 21:9 that leaves roughly a quarter of the target.

| Drawable | Center rectangle | Side target | Scale |
| --- | --- | --- | --- |
| 3840 × 2160 | 3456 × 2160 | none | — |
| 3840 × 1080 | 1728 × 1080 | 4272 × 1200 | 6× |
| 5120 × 1440 | 2304 × 1440 | 5696 × 1600 | 8× |
| 7680 × 2160 | 3456 × 2160 | 7832 × 2200 | 11× |

If allocation, rendering or SDL upload fails, the presenter tries the
lower targets in descending order at 8×, 6× and 4×. It remembers the
reduced limit across camera changes until the requested scale changes.
A source visibility rejection stops the pass immediately. Each attempt
checks the actual sampled rays. CPU fallback stays at 4× or below, with
at most 83 MiB of scratch space plus about 9 MiB for color. The six GL
targets at 11× require approximately 493 MiB in total before driver
overhead. Each full RGBA image at that scale occupies about 66 MiB.
The SDL texture, transfer buffer and host copy are additional.

The image and its SDL upload are reused while the scene, camera, exposure
and scale remain unchanged. The source visibility gate is still checked
against the current map on every submission. The bands contain no
interactive objects.

## Adaptive side resolution

For a target above 4×, the presenter times the independent GPU render and
readback. It ignores the first draw at each moving scale. Two consecutive
draws over 18 ms reduce the next changed view, using the expected pixel
count to skip sizes that would exceed 16 ms. The minimum moving scale is
4×. Promotion while moving requires 32 consecutive samples that predict
less than 12 ms for the next size. Each reduced view must pass the source
visibility check at both sizes with the same side meshes.

An unchanged view keeps its cached image. After at least six repeats and
650 ms without a change, the renderer refines a reduced image once. It
takes the highest working scale that it expects to redraw within 60 ms,
judged by the latest redraw and the pixel count, and keeps the reduced
image if there is none. Movement resumes at the previous moving scale.
Set `FIRESTAFF_DM1_MODERN_DYNAMIC_SCALE=0` to disable adaptive scaling
for both the side views and central scene. Allocation fallbacks still apply.

In a controlled camera sweep on PC34 map 0 at 7680 × 2160, two 11× side
draws measured 139 and 138 ms on the test host. Once the target settled
at 4×, three draws measured 20, 19 and 17 ms. After a 675 ms pause the
single 11× refinement took **267 ms**, a visible hitch. This predates the
60 ms limit and the skipped columns.
With adaptation disabled the same sweep stayed at 11×. These timings
cover the side adapter including GPU readback, excluding the central
scene and SDL upload. They do not predict frame rates on other hardware.

## Maximum canvas verification

With the PC 3.4 archive and an OpenGL-capable test build, set
`FIRESTAFF_PROGRESSIVE_TEST_GPU=1` and
`FIRESTAFF_PROGRESSIVE_TEST_4K=1` when running the Modern progressive
original-media test. The additional case exercises the 2688 × 1632 viewport
and 3840 × 2400 canvas used before fitting to a 4K drawable. It verifies GPU
presentation and source admission. The map 0 (0,5,S) control also checks
the four fitted rectangles above, rejects clicks just outside the center,
and forces both an 8× to 6× GPU retry and a complete 11× to CPU fallback.
It does not measure sustained frame rate
or the final physical display scaling.

## Ruster turns in the side bands

PC34 DUNVIEW.C G0219 line 1632 gives the Ruster an 80×49 profile
and a 48×49 rear view. F0115 lines 5321–5331 and 5529–5533 select
G601 when the party direction minus the member direction is one or
three modulo four. They mirror it for one and select G602 for zero.
[Retail DOSBox-X measurements](../parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md)
confirm the direction for G601. The same 49-row height keeps the 3D body
at one scale across a turn. As in the central view, the mesh reflects
its fork and feet together for G602 and the mirrored G601. The side
cache records the reflection. The largest horizontal radius across
16 walk phases was 0.221 squares, within the 0.25-square clearance.

Two controlled PC34 map 8 entries cover opposite sides of a wall corner.
Group 0x1039 occupies (15,30) and 0x104c occupies (23,10). In the
2136×600 comparison, neither CPU nor OpenGL drew a creature sample on
the hidden side of the corner. The CPU control removed just the wall
at (16,30) for the northward view or (22,10) for the eastward view.

| Party entry | Host tick | Source view | Visible samples | Wall removed | CPU/GL mask differences |
| --- | ---: | --- | ---: | ---: | ---: |
| (16,31,N) | 1 | G602 rear | 12,321 | 21,587 | 0 |
| (16,31,N) | 2 | G601 | 15,388 | 25,624 | 0 |
| (16,31,N) | 23 | G602 rear | 12,404 | 21,587 | 0 |
| (22,11,E) | 1 | G601 mirrored | 10,153 | 22,707 | 0 |
| (22,11,E) | 2 | G602 rear | 9,094 | 21,400 | 1 |

The central canvas stayed byte-identical to the fitted view. This test
uses the original archive and host idle ticks. Both encounters are in
the left band. G600 front views, attacks, shifts, extra members and
stale ACTIVE records still fall back to the fitted canvas.

## Demon profiles in the side bands

PC34 DUNVIEW.C G0219 line 1649 gives the Demon profile G658 a size
of 64×89. F0115 lines 5321–5329 and 5529–5533 select it for an odd
direction difference. They mirror it when party minus member direction
is one modulo four. The side
pass uses the same profile orientation as the central renderer. It
requires a single centred member with a unique live ACTIVE owner,
zero aspect and an unmarked corridor. Front, rear, shifted and attacking
poses keep the fitted view.

The original-media test uses controlled party entries to map 12 and a
host idle update. At tick 1 group 0x105d stands at (13,17) facing north.
Both views place it to the left of the central canvas. The test compares
the CPU and offscreen OpenGL material masks at 2136×600 before
post-processing. A separate CPU control removes walls from a scene copy.

| Party entry | G658 mirror | Visible samples | Without walls | CPU/GL differences |
| --- | --- | ---: | ---: | ---: |
| (12,18,E) | Yes | 35,704 | 35,704 | 0 |
| (17,13,W) | No | 1,150 | 2,126 | 0 |

At tick 2 of the eastward view the Demon moves to (12,17), level with
the camera. The side pass rejects that position. The central output
matches the fitted canvas byte for byte. These observations cover the
host timeline. The original game has no side bands.

## Rockpile and Ghost in the side bands

PC34 DUNVIEW.C G0219 lines 1634–1635 give G605 (64×43) and G607
(64×83). Neither creature has a distinct side or rear sprite. The side
pass places the existing mesh at the centre of its source square, uses
the live F0147 direction and checks every walk phase against a quarter
square of clearance from the central canvas. The same ownership checks
as for Screamers apply. Only a lone member with zero aspect is supported.
Additional members, attacks and shifts keep the fitted view.

The original-media test uses controlled party entries to map 3 and host
idle updates. A 2136×600 CPU and offscreen OpenGL comparison checks
material IDs before post-processing.

| Party entry | Tick | Observation | CPU samples | Mask differences |
| --- | --- | --- | ---: | ---: |
| (28,26,W) | 1 | Rockpile 0x101d at (26,28), north | 2,621 | 0 |
| (28,26,W) | 2 | Same Rockpile turns west | 3,096 | 0 |
| (29,26,S) | 1 | Same Rockpile behind a wall | 0 | 0 |
| (29,19,N) | 1 | Ghost 0x1020 at (27,17), left | 3,659 | 1 |
| (30,21,W) | 1 | Same Ghost at (27,17), right | 2,014 | 0 |
| (30,21,W) | 15 | Ghost moves to (28,17) | 5,744 | 0 |
| (30,21,W) | 26 | Ghost moves to (28,18) | 4,954 | 0 |

Removing walls only in a CPU control exposed 5,517, 5,713 and 6,618
Rockpile samples respectively. The live wall therefore obscured about
half the mesh in the first two views and all of it in the third. From
(29,19,N) the Ghost reached (28,17) at tick 3. One indexed creature
draw then owned the scene and the side pass was rejected. The test
compares the central canvas byte for byte with the fitted view.

## Creature surface detail

The CPU renderer uses material 4 normal and roughness maps on creature
meshes and gives some surfaces a separate treatment. For example, G613
uses a cloth atlas and G603 uses bark and foliage. OpenGL previously
required a central writer mask for these effects. The lateral renderer
admits unmasked creature meshes as material 6. The shader now recognizes
this combination while keeping central sprite sampling tied to the mask.
Ruster chitin and Demon skin also select their own relief instead of the
woven cloth branch.

The following controlled map 1 checks compare the original PC34 groups
at 2136×600. Errors are mean absolute differences per RGB channel on
CPU creature pixels. The two meshes and their surface treatments are
Modern interpretations. PC34 has no original side viewport.

| Graphic | Party | Update | CPU samples | Before | After | Samples changed by detail |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| G603 | (6,24,N) | 2 | 30,337 | 1.924 | 0.028 | 28,501 |
| G613 | (26,17,W) | 1 | 7,199 | 6.030 | 0.916 | 4,331 |

Each regression compares the normal OpenGL render to a second render
with mesh detail disabled. The detailed render must change creature
samples, match CPU more closely and stay within two bytes per channel
on average. The linen atlas remains active at zero detail strength.

## Standing Screamers in the side bands

The renderer accepts a centred Screamer or a pair with member zero in
the northeast quarter and member one in the northwest. GROUP.C F0176
lines 86–105 locate the members. DUNGEON.C F0145 and F0147 lines
1264–1310 select active cells and packed directions on the party map.
Each member faces independently. DUNVIEW.C G0219 line 1633 gives the
64×60 standing image G603. The side view uses this size at one square
to scale the existing mesh. There is no retail side-band sprite or
additional hit target.

The source gate checks the raw GROUP type and count, one live owner
with a unique slot, the original image size and an unmarked corridor.
Attacks, aspect shifts, other formations, extra Things on the square,
central creature draws and meshes reaching the central canvas retain
the fitted view. All 16 walk phases fit the horizontal radius used
for this clearance test.

### Original-media regression

The test recruits Tiggy and controls the party entry to PC34 map 1.
Host idle ticks update the original groups. The table compares CPU and
offscreen OpenGL material masks at 2136×600, excluding contact shadows.

| Party entry | Tick | Group and pose | CPU samples | Mask differences |
| --- | --- | --- | ---: | ---: |
| (6,24,N) | 2 | 0x109a moves to (5,23), left | 30,337 | 1 |
| (10,27,N) | 1 | 0x109a at (5,24), behind wall | 0 | 0 |
| (19,13,W) | 1 | 0x10a0 at (16,16), both north | 6,128 | 0 |
| (19,13,W) | 2 | 0x10a0, only member zero turns east | 6,193 | 0 |
| (20,14,S) | 1 | 0x10a0 at the right edge | 10,864 | 0 |

In the last view member one alone covers 14 CPU samples. Behind member
zero it adds no coverage and the GPU image matches member zero alone.
The central 1280×800 canvas stays byte-identical with side rendering
on and off. These controlled entries exercise the host timeline. The
native save timeline's slot check has no separate visual witness here.

## A single Mummy in the side bands

The PC34 224×136 viewport has no lateral sprites to sample here. The
renderer uses the native group on the square and its unique active owner.
GROUP.C F0176 line 86 and DUNVIEW.C F0115 line 5244 identify a single
centred creature by cells 0xff. DUNGEON.C F0147 lines 1303–1310 select
the active direction on the party map. The group must be alive and alone
on its square, and both its position and direction must match the active
records. Any nonzero aspect, including a strike, rejects this pass.

GROUP.C lines 432–435 copy the original cells to ACTIVE_GROUP and
store the active slot in GROUP byte 5. The side pass checks the
native slot against its unique owner. When the host timeline keeps
the original cells in byte 5, the check compares those cells and
validates the separate slot. For both the Mummy and Vexirks, the
controlled tests mutate the raw type, cells or slot and member count
individually. They also invalidate a slot and assign it to two owners.
Each mutation must suppress the bands before restoring the live data.

G0219 in DUNVIEW.C line 1637 gives the dimensions of G613. The estimated
world scale uses 64×82 pixels at one square, with feet on the floor.
All 16 walk phases fit a radius of 0.183 squares. A quarter-square
clearance from the central canvas keeps the mesh outside the HUD.
The renderer checks each side ray against the scene's solid cells before
using the depth buffer to clip the mesh against walls. Position, facing
and walk phase participate in the lateral image cache. Unchanged frames
reuse the image. No side-band action or hit target is added.

### Original-media regression

The test recruits Tiggy through the mirror and controls entry to map 1
at (26,17,W). Native idle updates move Mummy 0x1005. At a 1600×450
drawable the side target is 2136×600. The GPU comparison uses the same
scene without the mesh. The first update compares CPU and OpenGL at
2136×600. The remaining poses use a 712×200 CPU material page.

| Update | Mummy position | Facing | Right band |
| --- | --- | --- | --- |
| 1 | (24,13) | North | Rear view |
| 2 | (24,14) | West | Hidden by the corner |
| 20 | (24,14) | North | Still hidden |
| 52, 53 | (25,15) | South | Visible, walk phase changes |
| 72 | (25,16) | South | Bounds reach the central canvas, so the bands are rejected |

Both hidden poses produced zero CPU creature samples and no changed GPU
pixels. The central 1280×800 canvas was byte-identical with and without
side rendering. The test also checks stale ownership, a dead member,
a second member or Thing, mismatched wall geometry, repeated frames and
forced GPU failure. This covers the right-side route after controlled
map entry. Left-side movement, combat and physical monitor scaling remain
unverified.

## A lone Vexirk at the western map edge

The same ownership and clearance checks apply to a single Vexirk. The
renderer uses the existing Bob mesh at the standing height of G627
(DUNVIEW.C G0219 line 1641, 64×49). Its horizontal scale follows its
height. The largest measured radius across the 16 walk phases was
0.101 squares when rounded up. Creature type participates in the cache
key alongside position, facing and phase.

Two controlled entries on PC34 map 8 exercise group 0x104a using native
idle updates. From (1,2,N) the Vexirk at (0,1) appears to the left on
update 1. Its next step to (0,2) puts it level with the party, so the
pass rejects the view. From (2,4,W) it appears to the right.

| Update from (2,4,W) | Square | Active direction | Observation |
| --- | --- | --- | --- |
| 1 | (0,1) | North | Back and side of the robe are visible |
| 2 | (0,1) | West | Turns in place |
| 52 | (0,0) | North | Visible at the map corner |
| 61 | (0,1) | East | Stored group still faces south |
| 62 | (0,1) | East | Tiggy casts Um Ful through the rune panel |

The spell costs nine mana and changes the palette from 5 to 3. The test
compares CPU material coverage with the OpenGL image before and after
removing the mesh. No change reaches the opposite band or the central
canvas. An invalid owner, wrong direction, shifted pose, attack, second
member, second Thing or stale wall grid suppresses the side view.
Vexirk attacks in the side bands remain unsupported.

## Two Vexirks in one side band

The original PC34 map 8 group 0x1049 occupies quarter cells 1 and 0.
DUNGEON.C F0145 and F0147 lines 1264–1310 read the active cells and
directions on the party map. GROUP.C F0176 lines 86–105 locate each
member in its absolute cell. The side pass uses the same owner check
as the [central pair](modern_progressive_creature_ownership.md#map-8-pair-0x1049).
It places member 0 in the northeast quarter and member 1 in the
northwest. Each uses its own two direction bits. Both walk phases,
positions and facings enter the image cache key.

Each mesh must clear the central canvas by at least an eighth of a
square, larger than its measured walk radius. Neither member can
have an attack, flip or shifted pose. Both must be alive. Any other
cell arrangement, duplicate owner, central creature draw or second
Thing rejects the side view.

### Independent visibility checks

The test controls the entry position, then uses native idle updates.
From (7,4,W), the pair moves around a corner in the left band. The
table gives visible CPU samples for each member at 712×200. The second
number is the coverage in a separate render with the walls removed.
The game map stays intact.

| Update | Square | Facings | Member 0 | Member 1 |
| --- | --- | --- | --- | --- |
| 1 | (5,7) | North, north | 694 / 694 | 351 / 351 |
| 11 | (4,7) | South, north | 114 / 215 | 0 / 136 |
| 20 | (4,7) | South, east | 113 / 210 | 0 / 145 |
| 30 | (4,8) | South, east | 237 / 257 | 157 / 157 |
| 54 | (4,8) | West, east | 245 / 249 | 160 / 160 |
| 66 | (4,9) | South, east | 0 / 14 | 0 / 186 |

From (3,8,N), both members appear on the right at update 1. Update 2
produces a central F0115 draw and suppresses the bands. For all seven
side views the GPU test compares each member alone with the pair and
an empty reference. The projected robes are disjoint in these views.
Every changed sample of each separate render survived in the pair.
No changes reached the opposite band or the central canvas. Overlapping
robes in the side bands remain unverified.
