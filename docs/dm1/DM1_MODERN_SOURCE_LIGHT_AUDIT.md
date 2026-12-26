# PC34 source-light comparison for Modern

The original PC34 light receipt is scene dependent. The current Modern host
uses a synthetic HDRI, directional light, and atmosphere whose energy does not
follow the source palette. An illumination adjustment must be checked against
both dark and torch-lit source views before it can become a default.

| Original-media view | Source light | Palette | Modern admission | Measured source-to-Modern RGB |
| --- | ---: | ---: | --- | --- |
| Mummy T447, map 1 `(6,0,S)` | 0 | 5 | Yes | Static MAE 49.181/255; floor 68.007 |
| Mummy T448, map 1 `(5,0,S)` | 0 | 5 | Guarded opt-in | Viewport MAE 40.410/255; floor 67.116 |
| HoC stair descent with the original equipped torch, map 1 `(3,1,N)` | 100 | 0 | Guarded CPU; separate GPU opt-in | Viewport MAE 34.372 CPU, 34.347 GPU after boundary geometry fix |

T448 has 91,496 wall pixels at MAE 35.928, 20,584 floor pixels at
MAE 67.116, and 9,776 ceiling pixels at MAE 26.125. CPU and GPU Modern
material and object IDs agree exactly in this view. The source palette is a
valid zero-light state, so the brightness difference is real.

A private T448-only irradiance sweep reduced viewport MAE to 4.160 by setting
all Modern light and environment energy to zero. That produced a black scene
and lost source spatial detail. Scaling static albedo alone did not close the
gap: even zero albedo left MAE 25.102 because environment, fog, and specular
terms remained. Neither result supports a production scalar calibrated to a
single dark pose. The authenticated torch-lit HoC pose is now measurable with
an exact-pose CPU admission flag, but these three views do not establish a
general light-to-irradiance transfer curve. Keep the illumination policy.

## Guarded HoC admission

The first HoC rejection was door Thing `0x0000` at map-1 `(1,0)`, raw square
`0x94`, whose button bit is set. This door is at the D1L side position from
the party. ReDMCSB F0110 has no button transaction for D1L. Replacing every
opaque pixel of original PC34 G315 button art and redrawing changed zero
final frame pixels. The opt-in `FIRESTAFF_DM1_MODERN_HOC_TORCH_SIDE_DOOR=1`
exempts only this door at party `(3,1,N)`, tick 4, with original light 100 and
palette 0. With the flag unset, the host still declines the pose.

The guarded view keeps the GPU door-depth fallback by default. In a private GPU trial,
allowing this closed side door initially produced 5,376 CPU/GPU material-ID
mismatches and viewport RGB MAE 12.393 between backends. The production guard
admits CPU presentation unless the separate
`FIRESTAFF_DM1_MODERN_HOC_TORCH_GPU=1` flag is set. The original-media test
requests GPU, verifies the default CPU fallback, then enables that exact-pose
GPU path and tests a forced GPU failure. HUD pixels remain exact.

The initial private GPU trial localized all 5,376 mismatches to CPU floor material 1
versus GPU wall material 0, in two symmetric outer bands at viewport
`x=0..447, y=136..203`. They contain source palette indices `0x10`,
`0x12`, `0x13`, `0x15`, `0x1c`, `0x1d`, and `0x1f`. None of these pixels
changes when the original floor graphic G78 is perturbed and the source view
is redrawn, although G78 changes 7,100 pixels elsewhere. The same-frame
static ownership feed classifies all mismatch pixels as unassigned. On this
region alone, source-to-CPU RGB MAE is 95.341/255 and source-to-GPU MAE is
102.451/255. The mismatch was an oblique wall/floor depth-order difference.

An independent bounded scene with the HoC camera `(3.5,1.5,N)`, open north
edge, flanking walls, source ownership, and a stair cell showed the geometric
cause. The outer ray crosses the north boundary at depth 1.5 while its floor
intersection lies at depth 5.295. GL already emits ReDMCSB F0151's virtual
boundary wall; the CPU marcher had returned an infinite wall distance when
it left the grid. Before the fix, the synthetic screen band had 30,464
CPU/GPU material mismatches. The CPU now stops at the same virtual wall only
when source ownership is present. The synthetic band has zero mismatches,
with both backends reporting wall material 0 and depth 1.5. Without source
ownership, CPU still reports floor in this synthetic view.

