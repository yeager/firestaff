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

## Live floor transitions

On the English PC34 entrance walk, the full presenter handles map 0
at (1,3,S) and (1,6,S). The progressive presenter handles (1,4,S)
and (1,5,S). The full path previously drew rectangular tiles between
views of G78. It now saves G78 after F0128 chooses its orientation,
before walls or foreground objects are drawn. A current ownership
page, both PC34 bitmaps at their original sizes and built-in floor
maps are required. The full path calibrates the exposed floor
independently, preserving its wall and ceiling lighting. Explicit
diagnostic scene, exposure or floor lighting options retain their
own behavior.

The native SDL application was replayed twice using the original
English PC34 ZIP, Modern V2.2, a 1280×800 drawable and offscreen video.
The selector received Return. After game startup the CLI delivered
keypad sequence `5555511122222166` with a `wait:16` script command after
each key. Observation code in a focused development build captured
the indexed frame, owners, backend and composed output at each pose.
The route includes a blocked step and two right turns. It ends on
map 0 at (5,2,N). No position or party state was injected.

Both runs reached the same 16 poses. With OpenGL enabled 13 first
frames used OpenGL and three used CPU fallback. The second run
disabled GPU rendering. At source x=76–147 and y=150–165, all 17,136
floor-owned samples per run matched the entrance indices after the
expected horizontal flip for odd parity. The largest per-pose mean
absolute RGB difference in that patch was 0.97 on a 0–255 scale.
The separate controlled host test measures the first four poses.
Face and crack averages are 160 and 133–134 respectively in both
runs. Before the fix they were both about 150 at the entrance.
The first four positions now retain the source pattern as the
presentation path changes. Other maps and continuous movement through
every dungeon transition have not been checked this way.

## Live ceiling transitions

The same entrance walk exposed a separate lighting change. The full
presenter had estimated ceiling brightness from all visible ceiling
pixels. A nearby wall could hide much of the dark area and make the
remaining stone brighter. The progressive presenter used the dither
directly with limited indirect light. Switching presenters between
steps made the ceiling flash.

ReDMCSB DUNVIEW.C F0098 (lines 2962–3000) and F0128 (lines 8333–8434)
provide the 224×39 ceiling and its orientation. The full presenter
now retains both G78 and G79 in the current background capture.
The progressive presenter uses the corresponding restored source
pixels. Both filter the active G79 luminance on the source grid with
a nine-tap tent in each direction. The filter stops at other owners.
Each renderer lights the built-in stone with a unit diffuse bounce,
then scales it to the filtered PC34 light level. Averaging the shaded
response with the response of a plain stone face keeps the surface
detail. Explicit ceiling overrides and custom maps retain their own
handling.

With the native route above, the G79 patch at source screen x=78–145,
y=33–40 contains 89 white pixels at all four entrance positions.
Its Modern mean RGB level previously changed from 129 to 63 to 58
and then 180. After the change it measured 181, 185, 181 and 185.
The underlying indexed viewport and owner maps matched the baseline
at all 16 poses. The largest mean absolute CPU versus OpenGL-enabled
difference over the visible ceiling was 0.74 RGB levels. Thirteen
poses used OpenGL and three used CPU fallback. Postprocessing also
changed a few pixels along ceiling edges and some floor channels by
one level.

A separate controlled map 11 check at (26,13,W) covered all six
PC34 light levels. The mean brightness of the 5,381 ceiling samples
stayed within two levels of the indexed source on CPU and OpenGL.
These measurements cover the native English application and local
offscreen checks. They do not establish parity for other editions.

## Live wall transitions

In the Hall at (1,5,S), the distant wall showed the PC34 mortar
lines over the joints in the Modern stone. The progressive path used
each source pixel as a light sample. The full presenter instead
averaged the light over every wall in view, so an unchanged nearby
wall also changed brightness as the player stepped.

ReDMCSB `DUNVIEW.C` F0104 (3113–3156) and F0105 (3185–3247) select
the direct and flipped wall blits. The PC34 G2107 wall set starts at
G93 and includes G107 for the distant front wall. For each of these
15 graphics, the host now counts opaque writes by palette index
before drawing ornaments and objects. The final wall writer at each
point selects that graphic's mean luminance in the active dungeon
palette. This retains distance shading while the 3D material supplies
the mortar and grain. The source rectangles and projected 3D corners
do not line up exactly. A moving average with an eight-pixel radius
across each continuous wall span softens the transition on both axes.

Both presenters use this light only on wall-owned samples with the
built-in stone and G78 floor. A stale page or a wall without a
matching write rejects the entire change before it touches the
working luminance. Custom textures and explicit wall lighting settings
retain their previous behavior.

The [native walk](#live-floor-transitions) repeated all 16 poses.
The left wall patch at viewport x=0–15, y=44–87 previously measured
92 at (1,3,S) and 99 at (1,5,S). Both now measure 99. In the latter
view, the mean rendered contrast between palette indices 18 and 28
at x=65–144, y=50–67 fell from 15 to 4.2 levels. The original
indexed viewport, ownership and right HUD matched the baseline.
The largest per-pose mean absolute difference between the CPU and
OpenGL-enabled runs stayed below 0.91 levels across the walls. Thirteen poses
used OpenGL and three used CPU fallback.

The final output also changed 14,398 floor pixels by at most one
level. At (4,3,S), 38 output pixels on the edge of G272 differed by
up to 18 levels, all immediately adjacent to the relit wall. The
ceiling output was unchanged. In a separate controlled map 11
view at (26,13,W), all six PC34 palette settings darkened the wall
in sequence from 132 to 84 on both renderers. These checks cover
the English PC34 media and offscreen host. They do not measure torch
transitions during combat.
