# Same-frame static ownership feed at three PC34 poses

An opt-in `FIRESTAFF_DM1_MODERN_SOURCE_OWNERSHIP=1` fixture now records the
Classic PC34 viewport's wall, floor, and ceiling ownership while drawing the
authenticated entrance poses, map 0 `(1,3,S)` and `(1,3,W)`. F0098 seeds the 224×136 page
with the current ceiling and floor bands. F0128/F0104 front and side wall
blits overwrite wall-owned pixels in their actual draw order. The feed uses
the mounted decoded graphics and the existing source receipts. It does not
mutate graphics or redraw the scene. ReDMCSB `DUNVIEW.C` F0098:2962–3000 and
F0128:7831–7840,8318–8561 establish the source order.

The focused original-PC34 probe compares this feed with the independent
graphic-differential final masks at all 30,464 native pixels in each pose:
**zero ownership mismatches in both**. Bootstrap `(1,3,S)` has 16,311 wall,
9,970 floor, and 4,183 ceiling pixels; turned `(1,3,W)` has 24,864 wall,
3,584 floor, and 2,016 ceiling pixels. Modern CPU and hidden GL readback
consume the feed after geometric rendering with zero projected normal mismatches.
Geometric depth, color, velocity, and object material IDs are retained. The
T447 source-art fixture still passes its exact door-frame, button, Scroll,
and Mummy object masks, with the established 24 CPU/GL static wall-normal
edge differences before source projection.

In local 50-frame warm runs, the bootstrap source draw averaged 0.328 ms
without the feed and 0.351 ms with it; the turned pose measured
0.350–0.371 ms without and 0.386 ms with the feed. These are indicative CPU measurements,
not a frame-time budget. The earlier CPU/GPU renderer readback comparison at
the entrance stayed finite. GPU-native post presentation is disabled when
this fixture consumes the feed, because that post path reads its internal GPU
normals rather than the corrected host frame. The regular CPU post path
consumes the corrected normals for either renderer backend.

The full 640×400 composition check found zero changes outside the Modern
448×272 viewport, including the source HUD, in both poses. This fixture
still does not change static RGB: at T447 the measured static error remains
73.931/255. The feed is restricted to the three authenticated poses because
other poses can have different object and ornament overdraw, source pits,
stairs, and multiple wall zones. Extending it requires tagging every final owner in the
Classic scheduler before exposing it as a general Modern material input.

## Public first-Mummy pose T447

The same opt-in feed now accepts original PC34 map 1 `(6,0,S)` at tick 447.
F0098 and F0128/F0104 tag the wall, floor, and ceiling during the source
draw. Door-frame and button zone blits and the F0115 creature draw clear
their opaque pixels at the draw stage. The F0115 ordinal floor-item receipts
then supply projected alpha for G500 Scroll and the small G526/G527 items
from the mounted assets in the same frame. No graphic is mutated and the
full viewport is not redrawn.

The independent original-media differential has 11,497 wall, 8,257 floor,
3,843 ceiling, and 6,867 nonstatic native pixels. The latter includes 6,860
pixels in the isolated door-frame, button, Scroll, and Mummy masks and seven
exposed G526/G527 pixels. The same-frame feed differs at **zero of 30,464**
native pixels. Both Modern CPU and hidden GL readback have zero projected
static-normal mismatches while retaining geometric depth and object IDs.
The existing exact object masks remain 19,664 door-frame, 240 button, 16
Scroll, and 7,520 Mummy pixels at 2× scale. A 640×400 composition check
finds zero changes outside the Modern viewport, including the source HUD.

In separate local 20-frame warm runs, the T447 Classic source draw averaged
0.334 ms with the feed off and 0.400 ms with it on. The source ownership copy
also derives three small projected item masks; its warm cost is printed by
the original-media fixture. These single-run timings are indicative, and
static RGB error remains 73.931/255. Other poses still need source-owner
coverage and live presentation captures before default promotion.

The original-media full-grid probe now reports RGB error by the **source**
owner, rather than only by the rendered material. At T447 it measures
71.472/255 for walls, 87.314/255 for floor, 52.577/255 for ceiling, and
8.937/255 for nonstatic pixels. The floor is the largest color gap even
though its projected Modern silhouette has no false-positive pixels in
this pose. These are isolated fixture measurements, not normal-runtime
or DOSBox-X screenshots. They identify floor material and source lighting
as the next calibration target without discarding geometric depth or PBR.

