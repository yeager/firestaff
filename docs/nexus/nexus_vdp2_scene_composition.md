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

## Japanese title NBG0 source

`nexus_v1_title_nbg0_build_bitmap` reconstructs the complete 131,072-byte
NBG0 bitmap at the frame-8037 endpoint from the fingerprinted Japanese
`TITLE.BIN`. The observed transfers are applied in order. The endpoint
includes separate zero writes in the original execution, so the builder uses
unconditional copies to reproduce the final bitmap. It does not emulate
intermediate transfer timing.

The real-data test compares the complete bitmap with the hash-pinned Ymir
VRAM. The `--source` variant of the frame-8037 test composes the reconstructed
bitmap and first 256 CRAM words with captured VDP1, remaining CRAM and
registers. Both passes match Ymir.
Set `FIRESTAFF_NEXUS_JAPANESE_TITLE_BIN`,
`FIRESTAFF_NEXUS_YMIR_FRAME8037_CAPTURE_DIR` and
`FIRESTAFF_NEXUS_YMIR_FRAME8037_REFERENCE_DIR` to run it.

The trace verifier is `scripts/verify_nexus_title_nbg0_rectangles.py`.
Pass the retained `nexus_title_source_trace_20261030` evidence root. It checks
the pinned SH-2 register and VDP2 write traces and the final bitmap. The
source-address alignment is inferred from the verified WorkRAM and retail
file mapping. VDP1 scene ownership and live title timing remain separate.

The first CRAM bank is reconstructed from TITLE.BIN at offset 0x2326.
The pinned SH-2 write trace records 256 ordered word writes to the first
CRAM bank at PC 0x060856ec in frame 6893. The words match the retail source
and the final CRAM endpoint. The live source pointer is inferred from the
matching WorkRAM snapshot. Other palette banks remain independently owned.
