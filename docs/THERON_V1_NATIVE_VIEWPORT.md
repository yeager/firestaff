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
