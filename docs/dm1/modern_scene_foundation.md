# DM1 modern scene foundation

Related renderer notes cover [depth of field](modern_depth_of_field.md),
[planar water](modern_planar_water.md), [display scaling](modern_display_scaling.md)
and [external authoring tools](modern_external_tools.md).

`dm1_modern_scene` is an optional geometric renderer. It accepts a 32 × 32
solid-cell map, camera pose, and material IDs matching the builtin
`m11_v22_material_get()` index order. The caller owns its linear HDR color,
depth, world-normal, velocity, and material-ID buffers. A deterministic CPU
reference casts wall, floor, and ceiling geometry into those buffers. The
classic PC34 bitmap renderer and gameplay state are untouched.

The live Modern DM1 view renders its dungeon at 896 × 544 and presents it
in a 1280 × 800 frame. Geometry, lighting, temporal history and postprocessing
use native viewport pixels. The interface retains the source presentation
through EPX reconstruction. Original mode continues to use its source grid.

When full scene admission fails, the Modern presenter can relight the
source-owned static surfaces at the same native resolution. Unsupported
pixels retain the source palette, with EPX substitutions restricted to
neighbors in the same source lane. The GPU path resets temporal history for
this partial presentation, and a failed GPU draw rebuilds the frame on the
CPU. Unsupported objects can still appear as source sprites. This path does
not establish complete 3D coverage or temporal reconstruction.

The GPU and CPU paths share the source ownership page at 4 × 4 pixels per
source pixel. Modern reconstructs ornament pigment within those boundaries and
uses seamless 256 × 256 stone maps, mipmapped on the GPU. The
[scanned stone grain](modern_stone_grain.md) supplies additional surface detail.
Individual ornament geometry and unregistered items remain open.

The stone maps include a height channel for bounded parallax relief. Relief
fades with distance and applies only to the built-in stone materials. It
changes shading coordinates without changing source ownership or geometry.

The DM1 GL adapter accepts 448 × 272 and 896 × 544 frames for PC34 source
geometry. It maps the original 224 × 136 surface, ornament and cutout masks
to 2 × 2 and 4 × 4 pixel blocks respectively. At 896 × 544 the GPU renders
and presents at the requested size, including temporal history. The caller
must supply a matching frame, output stride and scaled overlay coordinates.

For a drawable of at least 1920 × 1200, the live adapter also shades
geometry at 1792 × 1088. Both dimensions must reach 1.5 times the canvas
size, so 3840 × 2160 and 5120 × 1440 qualify while 3840 × 1080 does not.
Resizing across the threshold resets temporal history. The extra HDR and
depth targets take about 22 MiB and remain allocated for reuse. The
896 × 544 resolve, readback and 1280 × 800 canvas retain their dimensions.
This adds shading samples without expanding the field of view.

At 448 × 272 the adapter draws geometry at 896 × 544 by default.
It averages the four linear HDR samples that match the center material,
using the center color if none match. This preserves the original 448 × 272
silhouette, depth, normals and motion. It smooths shading within a material
and keeps the base mask edges sharp. Set `FIRESTAFF_DM1_MODERN_SSAA=0`
to skip the extra draw or set it to 1 to request it at either size. An unavailable HD target
also leaves the regular draw active. Direct GL backends use one sample
unless `dm1_modern_gl_set_supersampling(backend, 2)` succeeds.

Modern source-surface smoothing also interpolates authored luminance between
neighboring samples with the same surface owner. It retains the original
ownership mask and leaves Original mode unchanged.

The material contract includes base color, roughness, metallic, and optional
albedo, normal, roughness, and metallic textures. Roughness and metallic maps
use the linear red channel. The metallic map multiplies the material's
metallic factor. OpenGL packs the map into the green channel of the
roughness texture array when supplied. An optional equirectangular linear HDR
environment provides a directional lookup. The reference shader computes a
GGX direct-light term, approximate environment diffuse and specular terms,
distance haze, and an ACES-inspired output transform. Missing textures use
material constants. The first corridor scene needs no private art assets.

