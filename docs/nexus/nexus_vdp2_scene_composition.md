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

## Gameplay priority stack

`nexus_v1_vdp2_scene_compose_gameplay` accepts a native VDP1 word
surface and independently verified, same-state VDP2 memory and registers.
It uses the bounded NBG0/NBG1/NBG2 profile verified at gameplay frame 300.
NBG0 supports 11.8 scroll coordinates and 3.8 zoom increments with wrapping at the selected bitmap
dimensions of 512 or 1024 by 256 or 512 pixels.
The gameplay adapter assumes these registers remain constant throughout the
frame and that the fractional accumulators start at zero. Per-line register
changes require the separate row-state path. Mosaic and line or cell scroll
are rejected for the affected layers.
Its bitmap base comes from MPOFN in 0x20000-byte units, with VRAM
addresses wrapped to the 512 KiB capture space.
The 8bpp bitmap also supports BMPNA palette banks and the NBG0 CRAOFA
offset in 1024-word and 2048-word CRAM modes. BMPNA supplies the special
priority and color-calculation flags for the supported bitmap profile.
NBG1 and NBG2 support integer scroll and select the corresponding A/B/C/D map before fetching the pattern
name and its priority metadata. The NBG1 layer decoder supports 4bpp and 8bpp.
NBG1 also supports fractional scroll and zoom with the same static-register
assumption as NBG0. Its priority lookup uses the zoomed source coordinates.
NBG1 and NBG2 support 8×8 and 16×16 character patterns. The latter use
32×32 patterns per page and four separately addressed 8×8 cells per pattern.
Both layers support 1×1, 2×1 and 2×2 page planes. The map base is aligned
to the plane size before selecting the page and pattern name.
One-word and two-word pattern names are supported. One-word names use
PNCN supplementary character and palette bits, with flip bits available
when extended character mode is disabled.
NBG1 and NBG2 apply their respective CRAOFA offsets before wrapping CRAM
addresses to the active word mode.
The gameplay profile supports additive and ratio color calculation for NBG0,
NBG1, NBG2 and sprite palette pixels with priority 5. The backgrounds support
special calculation modes for the screen, character, dot code and CRAM
color MSB within the supported profile. Dot-code selection uses SFSEL and SFCODE. Sprites retain the
configured priority selection.
The compositor retains the next visible layer for calculation and uses the
back screen when no other layer is present. Ratio calculation uses the selected
color ratio register and rounds down each channel independently. CCCTL can
select the ratio of the second visible screen, including the back screen.
Normal type-6 sprite shadows apply to the winning background or back screen
when its SDCTL bit is enabled and the sprite priority permits it.
Color offsets A and B apply to the selected output layer after blending and
shadow processing. Each channel uses a signed 9-bit offset and clamps to
the 8-bit output range.
The real-data regression also perturbs the scroll and map registers over
authentic VRAM to exercise NBG0 fractional zoom, all four bitmap sizes, eight base selections, palette and CRAM
offset combinations, all four map selectors, all supported plane sizes, both character sizes and both
NBG1 formats with fractional zoom. One-word decoding is checked with both
extended character settings against authentic VRAM. The NBG1 tile count records distinct
visited patterns.
These perturbed states are diagnostic cases, not captured frames.
Diagnostic register variations over the authentic capture also exercise
additive and ratio calculation on NBG1 and sprite pixels, including NBG1
special calculation selection. NBG0 and NBG2 selection is checked with bitmap
or pattern flags, both dot-code outcomes and CRAM MSB changes. The second-screen
ratio is checked for an NBG1 over NBG0 overlap. Other unsupported
color calculation and shadow modes are rejected.
The scene API does not assert that its inputs were captured by Ymir and does
not authorize presentation. Source ownership and live state construction remain
the caller's responsibility.

The real-data regression loads the displayed VDP1 bank from the pinned Ymir
capture into the native word surface and checks all 71,680 RGB pixels against
the same-pass output. This verifies the VDP2 adapter using captured VDP1 words.
It does not establish a live VDP1 producer. Run it with
`FIRESTAFF_NEXUS_FRAME300_EVIDENCE_DIR` pointing to the external
`nexus_face_vdp2_hud_join_20261030` evidence root. Missing evidence skips
the test, and changed evidence fails it.

The source-replay variant first reconstructs VDP1 words with the native
stepper using the captured command geometry, retail DGN and menu textures,
and the verified flat commands. It checks all 71,680 words against the
captured display bank before composing them through the scene API.
The resulting RGB frame is compared with the same-pass Ymir reference.
This establishes a capture-bound replay, with live command construction and
source ownership still required for production presentation.

## Gameplay NBG0 scanline state

`nexus_v1_vdp2_scene_compose_gameplay_rows` samples the NBG0 bitmap with
the supplied per-line scroll accumulators. The rows must cover the frame in
order without gaps or overlaps. Other layer registers and memory remain
fixed for the frame. The HUD scene accepts the same optional row state, which
also works through the source scene render path. Callers must establish the
row timing and ownership.
`nexus_v1_vdp2_scene_render_gameplay_rows` also accepts an ordered source
draw batch and applies the same scanline contract after VDP1 rasterization.
Failed admission leaves the output and frame receipt unchanged.

The `nexus_v1_vdp2_gameplay_rows_real` test checks all 71,680 RGB pixels
against the Ymir gameplay frame 0, serial 1. Set
`FIRESTAFF_NEXUS_GAMEPLAY_ROWS_DIR` to the external
`ymir-vdp2-gameplay-pass0-20261101` evidence directory. The test verifies
the hashes of the row trace, memory snapshots and rendered reference before
replay. A separate diagnostic test changes horizontal scroll mid-frame over
authentic frame-300 memory and compares each half with its static reference.
The captured frame has constant scroll increments. Live register ownership
and other layers' scanline changes remain open.

