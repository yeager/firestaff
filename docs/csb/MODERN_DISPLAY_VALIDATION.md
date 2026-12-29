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