When a point light is active, the GL adapter renders in-range creature and
floor-item meshes into a 256 × 256 depth cubemap per face. Each face uses
the current posed triangles, with conservative bounds to skip unrelated
faces. Filtered radial-depth comparisons attenuate the point light on
walls, floors, ceilings, doors and wall ornaments. The separate grid map
still handles wall blockers and the floor contact pass remains available.
Billboards cast no rectangular shadows. Mesh self-shadowing and shadows
from the directional light are outside this pass. Camera visibility masks
still govern on-screen ownership, while the light sees complete triangles.

Set `FIRESTAFF_DM1_MODERN_MESH_SHADOWS=0` before adapter creation to skip
the cubemap. Direct GL callers can opt in with
`dm1_modern_gl_set_mesh_shadows(backend, 1)`. The adapter skips the pass
when no caster reaches the light or the depth target is unavailable.
The CPU path retains grid and floor contact shadows.
`dm1_modern_mesh_shadows` exercises the moving light and caster, the
imported chest, supersampling, disabled lights and billboard exclusion.

### Atmospheric perspective and local light

Both PC34 Modern presenters enable `Dm1ModernAtmosphere` in rooms with
validated stone and ceiling light. They use a density of 0.045 per cell,
a height falloff of 1.2 and a maximum opacity of 0.115. The live room
palette controls ambient scattering. The local emitter follows torch and
magic power from ReDMCSB PANEL.C F0337 lines 400–422. Set
`FIRESTAFF_DM1_MODERN_ATMOSPHERE=0` before launch to disable the layer.
Direct callers still start with zero density.

CPU and OpenGL integrate exponential height density from the eye to the
actual surface hit. An oblique path covers more air than its projected
depth suggests. A ray toward the floor also crosses denser air than a
ray toward the ceiling. The renderer applies Beer–Lambert extinction to
linear HDR color. It estimates isotropic single scattering at four
midpoints inside the intersection of the ray segment and the local
light sphere. Each midpoint checks the grid shadow map before applying
the lamp's inverse-square attenuation and smooth radius cutoff.

A dedicated test places the receiving wall outside the source radius.
The lit air adds 0.007322 linear red on CPU and 0.007324 on OpenGL.
A side wall between the light and the sampled air reduces both differences
to zero. A second check compares the height integral on two oblique rays
with 128-step numerical quadrature. The native Chani torch route covers
the full and progressive presenters at ticks 372 and 378, torch removal
and replacement, all six light banks, burnout and combat. With the new
layer disabled, the two 1280 × 800 host frames and indexed inputs matched
the previous implementation byte for byte on each backend.

Grid walls shadow the air under local lights. Their volume shadows
ignore fine mesh silhouettes and openings within a grate. A ceiling pit connects
dungeon levels. Sunlight through it would need evidence of a lit opening
above. The native PC34 renderer only uses the room and local emitter.

### Directional shafts in authored scenes

A scene author can use `Dm1ModernScene.skyAperture` to admit the scene's
existing directional light into the air and onto surfaces. Its rectangular
bounds lie at the ceiling height of 0.5. Set `minX`, `minZ`, `maxX` and
`maxZ` in world cells. Each entry of the 8 × 8 `transmission[z][x]`
array gives the amount of light that passes through that canopy texel,
from 0 for opaque to 255 for open sky.

Without valid bounds, the renderer retains its ordinary directional
lighting. The same applies to a PC34 source surface page. With valid
bounds, the renderer treats the directional source as sunlight. It
projects each surface hit toward the opening, tests the canopy and
walks at most eight solid grid cells to the sky. The resulting fraction
scales both diffuse and specular sunlight. A closed canopy blocks both.
Environment light, emission and local sources remain independent.
The renderer applies the surface test even in clear air.

The author supplies the geometry, light and atmosphere. This feature
leaves ceiling geometry intact. The direction must point up toward
the light. The sum of the absolute X and Z offsets per unit rise must
be at most four cells. A light outside these limits contributes no
sunlight through the aperture. Zero atmospheric density disables
scattering. Native maps never infer an opening from a ceiling pit.

