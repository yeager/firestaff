# PC 3.4 creature profiles

ReDMCSB `DUNVIEW.C` F0115 line 5242 subtracts the active member's
direction from the party direction, modulo four. Lines 5321–5331
select a side bitmap for an odd difference when one exists. Lines
5529–5533 reflect the image only for a difference of one. Facing
north, the party sees an eastbound member looking right and a
westbound member looking left. The host previously reversed those
two cases for ordinary GROUP draws. Some per-member ACTIVE paths
already used the source convention.

The DM1 selector now uses this order for species with side bitmaps.
The host retains its previous convention outside the PC34 viewport.
The Modern mesh validator uses the same camera and member directions
as the indexed draw. The G648 Materializer sparks turn in the same
direction as their source profile. No gameplay directions change.

## DOSBox-X comparison

This is a controlled projection check on the retail executable with
a diagnostic dungeon copy. It does not reproduce campaign movement.

1. Copy the English PC 3.4 installation to a private directory. The
   original MD5s were `766450c940651fc021c92fe5d0d0b3a6` for
   DUNGEON.DAT and `fa6b1aa29e191418713bf2cda93d962e` for GRAPHICS.DAT.
2. In the copy, exchange the 16-byte map descriptors for slots 0 and
   8 starting at byte 44, and exchange their corresponding runs of
   column indices after the descriptor table. Set the little-endian
   party word at byte 8 to `23 + (11 << 5)`. This places the north-facing
   party one square behind the existing Ruster group 0x104c at (23,10).
3. Set only the low two bits of byte 15 in GROUP record 76 to 1 (east)
   or 3 (west). Recompute the final little-endian 16-bit sum of all
   preceding bytes. The two copies had MD5s
   `3d47dcf1995a2aaf7e99d8b3cfbbc30f` (east) and
   `1d5b47d143180ab06746b6106c0bf981` (west).
4. Launch DOSBox-X 2026.08.02 with SVGA Paradise, normal 386 core,
   9,000 fixed cycles, aspect correction off and surface output.
   Run `DM -vv -sn -pm`, enter the dungeon and capture the first
   complete G601 before the group turns to G600. The profile lasted
   about 0.16 seconds here. Sample alternate rows and columns of the
   640×400 client image from the top left.
5. Compare the 80×49 rectangle at (72,96) against decoded G601
   (G0219 line 1632). Exclude transparent index 8. The nonblack
   projected RGB values were 4 → (0,219,219), 7 → (0,36,0),
   11 → (109,73,0), 14 → (0,0,73) and 15 → (73,73,73).
   Compare the cyan fork separately across the entire rectangle.

| Member | Matching G601 | Wrong RGB samples out of 1,601 | Wrong RGB samples if reversed | Cyan mask differences, matching / reversed |
| --- | --- | ---: | ---: | ---: |
| East | Unreflected | 0 | 190 | 0 / 20 |
| West | Reflected | 0 | 188 | 0 / 20 |

The dark scene left 132 nonblack samples, including 12 cyan ones.
No emulator images or game data are in the repository.

## Centred Ruster projection

The old D1 host placed every Ruster at Y=103. It always chose cell 4
and treated the bottom coordinate as exclusive. In `DUNVIEW.C` F0115
lines 5244–5255, a single centred half-square creature viewed from
the side uses cell 3. Other directions use cell 4. F0115 lines
5616–5627 apply G0223 aspect shifts to the C696 zone. `COORD.C`
F0635 lines 2355–2358 give type 7 an inclusive bottom and round
half the width up. G601 therefore starts at 33 + 111 + 1 − 49 = 96.
For G600 and G602 the same calculation with 119 gives 104.

The D2 and D3 checks use the same creature at (23,10). In the
diagnostic copy set the party word to `23 + (y << 5) + (2 << 10)`
for y=8 or y=7, facing south. Use directions 0 through 3 in each
of the three positions. Capture the first complete view, before
the Ruster turns. The existing `tools/extract_zones_layout_696.py`
reads these centre-lane zones directly from the original GRAPHICS.DAT.

| Depth | Graphic | C696 | Top left | Width × height | Opaque samples | Nonblack |
| --- | --- | ---: | --- | --- | ---: | ---: |
| D1 | G600 front | 3309 | 88,104 | 48×49 | 1,411 | 155 |
| D1 | G601 profile | 3308 | 72,96 | 80×49 | 1,601 | 132 |
| D1 | G602 rear | 3309 | 88,104 | 48×49 | 1,249 | 40 |
| D2 | G793 front | 3294 | 96,91 | 31×32 | 595 | 67 |
| D2 | G795 profile | 3293 | 86,87 | 52×32 | 689 | 61 |
| D2 | G797 rear | 3294 | 96,91 | 31×32 | 521 | 18 |
| D3 | G792 front | 3269 | 101,86 | 21×21 | 269 | 8 |
| D3 | G794 profile | 3268 | 94,83 | 35×21 | 303 | 8 |
| D3 | G796 rear | 3269 | 101,86 | 21×21 | 245 | 3 |

Each profile was checked in both directions. All twelve comparisons
had zero RGB differences under the projected opaque mask and zero
cyan fork differences across the rectangle. Dark captures alone
cannot distinguish black texels from black background. The mask
comes from the original graphic and the F0129 source sampling rule.