## Material identity after source projection

The ownership application currently changes projected normals after CPU or
GPU shading; it intentionally retains depth, HDR color, velocity, and
`materialId`. The rendered wall and ceiling share material 0
(`dm1_modern_scene_init`), floor uses 1, and door uses 2. Thus source
ceiling ownership cannot be represented by replacing `materialId` with 2:
that would collide with the door material, and it would falsely imply that
the retained HDR color had been shaded as a ceiling. The same issue occurs
when a physical wall ray lies under a source floor pixel. The next
multi-pose code change should carry source wall/floor/ceiling as a separate
surface-class buffer, then select the matching PBR material before shading
while retaining the ray's physical depth for object occlusion. The
three authenticated owner pages can verify that path on CPU and GPU.
Changing `materialId` alone would give temporal and postprocessing code
misleading surface identity without improving RGB parity. The separate
opt-in path below supplies class before both backends shade.

## Opt-in pre-shading source surface class

`FIRESTAFF_DM1_MODERN_SOURCE_SURFACE=1`, together with the existing
`FIRESTAFF_DM1_MODERN_SOURCE_OWNERSHIP=1` gate, now supplies the authenticated
owner page to both renderers before shading. The CPU ray marcher selects
wall material 0, floor material 1, or a separately identified ceiling
material 7 before its PBR lighting call. The GL fragment shader samples
the same 224×136 page before albedo, normal, and roughness lookup. Both
retain the ray or raster depth and bypass source object pixels. This is
restricted by the existing entrance and T447 source-page gates and is not
enabled by default.

Original PC34 fixture checks at bootstrap `(1,3,S)`, entrance `(1,3,W)`,
and first-Mummy T447 `(6,0,S)` found zero CPU and hidden-GL source-class
ID mismatches. CPU physical depth and the established object IDs were
unchanged; T447 GL readback retained exact door-frame, button, Scroll,
and Mummy masks. The T447 hidden-GL warm render/readback remained about
0.6 ms in this local single-run check. The pre-shading path alone does
not solve material color: in the live T447 fixture, floor RGB MAE rose
from 87.520 to 114.155/255. Combining the separate one-pose floor-color
calibration reduced it to 59.526/255 versus 62.582/255 with calibration
alone. These are fixture diagnostics, not representative gameplay or
DOSBox-X RGB parity. Broader material calibration is still required.

## Source-lit floor base color trial

`FIRESTAFF_DM1_MODERN_SOURCE_FLOOR_LUMA=1` is an additional opt-in when
the source-surface page is admitted. It averages the current displayed
PC34 RGB values only where F0098 floor G78 survives the final compositor,
then bounds the PBR floor base-color scale to 0.2–1.5. The floor retains
its normal and roughness maps, source surface class, and physical depth.
It supersedes the older fixed map-1 floor calibration when both switches
are set. With no source-surface page, the flag has no effect.

The original-media entrance fixtures measured source floor means of
136.96/255 at bootstrap `(1,3,S)` and 178.04/255 after the public turn
to `(1,3,W)`, both at palette light 0. Their source-class PBR floor RGB
MAE fell from 61.554 to 56.784/255 and 65.354 to 46.658/255,
respectively. The first-Mummy T447 fixture at palette light 5 measured
6.04/255; its live-presenter floor error fell from 114.155 to
59.526/255. Hidden GL source-class and object-mask checks passed at the
entrance scales and at T447. These are isolated or fixture comparisons;
broader maps, normal gameplay captures, and synchronized DOSBox-X RGB
parity remain open. The trial is off by default.

## Source-lit wall base color trial

`FIRESTAFF_DM1_MODERN_SOURCE_WALL_LUMA=1` is a separate opt-in under the
same source-surface gate. It averages the current displayed PC34 RGB only
where final F0104 wall ownership survives, then scales the wall PBR base
color by the bounded source mean / 100 rule (0.2–1.5). The wall retains
its normal and roughness maps and physical ray depth. Ceiling material 7
is independent and is not changed. The flag has no effect without source
surface admission.