Both backends project the eye-to-hit segment onto the aperture along
the light direction. They clip to the bounds before integrating eight
midpoints. Each midpoint queries the canopy and walks at most eight
grid cells toward the ceiling to reject solid blockers. A shaft cannot
reach a hit in front of it. The GL pass uses uniforms for the canopy
and solid-cell bits. It adds no render target or shadow pass.

In the 96 × 64 authored test scene the added linear red radiance at the
centre was 0.088853 on CPU and 0.088806 on GL. Closing half of the canopy
reduced it to 0.044427 and 0.044373. Closing the entire canopy, inserting
a side wall or moving the opening behind the first wall reduced it to
zero. Removing the side wall restored the original signal. A CPU check
also covers a light entering from the opposite side and a translucent
canopy. The PC34 Chani torch route retained byte-identical indexed inputs
and 1280 × 800 host frames at ticks 372 and 378 on both backends.
The clear-air fixture uses a lit wall and floor. Opening the entire sky
reproduces the ordinary direct response at both samples. With a single
open texel at (7,0), only the wall receives sunlight. Setting all texels
to 128 admits 128/255 of the direct light. Closing the canopy, blocking
the sky with a side wall or moving the aperture outside the projection
gives the same two samples as switching off the directional source while
retaining local light.

The aperture is an explicit scene input. ReDMCSB DUNVIEW.C F0112,
lines 4361–4363, calls F0154 one level up and requires a valid map with
an open C02 pit there. This is evidence for an inter-level opening.
It provides no sky illumination value. Native source-owned scenes
continue to bypass the authored aperture.

For one bare, vertically sliding D1 G248 preview, CPU and GL
light rays test the panel at the cell centre. The slab axis follows
DUNGEON.C F0172. The closed rectangle covers the first 86 rows of
the 96 × 88 panel. Texture U follows the west-facing X slab and
south-facing Z slab and stays fixed for the reverse ray.

DUNVIEW.C F0111:4317–4335 selects the vertical child zone by door
state. The [C696 clip](../../src/engine/dm1_modern_door_zone.c) places
the closed image at viewport row 16. The three lifted slices start
one row higher, at viewport row 15. Their F0635 source offsets are
21, 43 and 65. At viewport row 16, the light ray therefore reads
source rows 22, 44 and 66. Index 10 and the cleared space below the
panel pass light. The frame beyond the closed rectangle stays opaque.
A stale state, unsupported graphic or ornament keeps the solid-cell
shadow.

The [CPU test](../../tests/test_dm1_modern_closed_grate_source.c)
uses map 0 (5,9) to select G248. It isolates the undecorated panel
and supplies a controlled sky. Both directions matched all 8,256
samples per state, including the clear space below each raised edge.

| State | First source row at viewport row 16 | Light passes | Light blocked |
| ---: | ---: | ---: | ---: |
| 4 | 0 | 3,802 | 4,454 |
| 3 | 22 | 5,013 | 3,243 |
| 2 | 44 | 6,175 | 2,081 |
| 1 | 66 | 7,276 | 980 |

The [CPU and GL panel test](../../tests/test_dm1_modern_door_panel_gl.c)
uses the original G248 alpha mask on a side door. The wall probe hits
a bar at (15,3) and sees light through rows 25, 47 and 69. The fog
probe hits the same vertical bar at column 26 in rows 27, 49 and 71.
Only state 1 lifts the panel above that ray. The separate synthetic
half-mask check halves the shaft contribution. Split and decorated
grates, general mesh shadows and native daylight remain unverified.

### Postprocessing

An optional CPU postprocess consumes the produced buffers with explicit
strengths for a local bright-pass bloom, velocity-sampled blur, and a
depth/normal-based contact occlusion approximation. A caller-owned scratch
buffer keeps it allocation-free. These are bounded screen-space effects, not
physically accurate contact shadows or full temporal reconstruction.