F0675 uses `M078_SCALED_DIMENSION` with scale 21 or 14 and half the
scale as the rounding bias. F0129 samples from half an increment
using six fractional bits. The old 53-pixel D2 profile and its
extra cyan pixels came from fixed rounding, corner sampling and
a per-creature palette. The corrected draw samples the native
graphic into existing scratch space and uses the map's F0093/G2025
slot 9 and 10 replacements. It leaves the general derived cache
unchanged. The same rules apply to verified single centred Pain
Rats in the straight PC34 lane. Other species, side lanes and CSB
keep their existing paths.

## Centred Pain Rat projection

G0219 line 1631 assigns the Pain Rat coordinate set 1. Its half-square
size uses the same cells 3 and 4 as the Ruster. For the DOSBox-X
comparison repeat the diagnostic setup above with GROUP record 71 at
(2,14). Face north from (2,15), (2,16) and (2,17). For the eastbound
D1 rat the diagnostic dungeon MD5 was
`56e167dd73b04b88428275a776059b17`. All poses used the original art,
executable and map 8 palette. In these captures, F0115 applied small
G0223 shifts that varied between runs. Comparing the complete dark
RGB projection under each keyed mask gave zero differences at these
observed offsets from the base rectangle.

| Graphic | Base top left | Size | Shift (X,Y) | Opaque | Nonblack |
| --- | --- | --- | --- | ---: | ---: |
| G596 front | 80,89 | 64×64 | +1,−1 | 2,315 | 132 |
| G597 east | 56,81 | 112×64 | 0,0 | 3,970 | 70 |
| G597 west | 56,81 | 112×64 | 0,+1 | 3,970 | 70 |
| G598 rear | 80,89 | 64×64 | 0,0 | 2,506 | 12 |
| G785 front | 91,81 | 42×42 | +1,−1 | 1,014 | 35 |
| G787 east | 75,77 | 73×42 | 0,−1 | 1,702 | 14 |
| G787 west | 75,77 | 73×42 | −1,0 | 1,702 | 14 |

The offsets are measured matches within the source shift range.
These screenshots do not prove which ACTIVE bits the executable used.
The D2 rear and all D3 rat samples were black in this lighting, so
those captures do not establish position.

The host regression uses the unobstructed map 8 GROUP 70 at (2,25),
facing north from (2,26) through (2,28). It controls the ACTIVE
aspect and direction. It checks all four headings, two attack
reflections and a profile with the attack bit set at each distance.
The indexed comparison checks each opaque writer independently using
the original mask and F0129 sampling. The renderer follows F0115
lines 5524–5533 for the special reflected D2 front and applies the
attack motion only to G599, G790 and G791. The host presenter also
shows the west-facing profile at all three depths.

CPU and OpenGL material masks differed by at most one sample across
the 21 checked poses. Reflecting the stance raised the D1 west profile
intersection over union with its source mask from 58.7% to 61.7%,
matching the east profile. These are controlled host results. The
original map 3 Magenta Worm groups all contain two members and are
outside this single-member check.

## Centred Stone Golem projection

G0219 line 1636 also uses coordinate set 1. The Stone Golem occupies
a full square. F0115 lines 5242–5255 therefore keep cell 4 in **all**
four headings. C696 zones 3309, 3294 and 3269 give inclusive bottoms
119, 89 and 73. Counting from screen row 33 puts G609–612 at row 52,
their D2 derivatives at 57 and D3 at 63, one row below the old draw.
The centred F0129 sampler uses the native 64×101 bitmap. F0115 lines
5524–5533 reflect G811 even with the ordinary flip bit clear.

Repeat the diagnostic setup above with map 6 in slot 0. For D1 face
north from (4,15) towards GROUP 113 at (4,14). For D2 and D3 face
west from (16,29) and (17,29) towards GROUP 151 at (14,29).
Set the low two facing bits as above. Only one G610 pixel remained
lit in the stock darkness. In the **diagnostic copy only**, clear the
high nibble of the little-endian word at byte 56 after exchanging the
descriptors and before computing the checksum. This selects the
stock difficulty-zero lighting in PANEL.C F0337 line 365. The
east-facing D1 test copy had MD5 `1b69664641a5efc2abdfd2513d714b37`.
The original executable and graphics stayed unchanged.

The table gives the measured horizontal offsets from the base X in
order of relative facing. Each of the 12 captures matched the host
projection on **every opaque RGB texel**, excluding index 4. All
vertical offsets were zero. Offsets describe the best matching
positions within G0223's range. They do not identify the ACTIVE bits.

| Distance | Base X,Y | Size | Rear | Right-facing profile | Front | Left-facing profile |
| --- | --- | --- | --- | --- | --- | --- |
| D1 | 80,52 | 64×101 | G611 +2 | G610 +2 | G609 +1 | G610 −2 |
| D2 | 91,57 | 42×66 | G815 0 | G813 −1 | G811 −1 | G813 +1 |
| D3 | 98,63 | 28×44 | G814 0 | G812 0 | G810 −1 | G812 −1 |

The host test keeps the original map data and installs the bright
palette. It compares row-major FNV-1a digests from the captures and
checks the entire indexed viewport in Original and Modern. Both
draws begin with the same RNG state for the field behind GROUP 113.
Two controlled swings per depth exercise the ACTIVE attack and
flip bits without a global cue. The profile and rear cases also set
the attack bit to check that the club stays upright. These checks do
not establish the timing of a swing in a natural encounter.

