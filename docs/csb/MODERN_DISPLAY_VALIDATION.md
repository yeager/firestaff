# CSB Modern display validation

## Original-media Viper Demon view

A local F31E MINI capture harness rendered the C22 group 0x1027 from
map 0 at party position (19,4), facing west, using the active map
palette. The same source view was rendered at 3840 × 2160 and
7680 × 2160. The output sizes and nonempty actor draws were checked.
The central 1600 × 1600 crops, aligned about the viewport center,
differed by a mean of approximately 0.0012 of an 8-bit level per
channel. This supports stable central projection across the two
aspect ratios for this fixed view.

The local process took 2.06 s and 2.64 s respectively, with peak RSS
of approximately 901,000 KiB and 1,297,000 KiB. These times include
archive loading, initialization, rendering and PPM output. They are
not frame times or evidence of sustained real-time performance.

The initial 4K crop showed color steps on the G657 hide and breastplate.
A second pass at 3840 × 2160 reconstructed the material at 1152 × 768,
using the same map, camera, shared dungeon PBR maps and HDRI. F31E and
F31J RGB frames matched byte for byte within each driver, both on
desktop GL and with `LIBGL_ALWAYS_SOFTWARE=1`.

In the software GL crops, 17,921 of 48,285 horizontal and vertical
neighbor pairs on the arm had identical RGB before the change, compared
with 6,636 afterward. The 180 × 135 patch starts at (1280,655) from the
upper left of the full frame. In a 160 × 52 patch at (1840,1020), the
99th percentile of the mean absolute channel difference between neighbors
fell from 15.0 to 12.3 on an 8-bit scale. These measurements describe
local variation. Visual inspection showed distinct overlapping scales
and less sharply stepped color boundaries. The claws and tail still
show projection seams. Movement, animation timing and HDR10 negotiation
require separate checks. Captures and media remain outside the repository.

## Local AMD accelerated GL sample

On the desktop X11 display, `glxinfo -B` reported accelerated radeonsi
on the Ryzen 9 9950X3D integrated GPU. A local harness used the same
fixed F31E view at revision 0c88794d4b. It enabled the shared output
texture and bracketed each viewport draw with `glFinish`. The table
shows medians of four draws after one warmup, including CPU viewport
preparation and GPU completion, excluding display presentation.

| Output | Scene scale | Median draw |
| --- | --- | --- |
| 3840 × 2160 | 100% | 105.9 ms |
| 3840 × 2160 | 70% | 68.4 ms |
| 3840 × 2160 | 50% | 45.7 ms |
| 7680 × 2160 | 100% | 286.1 ms |
| 7680 × 2160 | 70% | 136.2 ms |
| 7680 × 2160 | 50% | 99.7 ms |

The sample establishes a substantial cost reduction with scene scale
on this GPU. None of these settings met a 16.7 ms frame budget in this
view. The short run does not establish sustained performance or
separate individual GPU passes. Profile the passes and review quality
at reduced scales before selecting an automatic policy.

## Repeating the fixed-view sample

Build the opt-in target `bench_csb_v22_fmtowns_scene_gl_original` and
pass the local FM Towns archive as the first argument. The remaining
arguments select edition, width, height, measured frames, scene scale
and output mode. For example

```sh
cmake --build BUILD_DIR --target bench_csb_v22_fmtowns_scene_gl_original -j1
BUILD_DIR/bench_csb_v22_fmtowns_scene_gl_original ARCHIVE.zip E 3840 2160 4 0.7 shared
BUILD_DIR/bench_csb_v22_fmtowns_scene_gl_original ARCHIVE.zip J 7680 2160 4 0.5 readback
```

The probe authenticates the extracted source members in memory and
reports the GL renderer and completed draw time distribution. One
warmup is excluded. Shared output avoids CPU pixel readback, but still
waits for GPU completion. The scene is fixed and does not include
display presentation or gameplay simulation.

Set `FIRESTAFF_CSB_SCENE_BENCH_TEMPORAL=1` to enable temporal AA
and motion blur at strength 0.15. Set
`FIRESTAFF_CSB_SCENE_BENCH_MOTION=1` to translate the camera laterally
by 0.0125 square per frame. The first draw still serves as warmup.
These options can be combined to measure history processing with
controlled camera movement. Actor animation and gameplay remain fixed.
## Red Dragon native 4K review

The original-media GL probe accepts
`FIRESTAFF_CSB_V22_DRAGON_4K_CAPTURE` as a new output PPM path. It
captures the controlled G665-facing C24 pose at 3840 × 2160 using the
active map 9 palette. Supply the original F31 dungeon, graphics and
matching executable to `test_csb_v22_modern_gl_original`.

The local AMD run produced a 3840 × 2160 frame. Inspection showed broad
shell highlights and streak-like red marks with the earlier material.
The revised finish reduces normal amplitude, raises roughness and uses
bounded procedural flecks. These are artistic choices informed by the
source palette. The capture is a fixed scene and does not measure frame
pacing or establish HDR10 output.

## Post-merge temporal and motion sample

The fixed F31E C22 scene was measured on the local Ryzen 9 9950X3D
radeonsi GPU with Mesa 26.2.4. Six completed draws followed one warmup.
Camera motion was enabled in every run. Shared output excludes window
presentation and gameplay. The medians below are milliseconds.

| Output | Scene scale | Temporal off | Temporal on |
| --- | --- | --- | --- |
| 3840 × 2160 | 50% | 47.48 | 64.79 |
| 3840 × 2160 | 70% | 69.58 | 89.16 |
| 7680 × 2160 | 50% | 96.26 | 123.47 |
| 7680 × 2160 | 70% | 138.09 | 173.59 |

These short samples show the cost of temporal processing and output size on
this integrated GPU. They do not establish sustained frame pacing, discrete
GPU performance or HDR10 display negotiation. None met a 16.7 ms budget.