By default, the live GL host reads its HDR/depth/normal/velocity buffers back
and uses the CPU postprocess. An optional GL presentation path can instead tone
map and apply a local bright-pass bloom and three-sample velocity blur before
LDR readback. The optional GPU presentation can also apply the CPU-reference
four-neighbor depth/normal contact occlusion. A separate opt-in GPU temporal
resolve reprojects HDR history using velocity, depth, normals, and a
neighborhood clamp. A separate bounded GL presentation API can apply the
source primitive floor shadow in linear HDR before temporal resolve and the
other post effects. The live host can opt into GPU presentation for validated
non-temporal, no-contact scenes with
`FIRESTAFF_DM1_MODERN_GPU_PRESENT=1`; unsupported combinations retain CPU
postprocessing. The combined GPU path still needs live original-media object
visibility and full-frame parity checks.
Both paths use bounded
approximations rather than multiscale bloom, full scene-space ambient
occlusion, or physically accurate motion integration.

An optional `dm1_modern_exposure_update()` samples every other HDR pixel into
a 64-bin log-luminance histogram, trims the darkest and brightest 5%, and
adapts a caller-owned exposure toward a configurable middle gray. Pass its
value to the existing tone mapper; reset it after camera cuts or scene changes.
A 448 × 272 local benchmark measured
14.3 ms for 100 updates (~0.14 ms/update), excluding rendering and readback.
The live host can enable exposure explicitly with
`FIRESTAFF_DM1_MODERN_EXPOSURE=1`; it remains off by default.

A separate temporal resolve keeps caller-owned HDR, depth, and normal history.
It reprojects by the current velocity buffer using bilinear history taps.
Each tap is checked against depth, normal and available material identity.
Rejected taps reduce the history weight. The resolve clamps history to the
current 3 × 3 color range and exposes an
explicit camera-cut reset. This is a temporal accumulation foundation; the
host must supply stable animated-object velocities before it can be called
full temporal antialiasing. The camera carries current and previous subpixel
jitter in pixel units. CPU rays, sprite projection, GPU clip positions, and
both motion-vector paths use those values. `dm1_modern_camera_advance_jitter()`
supplies a repeating eight-sample Halton sequence and shifts the prior
offsets. The host must call it once per Modern frame and reset temporal
history after camera cuts.
Motion blur can run after temporal resolve. Its velocity excludes the
current-minus-previous camera jitter, so a stationary jittered view remains
sharp. CPU callers set the jitter delta in `Dm1ModernPostFx`. The OpenGL
renderer derives it from the camera used for the rendered frame. Modern
presentation uses five weighted subpixel taps with depth and material
rejection. The legacy three-tap mode remains available to other callers.
Both backends skip blur if the previous point was behind the camera or
within 0.01 world units of its projection plane, or if either jitter-corrected
motion component exceeds the corresponding viewport dimension. OpenGL
stores an offscreen vector in the finite RG16F range so temporal resolve
also discards invalid history. Discrete game camera cuts already reset the
previous camera independently.

The 3 × 3 temporal neighborhood clamp now scans RGB together once per pixel.
On a bounded 448 × 272 synthetic frame, 30 resolves measured 86.4 ms before
and 72.5 ms after on the local CPU; the final HDR byte hash was identical.
This microbenchmark excludes scene rendering, postprocessing, and presentation.
For widths up to 512 pixels, a separable horizontal/vertical clamp now uses
three bounded scanline buffers (36 KiB stack) and preserves the direct 3 × 3
fallback for wider frames. At 448 × 272 the same 30-resolve benchmark measured
73.1 ms before and 59.3 ms after this pass, with the same final HDR byte hash.
The focused test compares fast and direct paths exactly at widths 512/513.

Modern presentation binds a compact CC0 castle-cellar HDRI. Its diffuse and
GGX specular prefilters are built once and shared across frames. CPU and
OpenGL use the same radiance image. See [cellar image lighting](modern_cellar_lighting.md)
for provenance and reproduction. The older presentation retains the synthetic
atrium, whose in-memory generator matches the `synthetic_atrium.pfm` fixture.
Explicit preview bundles can replace the built-in environment.

The Modern host enables subtle primitive floor contacts at strength 0.6.
The CPU contact pass projects conservative horizontal bounds for each
primitive and retains the full width near the camera plane. A focused test
compares the result against per-pixel evaluation at four orientations and
with subpixel jitter.

