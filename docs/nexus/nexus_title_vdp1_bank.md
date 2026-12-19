# Japanese title VDP1 colour-bank sprites

The bounded word-surface adapter consumes mode-0 normal or distorted sprites
from the fingerprinted Japanese TITLE.BIN. It preserves the VDP1 colour-bank
code for subsequent VDP2 interpretation. The caller must bind the packet,
source offset and clipping state to the same scene instance. The adapter
does not determine command order or authorize presentation.

The frame-8037 real-data test uses the hash-pinned VDP1 VRAM snapshot and
checks the five normal sprites at command addresses 0x1560 through 0x15e0
against the corresponding TITLE.BIN spans. It compares native word output
with the same sprites represented using an explicit 16-entry colour table.
The table is derived from the captured bank code for this differential test.

Set FIRESTAFF_NEXUS_JAPANESE_TITLE_BIN to the retail file and
FIRESTAFF_NEXUS_YMIR_TITLE_VDP1_DIR to the retained
pr212-authenticated-frame8037-20261031/dumps directory. The test skips when
these inputs are absent.

The Japanese menu's three-row layout also has a static producer in DM.BIN.
The SH-2 loop at 0x0603ffd0 reads 18-byte records at 0x0604bc50 and emits
the selected row's two markers and every row's label. The command builder
at 0x06083a30 reads a runtime sprite descriptor table. Its allocation and
animation state remain necessary to produce live commands.

## Main-menu geometry

The title loader reads and authenticates the Japanese DM.BIN and decodes the
three menu rows into the title screen. The foreground renderer uses the
decoded positions and horizontal flip flags when available. The existing
source-bound layouts remain available if the executable is absent or has an
unrecognized revision. Sprite pixels and palettes are still bound separately.

The loop emits the selected row's two markers before that row's label, and
emits each label in row order. The builder reads sprite descriptors from a
runtime table. Its VDP1 allocation is not encoded by the layout decoder.
The real-data test checks all three selections and the 15 bounded marker IDs.
Set FIRESTAFF_NEXUS_JAPANESE_DM_BIN to the retail DM.BIN.

The SH-2 timer subtracts the caller's elapsed value, adds five once when
the result is nonpositive, and advances the marker index modulo 15.
The continuous Ymir command trace shows two or three frames per marker
step and a 37- or 38-frame cycle. The host main menu advances this clock by two timer units per idle frame,
matching the retained cadence. Its opening phase is initialized from the
first visible New Game marker in the trace. The elapsed-unit conversion and
opening phase are inferred from that recording.

The bounded marker timer and source-span helpers implement that rule and
map the runtime IDs to their authenticated TITLE.BIN image and palette spans.
The trace verifier checks all 15 descriptor joins and 40 consecutive frames.
Its initial phase and elapsed value are inferred from the observed cadence.
Run `scripts/verify_nexus_title_marker_frames.py` with the title trace root
and the pr212 frame-8037 evidence root.

The SH-2 loop at `0x0603ffd0` increments the selected row's label ID.
The six label descriptors resolve to distinct TITLE.BIN image spans and
the shared palette at `0x2f6`. The verifier checks their image bytes against
VDP1 VRAM and their palette bytes against CRAM. It also checks the five
selected-menu command descriptors in frame 8037. The host menu uses these
resolved IDs when the authenticated DM.BIN layout is available.

The bounded command-prefix encoder follows the writes at
`0x06083a56..0x06083ac6` for normal mode-0 menu sprites. It consumes a
caller-bound runtime descriptor and allocator link. It writes the first
16 bytes of the command, leaving the remaining command words to the caller.
The real-data test can compare all five prefixes with frame 8037 by setting
`FIRESTAFF_NEXUS_YMIR_TITLE_WORK_RAM` and `FIRESTAFF_NEXUS_YMIR_TITLE_VRAM`
to the hash-pinned work RAM and VDP1 VRAM files.

The palette upload helper copies each descriptor's authenticated 16-word
palette to its own CRAM bank. The real-data test checks all six label and
15 marker descriptors against the frame-8037 CRAM snapshot when
`FIRESTAFF_NEXUS_YMIR_TITLE_CRAM` is set. Descriptor ownership and live
allocation remain the caller's responsibility.

The companion texture uploader copies the packed retail image to the
descriptor's VDP1 allocation. The descriptor builder accepts the live
allocation address and colour bank and derives the remaining words from the
verified sprite dimensions. The real-data test reconstructs all 21 descriptors,
textures and palettes against the retained snapshots. The allocator and its
scene lifetime still need to supply the address and colour bank.