## Gameplay NBG1 scanline state

`nexus_v1_vdp2_scene_build_normal_rows` builds NBG0 or NBG1 accumulators
from ordered line-start register snapshots. It rejects mosaic and line or
vertical-cell scrolling. The caller must establish the snapshots' timing.
`nexus_v1_vdp2_scene_compose_gameplay_layer_rows` accepts independent NBG0
and NBG1 spans. NBG1 tile fetch, priority and color calculation use the same
per-line coordinates. NBG2, VRAM and other registers remain frame-constant.

The frame-300 real-data test compares the constant-row path against the
static compositor and checks a diagnostic NBG1 scroll change against two
static compositions of the authentic memory. The diagnostic snapshots are
constructed from the captured registers. Live NBG1 timing and other layer
changes still require independent evidence.

## Gameplay NBG2 scanlines

`nexus_v1_vdp2_scene_build_nbg2_lines` reads the integer NBG2 scroll
registers from ordered line-start snapshots. The renderer adds the output
line number to the vertical scroll, following Ymir's fixed unit increment.
`nexus_v1_vdp2_scene_compose_gameplay_scanlines` combines these lines with
the NBG0 and NBG1 accumulators. Tile fetch, priority and color calculation
use the same NBG2 coordinates.

The frame-300 test compares constant scanlines against the pinned Ymir
frame and compares a diagnostic horizontal and vertical scroll change
against separate static compositions of the authentic memory. The test
constructs its changing snapshots. Live timing and changes to other
registers or memory still require independent evidence.

The HUD scene accepts all three scanline sets through `Nexus_V1_HudSceneInput`.
The existing NBG0 verification flag covers the complete set when NBG1 or NBG2
lines are supplied. Partial sets are rejected. The source scene HUD renderer
passes this state through after submitting the VDP1 marker in command order.
The retail HUD and source scene tests compare constant scanline composition
with the corresponding static output. The caller still owns live timing.

For complete line-start register snapshots, use
`nexus_v1_vdp2_scene_build_gameplay_scanlines` to build the three scroll
lanes together. It compares the fixed rendering registers of every line
against the frame state and rejects changes that the compositor cannot
represent. The scroll registers are supplied through the lanes. The caller
still verifies snapshot timing and memory ownership. The retail-memory
regression exercises independent scroll changes and rejects changes to
fixed registers without modifying the output arrays.
The HUD scene also accepts verified line-register snapshots directly.
It builds the lanes against the scene's frame registers and rejects
mixed prebuilt lanes and snapshots. A failed check leaves the composed
frame and receipt unchanged.

The source gameplay renderer accepts line-start snapshots through
`gameplay_line_registers`, `gameplay_line_stride`, `gameplay_line_count` and
`gameplay_lines_verified` in `Nexus_V1_TitleSceneRenderInput`, with or without
the HUD. With a HUD, these snapshots are passed through to HUD composition.
Leave the HUD's own row and snapshot fields empty in that case. Direct HUD
callers can still supply snapshots through `Nexus_V1_HudSceneInput`.
The caller must bind snapshots to the same frame and display memory. The retail
scene regression compares composition with independent HUD composition using
changed scroll snapshots and checks rejection of conflicting inputs. It does
not establish live scanline timing.

## Cold-boot New Game display comparison

The cold-boot New Game replay in `nexus_startup.md` supplies a same-pass
VDP1 framebuffer and VDP2 VRAM, CRAM and registers. With these inputs the
native gameplay compositor reproduces all 286,720 pixels of the rendered
Ymir screenshot exactly, including the empty-party view. The test verifies
file hashes before composition. It uses the captured VDP1 framebuffer and
therefore does not establish native VDP1 command generation or live display
state ownership.

Set `FIRESTAFF_NEXUS_COLD_GAME_DISPLAY_DIR` to a directory containing
`vdp1-fbs.bin`, `vdp2-vram.bin`, `vdp2-cram.bin`, `vdp2-registers.bin` and
`screenshot.png`, then run `ctest -R nexus_v1_cold_game_display`.
The original dump and screenshot are retained in the TRV2 profile described
in `nexus_startup.md`. The screenshot is from the 60-frame rendered replay
of slot 7.

The same replay's VDP1 command chain has 151 records and 138 textured
draws. The retail DGN join matches all 138 image sources, with 131 palette
matches and seven direct-color matches. Structure3 face ownership matches
115 draws. Transform, culling and live command generation remain unverified.
Run `ctest -R nexus_cold_game_vdp1_sources` with
`FIRESTAFF_NEXUS_COLD_GAME_DUMP_DIR` pointing to the replay's `dumps` directory
and `FIRESTAFF_NEXUS_DATA_DIR` pointing to the authentic extracted corpus.

The cold-boot replay also reconstructs the VDP1 framebuffer using the
captured command chain and retail image/palette bytes. All 71,680 RGB555
pixels and opacity bits match the captured framebuffer. The source-bound
primitive adapter additionally matches 108 eligible face draws. The replay
uses captured command geometry and does not establish native command
generation or complete source ownership. Run
`ctest -R nexus_v1_cold_game_vdp1_replay` with
`FIRESTAFF_NEXUS_COLD_GAME_DISPLAY_DIR` pointing to the replay's dump
directory and `FIRESTAFF_NEXUS_DATA_DIR` pointing to the authentic corpus.

The replay can feed its reconstructed VDP1 pixels into the native VDP2
compositor. `nexus_v1_cold_game_replayed_display` compares the resulting
image with the pinned Ymir screenshot. All 286,720 displayed pixels match.
The command chain, register snapshots and VDP2 memory still come from Ymir.
Use the same display directory and retail data environment variables.