This foundation does not yet include complete door/creature/item geometry,
general 3D shadow maps, probe or screen-space reflections,
or complete temporal antialiasing.
The velocity buffer supplies camera-motion data for later
postprocessing; moving objects need their own previous transforms. Dynamic
resolution and quality settings should precede expensive full-scene effects.

The module is independent of the classic presentation path so emulator pixel
parity remains an explicit selectable mode. Modern mode integration should
map dungeon cell types through the existing V2.2 shape/material bridge and
never change collision, timing, item ownership, or other game state.

The reference geometry now distinguishes solid wall cells, recessed closed
door panels, lower pit floors, and shallow stair treads. A bounded list of
camera-facing creature, item, and projectile billboards can be depth-tested
against that geometry. Each billboard records current and previous position,
material ID, and optional reviewed sprite art; missing art uses neutral
material color. These are provisional shapes, not source-authenticated object
models or animations.

Closed source-class doors in the CPU renderer have an inset dark double-leaf
slab, stone jamb and lintel, center seam, iron bands, and paired handles.
The slab uses the door material's procedural or reviewed texture slots and
the frame uses stone. These are geometric/procedural placeholders, not the
authenticated classic door artwork.

`dm1_modern_scene_bridge` performs that mapping through
`m11_v22_shape_for_cell()` and `m11_v22_material_get()`. The host supplies the
live door/fake-wall blocking state; the bridge never decides gameplay
collision. A texture resolver is opt-in and should accept only reviewed source
art. Wall, floor, and door materials have deterministic, tileable 16 × 16
synthetic albedo, normal, and roughness maps owned by the scene. Reviewed
textures take precedence per slot; other material classes retain a small
2 × 2 fallback. Scene-owned texture pointers require reinitialization after
copying a scene struct. The bridge is a separate
link unit because it depends on the V2.2 shape library; classic M11 users do
not need that dependency.

`dm1_modern_reviewed_assets` accepts only an admitted V2.2 runtime art gate
whose manifest path matches the active finished-art gate. For the source-backed
wall, floor, and door material IDs, it decodes only slots classified REAL by
that gate, bounds source PNG dimensions to 2048 × 2048, and downsamples each
to an owned 64 × 64 RGBA texture. `dm1_modern_reviewed_texture()` is the
resolver passed to `dm1_modern_scene_bind_v22_materials()`. Missing,
placeholder, or undecodable slots retain the procedural scene maps. The
asset owner must outlive every scene bound to its pointers; reloading assets
requires rebinding scene materials and uploading GPU materials again. This
path reads admitted installed files only and never extracts game media.

## Optional OpenGL prototype

`dm1_modern_gl` is a separate SDL OpenGL 3.3 core backend. It compiles small
GLSL shaders at runtime, avoiding a mandatory external SPIR-V toolchain. It
builds bounded wall faces plus floor and ceiling quads from the same scene
grid, shades base color/roughness/metallic with a GGX direct-light term, and
draws to real GPU HDR RGBA16F, unsigned material-ID, and 32-bit depth
attachments, plus floating world-normal and motion-vector attachments.
Optional readback populates the shared HDR, depth, normal, velocity, and material
buffers. It does not modify the classic SDL texture renderer.

The OpenGL prototype uploads reviewed albedo/normal/roughness texture slots
from the shared material contract into small per-material texture arrays.
Missing maps use neutral defaults. It also uploads an optional linear HDR
equirectangular environment and samples a reflection direction. Materials
must be reuploaded explicitly after asset changes; normal frame rendering
does not upload textures again. A bounded moving point light adds distance
falloff; the shared depth/normal postprocess supplies approximate contact
occlusion, and the shared temporal resolver can use GPU readback with camera
motion. Environment reflections use a bounded 128 × 64 GGX importance-sampled
prefilter with seven mip levels and a 64 × 64 numerically integrated BRDF LUT.
Both are computed on material upload; the environment is sampled by roughness
at render time. This is a finite-sample split-sum approximation, not an exact
path-traced reflection. The point light uses a 512-direction radial depth map
built each frame from the same 32 × 32 solid-cell state as camera geometry.
It shadows full-height walls and blocking doors, including source-class cells
mapped by the bridge. This 2.5D map assumes the light is within corridor
height; it does not shadow raised objects, ceilings, billboards, or lights
above walls. A full cubemap would require six light-facing mesh passes and
dedicated dynamic occluder geometry. Reflections are not
physically accurate. The GPU backend submits centered source-class doors as
inset double slabs with stone frames. Creature, item, and projectile primitives
use bounded camera-facing quads with depth, material ID, normal, and motion
attachments. Optional reviewed RGBA sprites are sampled from a 64 × 64 layer
per primitive, with alpha cutout; without them the material provides a neutral
placeholder. Doors use a cardinal plane chosen from the camera side, and
sprites do not supply authored 3D meshes or animation. Unsupported source
states still require a classic or CPU fallback. The backend requires a current
SDL_GL 3.3 context and remains a renderable foundation rather than a complete
AAA pipeline.

