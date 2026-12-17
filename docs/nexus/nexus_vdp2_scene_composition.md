# Nexus VDP2 scene composition

The title compositor consumes a native VDP1 word surface and bus-order VDP2
VRAM, CRAM and registers from the same verified display state. It supports the
320×224 title profile with NBG0 bitmap, type-6 sprites and the observed color
calculation settings. Unsupported register configurations, palette overlaps,
shadow patterns and non-black back-screen words are rejected before output is
changed.

The output uses packed ARGB integers. The RGBA byte conversion function writes
SDL RGBA32 bytes for a caller that has independently authorized presentation.
The compositor does not load assets or establish live display-state ownership.

## Verification

The frame-8037 real-data test loads the hash-pinned Japanese Ymir capture,
converts the displayed VDP1 bank to native words and checks all 71,680 output
pixels against both authentic rendered passes. It also checks the RGBA byte
conversion and rejection without output modification. The capture provides
the VDP1 and VDP2 inputs for this test. Source ownership of the complete title
scene and the live producer remain to be established.