The Modern ceiling is at world Y=0.5. At D3 the nominal 38-row
rise above the horizon projects to Y=0.624 and clips the head.
All four source poses have opaque pixels in the first row. Even the
lowest G0223 shift leaves a rise of 37 rows. Using the same ceiling
fit as the [Animated Armour](#centred-animated-armour-projection)
would require a centre at most 2.464 squares away, outside the
original D3 square. The full centred Golem therefore stays indexed
at D3. The D2 projection can move just inside the square to allow
for its highest shift. No source pixels or game coordinates move.

At D2 the Bob crown lies about 4.9 source columns closer than
the centre in G811 and 7.2 columns closer in G817. Using the full
66 rows at centre depth put the top of the head up to seven
quarter-pixel samples above the first source row. Both presenters
now project the top at the crown depth while keeping the foot
anchor and width. In all eight D2 cases the first source row
contains crown samples and the rows above it are clear.

The controlled test covers 22 poses, including the vertical shift
extremes at D2 and D3. At D1 and D2, CPU and OpenGL mesh masks
differed by at most one sample. Bracing the feet below the hips
and raising the grip brought the swing silhouette from 72% to 78%
intersection over union at D1 and from 71% to 78% at D2. Profile
overlap remained about 72% at D1 and 73% at D2. At D3 the
test compares final indexed EPX pixels wherever the Golem owns all
four neighbours, including samples in the top seven source rows.

## Centred Skeleton projection

G0219 line 1639 assigns coordinate set 0 to G619–622. On map 9,
GROUP 126 at (3,11) has one member in cell 0xff. F0115 lines
5242–5255 and 5616–5620 select cell 4 in C696 zones 3244, 3229
and 3204. The inclusive bottom rows are 111, 85 and 72. At D2
F0675/M078 scales 80 rows to 52, since
`(80 * 21 + (21 >> 1)) >> 5` is 52. The previous projection had
53 rows and placed the top at 65. The corrected image starts at 67.

Repeat the illuminated DOSBox-X setup above, exchanging slots 0 and
9 and facing north from (3,12), (3,13) and (3,14). Set the direction
bits of GROUP 126 to 0 through 3 in separate runs. The east-facing D1
diagnostic copy had MD5 `b086d0e0a700550c96e18b1092ce0797`.
The original executable and graphics were unchanged. All twelve
captures matched on every opaque RGB texel at the measured X offsets
below, with zero vertical shift. These offsets do not establish which
ACTIVE bits the retail game used.

| Distance | Base X,Y | Size | North | East | South | West |
| --- | --- | --- | --- | --- | --- | --- |
| D1 | 80,65 | 64×80 | G621 0 | G620 +1 | G619 −1 | G620 +1 |
| D2 | 91,67 | 42×52 | G835 −1 | G833 0 | G831 0 | G833 0 |
| D3 | 98,71 | 28×35 | G834 +1 | G832 0 | G830 −1 | G832 +1 |

The host test compares the retail digests and complete Original and
Modern indexed viewports. It also checks the two reflections of the
sword swing without a global cue. The shorter swing bitmaps start at
Y=69, 69 and 73. Those six checks use controlled ACTIVE aspects.
A natural attack was not captured.

Modern draws the mesh at D1. The fitted shoulders, shield and sword
changed the silhouette intersection over union at 896×544 as follows.
The indexed reference includes the dark floor shadow. Both reflections
of the profile and strike gave the same scores.

| Source | Before | After |
| --- | ---: | ---: |
| G619 front | 54.26% | 56.39% |
| G620 profile | 55.84% | 57.17% |
| G621 rear | 41.34% | 46.47% |
| G622 strike | 60.32% | 60.79% |

The six controlled poses also guided the fit. CPU and OpenGL differed
by two material samples on G619 and agreed on the other five poses.
At D2 and D3 the
scene includes a visible G259 inscription on the wall at (2,12),
TextString 74, and a floor item. This combination retains the indexed
actor. The regression checks its final EPX output on every sample
whose four neighbours also belong to the actor. Mesh coverage in
those two views remains open.

## Centred Animated Armour projection

G0219 line 1645 selects coordinate set 0. GROUP 20 on map 11 at
(9,23) uses the same centred C696 cells as the Skeleton. The native
64×89 art has four poses. F0115 lines 5321–5344 and 5524–5533 keep
the side or rear view during an attack and reflect the special D2
front independently of the ACTIVE flip. Both flags together still
produce one reflection.

Use the illuminated diagnostic setup above with map 11 exchanged
with slot 0. For D1 face north from (9,24). For D2 and D3 face east
from (7,23) and (6,23). Set GROUP 20 to each heading in turn. The
south-facing D1 test copy had MD5 `768e2d2f1a13931868de58beeae8b85f`.
Frame 13 had the reflected front and frame 17 the ordinary front
in that run. Compare offsets relative to the original rectangle,
ignoring index 4. Every opaque RGB sample matched in all 13 poses.

| Distance | Base X,Y | Size | Rear | Right-facing profile | Front | Left-facing profile |
| --- | --- | --- | --- | --- | --- | --- |
| D1 | 80,56 | 64×89 | G645 (0,0) | G644 (+1,0) | G643 (−1,0), reflected (0,+1) | G644 (0,+1) |
| D2 | 91,61 | 42×58 | G883 (+1,−1) | G881 (+1,0) | G879 (0,0) | G881 (0,+1) |
| D3 | 98,67 | 28×39 | G882 (+1,0) | G880 (+1,−1) | G878 (+1,0) | G880 (0,+1) |

The host test compares opaque RGB digests, the source writer mask
and both indexed viewports. It also exercises both sword strikes at
each distance and the non-attacking reflection. These controlled
checks do not establish attack timing.

The D2 and D3 approaches have closed invisible pits at (10,26)
and (10,27), with (10,28) also in the D3 scan. At D2 four type 3
sensors at (12,25) share ornament ordinal 1. F0128 lines 8466–8542
never schedule those squares. The Modern check requires a single
matching ACTIVE owner, a dispatched source plan, no projected items
or missiles and no F0115 slot for the remote square. It authenticates
all four sensor records and the end marker. Opening a pit, moving
the closed pit into D1C, changing the second sensor or invalidating
the ACTIVE owner restores indexed fallback.

At the D3 square centre, projecting the crown 34 source rows above
the horizon put it at world Y=0.558, above the ceiling at 0.5.
The Modern presenter fits the same rectangle at the greatest depth
up to the square centre that keeps its top at or below 0.499.
With focal length `112 / tan(1.10 / 2)`, the unshifted depth is
about 2.68 squares. A fit nearer than 2.5 is rejected. This changes
only presentation. The source rectangle and game coordinates stay
fixed. Before the leg and sword changes below, CPU and OpenGL
material masks agreed exactly in all 21 poses.
Both renderers wrote the upper helmet in the first two source rows,
and the D3 front intersection over union rose from 66.8% to 69.0%.

### Animated Armour fit across G643–646

Map 11 lists Animated Armour, Materializer and Oitu in that order.
The replacement ordinals are packed as 0x00, 0xA9 and 0xA9.
F0093 selects sets 8 and 9. At level 0 the RGB6 entries for indices
9–11 in bank 16 are (56,40,0), (56,32,0) and (63,63,0). The last
entry marks 21, 36, 15 and 25 native pixels in graphic order.
The [host test](../../tests/test_m11_dm1_modern_progressive_real.c)
checks these entries and the source counts before the seven controlled
cases at each distance. Its bright diagnostic setup fixes magical light
at 99. G0222 and G0221 govern the D2 and D3 source remaps.

The [Bob model](../../assets-v2/creatures/modern3d/bob/18-animated-armour.pipe)
now carries broader greaves beneath separately fitted thigh plates.
The armet moves with the lean and the wrists carry both sword guards.
The table compares silhouette intersection over union in percent against
the indexed writer mask at 896×544 before and after the edit. Reflections
of the guard, profile and strike returned the same rounded scores.

| Native pose | D1 | D2 | D3 |
| --- | ---: | ---: | ---: |
| G643 guard | 72.08 → 75.95 | 71.78 → 74.63 | 69.02 → 71.49 |
| G644 profile | 59.84 → 67.18 | 58.80 → 64.75 | 58.16 → 62.85 |
| G645 rear | 66.91 → 69.24 | 67.49 → 69.60 | 66.08 → 68.53 |
| G646 strike | 69.18 → 69.18 | 71.76 → 72.53 | 71.01 → 71.76 |

The CPU and OpenGL material masks differed at one sample in each
of the two D2 guard cases and agreed in all 19 other cases.
These same views guided the fit. They leave the blade depths and
intermediate movement inferred. The comparison does not establish
photorealistic metal or capture the timing of a natural attack.

## Centred Trolin projection

Map 10 GROUP 106 at (6,16) has a single Trolin in cell 4. G0219
line 1643 assigns coordinate set 0. F0115 uses C696 zones 3244,
3229 and 3204 at D1–D3. G635 and G637 have 83 rows. G636 and
G638 have 74. At D2 the shorter poses scale to 48 rows, down from
49 in the old host projection. At D3 G864 has 415 opaque pixels.

For the DOSBox-X comparison, use the illuminated diagnostic setup
above with map 10 exchanged with slot 0. Face east from (5,16),
(4,16) and (3,16). Set GROUP 106 to each heading in turn. The
north-facing D3 diagnostic dungeon had MD5
`f5396a31e7908d2917ac7ad46be054fd`. The table gives offsets
from the host rectangle for the selected retail frames. The first
size and Y apply to front and rear, the second to both profiles.
All opaque RGB samples matched in each of the twelve views. The
offsets do not establish which random shift a particular tick uses.

| Distance | X | Y and size | Rear (E) | Right-facing (S) | Front (W) | Left-facing (N) |
| --- | --- | --- | --- | --- | --- | --- |
| D1 | 80 | 62 64×83, 71 64×74 | G637 (+1,0) | G636 (0,0) | G635 (0,+1) | G636 (+1,0) |
| D2 | 91 | 65 42×54, 71 42×48 | G867 (0,+1) | G865 (+1,0) | G863 (+1,0) | G865 (0,+1) |
| D3 | 98 | 70 28×36, 74 28×32 | G866 (0,0) | G864 (0,+1) | G862 (−1,+1) | G864 (0,0) |

The left corridor has type 8 sensors with no ornament at (4,14)
and (6,14). F0172 lines 2665–2719 and F0676 line 6280 still
permit floor art there. Modern requires an empty floor overlay and
no footprint. At (9,15) a type 3 sensor precedes GROUP 105.
F0115 line 5198 excludes the group at D4 and F0128 lines 8466–8477
have no D5 pass. This exception requires the original terminal
four-member Trolin group behind the unornamented sensor.

Each pixel must belong to a static surface, the keyed creature or
the left wall ornament G331. The latter stays indexed with 462
samples at D2 and 191 at D3. The tests reject a changed wall pixel,
an invalid ACTIVE slot or a newly ornamented sensor. The same
ceiling fit as Animated Armour keeps the D3 front and rear inside
the original square. Both G864 profiles covered 67.8% of the union
with their source masks. CPU and OpenGL masks agreed exactly in 16
of 18 controlled poses. The two D1 strikes differed by one sample
each. The strikes were exercised on the host only.

## Centred Materializer projection

On map 11, GROUP 0x1084 at (16,22) shows the G648 spark profile
on a side turn. ReDMCSB DUNVIEW.C G0219:1646 and F0115:5321–5344
select this form before the attack bitmap. The controlled PC34 test
sets both ACTIVE directions in turn, with the attack bit set and a
conflicting stored group direction. The two columns of each pair
give unmirrored and mirrored mask intersection over union at 896×544.

| Camera | Profile | Source samples | Previous | Revised |
| --- | --- | ---: | ---: | ---: |
| (15,22,E) | G648 | 323 | 27.16% / 26.71% | 31.07% / 30.99% |
| (16,24,N) | G889 | 138 | 24.63% / 23.89% | 29.18% / 28.80% |
| (16,25,N) | G888 | 54 | 23.98% / 25.05% | 27.71% / 28.52% |

The [Bob model](../../assets-v2/creatures/modern3d/bob/README.md#materializer-g647g650)
moves 62 of 112 sparks along the coils. Their radii and the core
are unchanged. Projected coverage stays between 323 and 329 equivalent
pixels at D1, 139 and 141 at D2, and 60 and 61 at D3. The two D1
views with a one-sample CPU/OpenGL difference were the mirrored
profile and the frontal attack. The other thirteen masks matched.
These projections helped fit the spacing. They do not measure other
animation phases, retail timing or a natural encounter.

## Centred Water Elemental projection

Map 10 GROUP 150 at (7,28) has one Water Elemental in cell 4.
Use G0219 line 1687 for I34E. The high nibble of `0x14` selects
coordinate set 1. The earlier editions at lines 1647 and 1683 used
set 0. C696 zones 3309, 3294 and 3269 give inclusive bottom rows
152, 122 and 106 on the full page. F0115 lines 5321–5344 and
5529–5533 select G651 or G652 from the member's attack bit and
reflect either image on bit 6. There is no separate side or rear view.

Repeat the illuminated DOSBox-X diagnostic above with map 10 in slot
0 and GROUP 150 facing east. The D1 diagnostic dungeon had MD5
`13328f69a76a0735565fd22c0922145f`. The two frames at each distance
showed opposite reflections of the pool. Every opaque RGB sample
matched at the stated coordinates without a shift.

| Camera | Pool and origin | Size | Opaque pixels | Ordinary / reflected frame |
| --- | --- | --- | --- | --- |
| (8,28,W) | G651 at 56,126 | 112×27 | 1288 | 14 / 13 |
| (9,28,W) | G895 at 75,105 | 73×18 | 552 | 14 / 13 |
| (4,28,E) | G894 at 87,95 | 49×12 | 250 | 13 / 14 |

Previously the host scaled G895 to 74 columns. Even after searching
nearby offsets, the best ordinary frame differed in 431 of its 571
opaque samples. G894 also started one column to the right. The
corrected path uses the original F0129 sampler on the native bitmap.

The host previously selected the pool even when the member's
`0x80` attack aspect made the model surge. Controlled ACTIVE tests
now verify G652 at 112×80, G897 at 73×52 and G896 at 49×35, with
both reflections. They also set the global attack cue to the
opposite state. These tests do not establish retail strike timing.
A stale bitmap, flip or ACTIVE slot leaves the indexed image in place.

The eastward D3 approach also sees a terminal type 3 pressure
sensor at (9,25) in the host scan. F0128 lines 8466–8542 never
draw that square, five ahead and three left. Modern requires the
sensor to be unornamented, the floor overlay to be empty and the
centred creature to have a single verified ACTIVE owner. Every
pixel of the 224×136 page must belong to the keyed creature or a
static surface. Adding an ornament restores indexed fallback.

The mesh presents its front even during a turn, so reflection
stays horizontal on screen. The off-map GROUP control also keeps
the long axis of the pool across the screen without an ACTIVE slot.
Live groups still require the matching ACTIVE record.

At full light, G651 on map 10 contains 465 pixels of #0000a2
(index 9), 431 of #000082 (10), 331 of #0000ff (14) and 61 of
white (15). The [Bob model](../../assets-v2/creatures/modern3d/bob/README.md#water-elemental-g651g652)
uses the three blues as base colors. Lighting changes the result.

The shallower fan and lower front lip improve the intersection
over union of the mesh and source masks at all three distances.
The revised G652 surge broadens the middle of the water column
and separates the five jets. The G651 fan and lip are unchanged.
Surge scores below use the unmirrored view at 896×544.

| Distance | Former pool | Revised pool | Former surge | Revised surge |
| --- | ---: | ---: | ---: | ---: |
| D1 | 52% | 80% | 73.3% | 75.2% |
| D2 | 71% | 77% | 76.5% | 78.0% |
| D3 | 71% | 73% | 78.7% | 79.9% |

CPU and OpenGL material masks agreed exactly in eleven of the twelve
views. The reflected D3 strike differed by one sample.

## Centred Rockpile projection

I34E G0219 line 1664 assigns coordinate set 0. The Rockpile uses
cell 4 of C696 zones 3244, 3229 and 3204. The bottoms are inclusive.
DUNGEON.C line 686 gives graphic flags `0x0220`. Under F0115 lines
5321–5344 and 5529–5533, G605 never reflects. During an attack
G606 replaces the resting stones and reflects with ACTIVE bit 6.
Both images present the same front regardless of travel direction.

Repeat the illuminated DOSBox-X diagnostic above, exchanging the
indicated map with slot 0. Set the GROUP heading north. The map 3
D1 diagnostic dungeon had MD5 `35789ef9aa3c98ce8329b7ff7a87a59f`.
Frame 13 matched every opaque sample in each resting view at the
coordinates below.

| Map, GROUP | Camera | Image and origin | Size | Opaque pixels |
| --- | --- | --- | --- | --- |
| 3, 29 | (26,29,N) | G605 at 80,102 | 64×43 | 1790 |
| 3, 29 | (26,30,N) | G803 at 91,91 | 42×28 | 762 |
| 2, 11 | (5,24,E) | G802 at 98,87 | 28×19 | 352 |

The old host drew the stones one row too high. Even after correcting
the offset, the legacy scaled images differed in 318 of 775 samples
at D2 and 155 of 346 at D3. The native F0129 sampler corrects both.
The host also kept G605 when a member attacked without a global cue.

The host regression controls all four combinations of attack and
reflection at each distance. G606 starts at (80,81), G805 at
(91,77) and G804 at (98,78). Above the resting stones, the longer
lightning arc changes sides in both the indexed image and the final
Modern output. The source arc turns orange at D2. CPU and OpenGL
masks agreed exactly in six D1/D2 poses and differed by one sample
in each D1 attack. The D3 view beside the false wall at (7,23)
keeps the original indexed image. No DOSBox-X attack was captured.

### Rockpile attacks during map 3 idle ticks

The host test starts with TIGGY, sets a controlled entry square and
advances one tick to load map 3. From there it draws once per idle
tick. GROUP 29 at (26,28) attacks without any edits to the creature,
attack cue or lighting. The global cue remains zero at both strikes.

| Camera | G606 | Reflected G606 | G605 again | Unscheduled wall text | Empty stair |
| --- | --- | --- | --- | --- | --- |
| (25,28,E) | +4 | +6 | +8 | D5R (30,29) | D5R3 (30,31) |
| (26,27,S) | +2 | +3 | +6 | D4R4 (22,31) | D4L4 (30,31) |

F0128 lines 8466–8486 visit only D4L/C/R beyond D3. The host
previously rejected both approaches because it also scanned these
remote records. Modern now checks that the wall text is terminal,
the inscription and floor overlay lists are empty and each of the
30,464 pixels belongs to the single creature or a static surface.
Changing the stair orientation or breaking the text chain restores
indexed fallback. The test checks the red lightning on the final
Modern image separately from the keyed source pixels, since the
dark original palette can obscure the arc. On these eight selected
frames, CPU and OpenGL material masks differed by at most one sample.

## Centred Ghost projection

Map 3 GROUP 32 occupies cell 4 at (27,17). I34E G0219 line 1665
assigns coordinate set 0. DUNGEON.C line 691 supplies graphic flags
`0x5225`. F0115 lines 5321–5344 and 5529–5533 select G607 or G608
using the ACTIVE attack bit. Both images reflect with bit 6 and
have no side or rear view.

Repeat the illuminated DOSBox-X comparison above with map 3 in
slot 0 and GROUP 32 facing north. Face west on row 17. The D1
diagnostic copy had MD5 `155088e3d2d577cb522540efdc4f6e07`.
The four captured views matched every opaque sample without a shift.

| Camera | Image and origin | Size | Opaque pixels | Retail frame |
| --- | --- | --- | --- | --- |
| (28,17,W) | G607 at 80,62 | 64×83 | 388 | 13 reflected, 15 ordinary |
| (29,17,W) | G807 at 91,65 | 42×54 | 167 | 13 reflected |
| (30,17,W) | G806 at 98,70 | 28×36 | 77 | 13 ordinary |

The old centred G807 was one row too high. Even after correcting
the offset, 106 of its 186 opaque samples differed at D2. F0129
on G607 restores the fine green edges. The lateral G807 retains its
existing sampling. Before the map entry tick there is no ACTIVE
projection, so the first frame uses the stored GROUP.

The host regression checks both resting and attacking reflections
at all three distances. G608 starts at (80,52), G809 at (91,58)
and G808 at (98,66). At D3 the same ceiling check as Animated Armour
keeps the head and claws within the source square. Both red eyes
stay level and the claws rise into the band above the resting Ghost.
The [articulated shroud](../dm1/tripo-creature-import.md#ghost-id-8)
keeps the two eye shells and gives each hand four fine hooks. G607
occupies columns 1–60 of the 64-column frame. G608 uses the full width.
The hooked fingers now follow separate curves on each side. The
middle pair on the viewer's right bends inward, and the fingers
thicken through the turn before narrowing to the tips. The two
outer fingers meet the shoulder arcs at rest. The Tripo eyes and
the drifting tail are unchanged.

At four times the original resolution, dividing the number of mesh
samples by 16 gives a D1 resting area of 367 pixels against 388 in the
original. The strike covers 480 against 502. Before the finger changes
the corresponding areas were 390 and 466.

| Intersection over union | D1 | D2 | D3 |
| --- | ---: | ---: | ---: |
| G607 and derivatives, previous | 33.9% | 24.4% | 18.5% |
| G607 and derivatives, revised | 44.1% | 30.8% | 23.6% |
| G608 and derivatives, previous | 32.3% | 27.1% | 21.9% |
| G608 and derivatives, revised | 32.9% | 28.9% | 23.6% |

The table uses the unreflected views. The fine outlines still miss
individual dots, particularly at D3. CPU and OpenGL material masks
agreed exactly in all twelve controlled map 3 views.

From the D1 entry square, ordinary host idle ticks selected G608
at +3, reflected it at +5, changed it back at +6 and restored G607
at +10. On [map 7](../dm1/modern_general_static_ownership.md#two-ghosts-at-portal-93)
the member on portal 93 strikes during four sampled frames. The
39 original pixels behind the nearer wall stay hidden. No retail
strike or independent retail turn timing was measured.

## Centred Black Flame projection

Map 12 GROUP 129 occupies (14,3). I34E G0219 line 1668 assigns
coordinate set 1. DUNGEON.C line 699 supplies flags `0x0225`.
F0115 lines 5321–5344 and 5529–5533 select G617 or G618 from the
ACTIVE attack bit. Both images reflect with bit 6. Neither has a
side or rear image. The cell 4 bottoms are inclusive at full-page
rows 152, 122 and 106.

Repeat the illuminated DOSBox-X comparison above with map 12 in
slot 0 and GROUP 129 facing north. Face north in column 14. The D1
diagnostic copy had MD5 `a4a97791c361176fee4ec94a1cdeff82`. Both
orientations at each distance matched every opaque source sample
without translation. The frame numbers are local to each capture.

| Camera | Resting image and origin | Size | Opaque pixels | Retail frame, ordinary / reflected |
| --- | --- | --- | --- | --- |
| (14,4,N) | G617 at 80,73 | 64×80 | 2,023 | 13 / 15 |
| (14,5,N) | G827 at 91,71 | 42×52 | 861 | 13 / 14 |
| (14,6,N) | G826 at 98,72 | 28×35 | 395 | 14 / 15 |

The old centred G617 was one row high. The previous D2 image had
53 rows and 899 opaque samples. Even after translation 210 differed
from the ordinary retail frame. F0129 sampling of the native image
restores the original D2 and D3 masks. Side lanes retain their
existing projection.

After controlled host entry with TIGGY at (14,4,N), four idle
ticks reflected G617 and eight selected G618 with no global attack
cue. The attack starts at row 54. Its D2 and D3 images, G829 and
G828, start at rows 58 and 64. No retail attack was captured.

Modern keeps the indexed image on this pressure plate. The D1
plate retains 434 F0108 samples at rest and 320 or 316 during the
strike, depending on reflection. A trial mesh extended below the
near edge of the plate. A safe replacement needs to preserve the
overlap in both directions. The tests check final plate and creature
writers separately for all twelve poses.

## Regression scope

`test_dm1_v1_creature_render_pc34_compat_integration` checks both
profiles for every side-bearing species, four camera directions,
D1–D3 and both attack requests. The real-media progressive Ruster
test compares Original and Modern indexed viewports, the projected
writer mask and a row-major FNV-1a digest of opaque RGB in the dark
scene. It also checks a stale ACTIVE record, controlled shifts and
every bright G601 fork coordinate. All 13 tested Modern poses
including one attack had identical CPU and OpenGL material masks.
The profile mesh covered 56% of the union with its D1 bitmap, 64%
at D2 and 65% at D3, rounded to the nearest percent.

Focused CPU and OpenGL runs also cover the G614 torch sidestep,
G820/G821 Mummy trio, G821 portal, map 11 Oitu overlap and G648.
Both map 11 views leave six G654 texels behind the flask. The
[ultrawide tests](../dm1/DM1_MODERN_ULTRAWIDE.md#ruster-turns-in-the-side-bands)
verify both Ruster and Demon orientations against walls. The retail
comparisons cover the centred Ruster, the visible Pain Rat poses
and the illuminated Stone Golem, Skeleton, Animated Armour and Trolin
views above, plus the Water Elemental pool and resting Rockpile, Ghost
and Black Flame. The ultrawide extensions are host-only.

## Centred Lord Chaos projection

The controlled native check uses the English PC 3.4 archive and the
original map 12 group 0x105f at (15,0). Face north from (15,1),
(15,2) and (15,3). Set the individual attack and reflection bits in
turn, then hold the attack bit through the profiles and rear. The
global cue deliberately disagrees with the individual attack.

I34E DUNVIEW.C G0219:1698 selects coordinate set 1. F0115:5242,
5321–5344,5529–5533,5616–5627 and COORD.C F0635:2355–2358 give
the facing, reflection and inclusive bottom. The last occupied
rectangle rows are 152, 122 and 106 in the 320×200 frame.
The test independently samples the mounted G661–664 bitmaps with
the half-step rule in BLTSHRNK.C F0129:1136–1145 and checks each
projected texel against the indexed image and ownership mask.

The table gives silhouette intersection over union in percent at
896×544. Both measurements use the corrected indexed projection.
Only the ceiling fit and profile width change between columns.
The cast row uses the unreflected hand.

| View | D2 before | D2 after | D3 before | D3 after |
| --- | ---: | ---: | ---: | ---: |
| Front | 85.5 | 85.5 | 82.0 | 87.0 |
| Cast | 83.4 | 83.4 | 79.3 | 83.8 |
| Either profile | 74.6 | 78.7 | 74.1 | 78.4 |
| Rear | 85.8 | 85.8 | 79.9 | 84.4 |

The first D3 front sample moved from row 144 to 130 in the 4×
viewport, against source row 128. The CPU and OpenGL checks require
crown coverage within the first two source rows. The model and its
Bob source are unchanged. The comparison covers controlled host
draws without a projectile. Retail timing and a natural turn into
a cast remain unverified.

## Red Dragon anatomy and palette

The [editable model](../../assets-v2/creatures/modern3d/bob/24-red-dragon.pipe)
keeps the jaw and tongue together as the lowered snout opens. The
forefeet brace closer to the body and the taller hocks support a
longer, tapered loop behind the back. The rear surface of the loop
carries the bright band visible at the top of G667.

The [map 13 test](../../tests/test_m11_dm1_modern_progressive_real.c)
counts source indices before host conversion and checks both active
palette replacements at all six light levels. The map permits only
type 24. G0219 gives 0xCB. F0093 and F8160 select sets 10 and 11.
At LIGHT0 the RGB6 entries for 8, 9 and 10 are (63,0,0), (32,0,0)
and (24,0,0). At LIGHT5 both replacement slots are black.
These palette checks are separate from the D1 indexed host draw,
which substitutes indices 1 and 14 for 9 and 10 in its shrink table.

The D1 comparison looks south from (24,8). It measures silhouette
intersection over union against the indexed writer mask at 896×544,
including the original dark floor shadow. Both profiles agree.

| Pose | Index 8 | Index 9 | Index 10 | Before | After |
| --- | ---: | ---: | ---: | ---: | ---: |
| G665 guard | 386 | 3,481 | 1,990 | 68.84% | 69.55% |
| G666 profile | 900 | 5,169 | 2,318 | 63.72% | 64.53% |
| G667 rear | 980 | 4,253 | 1,616 | 76.23% | 79.46% |
| G668 strike | 399 | 2,532 | 2,099 | 72.62% | 72.66% |

The table above predates the [neck and jaw rig](../dm1/modern-creature-motion.md).
With the runtime joints enabled the same moving poses measured
69.56%, 64.31%, 79.46% and 73.10% respectively. Both eastward D1
profiles measured 64.31%. D2 measured 62.37–62.48% and D3 measured
61.30–61.43%. CPU and OpenGL material masks matched on all 11 cases.

Before the rig, CPU and OpenGL material masks agreed in all five D1 cases
and both eastward D1 and D2 pairs. One D3 profile differed at a single
sample. The other D3 profile matched.

The G668 tongue ridges taper slightly further apart at the tip.
The [render test](../../tests/test_dm1_modern_creature_render.c)
sums linear RGB over three 4×9 patches between the lower fangs.
The left and right ridges reached 1.33 and 1.19 times the groove
brightness on CPU and 1.31 and 1.18 on OpenGL before the rig.
With breathing enabled those ratios were 1.57 and 1.18 on CPU and
1.53 and 1.17 on OpenGL.

The source poses also guided the fit. Depth, the swing between poses,
scale roughness and reflection remain interpretations. The masks cannot
establish photorealism. The live fireball tick checks the projectile
overlay separately.

## Dragon profiles from the west

The controlled PC 3.4 host check keeps map 13 group 0x1061 at (24,9)
and faces east from (23,9), (22,9) and (21,9). Both north and south
profiles are tested. The corridor at (24,7) contains a type 3 sensor
followed by a type 8 sensor. Neither specifies a floor ornament.
DUNVIEW.C F0128:8491–8542 visits D3L2, where F0676:6284 calls
F0108. Line 3959 skips the empty ordinal. The renderer checks the
sensor chain, footprint state and final floor marks before admitting
the 3D profile.

| Depth | Host bitmap | Silhouette overlap | Preserved indexed pixels |
| --- | --- | ---: | --- |
| D1 | G666 | 64.53% | No overlays |
| D2 | G925 | 62.42–62.51% | G297 wall ornament, 57 |
| D3 | G924 | 61.24–61.37% | G297, 23 plus G503, 8 and G560, 23 |

Overlap is intersection over union between the projected mesh and
the host's indexed ownership mask at 896×544. The two floor items
draw after G924. The test compares every 4×4 block belonging to a
surviving wall or item sample with the indexed palette on CPU and
OpenGL. These are native host comparisons using the original archive.
A retail VGA comparison and a natural encounter remain open.