One static creature study is available to the optional GPU path: source
creature type 1, the ReDMCSB swamp slime. The caller must set
`Dm1ModernPrimitive.sourceCreatureType` from the source group record. A
reproducible generator in `tools/dm1_modern_generate_study_mesh.py` bakes the
repository's reviewed `swamp-slime.glb` into bounded positions, normals,
vertex colours, triangle indices, and per-vertex roughness. The GPU scales it
to the source primitive's placement and dimensions and writes the same depth,
material ID, normal, and velocity attachments as other geometry. Other types
still use the reviewed sprite or neutral billboard. The study is a static
rest pose without animation, normal texture, or authored distance variants;
its vertex normals and four GLB material roughness factors drive the PBR
shader. It does not replace source gameplay or authenticated classic art.
The GLB contains no UV coordinates, images, samplers, normal texture, or
roughness texture. The Blender study instead uses object-coordinate Noise
through a Bump node on selected surfaces; that graph is not in the GLB.
`creatureMeshDetailStrength` defaults to zero. When explicitly enabled, the
GPU samples a deterministic 64 × 64 procedural tile in three planes using
mesh-local positions and blends subtle normal and roughness variation. This
is a bounded visual approximation, not an exported or reviewed material map.
Geometry, material ID, depth, and gameplay are unchanged by this option.

For source-class doors, the GPU stone jamb extends beyond the tile by a
camera-distance-dependent amount. This matches the CPU ray marcher, which
advances an oblique door hit from the tile entry face to its center; it is a
view-dependent parity measure rather than physical door geometry.
In the original map-0 door at party `(1,3,N)`, the CPU marcher hits the door
cell `(1,2)` at its entry edge, then advances the ray to the door center
without checking the adjacent wall `(2,2)`. The GPU depth test correctly
keeps that wall in front of the projected stone wing near the right viewport
edge. Its west-facing normal also receives less direct light, so the two
views visibly diverge. Closed source doors therefore remain on the CPU
presentation path until source-faithful door visibility is resolved; the GPU
door geometry is an opt-in prototype.

The CPU reference now builds the same radial depth map when a point light is
active, so wall contact occlusion can be compared on both paths. An optional
`pointShadowSoftnessRadians` samples three angular directions around the
receiver; zero keeps the original hard shadow. This is a bounded penumbra
filter, not a physical area-light integration: it cannot resolve vertical
occluder shape or dynamic object shadows. A focused hidden-GL test verifies
that a wall blocks floor illumination and that CPU/GPU softness deltas agree.
On the local 448 × 272 CPU corridor benchmark, 30 point-lit frames measured
0.31 seconds before the CPU shadow and 0.35 seconds with 0.08-radian softness.
The 320 × 200 offscreen GPU 50-frame timing rounded to 0.07 seconds both
before and after; that coarse result does not establish a GPU cost ceiling.

