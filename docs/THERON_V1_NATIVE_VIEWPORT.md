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

Modern offers UHD and DCI 4K up to 4096 × 2160 and aspect ratios up to
32:9. The 32:9 selections include 3840 × 1080, 5120 × 1440 and 7680 × 2160.
The selector limits height to 2160 pixels, aspect to 32:9 and pixel count
to 7680 × 2160. Unsupported selections map to a supported resolution.

The native frontend accepts Modern without a replacement-art pack. It uses
the original VDC/VCE raster and the host presentation pipeline. Wide aspects
stretch the original raster to the selected presentation rectangle. They
do not expand the game field of view. Historical capture rendering retains
its separate art-pack admission. The host scaler preserves source pixel
indices and reuses expanded rows.

The `theron_modern_selector` test checks saved resolution settings, aspect
selection and Modern launch admission. Launch still requires authenticated
game media.

The `theron_native_presentation_geometry` CTest checks presentation and
inverse axis mapping at UHD, wide and ultrawide dimensions. The geometry
helper also accepts 7680 × 2160, which covers 32:9 with a 2160-pixel height.
The Modern selector applies its own output limit. The SDL pointer adapter
maps the configured content through the upload dimensions to the presented
320 × 200 page. The inventory SDL regression checks visible marker pixels
through the window mapping, including letterbox rejection. These tests do
not establish full native gameplay or physical display behavior.

The `theron_modern_sdl` CTest renders the authenticated private dungeon
state through the native VDC/VCE viewport and the SDL software presenter.
It checks source pixel centers at UHD, DCI 4K, 3840 × 1080, 3440 × 1440
5120 × 1440 and 7680 × 2160 with the applicable aspect settings. Set
`FIRESTAFF_THERON_DUNGEON_STATE` to the pinned state used by the dungeon
scanout test. The test skips when the state is absent. Physical GPU texture
limits and display behavior still require hardware testing.

When a renderer cannot create the requested texture, indexed presentation
can upload the scaled output in bounded tiles. The tiles retain the
presentation rectangle and avoid filtering across tile edges. Linear
filtering uses an additional SDL-scaled surface before uploading the tiles.
The tile tests compare output with SDL software presentation, including
an authenticated Theron scanout. Hardware sampling and performance still
need device testing.

## Linear filtering checks

The SDL software test checks authentic raster output at 4K and 32:9
with linear filtering enabled. Exact raster comparisons use nearest
filtering. Physical GPU sampling remains unverified.

Modern linear scaling is checked against contrasting adjacent pixels from
the authenticated dungeon raster. The test samples the interpolated
boundary in a 640 × 480 presentation. Separate geometry checks cover
4K and 32:9.
