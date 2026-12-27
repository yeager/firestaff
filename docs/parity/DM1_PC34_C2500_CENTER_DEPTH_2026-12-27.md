# PC34 center floor-object scale

## Source and runtime

ReDMCSB `DUNVIEW.C` lines 372–373 and F0115 lines 4807–4811 obtain
G2027 view depth and G2028 object row from the same view square. D1C,
D1L and D1R are depth 1 with rows 8, 9 and 10. F0115 lines 4923 and
5004–5039 use the native image at D0 and select G2030 (line 1538)
at other depths. The I34E/I34M branch computes the ordinary scale index
as `2 * depth - 1 - (viewCell >> 1)`. At D3, cells 0 and 1 are excluded.

The center renderer formerly passed its zero-based pane index to the
floor-item draw. That gave D1C the D0C bitmap while both side lanes
used the correct depth. Authenticated I34E/I34M center draws now use the
same forward distance as the C2500 row lookup. D0, alcoves, side panes
and other editions retain their existing paths.

## Original English DOS measurement

A local DOSBox-X 2026.08.02 session ran the retail PC34 English files
with `DM -vv -sn -pm`, SVGA Paradise, a 386 CPU, normal core, fixed 3000
cycles and 640×400 surface output on a private Xvfb display. The source
GRAPHICS.DAT MD5 was `fa6b1aa29e191418713bf2cda93d962e`. Captures and
game data remain local. The DOS program supplied no coordinate receipt.

1. Enter the Hall and take the 28 moves in
   `tests/test_m11_dm1_pc34_mirror_skills_equipment_real.c` to CHANI.
   Use the portrait at (112,83) and resurrect at (130,115).
2. Turn right twice. Open the pack through (52,14), lift the sandals
   at (42,127) and close the pack with the right mouse button.
3. Drop at (120,133). Look straight ahead and strafe right for the
   clipped D1L comparison. Return left and pick up at (151,139).
4. Walk forward twice, drop at (78,157), then back up twice to compare
   D0C, D1C and D2C. Walk forward once and strafe left to compare D1R.
5. For each pose compare the floor before and after the drop or pickup
   with the mouse outside the viewport. Sample one pixel per 2×2 block
   and count changed RGB pixels in the 224×136 viewport at (0,33).
   Repeat using M11's indexed frame and the corresponding PC34 palette.

| Hall view | DOS changed bounds, inclusive | DOS pixels | M11 before | M11 after | Scale / 32 |
|---|---|---:|---:|---:|---:|
| D0C | (46,148)–(89,163) | 317 | 317 | 317 | 32 |
| D1C near | (134,133)–(169,145) | 217 | 317 | 217 | 27 |
| D1L near | (0,132)–(24,144) | 155 | 162 | 162 | 27 |
| D1C far | (69,121)–(97,130) | 127 | 317 | 127 | 21 |
| D1R far | (186,121)–(214,130) | 127 | 127 | 127 | 21 |
| D2C far | (85,104)–(103,110) | 59 | 118 | 59 | 14 |

The projected near D1C bitmap is 37×13, including its transparent
edge. Its changed footprint spans 36×13. The far D1C and D1R changed
footprints both span 29×10.

## Limits of the initial scale correction

This verifies the scale independently of the object origin. For comparison
only, shifting the M11 change mask down one pixel at D0, and left one
and down one elsewhere, gives identical D0 and D1 masks and RGB values
after clipping to the viewport. D2C still differs at six mask pixels.
The initial scale correction left these shifts unapplied. The English capture does not
establish independent I34M pixel parity or a complete campaign run.

The original-media regression walks to CHANI, uses her real sandals,
checks both D1 scale buckets against side poses, and checks D0 and D2.
The Modern regression also checks the scaled flask and food projections,
pickup hitboxes, shadow restoration, and floor ownership behind creatures.
The existing G555 metal greaves can still appear suspended near a wall.
Changing center scale alone cannot align both plates to the floor plane.

## Initial scale verification

The original-media mirror and equipment test passed after the change
and failed at near D1C/D1L when linked with the previous draw code.
The real F0115 apple capture, floor and alcove receipt, and floor-object
sensor tests also passed. Both 164-frame Modern CPU and OpenGL sweeps
passed with 91,859 source pixels, 54,072 EPX samples, 5 mesh frames,
and 19,344 mesh pixels. The two dropped flasks had 38 overlapping
source pixels including 4 shadow samples. The restored 4×4 floor block
at (154,136) had zero color difference on both backends.

## C2500 bitmap origin

