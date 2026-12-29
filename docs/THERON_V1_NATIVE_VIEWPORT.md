# Theron native viewport publication

The native viewport accepts a stable VDC/VCE device snapshot through
`theron_vp_publish_native_frame`. The caller supplies scroll and visible
dimensions. The device renderer produces 9-bit VCE indices, which are
compacted into the host's 8-bit indexed framebuffer without quantization.
The viewport retains the source palette entries for the M11 palette handoff.

Publication commits only after the entire frame fits the host palette.
Invalid dimensions, missing storage, capture-owned viewports and frames
requiring more than 256 source entries are rejected without changing the
previous frame. The native frame takes precedence over the generic asset
palette. Loading a capture returns the viewport to capture ownership.

The runtime can present a published native frame. A live scene producer
still has to update the VDC/VCE state and publish it for each scene change.
This interface does not establish world-to-scene ownership or complete
native gameplay.

The private frame 3800 and 4300 regressions publish authentic device state
through the runtime viewport and compare all 64,000 active pixels with the
source capture and the independent indexed conversion. The tests also
exercise the boot presentation path and rejection of an invalid frame.


The US frame 5135 regression also checks 64,000 active pixels against
a hash-verified reference surface. Set
`FIRESTAFF_THERON_FRAME5135_PREFIX` to the private capture prefix and
run `theron_v1_frame5135_surface` through CTest. The comparison supplies
captured VDC/VCE state and verifies display conversion. Native scene
production remains a separate requirement.

## Modern presentation

Modern exposes UHD 3840 × 2160 and the 32:9 aspect setting. The Theron
native presentation scales the published indexed viewport to the selected
output geometry. A 3840-pixel-wide 32:9 image is 3840 × 1080.

Theron Modern limits output to 3840 × 2160. Oversized 32:9 selections
map to 3840 × 1080.

The native frontend accepts Modern without a replacement-art pack. It uses
the original VDC/VCE raster and the host presentation pipeline. Historical
capture rendering retains its separate art-pack admission. The host scaler
preserves source pixel indices and reuses expanded rows.

The `theron_modern_selector` test checks saved 4K and 32:9 settings and
Modern launch admission. Launch still requires authenticated game media.

The `theron_native_presentation_geometry` CTest checks the production
presentation and inverse axis mapping at 3840 × 2160, 3840 × 1080,
and 3440 × 1440. The geometry helper also accepts 7680 × 2160, which covers 32:9 with a
2160-pixel height. It also checks padded source strides and clearing before a
frame is ready. The SDL pointer adapter maps the configured content through the upload
dimensions to the presented 320 × 200 page. The inventory SDL regression
checks visible marker pixels through the window mapping, including letterbox
rejection, UHD and 32:9 Modern output. The SDL adapter retains the sampled
content coordinates for precise native raster hit testing. The direct framebuffer input API also retains its own precision
tests. These tests do not establish full native gameplay or physical display
behavior.

The `theron_modern_sdl` CTest renders the authenticated private dungeon
state through the native VDC/VCE viewport and the SDL software presenter.
It checks the center of every source pixel at 3840 × 2160 in 16:9
and 32:9, at 3840 × 1080 in 32:9, and at
3440 × 1440 in 21:9. The separate geometry helper is also tested at
7680 × 2160 in 32:9.
The 4K wide-aspect case also checks the letterbox bars. Set
`FIRESTAFF_THERON_DUNGEON_STATE` to the pinned state
used by the dungeon scanout test. The test skips when the state is absent.
Physical GPU texture limits and display behavior still require hardware testing.
