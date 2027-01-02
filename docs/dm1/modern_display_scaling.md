# Modern DM1 display scaling

## Display setup

Select Modern for DM1, CSB or DM2 in the launcher. The 21:9 and 32:9
choices are available in Modern mode only. For DM1, select `32:9` as the display aspect
to enable the extended world view on widescreen and ultrawide displays,
including 16:9 and 21:9. `21:9` limits them to that width. The launcher's **Resolution** row offers
`3840x2160` followed by `3840x1080`, `5120x1440` and `7680x2160`.
Resolution is saved separately for each game. Earlier saved selections
retain their original indices.

Resolution sets the presentation target. The **Aspect** setting enables
the side views, and the window or desktop determines the actual drawable.
Changing resolution leaves the window size unchanged. The shared indexed
presenter accepts up to 8192 pixels across with a 16,777,216-pixel budget.
The largest target needs support for a 7680-pixel-wide texture when
uploaded at full size. The Modern scene still scales independently.

Windowed sizes can be requested with
`firestaff --width 3840 --height 2160` or, for a 4K-height ultrawide,
`firestaff --width 7680 --height 2160`. The latter requires a display and
GPU that support that drawable size. Window and drawable sizes can differ
on HiDPI systems.

The central HUD and controls retain their original proportions. Modern
continues the dungeon in the [side bands](DM1_MODERN_ULTRAWIDE.md#side-views)
at every position. GPU scene scale
can adapt to frame time. Set `FIRESTAFF_DM1_MODERN_DYNAMIC_SCALE=0` to
disable adaptive scaling for the central scene.

## FSR 1

Set **Scaling filter** to `FSR 1` in the launcher or the F10 panel to upscale the
DM1 Modern dungeon view with AMD FidelityFX Super Resolution 1.0. It is off by default
and needs the OpenGL renderer. The adaptive scene can then shrink to 4×
instead of 6×, also on canvases of 6×, and it skips supersampling at 4×.
The larger steps between samples are filled by edge-adaptive upsampling and
sharpening ([shader source](../../src/engine/dm1_modern_fsr_gl.inc)). At 12× a 4×
scene is a threefold enlargement per axis, more than the twofold maximum
that AMD recommends, so fine stone detail gets softer while the frame rate is low.
In the measurement below, FSR 1 helped at 1920×1080 and cost time at 3840×2160.

FSR runs on the finished viewport and only uses pixels that the Modern
scene owns. The HUD, native sprites, door panels and side views are not
upscaled by it. With HDR output, and in every other game or presentation,
the setting behaves as linear filtering. If the shaders or targets are
unavailable, the nearest expansion remains.

## Real-ESRGAN in V2.1

Set **Scaling filter** to `REAL-ESRGAN` to draw the DM1 and CSB V2.1 dungeon view with
the Real-ESRGAN network `realesr-general-x4v3`. It is off by default. Every
other game and presentation treats the setting as linear filtering, except
Original and V2.0, which keep nearest expansion.

- The original 320×200 page stays the source. Only the 224×136 dungeon view
  goes through the network, at 4×, and is then fitted to the window. The HUD,
  inventory, portraits and dialogs use the smooth HUD scaler of Modern mode,
  because the network blurs small faces.
- The page keeps its 8:5 shape in a window of another shape.
- The mean color around each source pixel is moved back to the original color.
- A background thread at low priority does the work, on half of the logical
  cores and at most eight. Until a view is ready the smooth HUD scaler draws
  it. If only part of the view changes, only that part is redone.
- The last 48 views stay in memory. No picture is written to disk.
- It needs a compiler with GCC vector extensions (GCC or Clang). Other builds,
  and installations without the weights, show the smooth HUD scaler there too.

The weights are `assets-v2/upscale/realesr-general-x4v3.weights`, converted
by `tools/convert_realesrgan_weights.py`. `FIRESTAFF_UPSCALE_WEIGHTS` names
another file. Real-ESRGAN is BSD 3-Clause
([license](../../assets-v2/upscale/LICENSE)). Its authors trained the network
partly on DIV2K pictures, which are offered for academic research only.

`FIRESTAFF_NEURAL_TIMING=1 test_m11_dm1_neural_view_real` prints how long a new
view takes. Measured 2026-12-31 on a Ryzen 9 9950X3D (GCC 15.3) that was busy with
other programs (load 21 to 23 on 32 logical cores), three runs of 12 views:

| Window | Smooth picture shown | Network done | Slowest view |
| --- | --- | --- | --- |
| 1280×800 | 28–30 ms | 119–138 ms | 161 ms |
| 1920×1080 | 32 ms | 98–104 ms | 122 ms |
| 3840×2160 | 76–105 ms | 122–155 ms | 314 ms |

Peak memory was 226 MB in a 1920×1080 run.

## Side view and 4K frame times, 2026-12-30

`test_m11_dm1_modern_side_fill_real` with `FIRESTAFF_SIDE_FILL_TIMING=1`
turns the party every eighth frame. Commit 257237a7 was measured twice on
the integrated GPU of a Ryzen 9 9950X3D (Mesa 26.2.4, radeonsi) while other
programs kept the machine busy. Ranges are the means of the two 40-frame runs.
These figures predate FSR 1 and the skipped side columns.

| Drawable | Full scale | Adaptive | Adaptive, no carved stone |
|---|---:|---:|---:|
| 1920×1080 | 37 ms | 38 ms | 28–29 ms |
| 3840×2160 | 164–186 ms | 77–81 ms | 53–55 ms |
| 3440×1440 | 160–163 ms | 133–164 ms | 50–54 ms |
| 3840×1080 | 57–69 ms | 55–58 ms | 37–40 ms |
| 5120×1440 | 157–161 ms | 85–134 ms | 41–52 ms |
| 7680×2160 | 287–296 ms | 197–247 ms | 59–72 ms |

Single frames took 0.2 to 1.3 seconds at the ultrawide sizes.

Commit 7dcc2740 adds FSR 1, the skipped side columns and the cheaper carved
stone. It was measured the same way on the same machine, with a higher load
average of 27 to 46. Repeated runs differ by up to about 60%.

| Drawable | Full scale | Adaptive | FSR 1 | Adaptive, no carved stone |
|---|---:|---:|---:|---:|
| 1920×1080 | 39–47 ms | 40–42 ms | 29–33 ms | 23–33 ms |
| 3840×2160 | 117–144 ms | 50–60 ms | 70–96 ms | 54 ms |
| 3440×1440 | 84–100 ms | 64–82 ms | 46–65 ms | 38–41 ms |
| 3840×1080 | 55–61 ms | 38–61 ms | 40–42 ms | 26–34 ms |
| 5120×1440 | 96–102 ms | 60–73 ms | 39–49 ms | 37–45 ms |
| 7680×2160 | 199–203 ms | 52–68 ms | 73–74 ms | 55–58 ms |

FSR 1 was slower than nearest expansion at 3840×2160 and 7680×2160 in all four sets.
It uploads the scene, filters the 2688×1632 viewport twice and reads it back,
which costs more than the smaller scene saves (see the stage times below).

A still view of three Mummies (`FIRESTAFF_SIDE_FILL_POSE=1,28,20,3`) took
96–108 ms adaptive at 3840×2160, against 56–66 ms for a still view of a nearby
wall (`0,0,5,2`). At 1920×1080 the figures were 67–72 and 36–40 ms. The views also
differ in what else they show, and a game was using the GPU.

`FIRESTAFF_SIDE_FILL_STAGES=1` prints the time of each step. A build of the
same commit with equivalent timers gave these means on the same busy machine,
in milliseconds over two runs. The timers wait for the GPU after each step.

| Step | 1920×1080, wall | 1920×1080, Mummies | 3840×2160 full, Mummies |
|---|---:|---:|---:|
| Scene draw | 13 | 31–32 | 102–105 |
| Contact shadows, reflections, temporal filter | 6–7 | 10 | 39–44 |
| Tone map | 4 | 6 | 20–22 |
| Readback, edges, HUD, composition, upload | 9 | 11 | 29–46 |
| Scene binding | 3 | 4 | 3–4 |
| Vertices and their upload | 1–2 | 13–14 | 9–14 |
| Whole frame | 38–39 | 76–78 | 203–237 |

The 1920×1080 columns use adaptive scale. The FSR 1 step takes 21–27 ms at
3840×2160 and 5–8 ms at 1920×1080. These figures predate the kept dungeon.

## Kept dungeon

Most of the scene draw is carved stone. In a software OpenGL run of the Mummy
view, removing the Mummies only shortened it from about 950 to 790 ms, so an
open corridor is what costs time there, not the creatures.

`dm1_modern_still_gl.inc` therefore keeps the finished walls, floor, ceiling
and doors while the party stands still. Each of the eight steps of the temporal
jitter has its own color, normal, material and depth targets, at most 256 MB
together. At 2688×1632 only two of the eight steps fit. A later frame copies the
pixels and their depth back, and the scene pass then draws only creatures and
items. A first version left the stone to the depth test instead. That saved
nothing on an AMD chip, which shaded every covered pixel, probably because the
scene shader can discard.

A creature's shadow moves over still stone. With a party light, each step
therefore has a second color without the light's direct part, and the copy
blends the two by the current mesh shadow.

A key over the scene without its primitives and water clock, the camera, the
dungeon's vertices and the source pages decides whether a kept picture is
valid. The first frame after a step or turn is drawn as before. Side views,
planar water and supersampling do not use it. Set
`FIRESTAFF_DM1_MODERN_KEEP_STILL=0` to turn it off.

`dm1_modern_still_gl` compares every frame with a complete draw. All 487,424
pixels are equal within its tolerances, with and without a party light. In the
original Mummy view at 1920×1080 no pixel differed by more than 1 of 255, or by
more than 16 with FSR 1, which sharpens single pixels.

Frame times on the integrated AMD chip described above, as the median of five
alternating runs of 48 frames, in milliseconds. Other programs used the GPU in
some of the runs.

| 1920×1080, still party | Complete draw | Kept dungeon |
|---|---:|---:|
| No creatures, full scale | 42 | 27 |
| No creatures, adaptive | 40 | 25 |
| No creatures, FSR 1 | 36 | 28 |
| Three Mummies and torch, full scale | 73 | 49 |
| Three Mummies and torch, adaptive | 72 | 38 |
| Three Mummies and torch, FSR 1 | 55 | 54 |

The two steps for the dungeon and creatures took 2 instead of 16 ms without
creatures, and 10 instead of 37 ms with the Mummies. With a party light and
creatures, each jitter step draws two pictures the first time. That starts only
after four frames in one place, so it does not slow a walking party down. The
eight frames after that cost more. The four-frame wait was added after these
measurements. Frames during a walk are not faster. At 3840×2160 other programs
disturbed the runs too much for a figure.

## Fixed-scale temporal resolve on RadeonSI

The Modern GL temporal resolve now fetches four history samples at safe
addresses before testing their weights and surface identity. At the top
and right edges only zero-weight history samples can cross the boundary.
The current pixel already seeds the clipping range, so eight clamped
neighbours complete it. Duplicating an edge value leaves the extrema
unchanged. The motion, depth, normal, material and source-detail tests
and blend weights are unchanged.

A focused SDL offscreen host probe compared `ec4a2618172` with the shader
change on the integrated GPU under Mesa 26.2.4. The context reported
`GL_RENDERER` as
`AMD Ryzen 9 9950X3D 16-Core Processor (radeonsi, raphael_mendocino, ACO, DRM 3.64, 7.3.0-23-generic)`.
The probe used the original PC34 map 7 at (30,20,S), cycled through eight
pointer positions and disabled dynamic scaling. All sizes preserved the
8:5 canvas at full drawable height. Both 32:9 runs requested lateral
views, but the pose queued no side textures. The result was pillarboxed
with black bars on the left and right. Active lateral views cost extra
work that these measurements exclude.

| Drawable | Scale | Scene | Logical RGBA canvas | Fitted centre | Each side bar |
|---|---:|---|---|---|---:|
| 3840×2160 | 12× | 2688×1632 | 3840×2400 | 3456×2160 | 192 px |
| 3840×1080 | 6× | 1344×816 | 1920×1200 | 1728×1080 | 1056 px |
| 5120×1440 | 8× | 1792×1088 | 2560×1600 | 2304×1440 | 1408 px |

Median milliseconds before → after, with 18 warm frames per version per size.

| Drawable | GPU scene | GPU reflections | GPU temporal resolve | Host draw through present |
|---|---:|---:|---:|---:|
| 3840×2160 | 22.52 → 22.60 | 15.51 → 18.31 | 21.43 → 10.63 | 95.34 → 88.12 |
| 3840×1080 | 6.26 → 6.37 | 2.16 → 2.31 | 3.49 → 2.15 | 20.20 → 19.40 |
| 5120×1440 | 10.16 → 10.14 | 3.50 → 3.48 | 4.53 → 2.48 | 29.37 → 27.34 |

Each size used four fresh processes in baseline, candidate, candidate,
baseline order. After initial presentation, each process drew 12 GPU
frames and discarded the first three timings. GL timestamp queries
bracketed passes and were read after synchronous pixel readback. A
monotonic host clock covered `M11_GameView_Draw` through return from
`M11_MainLoop_TestPresentDm1ModernGameFrame`, including GPU waits and
SDL staging. GPU and host times overlap. Scene rendering remained the
largest GPU pass. At 4K the baseline vertical copy took only 1.75 ms
versus 21.43 ms for temporal resolve. Host 10th–90th percentile ranges
overlapped at every size. These short measurements exclude simulation
and physical scanout and cannot establish sustained frame rates.

In separate runs, six successive FNV-1a 64-bit hashes of the complete
logical RGBA canvas matched at each size before and after the change.
The offscreen GL test also compared fractional-motion output with CPU
resolve. Mean absolute RGB error was 0.041 byte levels overall and 0.052
on the perimeter including corners. The material swap rejected stale
history at all 1024 checked pixels including 64 edge pixels.

## RadeonSI offscreen check, 2026-12-27

The authenticated PC34 map 7 pose at `(30,20,S)` was tested on a Ryzen 9
9950X3D RadeonSI integrated GPU. Eight warm host draw, presentation and input
probe samples gave these medians. The measurements exclude simulation and
physical display scanout.

| Drawable | Scene target | Median |
|---|---|---:|
| 3840×2160 | 2688×1632 | 106.39 ms |
| 3840×2160, adaptive minimum | 1344×816 | 52.27 ms |
| 3840×1080, 32:9 | 1344×816 | 26.35 ms |

The adaptive 4K run stepped through all four scene targets over 54 frames.
Sampled mouse and touch positions mapped correctly at both sizes, including
the viewport and HUD edges. Both horizontal bars rejected input. The resize
suite passed on private X11 and SDL dummy; SDL offscreen failed its window
restore check. These measurements do not establish 60 fps or physical
32:9 monitor behavior.

A separate instrumented 4K run on the same host recorded 384 successful GPU
frames across six runs. At 6× scene scale, 42 warm samples had a 42.76 ms
median and a 39.62–47.16 ms 10th–90th percentile range. The GPU timestamp
medians were 7.49 ms for the scene and 13.90 ms for postprocessing. TAA
accounted for 7.45 ms and screen-space reflections for 3.56 ms in a
separate pass measurement. CPU composition took 6.80 ms and SDL staging
and presentation 6.06 ms. Blocking readback included GPU work in its
26.08 ms wall time, so it cannot be added to GPU time. A synchronized
control measured 1.12 ms for readback alone. Disabling TAA reduced the
median to 34.07 ms in one run and changes image quality.

The large Modern canvas now uses two renderer-owned RGBA buffers. Composition
writes to the inactive buffer and SDL uploads it directly. Successful
presentation swaps the buffers so screenshots retain the fully composed,
brightness-adjusted frame. A failed composition leaves the previous frame
available while the host selects its fallback.

A paired offscreen comparison at this pose ran two 64-frame adaptive 4K
passes per version, with the original passes between the two new passes.
All 256 frames used the GPU. Excluding the first two samples at each scale,
42 warm frames per version at 6× gave these medians.

| Stage | Before | With buffer swap |
|---|---:|---:|
| RGBA staging before texture update | 4.21 ms | 0.01 ms |
| SDL staging, upload and presentation | 7.23 ms | 2.95 ms |
| Host draw through presentation | 43.48 ms | 39.88 ms |

The measurements include instrumentation. Staging is part of the SDL
total, which is part of host frame time. At 12× the host median changed
from 114.13 to 112.27 ms over 22 warm frames per version. A separate
comparison matched every byte of ten presented RGBA frames across four
drawable sizes, all four 4K scene scales and a forced fallback.

A further 4K check measured direct horizontal expansion from a 6× scene
to the 12× canvas. Each scene-owned pixel is copied twice within its
original run. EPX pixels retain their separate ownership, and frames with
door overlays keep the general sampling path. Two 207-frame runs at the
same map 7 pose alternated both methods in opposite orders within the
instrumented host, with the compositor compiled at `-O3`. All 414 frames
used GPU presentation. After scale transitions and warmup, 164 samples
per method gave median viewport composition times of 2.31 ms with the
scratch row and 2.10 ms with direct expansion. The corresponding host
medians were 39.88 and 39.49 ms. Separate process timings varied by more
than the small frame-time difference.

The Modern DM1 canvas retains its authored proportions when the 32:9
preference is selected. Rendering and pointer mapping use the same fitted
central rectangle, including on high-density displays. The saved display
preference remains unchanged. Original mode, Nexus and Theron's Quest retain
their existing presentation policy.

DM2, and CSB editions without a Modern scene renderer, show their original
frame enlarged when Modern is selected. The frame gets the largest 8:5 surface
inside the selected resolution and is centred on 21:9 and 32:9 displays, so
the HUD is never stretched. Pointer mapping uses the same surface. Title and
entrance pages follow the same rule. These paths have no side views.

On a drawable at least 32:9, the presenter can fill the side bands with
world-space wall, floor and ceiling shading. The central 320×200 source canvas
and HUD retain their existing placement and input mapping. The side pass
projects from the central viewport's optical center, which sits left of the
HUD. The presenter tries OpenGL and can render the same side scene on
the CPU. A [walking Mummy](DM1_MODERN_ULTRAWIDE.md#a-single-mummy-in-the-side-bands)
or [one or two Vexirks](DM1_MODERN_ULTRAWIDE.md#two-vexirks-in-one-side-band)
can appear independently of the central viewport. The [side image](DM1_MODERN_ULTRAWIDE.md#side-resolution-and-fallbacks)
can reach 7832×2200 on OpenGL. The CPU path stays within 2848×800.
SDL fits the outer bands to the drawable. The middle of this image never replaces
the central canvas or receives pointer input.

## Smooth HUD

`m11_modern_hud_scaler.c` treats each color in a 5×5 neighborhood of the
original page as a coverage field, reconstructed with a quadratic B-spline.
The strongest group of similar colors owns each output pixel. Distinct
colors meet at sharp contours and close shades blend. Flat areas keep their
exact palette color. No artwork is added or replaced. The dungeon viewport
and the HUD do not affect each other.

The lamp and the wheel on the Resurrect and Reincarnate buttons (C040) are
larger drawings, whose curves climb in steps of two to four pixels. That is
further than a 5×5 neighborhood sees. Their coverage is therefore summed along
the line through each output pixel (`draw_flow`). The direction of the line
comes from the changes in color around it, and a single dot has none, so that
it stays. The two are recognized by their original pixels, which are the same
on PC, Atari ST and Amiga (`M11_PAGE_FLOW`).

BLITFILL.C F0136 draws a disabled control box as a checkerboard. Modern
shows the same box filled in at 60% brightness.

DM1 uses the smooth HUD in the dungeon view, inventory and dialogs. Pages
that cover the viewport, such as the resurrect and reincarnate choice, are
presented whole instead of behind the 3D scene. CSB uses the same
enlargement in the FM Towns 3D views, inventory and dialogs, and for the
HUD of other editions in Modern. Original mode does not use it. Set
`FIRESTAFF_MODERN_HUD_SMOOTH=0` to restore the earlier enlargement.

`m11_dm1_modern_hud_real` and `m11_csb_modern_hud_real_en` present original
pages at 1280×800 and 3840×2160. They check that every source pixel is
shown at its original place, that the pointer maps back to it and that
Original mode contains only source colors. These checks cover the CPU
scene in DM1 and software OpenGL in CSB, not a physical 4K display.

## Central GPU resolution

The host checks the fitted rectangle in drawable pixels and selects the
smallest supported even scale from 4× through 12× that covers it. The
large progressive renderer requires a working GPU backend. It retains
the original 224×136 ownership page and 320×200 control coordinates.
Mouse, touch and source-to-window mapping use the canvas actually sent
to SDL. The HUD is enlarged directly to the canvas scale. Its contours are
reconstructed from the original page, so text, icons, frames and portraits
have smooth edges while every element keeps its position and size. See
[Smooth HUD](#smooth-hud).

| Offscreen drawable | Initial scene target | SDL canvas | Fitted center |
| --- | --- | --- | --- |
| 800×500 | 896×544 | 1280×800 | 800×500 |
| 1600×900 | 1344×816 | 1920×1200 | 1440×900 |
| 3840×2160 | 2688×1632 | 3840×2400 | 3456×2160 |
| 3840×1080 at 32:9 | 1344×816 | 1920×1200 | 1728×1080 |
| 5120×1440 at 32:9 | 1792×1088 | 2560×1600 | 2304×1440 |
| 7680×2160 at 32:9 | 2688×1632 | 3840×2400 | 3456×2160 |

The command line and runtime window sizing accept widths up to 8192
pixels. This accommodates a 7680×2160 desktop without changing the
central canvas or pointer mapping.

The original-media host regression checks every HUD pixel, the fitted
rectangle, the GL target dimensions and a pointer and touch round trip.
A separate opt-in check runs the game presenter on a controlled empty PC34
corridor at 3840×2160, 2560×1080, 3840×1080, 5120×1440 and 7680×2160.
It checks GPU presentation and reads a pixel from each side margin. The
same resolution does not guarantee side eligibility in other scenes.
This is an offscreen check, not a physical-monitor performance test.
A failed GPU presentation retries the established 4× path. Set
`FIRESTAFF_PROGRESSIVE_TEST_4K=1` for the two largest cases in
`m11_dm1_modern_progressive_gpu_real`. Fixed scaling that would crop
the larger canvas also keeps the established presenter.

A local offscreen measurement used PC34 map 7 at (30, 20) facing south,
two floor flasks, two warm-up repeats and eight timed presentations of
the same indexed frame. The 1600×900, 3840×2160 and 3840×1080 cases
averaged 10.75, 54.47 and 11.41 ms respectively. Timing included host
composition, GL presentation, SDL upload and the input probe. It excluded
the game simulation and source draw. These numbers describe one scene
on one host. The 3840×2160 case exceeded the 16.67 ms budget for 60 fps.

## Adaptive GPU scene resolution

Set `FIRESTAFF_DM1_MODERN_DYNAMIC_SCALE=0` to keep the full requested
scene scale. By default, the large present-only GPU path starts at the
requested scale and can step down by two to a minimum of 6×, or 4× with [FSR 1](#fsr-1). The
3840×2160 example above can render its scene at 2688×1632, 2240×1360,
1792×1088 or 1344×816. The 3840×2400 canvas and fitted 3456×2160 center
stay fixed. The 4× path has its own optional supersampling pass and
is outside this controller.

Only the rendered viewport uses nearest-pixel expansion. Both grids have
integer source scales, so the center sample always belongs to the same
PC34 source pixel. The tradeoff is reduced scene detail and potentially
more visible pixel edges under load. The HUD, protected sprites, inventory,
door overlay and pointer transforms retain the full canvas resolution.
The explicit fixed-scale render API remains deterministic.

The controller times successful composition including GPU synchronization
and excludes the SDL swap and its potential vertical-sync wait. It ignores
the first two samples after a size change. Eight of twelve samples over
18 ms trigger a reduction. Recovery requires eight consecutive windows
with at least ten samples projecting below 15 ms at the next pixel count.
If an increase fails within four windows, recovery waits another 600
measured frames. Resizing GL targets can still cause a short pause.

On the same offscreen map 7 fixture, a follow-up comparison used 48
settling frames followed by eight timed presentations per run. Full scale
locked at 2688×1632 averaged 58.24 ms. Adaptive resolution settled at
1344×816 and averaged 19.71 ms. The three target changes took 96, 79 and
74 ms on their respective frames, excluded from those warm averages.
This scene remained above the 60 fps frame budget. The maximum-scale
PC34 test also compares the four-mummy encounter at all three reduced
scales against fixed-scale references and checks the full-size door panel.

Scale changes now replace viewport targets in the existing OpenGL context.
Shaders, material arrays and the HDR environment remain uploaded. Temporal
history, contact targets and supersampling targets are recreated on demand.
The old targets remain available if allocation fails, and the adapter can
fall back to recreating its context. A focused offscreen grid benchmark
measured a 6× to 8× transition at 22 ms with target resizing, versus 169 ms
with context recreation. The reverse transition measured 12 ms versus 61 ms.
These are individual render-and-present samples on one host, including
synchronization, and do not establish steady-state frame rate.

## Single floor items in side views

The PC34 side pass accepts a chest (G498), drumstick (G504) or cheese
(G525) when it is the only Thing on all side rays. The original dungeon
record supplies the square, quarter cell, type and subtype. The renderer
checks the PC34 graphic mapping and the reviewed mesh catalog. The original
game has no side viewport at this angle, so the position within the cell
and projected size are estimates. The mesh stands on the floor at the
quarter-cell center, sized from the native image at one cell distance.
Its bounding circle must project outside the central canvas. World depth
determines visibility. Moving or changing the item invalidates the cache.

An item view requires a matching party pose, no central floor-item draws
and no Thieves’ Eye effect. Additional Things, creatures, doors, special
terrain, drawn projectiles or an unsupported side item retain the fitted
central canvas and pillarboxes. These conditions apply to the optional
side presentation. They leave the source game and pickup rules unchanged.

The original-media test compares GPU output with the same view cleared
of the side mesh and checks that changes overlap the CPU item material.
It verifies the full central canvas and HUD with the bands enabled and
disabled. The poses cover map 1 (3,29,W), map 2 (11,20,E) and (26,18,S),
and map 10 (23,16,W). A controlled change to the last item also checks
cache invalidation and rejection of an unsupported subtype.

The aspect tests cover 4K and 7680×2160 drawable dimensions, HiDPI mapping
and the central input transform. The PC34 integration test exercises a
source-empty side view at map 0 (0,5,S) and rejects a special-terrain control.
The scene tests compare off-center projection and depth with an independently
rendered wide reference.

## Screen-space floor reflections

Modern OpenGL enables bounded floor reflections by default. Set
`FIRESTAFF_DM1_MODERN_SSR=0` to retain environment lighting alone. Hidden
and off-screen geometry cannot be reflected by this pass.

In a local offscreen software-renderer test of the map 5 creature scene,
the fixed 12× viewport at a 3840×2400 host size took approximately 53 ms
without reflections and 75 ms with reflections. These are warm composition
times over 20 frames per run, with two runs per setting. They include
readback and presentation and do not establish physical GPU performance.
Adaptive scaling and target-hardware testing remain important.
