# PC34 Modern static source ownership

`FIRESTAFF_DM1_MODERN_GENERAL_STATIC_OWNERSHIP=1` opts the original PC34
viewport into a frame-local static owner page beyond the earlier named poses.
The page starts with F0098 floor and ceiling pixels and follows the actual
F0128/F0104 wall blits, including their source transparency and clipping.
The PC34 F0107/F0791 wall-ornament raster clears ownership at each opaque
pixel after source scaling, flip, palette mapping and transparent-color test.
Authenticated floor-item draw receipts clear static ownership for opaque item
pixels on any PC34 map. The original, narrower opt-in flag remains available.

This owner page covers static surfaces only. The copy call rejects overflowing
wall-sensor receipts and inscription draws without native inscription capture.
The ordinary sensor ornament pass has a precise mask. Native M648 glyphs
require the separate wall-inscription opt-in.
Creature, projectile and other dynamic material binding is a
separate renderer responsibility; this page does not claim their source pixels.
The separate wall-ornament opt-in binds source colors for bounded sensor and
inscription views without visible dynamic objects. See
`modern_wall_ornaments.md` for its limits.
Missing PC34 assets or unsupported editions leave the page unavailable.

A local original-media test boots the English DOS PC3.4 archive and uses two
public right turns. It checks wall, floor and ceiling classes on the first two
poses, a changed owner page after the first turn, and opaque ornament exclusion
in the third pose when an original wall-sensor draw appears. The existing authentic chest,
scroll and Green Gem test still passes with the new flag absent. This is
incremental static coverage, not full Modern visual parity.

## Source visibility and wall items

The Modern host now accepts corridor TextStrings without creating geometry.
ReDMCSB DUNGEON.C F0172/F0174 maps visible text to M648 on wall-like
squares. Corridor text remains available to the source message handling.
Wall inscriptions still require their source material receipt.

With the general static page and a complete same-pose F0107 receipt,
wall sensors absent from that receipt can be ignored by the geometric
prefilter. Wall items are similarly absent only when the frame-local
F0121/F0124 alcove material receipt is invalid. If an alcove item was
drawn, the existing conservative wall-item guard remains in effect.
The source renderer retains ownership of gameplay and the original frame.

The original-PC34 `FIRESTAFF_DM1_STATIC_VISIBILITY_PROBE=1` check
uses 25 controlled Hall poses with corridor text. The previous host admitted
0 and the updated host admitted 18. It individually unlinks and restores
289 wall items across the admitted poses, comparing all 64,000 indexed
pixels each time. It also checks the corridor text and rejects the scene
when source-surface ownership is disabled. Seven poses still fall back.
This is source-renderer evidence for the selected poses, with CPU Modern
presentation. General GPU coverage and public-route parity remain unverified.

### GPU presentation check

Add FIRESTAFF_DM1_STATIC_VISIBILITY_GPU_PROBE=1 to the visibility
probe to exercise the hidden GL presenter. Of the 18 admitted controlled
Hall poses, 17 presented on GPU. The remaining pose (6,14,N) kept the
CPU path because the closed source door at (5,9) blocks GPU admission.
All 18 matched CPU material IDs and HUD pixels. GPU versus CPU viewport
RGB mean absolute error ranged from 1.435 to 2.901/255 on the 17 GPU
frames. The fallback matched CPU RGBA exactly.

The first GPU frame also checks forced render and presenter failures against
the CPU frame, followed by two temporal resolves with a history cut and a
continuous frame. This offscreen check uses the local GL implementation.
It does not establish original-color parity, public-route reachability,
or performance on other GPUs.

## Distant floor and projected motion

ReDMCSB DUNVIEW.C F0098 starts the G78 floor on source viewport row
39. The Modern camera horizon is on row 68. Some rays hit a wall where
PC34 still owns a floor pixel. The CPU renderer now keeps the physical
hit height for motion vectors, matching OpenGL. Substituting floor
height during reprojection had made the motion blur smear stationary
floor pixels vertically. The same correction applies to ceiling hits.

G78 represents distant tones with a pattern of light and dark indices.
Modern reconstructs those tones in a working copy of the 224×136
luminance page before either renderer samples it. A nine-tap tent in
each direction stops at non-floor writers and any protected F0108
marks. Its contribution fades to zero by the projected D4 row. The
filter leaves the indexed frame and owner masks unchanged.

A controlled English PC34 view faces west on map 11 at (26,13).
Setting magical light to 99 selects LIGHT0 for the comparison. The
floor patch to the right of G580, x=64–79 and y=94–105 on the original
screen, contains 111 pixels of color 0, 17 of color 1 and 64 of color
12. On the 1280×800 Modern canvas, CPU and OpenGL previously differed
by an average of 19.56 RGB levels in this patch. Correct motion alone
reduced this to 0.08. With both changes the difference was 0.09, and
the mean absolute step between adjacent OpenGL rows fell from 10.1 to
1.3 levels. These figures describe a local offscreen comparison.

## Foreground G78 joints

ReDMCSB DUNVIEW.C F0098 (lines 2962–3000) and F0128 (lines
8333–8434) supply the floor and its alternating orientation. In
progressive PC34 views with floor set zero, Modern reconstructs the
cracks from this oriented G78 image after restoring admitted sprite
backgrounds. The built-in stone still supplies mineral grain, while
the original joints replace the generated block pattern.

The undimmed VGA palette gives the height differences for a Sobel
filter. The floor normal follows the camera heading. Tones below
LIGHT0 color 13 darken the recess, which keeps the cracks visible
when darker palettes collapse several grays to black. This relief
fades out between four and eight cells from the camera. A separate
three-by-three filter softens steps in the active luminance page.
A tap outside floor ownership or on a protected F0108 mark takes
the center value. Depth, motion, ownership and the indexed frame
stay unchanged. The relief is a shading approximation and does
not add geometry or change gameplay.

In the same controlled map 11 view the face at original screen
x=111–112, y=160–164 contains only colors 13 and 15. A generated
joint had darkened its center to a mean red channel of 152 against
176 on either side. The CPU and OpenGL captures now give 179 at
the center and 180 on the sides. The horizontal source crack at
y=158–159 still measures 151. Across all six light levels the
mean absolute CPU versus OpenGL difference in the lower 896×248
crop stayed below 0.72 RGB levels in this offscreen check.
