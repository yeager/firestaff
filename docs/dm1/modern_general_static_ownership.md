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

### Wall relief under torchlight

The vertical texture coordinate increases with world height on all
four walls. The old normal transform reversed it on walls facing +X
and −Z. Built-in Modern masonry now uses world up on every side.
A second sample of the same rock scan supplies broader slopes and
pigment on the block faces. This layer fades into the mortar and
between two and six cells from the camera. The depth buffer, original
wall palette and source ownership rules are unchanged.

In the 1280×800 PC34 host, the torchlit view from map 8 (1,1,W)
on tick 7 showed the Vexirk casting in front of a wall. On the block
at output x=35–214, y=303–385 the standard deviation of displayed
Rec. 709 luma rose from 3.33 to 6.77 on OpenGL. The mean changed
from 137.01 to 136.28 on the 0–255 scale. The mean absolute CPU
versus OpenGL luma difference across x=8–299, y=214–496 was 0.14.
These measurements used the default cellar lighting and focus.
The block texture is a material interpretation of PC34 masonry.

## Visible teleporter fields

ReDMCSB `DUNVIEW.C` F0113 draws a visible open teleporter after its
square's F0115 pass. In `BLITMASK.C` F0133, the final F0132 pass leaves
black transparent. The PC34 renderer now excludes each actual opaque
write from room replacement. A nearer wall or object can still cover
the effect. The original field pattern, phase, mask, palette and random
draws are unchanged. The progressive presenter uses the existing EPX
path for that foreground.

Where the field covered a verified static surface, the overlay tag saves
its owner and the low four colour bits before palette banking. A second
field keeps that first underlay. The presenter restores it in a scratch
copy for lighting and temporal history. The final owner page still
excludes the effect. This prevents blue flecks from changing the stone
colour or resetting the whole room's history on every phase. This
restoration covers static backgrounds and the separate creature
case below. An unsupported foreground keeps its native pixels.

### Native input checks

A local instrumented run used the normal-resource PC34 campaign route
through the HOLD food weight, Mummy 3 and the two portals in
`tests/dm1_pc34_hold_teleporter_route_real.h`. The I34E NEWGAME test
requires V1 at startup. The harness selected V2.2 Modern immediately
after startup and used the public input and live presentation paths.
Both CPU and offscreen OpenGL presented each checkpoint twice at
1280×800. The right strafe through portal 4 also rotated the party.

| Tick | Map 1 pose | Action or result | Visible field pixels |
| --- | --- | --- | --- |
| 3270 | (29,3,E) | Step forward into portal 3 at (30,3) | 1,619 |
| 3276 | (30,1,N) | Arrive beside the Gold key | 0 |
| 3277 | (30,1,N) | Pick up the key and strafe right into portal 4 at (31,1) | 0 |
| 3283 | (29,4,E) | Portal 3 visible on the left | 349 |

Each field pixel produced sixteen blue or cyan output samples. The
indexed screen and palette matched the previous code at all four
checkpoints. The two middle presentations remained byte-identical.
OpenGL discarded history on each teleport and resumed on the repeated
frame. The mean absolute CPU/OpenGL difference was at most 0.58 RGB
levels per channel across the viewport.

A separate ordinary movement run in the Hall of Champions advanced
five times, strafed left three times from (1,7,S) and returned with
three right strafes. Five idle ticks followed each command. Returning
to each square reproduced its viewport byte for byte. The OpenGL presentation callback ran at the two
endpoints. Intermediate squares matched the CPU images exactly and
did not use that callback.

### Automated field checks

The original-media regression places the camera at the two map 1
field views above. A control draw clears only portal 3's visibility
bit and then restores it. Two successive native phases must reproduce
the captured room owners and colours underneath every write, display
the expected EPX colour in each quadrant and preserve surrounding CPU
pixels. OpenGL must cut on the camera change and retain history across
the next phase. The test also rejects a stale camera receipt. This
fixture tests field drawing independently of the longer campaign.

### A creature beside a field

The progressive presenter can keep a single 3D creature beside an
active D1L or D1R field. F0128 must own the draw schedule. The portal
must be the only Thing on its square. The complete F0113 field zone
and the creature's F0115 rectangle must be horizontally separate.
Every viewport texel must have exactly one final writer among the
static room, field, creature and any separately verified D2 inscription.
All surviving field writes must lie
inside the matching PC34 zone. This permits restoring the two
backgrounds independently. The final field still uses its indexed
colours. Intersecting rectangles, missing underlays, extra overlays
and unverified writers retain the native foreground.

A second native input run branched from the HOLD route at map 1
(29,2,N), tick 3240, while following group `0x1003`. Turn right,
advance five idle ticks and turn right again. Before the next idle
tick the party faces south. Portal 3 is at (30,3) on the left. The
group moved into the nearer square one tick later. The same native
test startup and Modern presentation switch described above apply.

