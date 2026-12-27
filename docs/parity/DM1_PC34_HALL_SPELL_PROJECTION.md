# PC34 spell projection in CHANI's corridor

DOSBox-X and the M11 Original projectile draw agreed on all visible
coordinates and RGB values in **38 matched Hall frames**. These compare
G482 fireball and G483 harm non-material using a champion's spell.
ReDMCSB DUNGEON.C F0142 lines 1178–1201 and DUNVIEW.C F0115 lines
5668–5721 select the same aspects and C2900 projection for the
[Vexirk casts](../dm1/modern_progressive_creature_ownership.md#centred-spell-projectiles).
The captured shooter, world, direction of travel and timing differ from
that map 8 encounter. No corresponding DOSBox-X save or continuous
retail route to the map 8 fight was available. This comparison cannot
establish retail Vexirk combat, occlusion, RNG or animation parity.

## Retail route

1. Run the unmodified PC34 English retail release under DOSBox-X
   2026.08.02 (SDL2) using `DM -vv -sn -pm`. The reference run used a
   fresh private installation, SVGA Paradise, 386, normal core, 3000 fixed
   cycles, no menu, 640×400 surface output, no aspect correction and a
   private Xvfb screen. The installed and private game trees compared
   byte-for-byte equal at the start and end. The MD5 values for
   DUNGEON.DAT and GRAPHICS.DAT were `766450c940651fc021c92fe5d0d0b3a6`
   and `fa6b1aa29e191418713bf2cda93d962e`.
2. Enter the Hall. Use the movement arrows for five steps forward, three
   strafes left, five steps back, two strafes left, one step forward,
   two strafes left, one step forward, five strafes left, one step back,
   one strafe left and two right turns. Click CHANI at (112,83), resurrect
   at (130,115), then turn right twice. All coordinates here refer to
   the 320×200 source. M11 reports map 0 (14,3,S). The DOS executable
   supplied no coordinate or tick receipt.
3. For Lo Des Ew click (236,52), (292,52), (250,52). For Lo Ful Ir
   click (236,52), (278,52), (278,52). Cast at (250,68). Allow 12 or
   13 mana respectively. Start a fresh Hall run or open CHANI's inventory
   at (52,14), click sleep at (201,40), wait until the blue mana bar
   is nearly full and wake at (109,99) before repeating. The DOS run
   included rest between shots. An incomplete rune string did not
   launch a projectile and was excluded.
4. For a right-lane shot, press the left strafe arrow (246,157)
   immediately after casting. The reference mouse sequence held Cast
   for 70 ms, released, moved to the arrow, waited 50 ms and held the
   arrow for 120 ms. M11 reports (15,3,S). Return with one right strafe
   before another launch.
5. To test the outer cells, return to (14,3,S) and move CHANI before
   casting. In the DOS game click her top-left icon at (290,6), then
   click the top-right slot at (311,6). Confirm the icon stays in the
   right slot when the mouse leaves. A single drag left her in the
   original slot in the DOS run. M11 uses a press, move and release
   between the same icons and confirms her new cell. Wait for the
   movement queue to clear. Capture each spell both while stationary
   and with a left strafe.
6. Keep the pointer outside the viewport. Capture lossless 640×400
   frames for 3.5 seconds beginning before Cast. The reference loop
   sampled the X11 window about every 15 ms. Stable spell frames lasted
   around 210 ms. Discard partial repaints on the strafe. Compare against
   a clean view at the same camera, before launch for centred shots and
   after the shot disappears for right-lane shots.

## Measurements

`python3 tools/dm1_measure_pc34_spell.py clean.png first.png second.png`
requires Pillow. The tool samples the upper-left pixel of each 2×2 block
in the source viewport x=0..223, y=33..168. It reports changed pixels,
inclusive bounds and a 32-bit FNV-1a checksum over row-major changed
(x,y,R,G,B) bytes. Use separate clean views for each camera. Captures,
private installations and raw RGBA copies stay outside Git.

The matching rows below had zero differing mask or RGB pixels when
comparing the complete DOS viewport delta to the M11 projected RGBA
at its actual destination. No translation or resizing was applied.
`m11_dm1_pc34_mirror_skills_equipment_real` repeats the native Hall
route with a fresh champion per cast and checks all 38 counts
and checksums against the draw receipts. For each opaque sample it also
verifies the final indexed framebuffer colour through VGA bank 16.
For a centred shot, draw immediately after Cast to check D0C. For
the side shots the strafe advances the first update to D1R. Each
subsequent sample follows one more idle update. The two front
formation slots give 24 visible centred samples and 14 right-lane
samples. The first 18 measurements below came from D1 and D2. The
additional rows include the first and final visible half-cells and
the entire centred flight from the right formation slot.

| Spell | Lane | DOS bounds | Pixels | FNV-1a | M11 |
|---|---|---|---:|---|---|
| G483 | D1C | (73,80)–(75,80) | 3 | 65a2ac43 | Match |
| G483 | D1C | (81,80)–(83,80) | 3 | 0d7f3dc2 | Match |
| G483 | D2C | (86,80)–(88,80) | 3 | ed50773b | Match |
| G483 | D2C | (91,80)–(92,80) | 2 | e55f38c6 | Match |
| G482 | D1C | (71,73)–(80,80) | 58 | 5d7cfaa2 | Match |
| G482 | D1C | (79,75)–(85,80) | 30 | a47f10f1 | Match |
| G482 | D2C | (85,76)–(90,80) | 21 | 34bc385b | Match |
| G482 | D2C | (89,77)–(93,80) | 16 | 955c9b6a | Match |
| G483 | D1R | (217,80)–(219,80) | 3 | 38bb53d3 | Match |
| G483 | D1R | (195,80)–(197,80) | 3 | b5f6a7d0 | Match |
| G482 | D1R | (215,73)–(223,80) | 57 | c712bfe1 | Match |
| G482 | D1R | (193,75)–(199,80) | 30 | 86803aa1 | Match |
| G483 | D2R | (181,80)–(183,80) | 3 | a40e980e | Match |
| G483 | D2R | (170,80)–(171,80) | 2 | f85e52ce | Match |
| G482 | D2R | (180,76)–(185,80) | 21 | e17d72d8 | Match |
| G482 | D2R | (168,77)–(172,80) | 16 | 40ce4c4e | Match |
| G483 | D2R outer | (217,80)–(218,80) | 2 | 20b9f246 | Match |
| G482 | D2R outer | (215,77)–(219,80) | 16 | 48bccec6 | Match |
| G483 | D0C | (63,79)–(66,80) | 7 | 4a0ebee7 | Match |
| G483 | D3C | (94,80)–(95,80) | 2 | 4788aafe | Match |
| G482 | D0C | (60,71)–(71,80) | 87 | 3304e3f5 | Match |
| G482 | D3C | (93,78)–(96,80) | 9 | 571a7b4f | Match |
| G483 | D0C right slot | (155,79)–(158,80) | 7 | 71d6f90b | Match |
| G483 | D1C right slot | (145,80)–(147,80) | 3 | 5063653b | Match |
| G483 | D1C right slot | (138,80)–(140,80) | 3 | 97a125f7 | Match |
| G483 | D2C right slot | (134,80)–(136,80) | 3 | eaefa52b | Match |
| G483 | D2C right slot | (131,79)–(132,79) | 2 | e9ff45dc | Match |
| G483 | D3C right slot | (128,80)–(129,80) | 2 | daf04c96 | Match |
| G482 | D0C right slot | (152,71)–(163,80) | 87 | 2312ff89 | Match |
| G482 | D1C right slot | (143,73)–(152,80) | 58 | d9969ba2 | Match |
| G482 | D1C right slot | (136,75)–(142,80) | 30 | a77e1d3f | Match |
| G482 | D2C right slot | (133,76)–(138,80) | 21 | b7af278b | Match |
| G482 | D2C right slot | (129,76)–(133,79) | 16 | 2c513b6a | Match |
| G482 | D3C right slot | (127,78)–(130,80) | 9 | 377fc341 | Match |
| G483 | D3R | (161,80)–(162,80) | 2 | b630eb76 | Match |
| G482 | D3R | (160,78)–(163,80) | 9 | 8d126458 | Match |
| G483 | D3R outer | (199,80)–(200,80) | 2 | 544dbc66 | Match |
| G482 | D3R outer | (198,78)–(201,80) | 9 | fc74424e | Match |

## Right-edge correction

At 8413f006eac the G482 right-edge control produced no M11 projectile
receipts. The live spell gate admitted only G483 in D1R. DUNVIEW.C
line 7691 dispatches the same two cells for both spell aspects.
F0115 lines 5668–5686 select the C2900 zone by row and cell before
selecting the graphic. With the aspect restriction removed, the first
fireball at (215,73) is clipped from 10×8 to 9×8 at column 223, losing
one opaque pixel. The next 7×6 projection fits within the viewport.
Both now match the corresponding DOS frames exactly.

## Second square on the right

At a094f8510d0 the shot disappeared after D1R. DUNVIEW.C lines
372–373 and 4807 give D2R depth 2 and row 7. Lines 7211 and 7224
pass order 0x4312 to F0115, visiting all four cells. From the left
formation slot, C2931 then C2928 use the D2 scales and palette.
After the right-slot move (IO.C F0070 line 2353), the shot crosses
the other side of the same squares. D1R skips cells 2 and 1.
The next D2R cell, C2930, centres at x=236. Even the larger G482
bitmap at 32×28 and maximum G0215[3] scale 18 projects only 18 pixels
wide, starting at x=227. Filtering that fully clipped cell before
drawing avoids flagging a false projectile overflow. The fourth update
reaches C2929 at x=218 and produces the outer rows in the table.

In both right-slot DOS casts the viewport after the strafe was
unchanged for about 600 ms before C2929 appeared. This was a continuous
capture with no internal tick counter. The M11 test checks the live
projectile, square and cell on each of three hidden updates per spell,
with zero draws and zero overflow, then verifies the visible fourth
update. The six new D2R comparisons cover the indexed host. The
progressive renderer still requires separate evidence for a D2R
shot sharing a view with creatures.

## First and final half-cells

F0115 lines 5668–5686 exclude D0 cells 2 and 3, D3 cells 0 and 1
and any square without a G2028 row. The launch uses C2944/C2945
in row 11. At D3, C2902/C2903 and C2910/C2911 use rows 0 and 2.
Scale indices 0 and 5 give scales 12 and 4 for these low-energy
spells. DUNVIEW.C line 5863 and STARTUP2.C lines 827–830 map index
5 to G0214, the same palette as index 4. The right-slot casts also
confirmed that C2921 ends at screen y=79, one row higher than C2920.

To keep the projectile live past the final visible half-cell, walk one
step forward from CHANI's corridor, with her in the front-right slot.
Cast Lo Des Ew and back up while it is in flight. The DOS reference
pressed Back about 520 ms after pressing Cast. The first stable
frames after movement showed the two C2921 samples, then the two
C2902 samples. The next frame was identical to the empty corridor
before a separate impact effect. In M11, idle once after Cast, then
step back. The two projected frames match the same DOS checksums.
One idle update later slot 0 still owns a live projectile in (14,6),
absolute cell 3, relative cell 1. M11 reports zero projectile draws
and no overflow. The DOS capture has no internal C14 telemetry.

## Forward movement after a spell

Use the front-right slot at (14,3,S) and cast Lo Des Ew. Press the
forward arrow (275,134) immediately after Cast. The DOS capture used
the same mouse timing as the left strafe. Before advancing, the game
showed the first four stationary samples in the right-slot G483 series,
ending at (134,80)–(136,80). After the step the first stable shot was
back at (138,80)–(140,80) in the new view. Elapsed time from the first
spell display to the start of the view change was about 750 ms. These
are observed pixels and timing, not a DOS game-clock readout.

CHAMPION.C F0326 lines 2065–2069 sets G0311 to four and G0312 to the
launch direction. GAMELOOP.C lines 150–155 spends one tick before
opening the next input phase. COMMAND.C F0380 lines 2096–2106 keeps a
movement command in the queue while it points in the locked direction.
CLIKMENU.C F0366 lines 345–346 clears G0311 on a successful step in
another direction.

At 8c116c6b7d9 the world had three ticks remaining after the cast, but
the M11 input queue read zero. Both keyboard and pointer input advanced
immediately. The English PC34 spell path now copies the world lock
before the cast tick ends. The Hall test checks three elapsed waits,
repeated host polls with no time advance and exactly one forward step
when the lock expires. The last stationary and first moved shots match
the DOS checksums above. Both input types passed in Original and Modern.
The strafe control still moves immediately and clears both copies.

The separate paid-projectile test covers synthetic compact and native
timelines, including a full projectile pool where the cast consumes
mana without launching a projectile. Its unknown-edition control retains
the independent legacy counters.

## Forward movement after a throw

In the same Hall at (14,3,S) leave CHANI in the original front-left
position. Open inventory (54,14), take the silk shirt (42,87) and
close inventory (54,14). Throw through the right side (142,70), then
press forward (275,134) immediately. In DOSBox-X the throw button was
held for 70 ms. The next press followed about 50 ms after release.
Four successive stationary shirt views preceded the step. The first
stationary view appeared about 750 ms before the view began changing.
These times are capture observations. The delay in ticks comes from
the source.

CLIKVIEW.C F0375 lines 243–285 ends the input wait when F0329 accepts
the throw. CHAMPION.C F0328 lines 2189–2193 sets G0311 to four and
G0312 to the party direction after F0212. The throw side selects the
flight cell and does not change G0312. MENU.C F0407 line 1615 uses the
same F0328 path for the Throw action.

At de1b0598f20 the shirt left the leader hand and the world stored
three ticks south. The input queue had no delay and advanced to
(14,4) on the first input. The public Hall regression checks that
Thing 0x9827 instead reaches (14,5) after three idle ticks while a
single forward command waits at (14,3). The next poll moves once.
It checks both keyboard and pointer in Original and Modern.
The synthetic F0165 test also checks the action hand and the full
projectile pool case where F0212 drops the object.

## Silk shirt projection

Repeat the right throw above. For a second run use (80,60) to throw
left and leave the party stationary. These are the two front cells of
the centre corridor. On each run, capture an empty view with the shirt
on the pointer outside the dungeon, then measure each stable flight
frame with `tools/dm1_measure_pc34_spell.py`.

DUNVIEW.C F0115 lines 5896–5900 sends an ordinary object to the G0209
path with a C2900 anchor. Lines 5005–5040 use the original bitmap at
D0 and G2030 at greater physical depth. Each half-cell has its own
scale. STARTUP2.C lines 781–783 binds the corresponding G2031 palette.
The prior M11 path projected the first three frames at 54×13 with
edge sampling. It now shares F0675 centred sampling with spells.

| Position | Size | Scale | Opaque | Changed | Left FNV | Right FNV |
|---|---|---|---|---|---|---|
| D0C | 64×16 | 32 | 638 | 613 | c96920cf | 4ff26a3b |
| D1C near | 54×13 | 27 | 441 | 420 | bc5e3d76 | 466e6ec6 |
| D1C far | 42×10 | 21 | 267 | 254 | fb04a19c | 2eaa7172 |
| D2C near | 36×9 | 18 | 202 | 194 | 88d31626 | e6de6546 |
| D2C far | 28×7 | 14 | 123 | 109 | 87973f95 | b3b3d092 |
| D3C near | 24×6 | 12 | 92 | 81 | 541e6aee | f1f54908 |

All twelve visible deltas matched in position and RGB. Opaque counts
come from M11. Black folds over the black corridor are indistinguishable
from the background in DOSBox-X. A separate local comparison composited
the projected RGBA over the clean DOS viewport and found no differing
pixels in any of the twelve views. The left D3C sample comes from the
third throw in the timing check below. The right D2C far and D3C
samples come from the stationary throw described next.

The first-monster test also checks G523 at map 1 (6,0,S). It waits
for tick 447 with ordinary idle ticks if the first hit landed earlier.
At ticks 448 and 449 the Original and Modern diagnostic masks agree
on 638 and 441 source pixels. The two-times CPU and GL probes agreed
on 2,552 and 1,764 pixels with zero material mismatches. The 1280×800
host kept the full HUD unchanged. F0115 line 4923 hides Thing 0xdc1d
in relative cell 1 at D3C. The check confirms the item remains on
(6,3) and never appears in the draw. This map 1 test uses original
media in M11. The retail DOS captures are from the Hall only.

## Silk shirt seen from the adjacent corridor

With CHANI in the front left at (14,3,S), throw right at (142,70)
and remain still. The fifth right throw after repeated pickups in
one DOSBox-X session reached D3C. The bracketing snapshots showed
G0349 changing from 4fe388f2 to d4c73897. The three draws were
14, 14 and 24. M11 launched at energy 46. The earlier attempts
stopped at D2C. Captures used the same private retail installation
and 640 × 400 Xvfb setup as the rune shots.

For a separate comparison strafe left to (15,3,S) and take a clean
capture, then return to (14,3,S). Throw through the left cell (80,60)
or the right cell (142,70) and immediately strafe left. The longest
inner throw used a 110 ms press, an 85 ms gap and a 165 ms press on
the arrow at (246,157). The outer throw used 70, 50 and 120 ms.
Use the same empty side view for both. The table gives the clipped
M11 image and the DOSBox-X RGB changes against that view. Each row
matched after composing the indexed source image over the clean capture.

| Throw | Lane | Origin | Size | Scale | Opaque | Changed | FNV |
|---|---|---|---|---:|---:|---:|---|
| Left | D1R near | (193,68) | 31×13 | 27 | 290 | 281 | 04777c3d |
| Left | D1R far | (176,71) | 42×10 | 21 | 267 | 254 | 0d02836c |
| Left | D2R near | (165,72) | 36×9 | 18 | 202 | 194 | 5b9401e8 |
| Left | D2R far | (157,74) | 28×7 | 14 | 123 | 109 | c6bdc0c2 |
| Left | D3R near | (150,75) | 24×6 | 12 | 92 | 81 | e6e22137 |
| Right | D2R near | (218,72) | 6×9 | 18 | 23 | 22 | 1bdd1e38 |
| Right | D2R far | (204,74) | 20×7 | 14 | 102 | 89 | 3912fa76 |
| Right | D3R near | (188,75) | 24×6 | 12 | 92 | 81 | 2a7ec3d5 |

DUNVIEW.C line 7691 excludes the outer D1R cells. The outer throw
showed an unchanged viewport after moving until D2R. C2930 centres
at x=236. At scale 18 the 64-pixel shirt starts at x=218 and six
columns are visible. A G482 fireball in that cell is entirely clipped.
M11 previously used compatibility scaling and reported x=222 with an
unclipped width of 28. The English PC34 path now uses G2027 physical
depth for G523 while retaining the right-lane C2900 row from G2028.

The Hall regression fixes the recorded stationary seed for all three
throws to reach the last visible half-cell. It verifies live C14 cells,
both hidden updates, opaque counts, positions and RGB in Original and
Modern indexed draws. This isolates projection. The DOS side throws
had independent random states. The progressive scene display is a
separate check.

## Modern shirt visibility

At 46b2689bdd5 the indexed G523 shirt matched the retail captures.
The progressive scene still treated it as a lighting sample for the
underlying room. An offscreen CPU and OpenGL check found that only
three of 4,640 pixels in the D1R near shirt matched its original colour.

The PC34 F0115 raster now marks the actual opaque G523 writes on the
progressive overlay page. Later native wall and fitting draws remove
the marks in source order. The strict static page is unchanged. For a
single recorded throw over static surfaces with a valid C14 and matching
camera and tick, EPX omits these samples from edge smoothing. The final
colour on the fallback path comes from the current indexed frame.
No cached sprite is painted over the wall.

Before enabling the mesh, fifteen distinct positions covered 57,472
opaque output samples per backend on a 1280 × 800 canvas. Every 4 × 4
block matched its current PC34 source colour on CPU and OpenGL. The
committed regression walks to CHANI, checks 638 writes at launch and
23 after stepping left, then switches to a controlled camera at
(12,4,E) on the same live throw. The wall there hides 38 of 202 samples
and then all 23. Every hidden output block matched a pre-throw view
of the wall byte for byte. A stale camera or invalid C14 slot rejected
the exact writer mask.

The controlled camera checks native draw order in M11. It is separate
from the DOSBox-X corridor captures. The source fallback keeps the
shirt visible without admitting a 3D model.

## Silk Shirt in flight

ReDMCSB DUNVIEW.C F0115 lines 5896–5900 return object projectiles to
the front object raster. G2028 selects the C2900 row. G2027 and the
relative half-cell determine the scale. DUNGEON.C G0237 row 79
(line 160) selects the Silk Shirt, armour subtype 10 and icon 70.
Rows 74 and 76 also use G523 but represent different robes. A
controlled Hall throw of robe 0x5808 retained the original sprite
at all five visible positions. Its existing mesh showed 56–59%
coverage at the shirt pose and did not match the G523 trim.

Modern uses the folded Bob Silk Shirt only for one unobstructed
champion throw in the centre or right lane, moving along the viewing
direction.
The projection uses the actual F0115 rectangle, the existing
55-degree display tilt and 53% of the projected height. This pose
was fitted to the visible sprite. The original does not specify a
3D angle. The projectile has no floor pickup zone or contact shadow.

The single-throw writer page now contains the pre-blit surface and
its four-bit palette index. Each mesh sample requires a final opaque
write. The old silhouette exposes the restored room between folds.
A mismatched subtype, incomplete silhouette or changed indexed colour
keeps the original art. A cut at the viewport edge is handled
separately from occlusion by a nearer wall.

For the comparison, start at CHANI's mirror (14,3,N), resurrect her
and face south. Lift the shirt, set the recorded seed 0x4fe388f2
and throw left or right as in the Hall control. Draw at launch and
once per idle tick for five more ticks. The comparison used controlled
mirror approaches. The committed test walks to the mirror by input.
At 1280 × 800 the offscreen CPU and OpenGL material masks agreed on
every sample in both throws. All 3,526 packed backdrop samples matched
the original view without the projectile.

| Position | Native opaque pixels | Left 4× mesh samples | Right 4× mesh samples |
| --- | ---: | ---: | ---: |
| D0C | 638 | 9,478 | 9,733 |
| D1C near | 441 | 6,666 | 6,794 |
| D1C far | 267 | 4,052 | 4,102 |
| D2C near | 202 | 3,049 | 3,099 |
| D2C far | 123 | 1,850 | 1,875 |
| D3C near | 92 | 1,392 | 1,407 |

Two local warm loops of 2,048 D0C iterations at `-O1` measured
25–26 microseconds for the writer page, authenticated binding and
backdrop preparation together, including 7–8 microseconds for backdrop
preparation alone. These exclude rendering and presentation. DOSBox-X
verifies the indexed projection. It does not render this Modern model.

### Right edge and wall occlusion

The [eight right-lane projections](#silk-shirt-seen-from-the-adjacent-corridor)
matched the original DOSBox-X captures again after applying each
F0115 cutout to the empty side view. No viewport pixels differed.
The progressive test walks left to (15,3,S) for that reference,
returns to (14,3,S), then throws and strafes. The two outer D1R
half-cells have no draw, in agreement with DUNVIEW.C line 7691.

C2900 positions the full image before F0791 clips it. The 3D shirt
keeps its full projected width and centre, even when only six columns
remain visible at the right edge. Each clipped texture is bounded by
the viewport. The mesh remains inside the final opaque writer mask.
The 1,191 visible source pixels had the same pre-blit owner and colour
as the empty side view. At 4× both CPU and OpenGL covered 18,450 of
19,056 output samples with the folded shirt. The remaining samples
showed the room between the folds. No mesh samples escaped the mask.

| Throw | Lane | Full width | Visible width | CPU and GL mesh samples |
| --- | --- | ---: | ---: | ---: |
| Left | D1R near | 54 | 31 | 4,513 |
| Left | D1R far | 42 | 42 | 4,144 |
| Left | D2R near | 36 | 36 | 3,140 |
| Left | D2R far | 28 | 28 | 1,894 |
| Left | D3R near | 24 | 24 | 1,416 |
| Right | D2R near | 36 | 6 | 338 |
| Right | D2R far | 28 | 20 | 1,577 |
| Right | D3R near | 24 | 24 | 1,428 |

In a separate diagnostic at (12,4,E), forcing a partial mesh into
the 164 surviving pixels left 38 pixels behind the foreground wall.
The material masks did not cross the wall, but bloom changed three
of the 152 four-sample wall rows on both backends. Disabling depth of
field left all three differences. Disabling bloom removed them.
The production path therefore retains the original 164 visible pixels
and leaves all 38 hidden pixels unchanged. The next 23-pixel cutout
is fully hidden. Neither lighting effect was changed.

## Matched throw timing

The first left throw in DOSBox-X landed after D2C. M11 reached D3C.
That DOS run had no recorded random state. Three more left throws in
one retail session reproduced both outcomes. M11 matched each throw
when given the corresponding random state immediately before launch.

Keep CHANI in the front left at (14,3,S). Lift the shirt at (54,14),
(42,87), (54,14) and throw at (80,60). After it lands, step forward
once, click (70,140), step back and throw again. After the second
landing, step forward twice, click (62,155), back up twice and throw
again. These pickup coordinates depend on the preceding landing.
The DOS session also had an unsuccessful pickup and return to the
start before the second retrieval. M11 uses the successful inputs.

| Throw | G0349 before → after | Draws | Launch energy | Final energy / attack | Updates | Landing |
|---|---|---|---|---|---|---|
| 1 | 702a9546 → 678f28fb | 1, 2, 8 | 25 | 5 / 20 | 4 | (14,5) cell 1 |
| 2 | a128c16d → 5703cd4e | 14, 7, 13 | 39 | 9 / 10 | 5 | (14,5) cell 2 |
| 3 | 3c8749fc → ff3de929 | 9, 14, 9 | 43 | 3 / 0 | 6 | (14,6) cell 1 |

STARTUP1.C line 373 seeds G0349 from the clock. BASE.C F0027 lines
1688–1695 advance it as `(seed * 0xbb40e62d + 11) mod 2^32`. The
three draws use bits above the low byte and masks 15, 15 and 31
(DEFS.H line 2 and CHAMPION.C F0312 line 1260, F0328 lines 2158
and 2182–2189). All three throws start with attack 40 and step
energy 10. PROJEXPL.C F0219 lines 688–715 moves C48 once for free.
Each C49 then retires the projectile if its energy is at most 10.
Otherwise it spends 10 energy and attack and advances half a square.

For this check DOSBox-X wrote rotating one-second snapshots with
`autosave=1 1-10` and `-savedir` outside the game tree. Read the
little-endian `Memory` entry in snapshots bracketing each launch.
In this session G0349 was the 32-bit value at 0x348a8 that advanced
by exactly three draws on all three launches. The eight-byte C14 at
0x8e260 gave Next, Slot, energy, attack and event index. The ten-byte
EVENT was at 0x898c2 plus ten times that index (DEFS.H lines 877–913
and 1529–1535). Launch 1 gave C14 `feff279819280100` and EVENT
`7c000000300000b86ea8`. C48 carried Thing 0xb800, X 14, Y 3, south
and step 10. Retirement left C14 `ffff279805140100`. The offsets
apply only to this session. Snapshots sampled launch and retirement.
Update counts use distinct flight images and the F0219 rule. DOSBox-X
did not provide a continuous tick trace.

The original-media mirror and equipment test replays the three throws
on the default queue and separately on an empty native PC34 event pool.
The test supplies each pre-launch seed and checks the post-launch state,
C14, half-cell motion, G523 masks and the exact floor Thing at retirement.
The native control also checks C48/C49 and their packed coordinates.
It does not load a retail save or synchronize the two game clocks.

## Floor after landing

The same three throws give separate floor controls after C14 retires.
Measure the last stable frame of each with the pointer outside the
viewport, against the same empty corridor used for the flight.
The checksums use the absolute coordinates and RGB of each changed
pixel in the 224×136 viewport.

| Landing | C2500 row | Origin | Size | Changed bounds, inclusive | Changed | FNV |
|---|---|---|---|---|---|---|
| D2C near | 5 | (69,111) | 36×9 | (69,111)–(103,119) | 197 | 7cc687b7 |
| D2C far | 5 | (81,104) | 28×7 | (81,104)–(107,110) | 119 | 66348d4e |
| D3C near | 0 | (85,97) | 24×6 | (86,97)–(107,102) | 85 | 6f03426b |

DUNVIEW.C F0115 lines 4826–4837 restarts the pile counter for each
cell. Odd absolute cells start at index 8. Lines 5075–5090 apply
G0217 and G0223 and advance the counter within the cell. On the first
landing the old square-wide index selected X shift +1. The source index
8 selects −2. The far control lands in even cell 2 and keeps its
original +1. M11 now applies this rule to authenticated PC34 D2C and
D3C floor draws. The nearby pickup boxes and side lanes are unchanged.

The third landing exposed a different problem. At (14,6) the corridor
chain starts with text 0x0814 followed by shirt 0x5827. Text index 20
also matches mirror catalog ordinal 17, which had suppressed the
shirt as a champion possession. DUNGEON.C F0172 lines 2567–2613 and
2651–2682 handle portraits only on walls, including closed fake walls.
Corridor text is skipped before M550_FIRST_THING at line 2721. The
world candidate filter now follows this distinction for text lookup.
C127 controls still protect their payload. A separate synthetic test
holds one text and one weapon fixed across a wall, a closed fake wall,
an open fake wall and a corridor.

All three retail checksums match the Original and Modern indexed
draws with both event queues. In separate offscreen 1280×800 Modern
captures, CPU and OpenGL agreed on the 202, 123 and 92 source pixels
owned by the shirt, and on every RGB sample in their 4×4 output blocks.
These are the upscaled source images. The surrounding Hall records
still preclude a 3D item in this view. The camera, elapsed movement,
collision tests and underlying floor Things are unchanged.

## Limits

These tests do not establish left-lane, high-energy, explosion or
creature-cast edge parity. The Modern CPU/GL checks and the surrounding
wall, party, HUD and creature rendering are separate. The movement
change targets English PC34 rune spells and throws. Bows and magical item
actions require their own movement checks. Verify the left corridor and other object aspects against separate
retail throws.