Original PC34 entrance fixtures measured wall RGB means of 154.32/255 at
bootstrap `(1,3,S)` and 177.84/255 at the public west turn. Their source
wall RGB MAE improved from 89.587 to 76.157/255 and 79.514 to
56.638/255, respectively. T447 first-Mummy wall mean was 3.18/255;
its live-presenter wall error fell from 71.486 to 35.105/255. With both
source-lit floor and wall flags, T447 combined static error fell from
81.911 to 45.086/255. Hidden GL retained the authenticated door-frame,
button, Scroll, and Mummy masks and zero source-class mismatches at the
trial wall scale. The fixture's source palette and outside-view content
do not establish normal gameplay or synchronized DOSBox-X RGB parity.
The upper scale bound still leaves large entrance color error, so
directional lighting and wall art remain open.

## Source-lit ceiling base color trial

`FIRESTAFF_DM1_MODERN_SOURCE_CEILING_LUMA=1` adds the final F0098 G79
ceiling owner to the bounded PBR base-color scale. Wall, floor, and
ceiling now share one palette lookup and one native viewport scan when
their respective opt-ins are active. Ceiling material 7 retains its
normal and roughness maps and the geometric depth; the ceiling flag
has no effect without source-surface admission.

At authenticated PC34 bootstrap and entrance-west poses, source ceiling
RGB means were 135.45/255 and 185.79/255. The isolated source-class
ceiling error fell from 101.786 to 95.805/255 and 148.995 to
138.286/255. At T447, the source mean was 5.38/255 and the live
presenter fixture ceiling error fell from 44.120 to 29.339/255. With
all three source-lit surface flags, T447 combined static error was
49.427/255. CPU and hidden GL retained source-class and established
door-frame, button, Scroll, and Mummy masks. The large bright-entrance
error shows that ceiling lighting and source art are still incomplete;
this opt-in is not normal gameplay or DOSBox-X RGB parity.

## Source-lit ceiling indirect term

`FIRESTAFF_DM1_MODERN_SOURCE_CEILING_BOUNCE=1` also enables the ceiling
base-color scale and derives an indirect irradiance term from the final
F0098 ceiling pixels in the active PC34 palette. It adds `baseColor *
clamp((meanRGB - 100) / 100, 0, 1)` before tone mapping in both CPU and GL
shaders. This changes neither source ownership nor physical ray depth.
It is a per-pose source lighting estimate; spatially varying ceiling
irradiance remains open.

In the isolated 448×272 PBR fixture, authenticated bootstrap ceiling
RGB MAE fell from 95.805 to 51.915/255, and entrance-west fell from
138.286 to 21.509/255 at the respective source-derived base scales.
The dark T447 ceiling yields zero added irradiance. The original-media
fixture checks that the rule improves both entrance views, and the GL
fixture checks the resulting frame. This opt-in remains separate from
normal gameplay and does not establish synchronized DOSBox-X parity.

## V2.2 source-lit defaults

The guarded V2.2 Modern scene requests wall, floor, and ceiling source
RGB base-color scales and ceiling indirect light when no explicit scene
setting is present. `FIRESTAFF_DM1_MODERN_3D=1` retains the diagnostic
feature defaults. Each source-lit flag accepts `0` to disable its feature;
`FIRESTAFF_DM1_MODERN_SOURCE_CEILING_LUMA=0` also disables implicit ceiling
bounce, while an explicit bounce `1` enables both. The existing source
surface gate and original presentation fallback still apply.

With original PC34 T447 media and the general F0115 draw-receipt path,
normal V2.2 source-lit presentation reduced static viewport RGB MAE from
95.172 to 49.181/255. Wall, floor, and ceiling errors fell from 87.655,
129.416, and 44.083 to 42.293, 68.007, and 29.342/255. The Mummy
error stayed 28.270/255 and the HUD stayed unchanged. Explicit `0`
overrides restored the old static error; the explicit scene diagnostic
kept its prior defaults. At authenticated bootstrap and entrance-west
poses, the isolated source-class fixture verified lower error for each
surface and the hidden GL mask and color checks. These bounded captures
do not establish full gameplay or synchronized DOSBox-X visual parity.