The original-media GPU trial now has zero CPU/GPU material-ID mismatches and
zero depth mismatches above 0.02 across the full viewport; maximum depth
error is below 0.00002. All 75,028 source wall, 28,400 floor, and 12,812
ceiling ownership pixels map to the expected material on both backends. The
5,616 unassigned pixels also have identical CPU/GPU IDs. Outside-viewport
HUD changes are zero, and forced GPU failure produces the exact CPU frame.
Viewport RGB MAE between backends is 1.415. Source RGB MAE is 34.372 on CPU
and 34.347 on GPU. The boundary geometry correction is not a color
calibration; CPU source MAE was 32.740 before it. The separate GPU flag keeps
this one-pose admission reviewable while default gameplay uses CPU fallback.

Reproduce the dark-view comparison with the original PC34 archive using
`FIRESTAFF_DM1_T447_MODERN_ART_PROBE=1` plus
`FIRESTAFF_DM1_T447_LIVE_CAPTURE_DIR`, and the T448 host trial with
`FIRESTAFF_DM1_MUMMY_RETREAT_PROBE=1`, `FIRESTAFF_DM1_T448_HOST_TRIAL=1`,
`FIRESTAFF_DM1_MODERN_SOURCE_MUMMY_MESH=1`, and
`FIRESTAFF_DM1_MODERN_T448_SIDE_WALL=1`. The HoC torch receipt comes from
`test_m11_dm1_hoc_stair_torch_pc34` and
`test_m11_dm1_hoc_modern_torch_pc34` with `FIRESTAFF_DM1_DATA_DIR` set to the
same archive. The private sweep is diagnostic evidence, not a production
feature.

## Opt-in zero-light static calibration

`FIRESTAFF_DM1_MODERN_SOURCE_DARK_STATIC=1` applies a 0.05 HDR attenuation to
final wall, floor, and ceiling materials only. It is limited to V2.2 map-1
T447/T448 source-admitted poses with light amount 0, palette 5, same-frame
static ownership, and adaptive exposure disabled. PBR shading, normal maps,
depth, and object materials are evaluated before the attenuation. CPU and GL
both apply the scale before presentation. The flag is off by default.

| Original PC34 pose | Default source RGB MAE | Opt-in source RGB MAE | Object and mask result |
| --- | ---: | ---: | --- |
| T447 static | 49.181 | 11.228 | Mummy MAE stays 28.270; outside HUD unchanged |
| T448 viewport | 40.410 | 10.032 | CPU/GPU material and object mismatches stay zero; forced CPU fallback exact |
| Lit HoC viewport | 34.372 CPU / 34.347 GPU | Same values | Light 100 leaves the calibration inactive; masks and HUD unchanged |

On T448, CPU/GPU viewport RGB MAE decreases from 0.414 to 0.057. The source
art is very dark at palette 5; this calibration measures that presentation
without changing the original palette or game state. It is an output
calibration, not a new physical light transport model or a default lighting
policy. Other maps and intermediate light levels require separate evidence.

The same opt-in scale is now applied by both scene renderers before contact
processing and presentation. The GL presenter can retain its GPU path
for these poses. T448 admits GPU presentation only with the explicit
dark-static opt-in. A focused offscreen test compares each renderer against
its unscaled output for wall, floor, ceiling and an unaffected item.
The host still falls back to CPU rendering if GPU rendering fails.

The original PC34 T447/T448 host probes exercise the GL presenter with
dark-static enabled. T447 measured static RGB MAE 11.225, Mummy MAE
28.349 and zero changed HUD pixels. T448 measured CPU/GPU RGB MAE 0.059
with zero material and object mismatches and exact forced CPU fallback.

## Optional source luminance detail

`FIRESTAFF_DM1_MODERN_SOURCE_DETAIL=1` modulates the final shaded static
surfaces using the original indexed viewport's luminance variation. The
source owner page separates wall, floor and ceiling. Each class is
normalized to its own mean, with a 0.35 response and a linear HDR multiplier
bounded to 0.70–1.30. Unowned pixels and object cutouts remain unchanged.
The palette and owner page are read in memory and no game artwork is saved.
The source detail is screen-space and retains the original pixel grid.