The bounded allocator follows the free-list search at `0x06083cfa` and
allocates from the end of the smallest fitting 32-byte block. The sprite
builder combines that allocation with the authenticated texture and palette
uploads. It requires the caller's live free-list head and colour-bank
allocation. Tests exercise the retained VRAM free node and reconstruct each
of the 21 sprite payloads. The host startup route still needs to bind the
allocator lifetime and command submission to the same scene.


## Indexed menu background

For the authenticated Japanese layout, the host title loader retains the
reconstructed NBG0 bitmap from the frame-8037 endpoint. The menu renderer
combines its visible colors with the active menu sprite palettes in the
256-entry host palette. It draws NBG0 over black, then the menu sprites.
The renderer rejects a palette overflow before changing the framebuffer.

This path does not yet include the other VDP1 scene draws or intermediate
VDP2 writes. The real-data test compares every indexed output pixel for all
three selections and fifteen marker frames against the NBG0 source and the
separately rendered menu foreground.


## Source-owned VDP1 replay

`scripts/analyze_nexus_title_dgn_frame_replay.py` runs the native VDP1
stepper against the authenticated frame-8037 command geometry. It checks
retail DGN image and palette identities and requires a Structure3 face
owner for each replayed draw. Its build directory must be outside the
repository.

The retained capture has 105 replayable face-owned draws, 16 material
matches without face ownership, and 11 transparent draws. Of 69,089 pixels
written by the subset, 67,537 match the captured VDP1 framebuffer and
1,552 differ. Omitted draws can overwrite those pixels in the full scene.
The optional title source check attributes all 1,552 differences to later
writes. The five authenticated menu sprites account for 1,056 pixels and
captured flat polygons for 496. The polygons are capture-only geometry.
The diagnostic does not establish live projection or authorize presentation.

The optional CTest `nexus_title_dgn_frame_replay_real` uses
`FIRESTAFF_NEXUS_TITLE_REPLAY_CAPTURE`, `FIRESTAFF_NEXUS_DATA_DIR`, and
`FIRESTAFF_NEXUS_TITLE_REPLAY_BUILD_DIR`.

## Menu sprite batch

The source menu batch draws the five Japanese title-menu sprites in layout
order over a supplied VDP1 word surface. It checks each descriptor's source
dimensions and palette against the supplied CRAM before publishing the
surface. A rejected sprite leaves the entire surface and receipt unchanged.
The caller still owns the live descriptors, scene ordering and VDP2 state.
The retail layout regression compares the batch with individually assembled
source sprites and checks failure on a changed palette or descriptor.

`nexus_v1_title_scene_render_menu` inserts that batch after source scene
rasterization and before title VDP2 composition. It uses the scene's CRAM
and publishes the frame and receipts only after composition succeeds.
The optional title scene regression compares the combined path with separate
composition steps and checks rejection with a damaged descriptor. Its menu
descriptors are constructed for the test from the captured palette values.
The caller still needs to establish the live descriptor and scene join.

The retail regression also exercises all 45 combinations of selection and
marker frame through the batch and individual draws. When
`FIRESTAFF_NEXUS_YMIR_TITLE_FBS` and
`FIRESTAFF_NEXUS_YMIR_TITLE_DISPLAY_VRAM` are supplied together, it verifies
the pinned display snapshots and joins the matching marker frame to the
captured VDP1 commands and textures. All 1,451 source-owned framebuffer words
match, including 382 marker words. The separate layout snapshot uses a
different marker frame and cannot establish that framebuffer comparison.

`nexus_v1_live_title_scene_render_menu` selects the source graph from the
entity pose before composing the menu. The title scene regression compares
this path with separate live scene and menu composition steps. A rejected
menu leaves the camera, window, frame and receipt unchanged.

With the matching display VRAM supplied to the title scene regression, the
source menu raises the retained scene comparison from 69,725 to 71,176
matching RGBA pixels out of 71,680. All 1,451 menu-owned VDP1 words match.
The remaining 504 display pixels were resolved by the source-bound mode-0
flat polygon path. The path uses the source material color, the source shade
table and the existing VDP1 polygon rasterizer. The SH-2 color calculation
at 0608f5a0 through 0608f5f6 scales each five-bit channel by the shade and
shifts right by five. The title regression checks 28 flat polygons, 132
textured faces and all 71,680 RGBA pixels against the matching Ymir frame.
The comparison also checks every VDP1 word and verifies that the pose-selected
scene produces the same frame as the directly bound scene. The regression
builds the menu descriptors and uploads from the captured free-list head and
colour banks, checks each uploaded source image, and verifies that the
palette uploads preserve the matching CRAM state.

The flat path is opt-in. The regression uses pinned scene and display
fixtures and does not authorize runtime presentation. Other polygon modes
and live state admission remain separate work.