ReDMCSB `DUNVIEW.C` F0115 line 5109 calls F0791, which uses F0635
at line 3423. `COORD.C` F0635 lines 2355–2357 resolve a type 7 anchor
with `left = x - ((width + 1) >> 1)` and `top = y - (height - 1)`.
The existing plan used half the width rounded down and subtracted the
full height. For authenticated I34E/I34M C2500 floor draws, M11 now
moves the plan left one pixel for odd widths and down one for all
heights. This precedes the blit, hitbox and writer receipts. The
shared planner, non-PC34 editions, C2548 and fallback panes are unchanged.

The same six G554 Hall poses now match DOSBox-X across the entire
224×136 RGB viewport in all six occupied and six empty frames. The D2C
difference also disappeared. Shifting a change mask from the older
build could not account for an object pixel matching its new background.

## Modern sandal ownership

The original English PC34 Hall route above uses CHANI's sandals
(armour subtype 3, Thing index 40). A mirror elsewhere in the corridor
could keep a lone pair in its indexed form. In D1L, the pre-blit
background capture also missed the entire visible part of G554 because
its first 12 columns lay outside the viewport. The host now saves the
visible background before the keyed draw. The Modern renderer skips
those 12 columns in its texture while retaining the original stride,
full projected width and center.

The focused original-media test uses movement, inventory clicks and
pickup to compare each occupied view to its empty floor. It checks all
1,005 opaque writes, including the three in D2C that match the floor
color. A fresh comparison against the retained DOSBox-X captures found
zero differing RGB pixels per occupied 224×136 original viewport.

| View | Original top left | Opaque writes | Changed pixels | CPU and GL item samples at 4× |
| --- | --- | ---: | ---: | ---: |
| D1C near | 133,133 | 217 | 217 | 3,118 |
| D1L near | −12,132 | 155 | 155 | 2,294 |
| D0C | 46,148 | 317 | 317 | 4,650 |
| D1C far | 69,121 | 127 | 127 | 1,744 |
| D2C far | 85,104 | 62 | 59 | 682 |
| D1R far | 186,121 | 127 | 127 | 1,871 |

The local exception requires the original F0115 C2500 draw, matching
source and decoded item data, the first even-cell pile position and
an unobstructed G78 floor. All visible keyed pixels must have the
correct final writer. The mesh stays within six extra source pixels
horizontally and four vertically on verified floor. Changing the
decoded subtype after the D1L draw suppresses the mesh. This route
does not establish coverage for odd cells, stacked pairs or combat.

## Odd cells and mixed piles

F0115 in `DUNVIEW.C` lines 4826–4837 computes the absolute cell from
the party direction and view cell. For each floor cell it initializes
G0217 at 0 or 8 according to the low bit of the absolute cell. Lines
5077–5090 increment and wrap that counter after each object. At
lines 1573–1591 and 1825–1837, the difference between the two initial
X shifts is five, three or two pixels depending on distance.
The PC34 host used the ordinal in the entire square for near and side
views. It now applies the distant center rule across the C2500 floor
passes. Other editions and C2548 alcoves keep their existing behavior.

For the complementary Hall test use the English retail configuration
above. DOSBox-X ran a local writable copy of the original files. After
lifting the sandals, drop at (72,133), strafe left, return right and
pick up at (74,139). Move forward twice and drop at (145,157).
Back up twice, then move forward and strafe right. Compare occupied
and empty captures as above.

| View | G554 rectangle origin | Opaque writes | Changed pixels |
| --- | --- | ---: | ---: |
| D1C near | 54,133 | 217 | 217 |
| D1R near | 198,132 | 140 | 140 |
| D0C | 133,148 | 317 | 317 |
| D1C far | 124,121 | 127 | 127 |
| D2C far | 120,104 | 62 | 60 |
| D1L far | 7,121 | 127 | 127 |

All 990 original G554 writes match the corresponding DOSBox-X RGB
pixels. After the D1 ornament correction below, all six complete occupied
viewports match as well.

Modern uses the same validated first pile for the complementary G554
views above. D1R crops the final 11 columns and D1L crops the first 12
in the opposite route. Both keep the full 37-column stride and world
projection. The test restores all 1,995 opaque floor samples across
the two routes and checks a stale subtype at both edges. At 4× the
six odd-cell item masks matched between CPU and OpenGL with 3,032,
2,144, 4,820, 1,745, 672 and 1,768 samples respectively. The two
mixed-item views below still use the original presentation.

Strafe left, move forward and pick up the sandals at (135,157),
three pixels left of the old hitbox. Re-equip them, take the Silk
Shirt and drop it at (145,157). Move the shirt to (78,157), then
drop the sandals first at (145,157) and then on the shirt at (78,157).
These four full original 224×136 views match DOSBox-X exactly. The
shirt starts at x123 on the right and x36 on the left. The sandals
retain (133,148) in the separate right cell. They advance to (44,149)
in the same left cell, covering 263 of the shirt's 638 opaque pixels.