The original PC34 entrance-west and bootstrap probes measured static RGB MAE
79.840 → 79.433 and 81.226 → 77.263 respectively. At the torch-lit HoC pose,
CPU source MAE changed 34.372 → 32.145 and GPU source MAE changed
34.347 → 31.770. With dark-static also enabled, T447 static MAE changed
11.225 → 9.998 and T448 CPU source MAE changed 10.032 → 9.090.
Material masks and HUD remained unchanged in the host probes.

The feature remains opt-in. These views do not establish its behavior across
the campaign, other palettes or every source object overlap. The focused
offscreen test checks the same modulation on CPU and GL.

The entrance comparison uses the first-monster test executable with
`FIRESTAFF_DM1_MODERN_SOURCE_OWNERSHIP=1`,
`FIRESTAFF_DM1_SOURCE_DETAIL_POSE_PROBE=1` and either
`FIRESTAFF_DM1_STATIC_ENTRANCE_PROBE=1` or
`FIRESTAFF_DM1_STATIC_BOOTSTRAP_PROBE=1`. Set
`FIRESTAFF_DM1_PC34_ARCHIVE` to the original PC34 archive. The test
renders each pose with and without the detail page.

## Source detail temporal history

CPU and GL temporal resolve reject individual static-surface history taps
when the source luminance multiplier changes by more than 12/128. Other
material, depth and normal tests still apply. The CPU retains the preceding
224×136 detail page. GL stores the multiplier in the normal target's alpha
and the resolved history color's alpha. Switching source detail on or off
resets or validates the corresponding history. The feature remains opt-in.

The synthetic CPU test covers partial rejection of a fractional four-tap
sample. The offscreen GL test checks a forced detail change across 71,264
static pixels. The original PC34 T447 host probe ran three GPU and three CPU
frames with no HUD changes and three GPU temporal resolves. Enable
`FIRESTAFF_DM1_SOURCE_DETAIL_TEMPORAL_HOST_PROBE=1` alongside the T447
art, Mummy host, source ownership, source surface, source detail, dark-static,
GPU present and TAA flags. The test explicitly restores the GPU context
between presented frames.

The eight-frame original-media entrance-west and bootstrap probes measured
raw / legacy temporal / detail-aware temporal RGB MAE of
82.063 / 82.071 / 82.039 and 78.101 / 78.606 / 78.183 respectively.
They use standalone geometry with camera jitter and do not establish full
host-frame parity. Raw rendering remains closer at bootstrap.

## Optional source luminance calibration

`FIRESTAFF_DM1_MODERN_SOURCE_LUMINANCE=1` uses the same-frame indexed
viewport and active palette to build a display-luminance page for owned static
surfaces. Enable source ownership and source surface as well. The existing
source detail option may be combined with it. Adaptive exposure disables this
calibration because the target assumes unit presentation exposure.

The renderer inverts the unit-exposure ACES curve for a neutral luminance
target, then applies half the target-to-current correction as a scalar gain
bounded to 0.6–1.6. This retains the shaded RGB ratios and leaves objects and
unowned pixels alone. CPU and GL apply the correction after static HDR
scaling and before contact shadows. Temporal history records source luminance
and rejects taps differing by more than 12 display levels. Switching history
modes invalidates the old history.

| Original PC34 comparison | Detail only | Calibrated |
| --- | ---: | ---: |
| Entrance west, standalone static RGB MAE | 79.433 | 51.733 |
| Bootstrap, standalone static RGB MAE | 77.263 | 57.406 |
| Torch-lit HoC, CPU viewport RGB MAE | 32.145 | 25.753 |
| Torch-lit HoC, GL viewport RGB MAE | 31.770 | 24.604 |
| T447, host static RGB MAE | 9.998 | 8.514 |
| T448, host viewport RGB MAE | 9.090 | 7.952 |

The dark host comparisons also enable dark-static calibration. T447 retained
the Mummy mask and HUD, with three GPU temporal resolves and three CPU
frames. T448 CPU/GL material and object IDs matched, with RGB MAE 0.241 and
exact forced CPU fallback. The focused GL test checks the bounded gain and
rejects stale luminance history.