The GL projection uses the same horizontal field-of-view convention as the
CPU reference. A same-scene 448 × 272 corridor check found zero material-ID
mismatches across 121,856 pixels and negligible depth error. This verifies
geometry/projection agreement for that bounded scene; lighting and full DM1
art parity still require separate comparison.
An adjacent-solid near-wall case exposed a mesh culling mismatch: the CPU
marcher skips the camera's starting cell and hits the next solid boundary,
while the GL mesh had omitted faces between solid cells. GL now submits every
bounded solid-cell face but skips the camera's own solid cell. At camera
(1.5, 3.5) facing east with both the party cell and east neighbor solid,
CPU and GL center depth both read 0.5 tile and the same inward-facing normal;
the 448 × 272 reference has zero material-ID mismatches and HDR MAE 0.0015.
The CPU and GPU shaders now use the same tangent basis for normal maps. On the
same 448 × 272 scene with identical materials, environment, and directional
light, linear HDR RGB mean absolute error across 365,568 channel samples fell
from 0.0061 to 0.0025; the 99th-percentile absolute error fell from 0.0392
to 0.0077. Remaining differences include texture sampling and approximated
environment specular lighting. This is a corridor reference, not a live art
parity result.

`dm1_modern_gl_adapter` owns a hidden SDL_GL 3.3 context and lazily creates or
resizes the backend for a caller-owned `Dm1ModernFrame`. It restores the
caller's prior GL context after each render and returns zero on failure for
the host's CPU fallback. The host supplies a material revision number and
increments it when texture pixels, environment, or material constants change;
grid, camera, and light values are read each frame. Rendering currently reads
HDR, depth, and material IDs synchronously from the GPU, plus normal and
velocity when their frame buffers are present. This transfers several bytes
per pixel and can stall the GPU; the hidden-window 96 × 64 adapter smoke took
about 0.07 seconds for initialization and 22 frames on the local offscreen
driver, which is not a production frame-time estimate. The adapter requires
SDL video already initialized on the render thread and does not change the
classic renderer's window or context.

The host-facing `dm1_modern_backend_registry` contains only a callback and
caller pointer. Core M11 code can request a Modern frame through it and use
the CPU reference when it returns zero. The desktop application registers the
offscreen GL adapter at startup only when the optional GL target is built,
then unregisters and destroys it after M11 exits. M11 tests therefore have
no GL link dependency. Registration and rendering occur on the application
render thread; the registry is not a cross-thread dispatch queue.

Local feasibility check: SDL3 3.4.14 created a hidden OpenGL core context on
Mesa 4.6/GLSL 4.60. The hidden-window test rendered a 96 × 64 corridor into
all three offscreen attachments and read back finite HDR/depth and both wall
and floor material IDs. Follow-up smoke tests change reviewed map slots,
the HDR environment, and a point light and verify offscreen pixels change;
they also read nonzero world normals/camera velocity and pass the frame through
the depth-aware temporal resolver. A local 50-frame 320 × 200 render and
readback benchmark of all five attachments took 0.06 seconds with optimized
code on this host. This excludes the full application and is not a gameplay
frame rate.

## Live Modern DM1 frame timing

The original PC 3.4 DM1 media was launched in the 640 × 400 Modern presentation
with `FIRESTAFF_DM1_MODERN_3D=1` and SDL's offscreen video driver. The Modern
viewport was 448 × 272. A scripted series of actual HUD clicks alternated
`click:610:270` (turn right to west) and `click:495:270` (turn left to south),
with `wait:30` between clicks. The run used `--duration 11000`; eight of the
eleven scripted turns completed. Source outcome serials 1, 3, 5, and 7 all
reported `turned=1` at map 0, party (1,3), facing west. The intervening south
frames used the classic fallback because nearby source visuals remain outside
the geometric preview. The values below are `draw-to-present-return-ms` from
those four west-facing source outcomes, including the Modern render and SDL
present call; physical display scanout was not measured.

| Mode | West frame times (ms) | Warm median (ms) | Warm worst (ms) |
| --- | --- | ---: | ---: |
| CPU preview | 16.233, 14.739, 15.615, 14.708 | 14.739 | 15.615 |
| GPU preview, `FIRESTAFF_DM1_MODERN_GPU=1` | 56.914, 8.698, 9.632, 9.751 | 9.632 | 9.751 |
| CPU temporal resolve, `FIRESTAFF_DM1_MODERN_TAA=1` | 17.631, 16.047, 16.213, 15.610 | 16.047 | 16.213 |