In the map 7 regression the adjacent red flask no longer advances
the two long-neck drops. The projected origins are (145,131) and
(143,132). The floor restoration test now checks all 47 shared writes,
including six shadow samples. The 4×4 block at (155,136) had zero color
difference on CPU and OpenGL. The earlier measurements in this document
describe the previous pile rule.

## Side-facing Hall ornaments

The odd-cell comparison isolated two unrelated differences outside
the sandals. In `DUNVIEW.C` F0107 lines 3576, 3608–3610 and 3722–3750,
the D1C branch advances to the second of the F0174 bitmaps. D1L and
D1R keep the first bitmap. D1R additionally flips it horizontally.
The authenticated PC34 host now applies that choice when converting
the shared material to a draw. The shared table, CSB paths, center
mirror portrait and other editions are unchanged.

| Party on map 0 | Item view | D1 ornament | Blit at screen X,Y | Wrong RGB pixels before / after | Viewport FNV-1a |
| --- | --- | --- | --- | ---: | --- |
| 15,3,S | D1R near | D1L mirror G345 | 41,64 at 16×35 | 1,694 / 0 | `0c518fe3` |
| 13,4,S | D1L far | D1R grate G327 flipped | 161,118 at 16×19 | 610 / 0 | `376d76ef` |

The English real-media mirror and equipment test checks each selected
bitmap, size, position, flip and full viewport against the DOSBox-X
captures. The checksum starts at 2166136261 and visits RGB bytes in
row order from (0,33) to (223,168), exclusive of the HUD. The mirror
catalog test also checks the side and distant backings across the Hall.
No comparison of other language editions was made.

## Separate G555 diagnostic

The Hall has no natural Greave of Darc acquisition on this route.
A separate local copy ran the same DOS program (DM.EXE MD5
`a7d61d6127cca1b5068110f531b988b8`) and graphics. The only two changed
bytes in the private DUNGEON.DAT were the subtype bytes at zero-based
offsets 19170 and 19446, swapping C06[40] and C06[109] with their
high bits preserved. The installed file retained MD5
`766450c940651fc021c92fe5d0d0b3a6`. The diagnostic copy had MD5
`09a0dc7658ab8c4965d01e06925bc77c`. A local M11 harness booted the
original archive and made the equivalent in-memory swap before walking
the Hall. No edited game data is needed by the committed tests.

Repeating the route with G555 and taking the D0C item back at (82,158)
gave the following results. Bounds include only pixels whose RGB changed
between the empty and occupied views. Both full RGB viewports matched
at every pose.

| Hall diagnostic | Changed bounds, inclusive | Changed pixels | M11 origin | Bitmap |
|---|---|---:|---|---|
| D0C | (36,139)–(99,163) | 751 | (36,139) | 64×25 |
| D1C near | (125,125)–(178,145) | 509 | (125,125) | 54×21 |
| D1L near | (0,126)–(33,144) | 359 | (−20,124) | 54×21 |
| D1C far | (63,115)–(104,130) | 309 | (63,115) | 42×16 |
| D1R far | (180,115)–(221,130) | 312 | (180,115) | 42×16 |
| D2C far | (81,100)–(108,110) | 149 | (81,100) | 28×11 |

The unmodified archive has G555 Thing 0x986d at map 11 (29,30).
The regression selects (29,29) facing south and checks the same D1C
far origin and 394 opaque projected pixels. This count includes
same-color writes. The DOS test used a constructed Hall setup and
does not establish a campaign route to map 11 or I34M parity.

At map 11 the wall ends just above screen row 126 in the item region.
The retail Hall bitmap shows overlapping angled plates. Both Modern
backends present two parallel pieces and the upper one still ends
around row 122. The verified one-pixel adjustment cannot ground both
pieces. Neither a per-item offset nor a speculative mesh rotation
is applied.

For the Oitu comparisons, subtracting static and creature owners from
the reprojected floor masks predicted every remaining item writer in
the eight profile and mixed views. The mirrored single profile now
has 95 visible item pixels (211 minus 116). Map 2 G525 still covers
145 opaque samples, with 62 above wall and 64 above floor behind the
mummies and 19 visible.

The 164-frame CPU and OpenGL suites passed with 91,859 source pixels,
54,072 EPX samples, 5 mesh frames and 19,344 mesh pixels apiece. The
restored 4×4 block at (153,137) had zero color difference after the
two flask drops. The original-media CHANI test passed and failed at D1
when linked with the prior draw code. Hall scroll and orientation,
floor sensor, F0115 apple, floor and alcove receipt, F0108 and pit
checks passed.

The separate Vi altar test originally failed on death-drop pickup with
either draw implementation. After storing G557 it returned before
closing the pack. Completing each floor click with a release and idle
tick and closing the pack through its existing input route let the
test pick up G540 and complete the C13 rebirth phases. The corrected
fixture passed with both host versions using canonical and extracted
PC34 data.