| Tick | Mummy | Creature pixels | F0113 pixels | OpenGL history |
| --- | --- | --- | --- | --- |
| 3247 | G821 side at (29,4) | 705 | 230 | Start |
| 3248 | G613 front at (29,3) | 1,880 | 230 | Reset |
| 3249 | G613 front at (29,3) | 1,880 | 249 | Reuse |

ReDMCSB `DUNVIEW.C` F0115 and `STARTUP2.C` F0460 select G614
and its G821/G820 side views. The unmirrored G821 arms reach to
the right. The mesh now follows the authenticated bitmap and
mirror bit at each depth. Other Mummy views keep their existing
direction rules.

CPU and OpenGL presented twelve sampled ticks through 3277, with
two presentations per sample. On the first presentation at every
sample the original viewport and owner page matched the previous
OpenGL run. Every field sample also matched the earlier output on
both renderers. The mean absolute CPU/OpenGL difference was at
most 1.33 levels across the viewport.

The automated fixture separately repositions the actual group and
tests both G821 mirrors and G613. A control hides the field to
measure native creature coverage before F0113. Two intentionally
overlapping placements put the group inside the portal. The field
covered 2 side-view pixels and 178 central pixels. Both retained
the original art. This approach covers the left field. The
[return route](#returning-through-portal-4) below covers the right field.

The G821 arm test compares the two poses under the default cellar
lighting. In a local control, switching only the environment back to
the synthetic atrium with F0337 enabled gave 194 and 222 CPU samples
with red above 20 on the extended side. OpenGL gave 196 and 221.
Under the cellar those counts fell to 32 and 50 on CPU and 35 and 50
on OpenGL. The separate fixed atrium used for material tests disables
F0337 and both windows exceeded 20 at all 1,440 samples.

The test also checks the original mask in both 32×45 windows.
At 4× scale the G821 reference covers 784 samples on the
extended side and 32 behind the Mummy. The counts switch sides with
the mirror. No F0113 change may enter either window. For each pixel,
compare the RGB sum in the extended pose with the opposite pose.
At least 100 samples must gain more than six levels across RGB, and at
most 20 may lose that much. CPU gave 217 and 154 gains for left and
right. OpenGL gave 218 and 153. Both gave zero losses. Separate local
controls reversed the mesh, held it facing one way or moved it off
camera while leaving the source poses intact. Both renderers rejected
all three controls.

A separate local control moved portal 3 to the opposite side of the
corridor in memory. An additional wall sensor then contributed 94
unclassified pixels in the first G821 view, so the mesh stayed off.
Removing that sensor in the control admitted both G821 mirrors and
G613. The right-hand field occupied 563–569 pixels. These synthetic
placements do not establish an ordinary right-hand encounter.

### A creature behind or inside a field

The map 7 Ghost demonstrates an actual F0113 and F0115 intersection.
The field can cover a creature on its own square or one square
farther from the party. ReDMCSB `DUNVIEW.C` F0128 visits D3C before
D2C and D2C before D1C. F0113 writes the field after F0115 on the
same square.

The progressive presenter accepts a single scheduled creature in
the centre lane, with one active D1C or D2C field. When the creature
occupies the portal, the teleporter must link directly to the single
group and the chain must end there. Otherwise the teleporter must be
alone. A field over a verified creature write saves the room surface
from before F0115. The top two bits of the field receipt identify the
covered writer. Every opaque projected creature texel must match a
surviving writer, a later creature or one of these intersections.
All 30,464 viewport pixels must have exactly one final owner among
the room, creature and field. Every field pixel must lie inside its
source zone.

Both renderers draw the complete 3D surface behind the field. OpenGL
checks the pre-field creature silhouette for history changes, so each
new shimmer phase can reuse the previous pose. Movement to another
square still cuts history. The indexed shimmer stays on top through
the final EPX pass.

The original-media test starts with a controlled camera at map 7
(12,22,E). It leaves Ghost 66 at (15,22) and portal 93 at (14,22).
An ordinary forward input at tick 1 and two idle ticks let the Ghost
walk onto the portal. A backward input at tick 16 changes the depth.
A second draw with just the visibility bit suppressed supplies the
reference silhouette for each sample. CPU and OpenGL matched every
output sample of the field, including the covered creature pixels.

| Tick | Image | Field pixels | Intersections | OpenGL history |
| --- | --- | ---: | ---: | --- |
| 0 | G806 | 715 | 8 | Start |
| 1 | G807 | 1,611 | 9 | Party step |
| 2 | G807 | 1,612 | 20 | Reused |
| 3 | G607 | 1,607 | 34 | Ghost step |
| 16 | G807 | 709 | 8 | Party step |
| 17 | G807 | 716 | 18 | Reused |

This fixture exercises the native input and simulation after camera
placement. It does not establish a campaign route to map 7.

### Returning through portal 4

The normal-resource I34E campaign probe follows the HOLD route through
the food weight. At tick 3252 the party is on map 1 at (29,3,E), with
Mummy 3 at (29,4). One forward command takes portal 3. After the five
ordinary idle ticks in the input helper and ten additional idle ticks,
a right strafe takes portal 4 to (29,4,E) at tick 3269. Five idle ticks
and a left turn reveal the Mummy facing north at (29,3). No party,
creature or portal data was changed for this run.

ReDMCSB `DUNVIEW.C` F0113 places the D3R2 field zone entirely inside
D1R. The mirrored D3L2 zone likewise fits inside D1L. Both teleporters
must be the only Thing on their own square. The D3 sensor four squares
to the side is outside the F0128 schedule. The D2 wall between the
actor and the near field carries TextString 28. F0107 and F0791 select
G259 and leave 29 opaque samples in its 6 by 17 box. The presenter
checks the current inscription draw, its indexed material and the
final wall writers. Every viewport pixel must belong to exactly one
of the room, creature, field or inscription. The original EPX pass
preserves the inscription and field. The mesh remains disjoint from
both rectangles.

| Tick | G615 writers | Field pixels | OpenGL history |
| --- | ---: | ---: | --- |
| 3275 | 1,747 | 231 | Party turn |
| 3276 | 1,747 | 230 | Reused |
| 3279 | 1,747 | 230 | Reused |
| 3286 | 1,747 | 223 | Reused |
| 3289 | 1,747 | 227 | Reused |
| 3290 | 0 | 204 | Mummy teleported |
| 3293 | 0 | 208 | Reused |

The Mummy moved directly to (30,1) at tick 3290. No intervening
sprite on the field was observed. In four paired captures through
tick 3286 the native indexed viewport, owner page and every output
pixel of the inscription and field matched the earlier version on
both renderers. A separate automated fixture positions the original
group for the return view. It checks every field and inscription
sample and rejects the mesh if one inscription index is changed.
The mirrored multi-portal layout has no equivalent campaign capture.

### Two Ghosts at portal 93

ReDMCSB `DUNVIEW.C` F0128 visits D1L and D1R before D1C. A
central field can cover a creature approaching from either side.
F0115 can also place a second creature above the first before F0113
draws the field. The presenter now records which of the two writers
was immediately below each field pixel. It checks every opaque texel
in draw order and requires visible source pixels for each creature.
The two-creature case requires separate single-member groups, with
the last draw on the D1C portal. The other group must be within the
first two rows and one lane of the centre.

The original D3C plate has three C003 sensors selecting ornament 4.
The renderer retains its final opaque F0108 samples and keeps them
out of the stone relief calculation. The side pit is closed and
F0172 treats it as a corridor. Any unclassified foreground pixels,
including those from the outer stair, still block the mesh pass.

The original-media fixture uses two controlled starting cameras.
A forward input from (14,20,S) shows Ghost 66 to the left of the
field. From (14,23,N), ordinary idle ticks show the same Ghost on
the right before it enters the portal. The latter run draws each
of the first eleven ticks, then ticks 13, 17 and every fourth tick
through 197. This keeps the original field random calls reproducible.
No group, plate or portal is repositioned.

| View | Tick | First draw under field | Second draw under field | Plate samples |
| --- | ---: | ---: | ---: | ---: |
| Left | 1 | 27 | 0 | 0 |
| Right | 1 | 38 | 0 | 35 |
| Centre | 3 | 35 | 0 | 43 |
| G607 and G608 | 81 | 35 | 53 | 37 |
| G607 and G607 | 85 | 36 | 31 | 37 |
| G807 and G607 | 93 | 14 | 23 | 37 |

CPU and OpenGL matched the reconstructed F0115 order, every final
field sample and every visible plate sample. Before the centred Ghost
correction, a separate live
presentation replay cut OpenGL history when Ghost 64 arrived at tick
81. Ticks 85 and 89 reused both previous poses. Tick 93 cut history
as Ghost 64 stepped back. By tick 149 Ghost 63 supplied a third draw,
which requires the [wall order check](#third-ghost-behind-the-wall).

These are mirrored approaches to one central field. A scan of the
initial PC34 corridor squares found no simple left-hand mirror of
the paired D1R and D3R2 portals on map 1. The four D1L and D3L2
matches on map 4 contained six to nine active field zones each.
The scan excludes later puzzle changes.


### Third Ghost behind the wall

At tick 149 the PC34 viewport draws G806 for Ghost 63 at (15,20),
G807 for Ghost 64 at (14,21) and reflected G608 for Ghost 66 on portal 93.
A nearer wall covers 39 of the original G806 pixels, including
viewport pixel (75,38). F0113 covers two of those wall pixels later.
Recovering only the final room and creature colours would lose the
order of these writes.

For each opaque G93–G107 wall pixel, the upper nibble now records how
many F0115 draws had completed when F0104 or F0105 wrote that wall.
The lower nibble still selects the wall material. The field receipt
can identify any of three preceding creature writers. Its internal
byte has 192 available values, enough for four writer states, three
surfaces and sixteen colours. The same layout still exposes the
room owner, palette index and writer to the presenter.

The three-draw pass requires separate single-member groups, a D1C
field with a group on its own square, and visible pixels from every
creature. All draws must be within the first three rows and one lane
of the centre. A missing opaque texel is accepted only if a verified
later write accounts for it. The final mesh mask also clips new
geometry outside the old sprite against the complete later wall.
Nearer creatures remain visible in front of it. The native field and
plate are composited last.

| Tick | First draw under field | Second | Third | Wall covers | Plate samples |
| --- | ---: | ---: | ---: | ---: | ---: |
| 149 | 3 | 18 | 39 | 39 | 41 |
| 153 | 3 | 8 | 51 | 39 | 42 |
| 197 | 8 | 40 | 46 | 0 | 36 |

The original-media regression compares the projected creatures with
the field and wall writers, checks every field and plate sample and
checks the covered area for green wisps or red eye pixels. The
earlier live CPU and OpenGL replay sampled ticks 149, 153, 157,
165, 177 and 197. The wall order agreed with the independent
`FIRESTAFF_DM1_CREATURE_WALL_WRITER_DIAGNOSTIC=1` page at all 39
covered pixels on ticks 149, 153, 157 and 177. With the diagnostic
off, both renderers preserved the earlier indexed viewport, owner
page, palette and field pixels. The largest mean absolute RGB
difference between backends was 0.74 levels. At tick 153 OpenGL
reused all three poses. At tick 157 a step cut history.

### Ghost between two separate fields

Start a fresh PC34 game with a controlled camera on map 7 at
(15,19,S) or (16,19,S). Step forward once and advance the native
timeline. Neither route changes a creature, portal or sensor. Ghost 66
moves from (15,22) to the row in front of the party. From the first
column, portals 94 and 93 occupy D2L2 and D2R. From the second column
they occupy D2L and D2R2.

ReDMCSB DUNVIEW.C F0678/F0679 and F0128 visit the outer D2 lanes
before the inner ones. The PC34 F0113 plans place the outer shimmer
in eight columns and the opposite shimmer in 78 columns. Both must
leave visible writers and both teleporter lists must end immediately
after the portal. The projected actor must fit between those zones.
Check the entire F0115 alpha mask against the final creature writers
and require a single owner at every viewport pixel. The D3 side
sensor selects ornament 4 but no F0108 samples survive. Any visible
plate, clipped actor or field over a creature blocks this path.

| Party x | Tick | Graphic | Actor pixels | D2 side field | D2 outer field |
| --- | ---: | --- | ---: | ---: | ---: |
| 15 | 1 | G807 | 167 | 510 | 35 |
| 15 | 3 | G607 | 388 | 503 | 38 |
| 16 | 1 | G807 | 186 | 96 | 38 |
| 16 | 17 | G607 | 388 | 100 | 37 |

The [centred Ghost](../parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-ghost-projection)
uses the F0129 sample grid. At x=16 the first G807 is lateral and
retains its 186 samples. The regression compares all 16 output samples for each
field pixel with the indexed EPX result in CPU and OpenGL mode. A
negative control clears each portal's visibility bit in turn after
the draw and checks that the renderer falls back to native artwork.
These checks exercise public movement and idle updates from controlled
positions. They do not establish an uninterrupted campaign route.

A separate replay through the game presenter sampled ticks 1, 3
and 17 at both positions. Compared with e0698f88383, the indexed
frame, palette, ownership and every visible field sample remained
byte-identical on each backend. At x=16 on tick 3 the Ghost is out
of view and the full viewport also matched. Mean absolute RGB
differences between CPU and OpenGL peaked at 0.52 levels across
the six viewports. On tick 17 at x=16 the model faces east with
the moving group, while PC34 still uses its G607 front sprite.

### Four Screamers in the map 1 corridor

A fresh PC34 game with a controlled start at (24,29,W) on map 1
reaches Screamer group 153 through three forward inputs at ticks
1, 7 and 13. Advance idle ticks between commands and draw every tick.
The group remains at (20,29). No group, item or wall record changes
in this replay. The camera start does not establish a campaign route.

The old presentation rejected all four meshes because of TextString
34 at (18,27). The first two views put the text outside the F0128
wall schedule. In the third view the square is D3R2. ReDMCSB
DUNGEON.C F0172 line 2573 maps the north cell to the right face
when looking west. DUNVIEW.C F0677 line 6330 reads only the left
face. F0676 line 6263 reads the opposite face in D3L2. The renderer
requires a single TextString on the wall and a current empty F0107
inscription list. A visible face still blocks the new path.

F0145 returns packed cells 198, with all four subcells occupied.
DUNVIEW.C lines 6813, 7356 and 7925 draw the back row first. F0115
selects C3200 anchors for each member. Modern projects each source
rectangle through its own quarter-cell centre, one quarter tile behind
or ahead of the square centre. This separates the roots and crowns
in depth without moving the projected anchors. It is a presentation
choice and changes no dungeon coordinates or combat calculations.

| Tick | Graphic | Back left | Back right | Front right | Front left |
| --- | --- | ---: | ---: | ---: | ---: |
| 1 | G798 | 138 | 156 | 380 | 380 |
| 7 | G799 | 293 | 285 | 864 | 864 |
| 13 and 15 | G603 | 856 | 807 | 2014 | 2014 |

Counts follow draw order, with left and right taken from screen
positions. The original-media test rebuilds every F0115 writer from the projected
alpha masks. Each opaque pixel belongs to that draw or a later
member. All other pixels must belong to the room. OpenGL checks the
four submitted depths, resets history on each party step and reuses
all four poses on tick 15. Negative controls collapse the four
subcells into one and move the inscription to the visible wall face.
Each control restores the indexed creature presentation.

A separate game-presenter replay preserved the indexed frame, owner
page, projected writer order and palette byte for byte against the
previous renderer at all four ticks. The largest mean absolute RGB
difference between CPU and OpenGL was 0.44 levels across the viewport.
This test covers the four-member centre formation at a hidden wall
inscription. The nearby portal at (26,29) lies behind the camera.
No field or other group overlaps the four Screamers here.

### Screamers moving to either side

The same full group can move into a side lane, or the party can
strafe beside it. Group 153 still occupies four cells. The host
F0115 side plan records three draws in the views below.
`dm1_creature_side_draw_plan` caps the number of placements at three.
`dm1_viewport_3d_c3200_creature_side_zone_point` selects the original
anchors from the side rows of ReDMCSB DUNVIEW.C G0224, lines 1836–1848.
Modern accepts only matching current draws with all four F0145
cells occupied. It never fills an absent placement. This verifies
the host's indexed projection without claiming retail DOS parity.

Start each trial with a fresh game and a controlled camera at map 1
(x,29,W). Use the native timeline and commands below. Draw each tick
in the first two trials. In the last trial draw ticks 1–11 and then
13, 17 and every fourth tick through 133.

| Starting x | Input | Recorded transition |
| --- | --- | --- |
| 21 | Back up at ticks 9 and 17 | The group moves from D1C to D1L on tick 2, then recedes to D2L and D3L |
| 22 | Strafe left on tick 1 and right on tick 9 | D2R behind the wall, then D2C |
| 23 | Idle | D3C at tick 121, D3R at ticks 125 and 133 |

| View | Graphic | Draw 1 | Draw 2 | Draw 3 | Later wall covers |
| --- | --- | ---: | ---: | ---: | ---: |
| D1L | G603 | 2014 | 1279 | 2014 | 0 |
| D2L | G799 | 864 | 521 | 864 | 0 |
| D3L | G798 | 380 | 179 | 380 | 0 |
| D2R | G799 | 860 | 703 | 864 | 4 |
| D3R | G798 | 380 | 363 | 380 | 0 |

The CPU and OpenGL checks rebuild the original frontmost writer at
each pixel, then apply later F0104/F0105 wall writes. The wall masks
the entire mesh, including leaves outside the original silhouette.
The D2R wall covers four opaque samples from the first draw. A separate
game-presenter replay with the independent creature wall diagnostic
confirmed those four samples at ticks 1 and 2. OpenGL resets history
on the lane change and reuses the three D3R poses on tick 133.

With diagnostics disabled the game presenter matched the previous
indexed frame, palette, owner page and projected writer order at
14 samples. Centre views also matched the previous rendered viewport.
The largest mean absolute RGB difference between CPU and OpenGL
was 0.36 levels. The extra samples include a forward step from
(22,29,W) on tick 1 followed by a backward step on tick 9.

The nearby D1R strafe produced no F0115 draws in the measured view.
There is no D1R mesh claim. The partially occupied group case and
multiple members behind a teleporter remain open.

### Three Mummies and the floor marking

Two controlled starts on map 1 face Mummy group 6 at (27,20).
Start a fresh PC34 game at (24,20,E) or (30,20,W). Draw the initial
view, step forward at ticks 1 and 7, and use ordinary idle ticks
otherwise. Draw every tick through tick 13. The game advances the
group, with no edits to its position, direction or health.

| Direction | Tick | Graphic | F0115 visible pixels | F0108 floor pixels |
| --- | --- | --- | ---: | ---: |
| East | 0 | G820 | 800 | 40 |
| East | 1 | G821 | 1665 | 62 |
| East | 7 and 13 | G613 | 4518 | 211 |
| West | 0 | Mirrored G820 | 796 | 27 |
| West | 1 | Mirrored G821 | 1669 | 58 |
| West | 7 and 13 | G615 | 4186 | 232 |

ReDMCSB DUNVIEW.C F0115 lines 5307–5330 and 5613–5620 describe
the view selection and C3200 placement. The PC34 host expands
this group into three copies of the selected graphic. At tick 7,
the stored group direction is west and the packed ACTIVE value
is 3. Reading that value as three independent directions turned the
last two models north, even though all three indexed draws show the
front or the back. Both Modern presenters now use the group direction
only when it reproduces the selected bitmap and mirror. The side
views retain the existing profile orientation rule.

F0145 returns packed cells 27, three distinct occupied cells. The
first two C3200 anchors share the rear row. The third is nearer.
Projecting at the quarter-cell centres separates their bodies while
retaining the source rectangles. The check requires three living
members, the planned F0128 schedule, matching C3200 positions,
the actual F0115 writer at every opaque pixel and a room owner at
every other pixel. It rejects a changed floor mark. F0128 has no D5
wall pass, so a remote wall sensor or weapon in that row can no
longer block the verified progressive scene.

The full presenter now restores the captured room underneath all
three cutouts before calculating the surface lighting. This removes
the old dark outline beside the narrower side models. Both presenters
preserve each final blue and black F0108 mark at its indexed colour.
The original-media regression exercises the game presenter and the
progressive renderer independently, verifying all 16 output samples
per mark. The OpenGL callback checks the three model depths, facing
and complete room coverage. These are native host comparisons from
controlled starting positions. They do not prove a campaign route
or a retail DOS replay.

Across the eight game-presenter samples, the indexed image, palette,
source owner page and projected writer order were byte-identical to
the baseline at 380708ea854. The largest mean absolute RGB difference
between CPU and OpenGL was 0.46 levels. This check covers the
three-member group in the centre lane without a teleporter. It does
not extend to attack images, other group sizes or field intersections.

### Two Screamers beside a wall ornament

Start a fresh PC34 game with a controlled camera at (19,16,W) on
map 1. Draw tick 0 and step forward on ticks 1 and 7. Use native
idle updates otherwise and draw through tick 13. Group 160 stays
at (16,16). The test leaves creature and sensor updates to the game.

| Tick | Range | Graphic | F0115 pixels per member | G268 pixels |
| --- | --- | --- | ---: | ---: |
| 0 | D3C | G798 | 380 | 0 |
| 1 | D2C | G799 | 864 | 97 |
| 7 and 13 | D1C | G603 | 2014 | 191 |

ReDMCSB DUNVIEW.C F0128 lines 8466–8542 place the wall Things
at (15,13) outside the drawing passes along this route. The portal
at (13,16) never reaches F0113. DUNGEON.C F0172 line 2573 maps the
text at (14,16) to the back face when it reaches D3C. The check
requires an empty F0107 inscription list for this case. The corridor
sensor at (14,14) has ornament ordinal zero and no F0108 marks survive.

The progressive presenter verifies two live members, distinct F0145
cells and the two rear C3200 anchors. The meshes use the same rear
quarter-cell offset as a full group. Every pixel must belong to a
room surface, a matching F0115 write or the recorded F0107 wall
ornament. The latter keeps its indexed EPX output. The original-media
test checks all 16 output samples per ornament pixel and verifies that
a changed ornament pixel or duplicate cells prevent mesh admission.

The indexed frames, palette, owner pages and projected writer order
matched the baseline at e847cfab401 in both renderers. The largest
mean absolute CPU versus OpenGL RGB difference in the four viewport
captures was 0.39 levels. This is a controlled native approach to a
centre pair. It does not show a group inside a field or establish a
campaign route.

### Sidestepping the first Mummy

Follow the [native Chani route](modern_source_local_light.md#native-route)
to (6,0,E) on map 1. Leave the torch equipped. Turn south, wait
until tick 411 and click the grate button at (167,81). Sidestep
left on tick 458 and turn right on tick 464 to face west. Repeat
from the entrance with the opposite inputs to face east. The test
uses movement commands, logical pointer clicks and idle ticks only.
It presents the native PC34 frame at 1280×800.

| Tick | Mummy graphic | F0115 creature pixels | West G542 pixels | East G542 pixels |
| --- | --- | ---: | ---: | ---: |
| 464 | G614 profile | 1635 | 163 | 240 |
| 480 | G613 front | 1880 | 163 | 275 |
| 487 | G613 front | 1880 | 163 | 275 |
| 499 | G616 attack | 2076 | 164 | 278 |

Group 169 leaves the grate for the weapon square at (6,0).
G614 is mirrored in the east view. The Mummy turns before its
attack at tick 483. Its next attack at tick 498 takes Chani from
47 to 29 HP. ReDMCSB DUNVIEW.C F0115 lines 5242–5244, 5299,
5321–5331 and 5524–5533 select the member's direction and aspect.
The indexed D1C view uses G616 when the lone Mummy attacks facing
the party. Side and rear images take precedence during a turn.
Both Modern presenters follow the selected strike and mirror.
Both renderers preserve all 16 output samples
for every surviving native weapon pixel. The OpenGL callback also
checks facing, pose continuity and the attack bit.

ReDMCSB DUNVIEW.C F0128 lines 8466–8482 dispatch F0115 alone at
D4L, D4R and D4C. The empty stairs at (3,1) therefore have no stair
or object pixels in the west view from (7,0). The progressive scene
can now admit one creature when the scheduled D4 stair has no Thing
list. The CPU and OpenGL renderers keep the F0098 floor level beyond
D3 in smooth source views. Raising the distant tread left a triangular
gap with 253 blue background samples in the OpenGL profile capture.

The closed door at (1,0) lies at D6C, beyond the last panel pass.
Both renderers now keep its recessed depth and let the recorded
surface select the material. The mean red value in the west profile
at viewport x=101–104, y=73–79 rose from 39 with the mesh alone on
OpenGL to 109. CPU measured 108. Explicit panel previews and views
without a smooth source luminance page retain their previous rules.

Across eight paired captures the indexed image, palette, owner page
and projected writer order matched the baseline at 41f3282d1d8.
The largest mean absolute RGB difference between CPU and OpenGL was
1.78 levels. The east CPU frames also matched the baseline output
byte for byte. This verifies native host input and rendering with
the installed PC34 media. G542 was an indexed weapon at the time and this
route does not cover a party on a nearer stair.

### Closing the grate on the first Mummy

Use the [native Chani route](modern_source_local_light.md#native-route)
to reach (6,0,E) on map 1. Keep the torch equipped, turn south, then
click (167,81) at ticks 411 and 448. The first click opens the grate.
The second closes it on the Mummy at (6,1). The test draws each tick,
using the original PC34 data and native movement, pointer and idle
commands. The party and monster start from the original entrance game.
The door state and Mummy HP agree in V1 and V2.2. The pixel counts
come from the Modern ownership capture.

| Tick | D1C state | Mummy HP | F0115 creature pixels | F0111 panel pixels |
| --- | --- | ---: | ---: | ---: |
| 414 | Quarter closed, unoccupied | 20 | 0 | 1015 |
| 446 | Open, occupied | 20 | 1880 | 0 |
| 449, 452, 455, 458, 461 | Quarter closed, occupied | 20, 15, 11, 7, 2 | 1880 | 957 |
| 462 | Open, death cloud | 0 | 0 | 0 |

ReDMCSB DUNVIEW.C F0124 lines 7875, 7907–7910 and 7937 put a second
F0115 pass after F0111. F0115 lines 5244–5247 defer a single centred
creature to that second pass. The host previously skipped the creature
in a partly closed lane. It now draws the occupant at the
C3200 anchor in the scheduled 0x0349 pass for a quarter-closed D1C
vertical door, a single live Mummy and F0145 cells 0xff. The squares
behind it remain blocked. The change applies to the PC34 indexed draw.
It leaves the native door movement and damage sequence alone.

The independent V1 and V2.2 replays compared all indexed frames
from ticks 447 to 464 against f4878d0942d within each mode. The only
differences were 1774 pixels inside G613 on each occupied quarter
closure. Its other 106 opaque samples wrote the same colour. All
five Modern hits kept the same 1880 G613 writes as tick 446.
The silhouette covered 58 G248 pixels from the unoccupied panel.
Modern uses the captured frame and button beside it, with the original
EPX output at every surviving bar. The solid door used for gameplay
does not obscure the floor or cut through the Mummy in this view.

F0115 lines 5915–6137 also draw keyed C15 explosions. The Modern
ownership capture uses an unused index in the temporary viewport to
distinguish transparent holes from opaque writes, even when the colour
matches the background. The native blitter still selects the graphic,
colour replacement, scale and clipping. At tick 462 the scheduled
passes complete two material requests. CPU and OpenGL preserve all
16 output samples for each of the 5244 final cloud pixels. This check
covers the native indexed effect. It does not establish a volumetric
replacement, the separate D0C pattern pass or other door encounters.

An earlier test replay left a V1 mouse release queued after equipping
the torch at (33,19) on tick 312. The next movement call consumed
the release and the first idle call executed the turn. With five idle
calls per movement, V1 entered map 1 on tick 336 and V2.2 on tick 337.
Waiting until tick 411 to press the button concealed this offset.
It changed the damage at tick 456 and whether the Mummy fled at tick 460.

The test now polls pending source commands between input events, as
the main loop does when idle. Both modes enter map 1 on tick 337 and
finish the approach at (6,0,E) on tick 372. Removing only the poll
after release from a diagnostic copy failed this checkpoint. With
polling, both modes matched on tick, master RNG seed, pose, party size
and Mummy HP across 558 input, idle and draw records through tick 480.
No runtime gameplay code changed.

The regression starts each mode from the original entrance and compares
the full 224 × 136 indexed viewport before presentation on every tick
from 412 through 462. It also checks the party pose, master RNG seed,
door square and Mummy HP. Both CPU and OpenGL runs matched on all 51
ticks. Both replays had 7 HP at tick 456 and the death cloud at tick
462. This covers one input schedule and excludes the mode-specific HUD.
It does not establish equivalence for all timings or a retail DOS replay.

### Stepping into the first doorway

Follow the [first Mummy route](modern_source_local_light.md#first-mummy-encounter)
with Chani and the equipped torch. Press the door button at (167,81)
on tick 411. Draw tick 412, then step forward on tick 417 and use
idle updates for the other ticks. Draw after every update. The party
stands on the open grate at (6,1,S) on map 1. The test starts from
the entrance and uses native movement, pointer and idle commands.

| Tick | Mummy | F0115 creature pixels | G516 / G526 / G527 / G500 | G358 | Chani HP |
| --- | --- | ---: | --- | ---: | ---: |
| 417 | G823 rear at (6,3) | 747 | 6 / 10 / 26 / 42 | 13 | 47 |
| 427 | G613 front at (6,2) | 1880 | 4 / 10 / 26 / 39 | 5 | 47 |
| 447 | G616 attack at (6,2) | 2076 | 0 / 5 / 9 / 15 | 6 | 31 |

The D3C wall at (6,4) contains two sensors and a Falchion, Thing
`0x144c`. ReDMCSB DEFS.H line 1405 identifies weapon type 9.
DUNVIEW.C F0118 lines 6716–6720 return after F0107 unless the wall
face is an alcove. Here the last front sensor selects ordinal 7,
global ornament 49. F0107 draws G358 and the weapon has no C2548
draw. The presenter checks the sensor face, map ornament table,
F0107 receipt, alcove classification and weapon record before allowing
the Mummy mesh. It leaves the separate item mesh guard unchanged.

F0115 line 4929 selects C2500 for the four floor objects at (6,3).
Line 4837 starts G516 and G526 in separate piles. G527 and G500
advance their corresponding counters. The test replays the projected
opacity of all four draws and the final creature coverage at each
pixel. At tick 447 the attack hides G516 completely. Each opaque
item pixel must still have a matching writer from the item, a later
drop or the nearer Mummy. The rear pose has 126 warm cloth
samples on CPU and 132 on OpenGL. The two front views each exceed
1,000 warm samples.
The presenter verifies each surviving item writer against its own
projected opacity and colour. Every source pixel must belong to
exactly one room surface, creature, item or wall ornament. The test
checks all 16 output samples for each surviving item and wall pixel.
Changing one visible item or ornament pixel in the test buffer prevents
mesh admission.

At tick 417 the active AI direction is west but the stored GROUP
direction is south. The current indexed draw selects G823. The mesh checks the
stored direction against the actual graphic and mirror flag before
showing the rear pose. The [G78 contact test](MODERN_CONTACT_SHADOWS.md#first-mummy-at-the-open-grate)
covers both feet at this distance. The attack recorded at tick 446
is visible at tick 447. This route covers the original four items and one centred
Mummy. Other item counts and other wall fixtures remain unverified.

#### The wall behind the Mummy

F0128 in DUNVIEW.C draws D3C before D2C and D1C. At tick 417 the
original G823 leaves 13 G358 pixels around the shoulders. Applying
all of these after drawing the broader 3D shoulders cut holes through
the wraps. The presenter now checks the actual material ID of each
sample within those surviving G358 pixels. A sample with creature
material 6 uses the rendered mesh. Every other sample keeps its
original EPX colour, as do all four floor items.

| Tick | G358 samples at 4× | Covered by CPU mesh | Covered by OpenGL mesh |
| --- | ---: | ---: | ---: |
| 417 | 208 | 159 | 162 |
| 427 | 80 | 8 | 9 |
| 447 | 96 | 50 | 51 |

CPU and full material captures already have the depth result.
For presentation without a full material capture, OpenGL reads the
11 × 12 source rectangle at (106,38) after presentation, scaled to
the scene resolution. At 4× this transfers 44 × 48 material IDs.
An unavailable or invalid region leaves the original EPX output.
The reference and small-region OpenGL captures matched byte for byte
at all three ticks. The native indexed screens, ownership and palettes
matched the earlier build as well. Up to two room samples per frame
changed by one RGB level outside the ornament.

An additional OpenGL check at tick 417 used 6× scene resolution.
At 6×, 8× and 12× output the mesh covered 372, 661 and 1488 samples.
The remaining 96, 171 and 384 retained exact EPX colours. The region
uses the same pixel-centre conversion as the rest of the viewport.