Use `FIRESTAFF_TEST_DM1_SOURCE_LUMINANCE_PROBE=1` with the original PC34
HoC torch test to reproduce the lit comparison. The entrance probe uses
`FIRESTAFF_DM1_SOURCE_DETAIL_POSE_PROBE=1` with the entrance or bootstrap
flag described above. These measurements cover selected poses only.
The source is screen-space and the gain can reduce independent lighting
variation. Campaign coverage and motion quality remain unverified. The
calibration stays opt-in.

## Optional Mummy source luminance

`FIRESTAFF_DM1_MODERN_MUMMY_SOURCE_LUMINANCE=1` calibrates the guarded
source Mummy mesh and its CPU cutout using the original sprite's display
luminance. It requires the source Mummy mesh admission and unit exposure.
The same bounded ACES target correction used for static surfaces preserves
the shaded RGB ratios. The GPU uses the authenticated screen-space cutout
sample. The CPU uses the projected sprite sample. Switching the option
invalidates temporal history.

At original PC34 T447, Mummy RGB MAE changed from 28.349 to 19.655 on GL and
28.270 to 19.683 on CPU. The HUD remained exact. The source cutout mask
check passed. Enable `FIRESTAFF_DM1_MUMMY_SOURCE_LUMINANCE_PROBE=1` with
the T447 art and Mummy host probes to compare these paths. The original
T448 host check also passed with zero material and object mismatches and
exact forced CPU fallback. Its whole-viewport metric did not resolve an
additional improvement at three decimal places.

This correction is opt-in. It can reduce independent shading variation,
and animated poses and other creature types remain unverified.

## Optional floor and projectile source luminance

`FIRESTAFF_DM1_MODERN_SOURCE_SPRITE_LUMINANCE=1` enables the bounded
luminance correction for authenticated floor-item and projectile draw
receipts. The source sprite remains the alpha and ownership boundary.
The CPU and GL paths apply the correction after shading. Adaptive exposure
disables it, and changing the option invalidates temporal history. Legacy
named-pose sprites and unrelated objects remain unchanged.

Original PC34 source-sprite fixture RGB MAE improved from 40.097 to 30.044
on CPU and 40.514 to 33.059 on GL for the projectile. The floor item
fixture improved from 33.667 to 24.000 and 28.000 to 19.667 respectively.
The T449 host projectile improved from 33.453 to 23.172 with zero material
or HUD changes.

Four original-media floor receipt host poses measured 20.192 to 17.188,
19.038 to 16.333, 28.158 to 21.929, and 30.676 to 22.335 RGB MAE.
All four retained their source masks. Enable
`FIRESTAFF_DM1_FLOOR_RECEIPTS_HOST_PROBE=1` and
`FIRESTAFF_DM1_FLOOR_LUMINANCE_PROBE=1` in the focused projectile-impact
test. The first-monster test supports
`FIRESTAFF_DM1_PUBLIC_SPRITE_LUMINANCE_PROBE=1` with the public projectile
and Modern probes, and
`FIRESTAFF_DM1_PUBLIC_SPRITE_LUMINANCE_HOST_PROBE=1` with the public
projectile host and follow-up probes. The GL fixture additionally uses
`FIRESTAFF_DM1_PUBLIC_PROJECTILE_GL_PROBE=1`.

These measurements cover selected source poses. Sprite animation under
temporal accumulation and broader campaign coverage remain unverified.
The calibration remains opt-in.

## Optional projectile motion reprojection

`FIRESTAFF_DM1_MODERN_SOURCE_PROJECTILE_MOTION=1` tracks the preceding
successfully presented F0115 C2900 projectile receipt. Matching requires
the same live C14 slot and associated value, graphic, flip and dimensions,
the same party pose, and the same or immediately following game tick.
Unmatched or newly visible projectiles retain their current position.
Changing the option invalidates history. The resulting vectors feed both
temporal resolve and velocity-based motion blur.

In original PC34 T448→449 the source projectile moved 10 indexed pixels,
or 20 viewport pixels. CPU and GL probes measured 20.000 horizontal pixels
on all 1,752 opaque viewport pixels. The previous projection reported zero.
With source sprite luminance enabled, TAA on and blur off, the union of
the old and new cutout masks measured RGB MAE 32.538 without reprojection
and 28.418 with it. The overlapping region changed from 31.398 to 22.644.