Warm statistics exclude the first west frame. The first GPU frame paid a
56.914 ms context/upload cost; subsequent west frames stayed below 10 ms in
this small sample. Warm temporal resolve added about 1.3 ms to the CPU median.
Each west frame followed a south-facing classic frame, so the host reset its
temporal history before the next west frame. These values measure resolve and
reset overhead, not stable multi-frame temporal accumulation. GPU and temporal
resolve remain separate opt-in flags. A prior same-pose west capture had exact
HUD pixels and CPU/GPU viewport RGB mean absolute error 2.02; this timing run
did not capture screenshots.

### Stable temporal-history replay

To measure accumulation rather than repeated resets, a second original-media
run made one actual `click:610:270` turn from the Hall start to map 0,
party (1,3), facing west, then held that pose for `--duration 12000`. The
640 × 400 offscreen presentation used the same 448 × 272 Modern viewport.
`FIRESTAFF_DM1_MODERN_3D=1` was set in both runs; only the second added
`FIRESTAFF_DM1_MODERN_TAA=1`. Temporary, uncommitted instrumentation timed
each complete Modern host presentation with `SDL_GetPerformanceCounter` and
recorded camera-cut, history-valid, and jitter counters. It was removed from
the shared checkout after the test. The timer includes scene setup/render,
postprocessing, tone mapping, HUD composition, and the SDL present return;
it excludes source outcome/draw time and physical display scanout.

Both runs presented 22 Modern frames at the fixed pose. Frame 1 was a camera
cut. TAA reused valid history on all following 21 frames (`cut=0`) and
advanced the Halton jitter counter to 22. Fixed exposure and CPU rendering
were used in both runs; GPU and eye adaptation remained off.

| Mode | First frame (ms) | Warm median (ms) | Warm worst (ms) |
| --- | ---: | ---: | ---: |
| CPU preview, TAA off | 17.149 | 15.640 | 18.171 |
| CPU preview, TAA on | 18.012 | 17.125 | 18.331 |

Warm statistics cover frames 2–22. TAA added 1.485 ms to the warm median
and its 17.125 ms median exceeded the 16.7 ms frame target on this host.
The final TAA viewport differed from the fixed-view screenshot by RGB mean
absolute error 0.342, while every pixel outside the viewport, including the
HUD, matched. Both runs reported the same source turn outcome (`turned=1`,
`moved=0`). TAA remains opt-in; this receipt verifies history reuse and
input/HUD isolation, not a sustained 60 FPS guarantee.

## GL wall overdraw

For a source-owned camera centered in a cell and facing a cardinal
direction, GL submits static grid rows in increasing camera depth. A
full-height solid wall hides its far faces because the camera is inside
the vertical span of the wall and its first visible face lies beyond
the near plane. The renderer keeps the complete geometry for doors and
leaves primitive order unchanged. Wider fields of view above 1.6 radians,
jitter above one pixel and non-centered cameras retain the all-face path.

A temporary offscreen profile on the integrated Radeon of a Ryzen 9
9950X3D isolated the PC34 mixed 12× encounter at map 2 (28,11,W).
Synchronizing the original passes separately attributed roughly 90 ms
to geometry and 16 ms to postprocessing. Readback took about 2 ms and
the test visibility checks took under 0.1 ms. The timing comparison
used eight warm compositor calls per build without those synchronization
points. Mean time fell from 116.1 ms to 61.4 ms. This measurement excludes
window presentation, input and simulation. The result varies with
scene depth, hardware and driver.

## GL bloom and ambient occlusion

The four-neighbor bloom and contact ambient occlusion filters share
one loop over neighboring pixels. The shader fetches normals only
when the depth difference can contribute occlusion. Gaussian bloom
retains its own 3×3 weights. The test compares these combinations
against CPU output using exact half-float input values and the
rendered depth and normals.

On the same integrated Radeon and 12× mixed encounter, four batches
of 16 warm calls per build averaged 62.7 ms before and 59.2 ms after
the change. These measurements include the entire offscreen compositor.
One of the four batches was slower with the new shader. Timings depend
on the driver and hardware.