The title scene menu input can also bind Saturn bus-order VDP1 VRAM.
This route checks each descriptor's uploaded image against TITLE.BIN and
renders the bytes from VRAM. It also checks the active CRAM palette. The
pinned title regression verifies the complete frame and rejects a modified
upload while preserving the frame and receipt.

The title menu input can request reconstruction of NBG0 and the first CRAM
bank from TITLE.BIN. The renderer stages those changes in a copy of the
supplied display memory. The regression checks the complete frame and rejects
a modified source without publishing a frame or receipt. The remaining VDP2
memory and registers still come from the pinned display fixture.

The shared scene input can also bind the active scene's high work RAM for
both title and gameplay composition. The VDP2
register builder follows the register-shadow transfers in the Japanese DM.BIN
SH-2 routines at 060855f0–06085624 and 06085770–060857f0. It checks the
register destination pointers before copying the shadows. Status and counter
words and the reserved word at 0xfe retain the supplied hardware values.

The frame-8037 regression compares the reconstructed register image with the
Ymir snapshot, then composes the title using the shadows, source bitmap and
uploaded menu. The caller must establish that work RAM and display memory
belong to the same active scene. The snapshot does not establish scanline
timing or general support for other VDP2 profiles.

The optional Japanese back-table builder follows the initialization call at
06037f5c and the routine at 06038c02–06038c34. The routine clears 448
stack bytes and copies them through 06084034 to 25e7f000. The resulting
224 zero words match the frame-8037 VRAM table selected by BKTA 8003f800.
The menu renderer can stage this initialized table alongside the source
bitmap and palette using the fingerprinted Japanese DM.BIN. This endpoint
does not model the initialization time or subsequent table changes.

The menu can also rebuild its active CRAM banks from the verified sprite
descriptors and TITLE.BIN. The renderer rejects conflicting allocations and
overlap with the reconstructed NBG0 palette. The regression corrupts a menu
palette in the supplied snapshot and verifies that the source upload restores
the complete title image. Other CRAM banks remain caller-bound.

The frame-8037 scene regression also fills the supplied VDP2 VRAM and CRAM
with a diagnostic pattern before enabling the source bitmap, palette,
back-table and menu uploads. The composed image remains identical to the
verified title frame. The test also fills the supplied register image with the
same pattern before binding the work RAM shadows. This establishes ownership
of the VDP2 data read by this bounded title profile. Unused VRAM, CRAM and
hardware status registers are not reconstructed. VDP1 scene state still
requires its own binding.

The optional `source_display_only` title menu path clears the VDP1 surface
and constructs the supported VDP2 inputs without a captured framebuffer,
VRAM, CRAM or register image. It requires the source bitmap, menu palettes,
Japanese back table and verified work RAM shadows. Indexed sprite colours
outside the reconstructed palette banks are rejected. The frame-8037 test
passes null display-memory pointers and compares the resulting full image
with the verified title frame. Scene geometry, VDP1 texture uploads, menu
layout and raster state remain independently bound. This path does not
establish live startup timing or production admission.

The source-only path gathers menu descriptors from the active work RAM table
selected by the pointer at 060951b4. It checks the table pointer, descriptor
dimensions, colour format and VRAM bounds. The regression compares the
gathered command fields with the captured VDP1 packets. A separately
allocated descriptor may use a different VRAM address for the same sprite.

The live title entry point can also derive the layout from work RAM when
the source-only menu has no supplied layout. The selected row is the long
at 06082d0c and the marker index is the word at 06082d10, as read by the
menu code. This describes the current command-building state. A displayed
VDP1 bank can contain an earlier marker index, so the two must be joined
at the appropriate frame boundary.

`Nexus_V1_TitleMenuPublication` stages a copy of the validated layout and
descriptors at command build and retains the last published copy until an
explicit publish. The source-only title renderer accepts this publication
through `Nexus_V1_TitleSceneMenuInput.publication`. The caller must establish
the actual VDP1 publication boundary and corresponding scene state. The API
does not infer an earlier marker by subtracting one or own VRAM and CRAM.
In the frame-8037 evidence, the displayed command prefixes identify marker
frame 5 while the live work-RAM clock identifies frame 6. Matching the two
displayed marker packets to their descriptors yields 71,680 equal composed
pixels in the source-only comparison. The capture establishes this particular
join, and does not establish a fixed frame delay.
The full title regression now renders through the public publication API,
compares all VDP1 words and composes both images with the same VDP2 renderer.
Its test fixture reconstructs the marker index from the matching displayed
command; the remaining work-RAM bytes come from the pinned capture.