`FIRESTAFF_DM1_MODERN_MOTION_BLUR` accepts a strength from 0 to 1.
The existing default is 0.2. With that blur enabled, the corrected vector
smears the projectile and the same sharp-source comparison rose to 35.322.
The original PC34 image contains no cinematic shutter blur. Motion
reprojection remains opt-in pending more animated scenes.

The first-monster test supports
`FIRESTAFF_DM1_PUBLIC_PROJECTILE_MOTION_PROBE=1` for the CPU velocity
comparison and `FIRESTAFF_DM1_PUBLIC_PROJECTILE_MOTION_GPU_PROBE=1`
alongside the public projectile Modern and GL probes. Use
`FIRESTAFF_DM1_PUBLIC_PROJECTILE_MOTION_TAA_PROBE=1` with the public
projectile host and follow-up probes to measure the union mask. The
sharp-source comparison uses `FIRESTAFF_DM1_MODERN_MOTION_BLUR=0`
and `FIRESTAFF_DM1_MODERN_SOURCE_SPRITE_LUMINANCE=1`.

## Optional wall ornament luminance

`FIRESTAFF_DM1_MODERN_WALL_SOURCE_LUMINANCE=1` calibrates the shaded
luminance of source-owned wall ornaments against their authenticated
indexed-palette colors. It uses the same bounded HDR gain as the other
source luminance paths. CPU and GL apply the correction only to opaque
ornament pixels, preserving the existing material ownership and shading
outside the mask. Adaptive exposure disables the calibration. Changing the
option invalidates temporal history.

With `FIRESTAFF_DM1_WALL_ORNAMENT_HOST_PROBE=1` and
`FIRESTAFF_DM1_WALL_LUMINANCE_PROBE=1`, two original PC34 poses measured
RGB MAE 26.917 to 19.219 (14,712 pixels) and 23.765 to 16.942
(2,560 pixels). Adding `FIRESTAFF_DM1_WALL_ORNAMENT_GPU_PROBE=1` measured
23.734 to 16.945 on GL for the latter pose. No ornament ownership changes
were detected. The two other sampled poses contained no ornaments.

These are selected static poses with TAA and adaptive exposure disabled.
Broader dungeon coverage, temporal behavior and default enablement remain
unverified.

## Optional source door panel luminance

`FIRESTAFF_DM1_MODERN_DOOR_SOURCE_LUMINANCE=1` calibrates the shaded
luminance of the authenticated panel preview. The live option applies only
when the existing D1 GPU panel gate is requested and adaptive exposure is
off. It does not open additional door poses. Toggling it invalidates history.
The CPU panel overlay and GL panel shader use bounded source-luminance gain
while retaining their respective source alpha boundaries.

Run `test_dm1_modern_door_panel_gl` with the original PC34 archive,
`SDL_VIDEODRIVER=offscreen` and
`FIRESTAFF_DM1_DOOR_LUMINANCE_PROBE=1`. Across 24 source panel fixtures
covering three depths, two opening directions and four states, both paths
reduced RGB error against the indexed source samples with unchanged masks.
For D1 vertical state 3, CPU RGB MAE changed from 40.624 to 19.495 and GL
from 39.411 to 18.774. These are fixture measurements with fixed exposure
and no temporal accumulation. Live campaign coverage and HDRI environments
remain unverified. The option remains opt-in.

## Optional wall ornament temporal rejection

`FIRESTAFF_DM1_MODERN_WALL_SOURCE_TEMPORAL=1` extends source-detail
history rejection to opaque wall ornament pixels. It requires
`FIRESTAFF_DM1_MODERN_SOURCE_LUMINANCE=1`, source wall ownership and
fixed exposure. CPU merges ornament luminance into the temporal detail
page. GL writes the same quantized luminance to its existing metadata
attachment. Changes larger than 12 luminance levels reject individual
history taps. Toggling the option invalidates history.

With `FIRESTAFF_DM1_WALL_ORNAMENT_HOST_PROBE=1` and
`FIRESTAFF_DM1_WALL_TEMPORAL_PROBE=1`, the projectile-impact test
selects colors from two original PC34 ornament pages and constructs a
controlled luminance change. The CPU history error in normalized HDR
changed from 0.341961 to 0 and from 0.570980 to 0 for the two samples.
The test uses synthetic temporal frames with original-media colors.
Actual animated ornament transitions and GL temporal output remain
unverified.
