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

The 4K crop revealed visible color steps in the G657 surface bake.
Review higher-resolution surface reconstruction and material seams
during movement. The fixed view does not establish natural animation
timing, physical GPU performance or HDR10 display negotiation.
Captures and original game media remain outside the repository.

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
