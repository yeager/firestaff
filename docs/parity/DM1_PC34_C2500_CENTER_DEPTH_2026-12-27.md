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

## Limits

This verifies the scale independently of the object origin. For comparison
only, shifting the M11 change mask down one pixel at D0, and left one
and down one elsewhere, gives identical D0 and D1 masks and RGB values
after clipping to the viewport. D2C still differs at six mask pixels.
The runtime does not apply these shifts. The English capture does not
establish independent I34M pixel parity or a complete campaign run.

The original-media regression walks to CHANI, uses her real sandals,
checks both D1 scale buckets against side poses, and checks D0 and D2.
The Modern regression also checks the scaled flask and food projections,
pickup hitboxes, shadow restoration, and floor ownership behind creatures.
The existing G555 metal greaves can still appear suspended near a wall.
Changing center scale alone cannot align both plates to the floor plane.

## Verification

The original-media mirror and equipment test passed after the change
and failed at near D1C/D1L when linked with the previous draw code.
The real F0115 apple capture, floor and alcove receipt, and floor-object
sensor tests also passed. Both 164-frame Modern CPU and OpenGL sweeps
passed with 91,859 source pixels, 54,072 EPX samples, 5 mesh frames,
and 19,344 mesh pixels. The two dropped flasks had 38 overlapping
source pixels including 4 shadow samples. The restored 4×4 floor block
at (154,136) had zero color difference on both backends.
