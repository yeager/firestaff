# PC34 spell projection in CHANI's corridor

DOSBox-X and the M11 Original projectile draw agreed on all visible
coordinates and RGB values in **eighteen matched Hall frames**. These compare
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
   movement queue to clear. Repeat the spell and left strafe.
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
route with a fresh champion per cast and checks all eighteen counts
and checksums against the draw receipts. For each opaque sample it also
verifies the final indexed framebuffer colour through VGA bank 16.
For D1R the strafe advances the first update. Otherwise use one idle
update after Cast. Each subsequent sample follows one more idle update.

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

## Remaining differences

DOS also showed a centred frame before D1C (7 and 87 changed pixels
for G483 and G482) and after D2C (2 and 9). After D2R the right-lane
changes continued for one frame (2 for G483 and 9 for G482) from each
formation slot. These observations remain outside the matching frames.
This check covers spell pixels only. The Modern CPU/GL checks and the
surrounding wall, party, HUD and creature rendering are separate.
