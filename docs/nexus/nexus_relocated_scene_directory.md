# Nexus relocated scene directory

The Japanese frame 8037 WRAM capture contains the LEV00 Structure3
directory at `0x060d0564`. Its 19 entries point to mesh headers in the
relocated payload. The four pointer fields in each header resolve to the
corresponding retail offsets relative to that directory.

The scene root is at `0x06049b10` in this capture. In DM.BIN, the startup
path at `0x06012ba4` calls `0x0601690e` and stores its result at
`0x06012bb8`. The reset path returns the node array base
`0x06067634`. The construction routine uses 52-byte records and writes
the sibling and child links at `0x06016a4c` and `0x06016a52` through
`0x06016a58`. The runtime population and subsequent mutations still
require verification.

The directory binder checks the relocated directory and headers, then
compares the selected mesh vertices and source face fields. The bound
projection API extracts the corresponding retail mesh and checks its
normals before projecting. The caller must authenticate the DGN and
supply the directory for the same memory snapshot. A successful
projection grants no material or draw permission.

## Verification

Run the `nexus_bound_projection_real` CTest with the title camera evidence
variables described in [Nexus title scene camera](nexus_title_scene_camera.md).
The verifier checks the capture and retail hashes. Of 62 scene nodes,
59 bind and project to 532 faces, two reference external meshes and one
is meshless. Corrupt directory and vertex data are rejected.

The projected face count verifies integration with the native projector.
Independent vertex and pixel parity, live directory discovery and scene
construction remain separate work.

## Captured vertex comparisons

The frame-1605 verifier binds LEV01 vertex streams through the relocated
directory and compares native fixed-point projection with SH2 table
stores. Read-register snapshots identify the source stream, matrix slot
and output table. Matrix stores provide the candidate transforms.

Entries 9, 11 and 12 reproduce 117/117, 39/39 and 24/24 vertices with
one best matrix candidate each. Other groups can be tied or partial.
The comparison uses sets of observed values per address, so temporal
ownership remains unresolved. The title frame 8037 capture lacks the
projected-table stores needed for the same independent comparison.

Run `nexus_captured_vertices_real` with
`FIRESTAFF_NEXUS_VERTEX_CAPTURE` pointing to the frame-1605 dump
directory and `FIRESTAFF_NEXUS_VERTEX_LEV01` pointing to LEV01.DGN.
The verifier pins the source and trace hashes and checks trace receipts.

## Flat source placement

The bounded flat-placement decoder follows a Structure1B grid cell to
Structure1A and its Structure3 index. The SH2 stores at
`0x06012ff8` through `0x06013032` establish the translation calculation
using the grid stride, cell-center offset and signed source offsets.
The decoder retains the source angle words and grid rotation. It accepts
Structure1A kind 0. The node translation adds the four-corner average
to the model's Y offset, following `0601300e..06013024`. The source
cell's directional step determines the corner heights.

Twenty-five captured title nodes match the decoded source index, position
and angles. The observed grid rotations include all four values. The
remaining 34 directory-bound nodes lie outside this direct Structure1A
subset. The floor-decoration decoder below binds 32 of them.
The decoder does not construct links or establish the complete scene root.

Run `nexus_flat_placement_real` with the title camera evidence
variables. The test checks the retail and WRAM hashes and rejects
out-of-range coordinates.

## Floor decorations

The Structure1F floor-decoration family provides a second source of
scene placements. The descriptor builder at `0x060166be` through
`0x060167ea` and the node builder at `0x06013888` establish the record
fields used by the bounded decoder. Flat cells use their source height at
`06013a32..06013a3e`. Signed byte offsets become fixed-point positions.
The decoder accepts levels with data following the six bounded placement
tables. Sloped decorations still require the source angle and interpolation paths.

The native matcher requires a unique source record with the same mesh
index, position and angle words. Thirty-two captured nodes match.
Two source records do not occur in the captured scene, and two captured nodes
remain unbound. The matcher does not establish scene links or live
ownership.

Run `nexus_floor_decoration_real` with the title camera evidence
variables. The test checks the retail and WRAM hashes, six SH2 opcode
anchors, unique matches, and rejection of duplicate and truncated input.

## Static textured face binding

The static face binding checks the original and relocated face prefixes and
verifies the runtime selector against the mesh material base. It resolves
ordinary mode-1 faces using the source selector in the owning DGN. Remapped
and animated selectors are excluded.

The real-data test checks 59 source-bound nodes and 498 static textured faces
against the authenticated title WRAM and LEV00 data. It also checks rejection
of a changed runtime selector. This evidence does not establish VDP1 VRAM
allocation or draw submission.

## Source-entry projection

The native projector can accept a retail Structure3 directory index and a
camera-space matrix directly. It validates the loaded level's payload hash
through the existing mesh extractor and projects the extracted vertices and
normals without a captured Saturn node or mesh pointer.

The bound-projection real-data test compares camera coordinates, screen
words, masks and face flags against the captured-node route for every bound
title node. Both routes require caller-supplied projection state. Source
placement, scene ordering and live draw admission remain separate.

## Structure1E paired placements

Grid cell (32, 27) selects two linked 16-byte Structure1E records.
The SH-2 path at `0x06013150` calls the lookup and construction routines
at `0x06019e6c`, `0x0601a25a` and `0x0601a384`. For the two retail
records the positional offset component is zero. The second record adds a
half turn. The bounded decoder accepts this zero-offset form and uses the first generated
terrain vertex height, as copied by `0x0601a2e2`. The real-data test also
checks the elevated pair in LEV11 at (36, 38).

The real-data test compares both source placements to the retained title
nodes and checks nine SH-2 anchors and malformed records. Together with
the flat and floor-decoration decoders, these placements account for all
59 directory-bound title nodes. Scene link construction and live root
ownership remain open.

Run `nexus_structure1e_real` with the title camera evidence variables.

## Source texture upload

The native upload helper reads Structure2 image and palette data and emits
the 10-byte runtime descriptor. The caller supplies allocated image and
palette addresses. The helper validates source and destination bounds,
32-byte alignment of image storage, and overlap for the individual upload
before writing any bytes.

The retail title test supplies addresses from the authenticated frame-8037
descriptor table. All 82 descriptors and images and 81 indexed CLUTs match
the captured VDP1 VRAM, including after all uploads complete. Allocation
and lifetime management remain caller responsibilities.

Run `nexus_scene_texture_upload_real` with the title camera evidence
variables and `FIRESTAFF_NEXUS_TITLE_CAMERA_VDP1_VRAM` pointing to the
matching VDP1 VRAM capture.

## VDP1 free-list operations

The bounded pool helper follows the SH-2 allocation and release routines
at `0x06083cfa` and `0x06083d8c`. It validates the sorted, disjoint free list,
allocates from the end of the best-fit block and coalesces released blocks.
The caller supplies the initialized pool and owns allocation lifetimes.

The real-data test starts from the authenticated frame-8037 free-list
metadata. It checks allocation, release, coalescing, exhaustion and cyclic
list rejection. Pool initialization and the live scene's allocation order
remain to be established.

## Source placement list

The native list enumerates the supported flat, Structure1E and floor
decoration records over a caller-supplied inclusive grid rectangle. It
retains source indices, grid coordinates, mesh indices, angles and sibling
indices. The placement transform composes the type-zero node rotations with
a caller-supplied parent matrix and the retail trigonometric table.

For the frame-8037 window (27..37, 26..36), the test matches all 59
directory-owned nodes in sibling order and compares their transforms.
The window is consistent with the retail radius-five bounds calculation.
The list excludes the root and trailing built-in mesh, unsupported placement
forms, and dynamic scene state. Live selection of the center and the
built-in mesh generation remain separate.

Run `nexus_scene_placement_list_real` with the title camera evidence
variables.

## Title scene graph

The source graph builder combines the placement list with the built-in
root and trailing mesh references. It retains logical child and sibling
indices and the retail placement identity. The frame-8037 test matches
all 61 nodes, their positions, angles, mesh identities and links.

The window helper follows the clipping at SH-2 `0x06012bca..0x06012c66`.
The title call sites supply radius five and the active pose supplies the
center. Center (32, 31) yields origin (27, 26) and an 11 by 11 window.

The graph currently covers the supported flat placement forms and rejects
windows touching the last grid row or column. The built-in mesh references
require separately generated grid geometry. Live pose selection, grid
geometry and complete draw submission remain open.

Run `nexus_title_scene_graph_real` with the title camera evidence
variables. It also checks four clipped windows and invalid input.

## Source graph projection

The title projection entry point composes each retail node's source placement
with the supplied parent matrix, extracts its Structure3 mesh and projects
it without consulting captured node or mesh memory. Built-in grid nodes are
rejected by this entry point until their generated geometry is supplied.

The real-data test compares camera coordinates, screen words, projection masks
and face flags for all 59 retail nodes with the captured-bound projection
route. It uses the same caller-supplied projection state in both paths.
Run `nexus_title_scene_project_real` with the title camera evidence variables.

## Flat grid geometry and camera handoff

The flat-grid generator emits four source-ordered vertices and a face normal
per cell. Its frame-8037 comparison matches 484 vertices and 121 face
indices and normals. Material flags, non-flat terrain and the ceiling path
remain separate. The generator rejects non-flat corners.

The free-list initializer accepts the runtime configuration at SH-2
`0x06083476..0x06083494`. The captured base and block count initialize the
same free-list head. The caller must supply the live configuration.

The camera handoff follows `0x06010d00`: it copies the entity position and
angles, applies the configuration height and signed vertical step scaled by
eight, and preserves the separately retained first camera translation.
Three authenticated snapshots verify the handoff. The source step is the
signed word at offset 6 of the structure referenced by `0x06064568`.
Live entity and configuration ownership remain the caller's responsibility.

Run `nexus_live_scene_pose_real` with the title camera evidence variables
and `FIRESTAFF_NEXUS_TITLE_CAMERA_CONTROL_BUNDLE` and
`FIRESTAFF_NEXUS_TITLE_CAMERA_UP_BUNDLE`.

## Flat grid projection

The grid material helper resolves source cell control bits and the texture
slot using a caller-supplied selector base and 32-word render-flag table.
The source grid projector combines these material words with generated
vertices and normals, then applies the same bounded projection and face
visibility functions used by retail meshes.

The real-data projection test compares all 121 generated faces and 484
vertices with the authenticated title inputs. It checks projected camera
coordinates, screen words, masks and visibility flags using the same
matrix. The render-flag table is generated from the source Structure2
descriptors and compared with the captured table. The test supplies the
captured selector base; live allocation and render-state ownership remain
separate.

Run `nexus_flat_grid_project_real` with the title camera evidence variables.


The grid texture flag builder follows SH-2 `0x06018360`. It retains
previous values for unwritten slots and reports the descriptor and palette
allocation counts. Selector-base allocation remains caller-owned.

## Texture bank retirement

The scene texture bank release function returns image allocations to the
caller-supplied VRAM free list in reverse descriptor order. Palette storage
remains caller-owned. Callers must retire references before releasing the bank.
A conflicting descriptor leaves both VRAM and the free-list head unchanged.
The real-data texture upload test checks this behavior against the captured
82-entry title bank and verifies the subsequent reload.

## Traversal pool construction

`nexus_v1_scene_node_append` implements the bounded child and sibling link
operations observed in `FUN_0601690e`. It uses the retail 0x34-byte record
stride and leaves the separate allocator bookkeeping to the caller. Appending
a child follows the existing sibling chain. An occupied immediate sibling
link is rejected without changing the pool.

`nexus_v1_scene_placement_append` writes the source placement's angles and
translation into a type-zero traversal node, with the caller's resolved mesh
address and header word. The caller also supplies allocation order and links.
The real placement test constructs all 59 supported nodes and compares their
28-byte prefixes and addresses with the authenticated title hierarchy.
The header and mesh addresses are taken from the capture in this test.
Live header allocation, mesh relocation, root selection and the external tail
remain unbound.

`nexus_v1_title_scene_build_pool` materializes the supported title graph,
including its two built-in nodes, using caller-resolved mesh addresses. The
fresh title pool uses consecutive header indices. The real-data test compares
all 61 traversal prefixes and links against the authenticated title WRAM and
checks graph transforms. The static outer root is copied from the pinned
Japanese DM.BIN at offset 0x39b10 and linked to the pool. The real-data test
compares the complete 62-node traversal and matrices with the captured graph.
The test resolves the 59 retail mesh addresses from the source directory.
Only the two built-in mesh addresses come from the capture. Live allocation,
material state and scene selection remain unverified.

## Source directory relocation

`nexus_v1_scene_directory_relocate_headers` copies the Structure3 payload and
relocates the directory and four header pointers to a caller-supplied bus
base. Face material state remains in source form. The entry-address helper
resolves a source mesh index in that relocated copy. Neither function
allocates VDP1 resources or establishes scene lifetime.

The `nexus_scene_directory_real` CTest checks every byte of the relocated
payload at two bases for all 16 hash-verified Japanese levels. Set
`FIRESTAFF_NEXUS_DATA_DIR` to the extracted retail directory. The title
placement test also binds the resulting source meshes against their original
vertices and faces before constructing the traversal pool.

## Title ground projection

The first built-in title node owns the generated ground mesh. The title
projection adapter accepts its composed camera transform and the selected
scene window and texture flags. The real-data title test compares all 484
projected vertices and 121 face flags with the flat-grid projector. It also
checks that the trailing built-in node is rejected. Ceiling geometry, live
window selection, and draw submission remain separate work.

The ground candidate path consumes the generated projection and its already
based selectors. It resolves against the loaded scene bank without applying
the retail mesh offset again. Wholly offscreen ground faces with four identical
clip sentinel corners are skipped for raster purposes. The title test compares
the generated face records with the captured ground records and checks the
candidate results for both. Command ordering and live scene ownership remain
unverified.

## Title ceiling

The second built-in title header shares the ground vertex pointer and has zero
faces in the authenticated title capture. The source cell selects a ceiling
texture from the four IDs in the level header. The flat-window check also
requires flat adjoining corners. The title test verifies the captured header
and exercises a marked cell with a nonzero header texture.

## Title scene selection from an entity pose

The live transform adapter derives the radius-five title window from the
normalized entity X/Z coordinates and updates the camera from the same pose.
The caller supplies the source-owned entity and configuration values.
The real-data test reconstructs the captured camera origin and compares all
61 transforms with the explicit-window route. It also checks rejection of
an out-of-range position. Binding the live entity owner remains open.

Plain ground selectors can be mapped back to their Structure2 source index for
the source-verified VDP1 raster path. The adapter checks the candidate's
descriptor index and rejects special selectors. The real-data title test
renders a ground face against the loaded texture bank. This verifies a face
handoff, with explicit raster state, and leaves frame submission open.

## Projected face queue

The scene draw queue retains face and texture command values across reuse of
the projection workspace. It appends textured faces to SH-2 depth buckets in
input order using caller-supplied depth state. The title test queues the
generated ground and all supported retail nodes and verifies bucket links,
capacity failure, and ownership indices. The test depth state is explicit.
Live bucket configuration and final bucket traversal remain to be established.

The queue raster adapter traverses buckets in the caller-selected direction
and preserves insertion order within each bucket. It checks queue links and
source texture ownership before publishing the scratch surface. The real-data
test compares queued ground draws with sequential VDP1 rasterization and
checks that a broken link leaves the output unchanged. Live traversal direction
and complete frame admission remain open.

The authenticated title scene now exercises the complete source-texture queue
through the VDP1 raster adapter with explicit test depth and raster state.
The supported test produces 368 queued commands and 222288 pixel writes.
Ground rotation bits are retained in the command while the texture lookup uses
the low selector. Faces whose four clipped corners are the same sentinel are
excluded from raster queuing. This test does not establish a matching displayed
frame or the live VDP2 state.

## Title scene composition test

The real-data test composes the source-texture queue with the authenticated
title VDP2 register, VRAM and CRAM snapshot using the title compositor.
The resulting frame contains 18,513 NBG0 pixels in the current test state.
Set `FIRESTAFF_NEXUS_SCENE_DEBUG_PPM` to an external scratch path to inspect
the test frame as a PPM image. The test uses explicit depth, bucket direction
and raster settings. It does not establish a pixel match with the displayed
Ymir frame or authorize live presentation.


## Screen bounds and command trace comparison

The SH-2 face loop rejects faces wholly outside any screen edge before
material processing. The title test binds the bounds to the captured words
at `0x06097450` (left -160, right 160, top -112, bottom 112). The depth
configuration uses the captured near value at `0x06096880`, shift 10 and
512 buckets. Partial projection writes are retained across nodes for the
frame 8037 comparison. The SH-2 screen tests at `0608f0e4..0608f16c`
include coordinates equal to each boundary. In particular, accepting x=160
recovers the captured command for node 17, face 4. The projection writes depth
markers 1 and 0 for the far and near rejection branches respectively, as
observed at `0608ed3c..0608ed50`. The current source queue contains 132
commands and matches all 132 captured texture, corner and Gouraud values.

The SH-2 divides each mesh's face count by two using integer division.
Within each ascending depth bucket, first-pass faces precede second-pass
faces across nodes. The resulting queue matches all 132 captured packets
in order, with no bucket inversions. This does not establish complete scene
admission or pixel parity.

The staging evidence can be checked with
`scripts/verify_nexus_ymir_scene_submission_order.py` using the extracted
SH-2 read and write bundles, register snapshots, write trace, WRAM and
the exported queue. The external archive
`ymir-scene-submission-order-20261219.tar.gz` has SHA-256
`cd93b287ba35e271a58f3fc2381ce55cc662feb06a82b363c07109f97dadc035`.
The 160 staging snapshots include 28 incomplete submissions. The 132
completed submissions match the source, with zero bucket differences.

The ordered scene renderer draws textured commands directly into its
unpublished scratch surface. It publishes only after the entire queue
succeeds. Single-command entry points retain their atomic surface update.
This avoids copying the full VDP1 surface twice for each textured command.

Set `FIRESTAFF_NEXUS_RETAINED_QUEUE_CSV` to an external scratch path to
export the test queue. Run `scripts/compare_nexus_scene_queue_trace.py QUEUE
TRACE --frame 8037 --require-matches 132` with the authenticated Ymir command
trace. The test also compares the composed output with the captured display.
The retained workspace with ascending traversal and source depth lighting
yields 69,725 equal display pixels out of 71,680 in the current test state.
The screen clipping distance uses the signed wrapped sum of squared screen
coordinates from the SH-2 multiply and accumulate instructions.

## Source title rendering pipeline

`nexus_v1_title_scene_render` connects the source graph transforms, ground
and retail projection, texture-bank candidates, depth queue, VDP1 raster and
title VDP2 composition. The caller supplies scene ownership and render state.
The test compares the resulting frame with the independently assembled host
path and rejects reuse of a populated queue.

The baseline clears the partial projection workspace for each node. The
retained pass clears camera and screen storage once at the frame boundary
and retains partial writes across nodes. Set `clear_projection_per_frame`
for this behavior and leave `clear_projection_per_node` disabled. The two
settings are mutually exclusive. The frame-8037 test starts with dirty storage
and verifies the retained queue and the complete published title. Live
initialization and ownership of the scene state still require integration.

`nexus_v1_live_title_scene_render` selects the supported source graph and
camera from the supplied entity pose before rendering. The real-data test
checks that the pose-derived frame matches the independently bound scene.
The caller still supplies the resource bank, display state and render
workspace. The Firestaff presentation loop does not yet invoke this entry
point.

## Source Gouraud selection

The queue retains the four camera depths and visibility word used by the
SH-2 face loop. The shaded raster path computes a per-face Gouraud table
address from the wrapped average depth, the source lighting bucket and the
caller-bound depth bias and table base. The title test uses the bias at
`0608f450` and table base `1814` inferred from the captured title commands.
Its light vector is read from the captured context at `060968c0`.

For frame 8037, all 132 captured textured commands match the source texture,
corners and Gouraud table address. The retained queue has 132 commands and 132 ordered
matches. The VDP1 comparison reports 69,019 equal nonzero words out of 70,970
pixels occupied in both buffers, with 710 additional captured pixels and no
source-only pixels. Differences in raster coverage and ordering remain. The source lighting table
allocation and live VRAM initialization still need to be bound to the
runtime. This test uses authenticated captured VRAM for table contents.

The geometry-only comparison omits the menu sprites. With the Japanese
`TITLE.BIN`, `TITLE.CG` and the frame-8037 display VRAM configured, the
published source title path also checks all 71,680 VDP1 words and composed
RGBA pixels. The five menu sprites account for 1,451 owned words. The test
still uses the captured scene state and verifies the bound source resources.
When the retail directory contains both title files and the capture contains
VDP1 VRAM, the real-data test enables this check automatically. Explicit
title and display environment paths take precedence.
Set `FIRESTAFF_NEXUS_RETAINED_WORDS`, `FIRESTAFF_NEXUS_RETAINED_OWNERS` or
`FIRESTAFF_NEXUS_REFERENCE_WORDS` to external scratch paths to export
big-endian diagnostic word surfaces for the geometry-only comparison.

Use `--require-shading 132` with the queue trace comparison to check the
Gouraud addresses in addition to the geometry.

Use `--require-packet 132` to check the command control bits, draw mode,
colour and Gouraud address together with the texture and corners. All 132
packets match for frame 8037. The control comparison excludes the link and
jump bits, which depend on command-list placement.

Set `FIRESTAFF_NEXUS_TITLE_CAMERA_COMMAND_TRACE` to the authenticated
`vdp1-command-trace.csv` to run the packet comparison within the real-data
CTest. The test verifies its SHA-256 before use. The frame comparison also
enforces the recorded display and VDP1 matching-pixel floors.

The source luminance levels at DM.BIN offset `0x3a180` expand into 32
four-corner RGB555 Gouraud tables. The real-data test reconstructs all
256 bytes and compares them with the captured VDP1 VRAM at table base
`0x1814`. The loader accepts the verified level bytes and the scene's
allocated table base. Live allocation and upload ownership remain to be
connected to the runtime.

## Uniform elevated grid cells

The ground geometry helper accepts a uniform nonzero elevation when the
sampled cells have no shape flags. The SH-2 extracts the signed low ten bits
of the word at cell offset 2 and scales the value by 4096. The optional
`FIRESTAFF_NEXUS_GRID_LEVEL01` test checks a hash-verified elevated LEV01
cell and its Structure1A placement. Material selection is independent of the
height. Directional slopes and two additional placement families are supported
by the source geometry helpers. Live dungeon scene admission remains open.

`nexus_v1_grid_cell_vertices` now decodes the directional height steps
selected by bits 5 and 4 of the source cell. The branch follows
`06012d78..06012e5c` and retains the current height at the grid edge.
The LEV01 checks cover both directions and signed heights. The general terrain generator now computes stepped face normals using the
signed fixed-point operations at `06088e3c..06088f6a` and reciprocal square
root at `06088f70`. It preserves 32-bit intermediate overflow. The source
grid projector uses these vertices and normals for the ground pass.

The real-data test compares the general generator with all 121 captured
flat title faces and checks two LEV01 slopes against a fixed-point
translation of the SH-2 routine. The ceiling check decodes the source
cell's two-bit selector and the corresponding level-header texture ID.
The LEV11 test checks populated ceiling cells.

For an independent instruction-level check, run
`scripts/verify_nexus_terrain_sh2.py RAM DGN BRIDGE` with Capstone installed.
Use the authenticated title `wram-hi.bin`, LEV01 or LEV11, and the built
`nexus_title_camera_test_bridge` shared library. The script executes the
captured normal routine on each stepped cell's generated vertices and
compares its output with the native generator. The current retail inputs
cover 5 LEV01 and 58 LEV11 cells. Live dungeon scene admission remains open.

## Gameplay scene composition

The live scene transform helper accepts a caller-supplied radius and derives
the window and camera from the same entity pose. The title entry point retains
its observed radius of five. The real-data test selects a window at the retail
New Game position (29,47) in LEV01 and compares its 17 nodes with the direct
source transform path.

The gameplay render entry point selects the source graph and uses the gameplay
VDP2 compositor. Its caller must bind the live pose, radius, source textures
and same-frame display state. The graph generates ceiling faces from the
source cell selectors and level-header texture IDs. An optional test combines title geometry with an independently
authenticated frame-300 gameplay display to verify pipeline dispatch. This
combination does not establish same-frame gameplay parity. The live engine
still lacks the complete source-state binding and presentation path.

The native game-state adapter can now select and submit the scene using the
party cell and cardinal direction. It requires the caller to bind the
matching level, camera offsets and hardware state. It preserves the frame,
camera, window and receipt on failure. The LEV01 start test loads its retail
textures into a copy of the captured title allocator state, then compares
the game-state adapter with direct rendering. It uses the independent
frame-300 display fixture to exercise composition. This establishes pipeline
dispatch with authentic source assets and a constructed hardware state.
The LEV01 live allocator, display state and camera offsets still require
same-frame verification.

The retained New Game control capture provides an independent LEV01 texture
bank join. Run

```sh
python3 scripts/verify_nexus_new_game_texture_bank.py CAPTURE_DUMPS LEV01.DGN
```

Use the `replay_new_game_from_menu/control/dumps` directory from the
`nexus_new_game_capture_20261028` evidence set. The verifier pins the
WRAM, VDP1 VRAM and retail DGN hashes and checks all 122 descriptor records,
122 image payloads and 119 indexed palettes. The capture establishes the
loaded texture bank at the captured endpoint. It does not establish
continuous allocation timing or full frame parity.

Add `--replay PATH_TO_TEST_NEXUS_SCENE_TEXTURE_BANK_REAL` to replay the
native texture uploader at each captured allocation address. The replay
compares the generated descriptors, image bytes and indexed palettes with
the capture. The allocator's preceding free-list history remains unverified.

The New Game native bank test also retires the captured 122 allocations and
reloads the retail source into the reconstructed free list. It checks the
uploaded image bytes and a second retirement and reload for deterministic
descriptors and allocator head. The reconstructed pool exposes free spans that
were not necessarily available during the original load. Its allocation
addresses therefore cannot establish the historical New Game allocation order.

The same test checks that all 122 captured allocations are contiguous in
descending source order. It derives the occupied span from the captured
descriptors, initializes a free list for that span, and verifies that the native
allocator reproduces every descriptor. This establishes placement within the
observed span. The other free nodes and the original initialization sequence
remain unverified.

`nexus_v1_scene_pool_layout_from_work_ram` checks the initialized pool words
and four pointer slots against the layout derived by the retail initializer.
The pinned New Game snapshot gives a free-node reset location of
`0x25c19f20`. Its live free-list head is a separate value and must not be
replaced with that reset location when restoring a captured bank.
`nexus_v1_scene_pool_initialize_from_work_ram` performs the explicit reset
on caller-owned VRAM. It does not establish when the retail game performed
the reset or reconstruct intervening allocations. The real-data regression
checks the layout, rejection without mutation, and allocation and release
after reset.
`nexus_v1_scene_texture_resources_create_from_work_ram` checks the palette
pointer as well and creates a private reset pool with the derived palette
base. The retail regression loads the level's textures through this pool.
This path begins a new allocation history and cannot restore the captured
descriptor addresses without further evidence.

With `FIRESTAFF_NEXUS_NEW_GAME_CAPTURE_DIR` pointing to the same dumps,
`nexus_title_scene_project_real` also compares the native party-derived camera
with the captured camera block. At the LEV01 start cell the grid height is
zero and the observed camera offset is `0xe666`. This checks the captured
start pose. The offset policy for other elevations remains unverified.

The same optional test binds the captured LEV01 texture bank, material remap,
light direction, Gouraud tables and VDP2 state. It compares all 138 generated
textured packets with the New Game frame-1605 trace. All packets match,
including Gouraud addresses. The ordered comparison matches 135 packets.
The native VDP1 surface matches all 71,680 visible words in both captured
framebuffer banks. The remaining packet-order differences do not affect this
frame's VDP1 words. Full VDP2 display, HUD and dynamic gameplay parity remain
unverified.

The New Game regression also composes the source-rendered scene and the
captured VDP1 bank using the same captured VDP2 state. All 71,680 RGB pixels
agree. This compares two native compositor inputs and does not establish
an independently captured RGB frame, live display ownership or HUD parity.

The LEV01 start-window test also projects all 121 ground cells and 15
retail mesh instances, totaling 496 mesh vertices and 310 mesh faces.
The ground material selector follows SH-2 06012ea6..06012f14. Bits 1 and
2 of the second cell byte do not participate in this selector. Six cells
in the tested window set those bits. The test checks their selectors and
material flags with a relative selector base. Live texture allocation and
same-frame display parity remain unverified.

The general terrain generator and projector accept cells on the last row
and column. Their adjacent-height lookup clamps at the source grid edge.
The real-data geometry test checks both complete edge strips in LEV01 and
LEV11, including face rotation and ceiling-bit classification. Placement
selection also accepts edge windows. The LEV11 test verifies the source
Structure1A placement at (3,63), including its presence in the selected graph.
Directional placement elevation clamps the adjacent sample at the grid edge.

Structure1A records can carry a nonzero high byte in their resource key.
The source passes the full word through the resource-cache path at
06012fca and 0601690e. At 0601312a..06013134 it reads byte 1 of the
source record, indexes the relocated Structure3 pointer directory, and
stores the selected pointer at offset 24 of the resource descriptor.
The directory pointer at 06064584 is initialized to the first entry
of the relocated directory. The high byte remains part of the cache
identity while the low byte selects the geometry.

The placement list retains the full key in `resource_key` and uses
the low byte as the Structure3 index. Retail LEV01 (24,36) has key
0122 and projects entry 22 hexadecimal. LEV11 (26,26) has key 0238
and selects entry 38 hexadecimal. The real-data tests check both
selections and project the LEV01 instance.

Run `scripts/verify_nexus_flat_resource_keys.py --wram RAM --levels DIR
--library BRIDGE` with the title capture, the Japanese retail directory
and the title camera test bridge. The verifier authenticates the capture
and retail manifest, checks the SH-2 instructions, and compares native
placement decoding with the source records for all 16 levels.
The retail run checks 14,758 placements, including 91 extended keys.
Set `FIRESTAFF_NEXUS_RETAIL_DIRECTORY` to the same directory when running
`nexus_title_scene_project_real` to extract and project the mesh for every extended
Structure1A record across the 16 levels. The test exercises the scene
projection entry point using a fixed camera-space matrix for all 91 records.
This verifies source mesh selection and projection, while live scene
composition remains separately gated.


## Cell-centered gameplay positions

The source routine at 0601ac76 reads the signed ten-bit cell height.
Its shifts at 0601ac98..0601acb4 scale actor height by 2048, half the
4096 scale used by terrain vertices. At zero local offsets the directional
interpolation averages the current and selected adjacent actor heights.
Cells without a step and cells at the selected grid edge retain the current
height. The center-position helper adds the caller's vertical offset and
the X/Z center conversion at 0601abc0. It preserves 32-bit wrapping for the
vertical sum.

The real-data scene test checks all 65,536 cells in the 16 Japanese
retail levels, including stepped heights on both axes, and round-trips the resulting X/Z positions through the
live grid-center selector. The helper supplies a cell-centered pose.
`nexus_v1_grid_placement_height` also evaluates the source's nonzero local
offsets with signed fixed-point products and division by 80. The game pose
binding can add the caller's separately owned vertical offset to this result.
Live input timing and ownership of that vertical offset remain open.
The actor-height calculation was checked by executing the captured SH-2
instructions at 0601ac76..0601ad7a with the fixed multiply and signed divide
calls supplied by the verifier. Across the 16 hash-verified Japanese DGN
files, 3,750 comparisons covered 609 stepped cells and sampled flat cells
using offsets from the retained Ymir travel runs. The SHA-256 of the captured
instruction span 0601ac76..0601ad7b was
`976f4f4954a07026a804b3fa1bcfd424ffa5751ee7fae2c623c68e650197d523`.
The LEV01 regression includes nine source-derived results for stepped cells.
The scene transform entry point can also consume a cell-centered position
directly. The LEV01 regression compares its camera, window and complete
transforms with the existing world-position route.
The native game-state adapter selects the bound continuous heading when
available and otherwise selects the cardinal heading from the party
direction. It checks the requested DGN level against the active game level.
The caller supplies the remaining tilt angles and vertical offsets. The
LEV01 test compares the resulting scene with the world-position route and
rejects mismatched levels and invalid directions. This adapter prepares
transforms and does not authorize presentation of an incomplete frame.

## Comparing the New Game word surface

The real-data scene test can export its native VDP1 words, last-writer IDs and
queue to explicitly selected local files using `FIRESTAFF_NEXUS_NEW_GAME_WORDS`,
`FIRESTAFF_NEXUS_NEW_GAME_OWNERS` and `FIRESTAFF_NEXUS_NEW_GAME_DEBUG_QUEUE`.
The word files contain 320 by 224 big-endian words. Keep these files outside
Git because they contain game-derived data.

Run `scripts/compare_nexus_vdp1_surface.py WORDS VDP1_FBS --rows` to compare
against a Ymir capture. Add `--owners OWNERS --queue QUEUE` to attribute
differing nonzero words to native source faces. The default first command is 7
for the New Game fixture. Use `--first-command` for other command offsets.
The comparison accounts for the 512-word hardware framebuffer stride.

The LEV01 frame-1605 comparison exposed six missing ceiling commands.
Their source cells select texture 7 from the level header. Generating the
reversed grid faces closes the VDP1 word differences for this capture.

## Captured New Game packet replay

The optional real-data test replays the 138 textured commands from the
hash-verified frame-1605 trace in capture order, using the matching captured
VDP1 image and palette spans. All 71,680 visible words match the captured
framebuffer. The capture-only entry point reports no retail source join and
grants no renderer permission. This comparison checks the integer stepper
and captured command sequence. The source scene independently generates all
138 packets for this frame, including the six ceiling faces.

## Source ceiling geometry

The projector selects one of four header texture IDs using bits 1 and 2 of
the source cell's second byte. IDs zero and 255 omit the face. The ceiling
uses the grid vertices with reversed winding and normals and the ceiling
node's transform. The all-level test checks the generated face indices,
texture selectors and flags against the retail cell data. Exact frame
parity is established for the LEV01 New Game capture only. Other levels and
camera positions still require independent capture comparisons.

## Cold-boot terrain window

The cold-boot WRAM contains the generated 11 by 11 ground window at
(24,42). The native terrain generator matches all 484 vertices, 121 face
indices and normals. Material flags and selectors also match all 121 rows
using the captured texture state. The test verifies the WRAM and LEV01 hashes
before comparison. It does not establish which generated faces produced
individual VDP1 commands. Run `ctest -R nexus_cold_game_grid_real` with
`FIRESTAFF_NEXUS_COLD_GAME_DUMP_DIR` and `FIRESTAFF_NEXUS_DATA_DIR` set.

The native camera and ground projection also produce 24 quads matching the
cold-boot VDP1 command corners up to cyclic rotation or reversed winding.
Each match has the same texture address, dimensions, encoding and, for
indexed textures, palette address. This is a geometry and descriptor
comparison. It does not establish the command's execution order or unique
ownership when another source face has identical geometry. Run
`ctest -R nexus_cold_game_grid_projection` with the same evidence variables.

## Cold-boot scene queue

The native scene renderer generates 138 textured packets for the cold-boot
New Game view. All 138 match the Ymir packets in order, including texture,
corners, shading and packet fields. The rendered VDP1 viewport and composed
RGB frame also match the captured display. The test binds captured texture,
lighting and display state and does not establish a live producer for them.

Run `ctest -R nexus_cold_game_scene_queue` with
`FIRESTAFF_NEXUS_COLD_GAME_DUMP_DIR`,
`FIRESTAFF_NEXUS_DATA_DIR` and
`FIRESTAFF_NEXUS_COLD_GAME_REFERENCE_DIR` set. The reference directory
contains the retained `title-hud-evidence`, `title-texture-evidence`,
`japanese-retail` and `frame300-scene` fixtures used by the shared scene
regression. All inputs are hash checked.

The cold-boot queue test also verifies the loaded LEV01 texture bank against
all 122 retail images and 119 palettes. The verifier accepts `--cold-boot`
to select the pinned cold-boot hashes.

The same test runs the native texture loader after resetting its pool from
the captured layout. It checks all 122 descriptors and 119 palettes and
repeats the release/reload cycle. The reserved VRAM and pool layout still
come from the capture.

## Live title rendering

The live title renderer resolves the static root from the authenticated
Japanese program and the directory from the loaded level address and DGN
header. It enables live mesh binding when the complete generated title graph
matches the live traversal. The renderer then projects each retail mesh through
its relocated header. The title receipt reports whether binding was used.
An explicitly supplied root and directory must both validate. When automatic
resolution cannot match a graph, the existing source projection remains
available and the receipt leaves live binding clear.

The real title scene regression verifies automatic binding and compares the
resulting frame against source projection. It also checks that a mismatched
explicit directory is rejected before queueing faces. This covers the captured
title graph. Moving gameplay graphs still require independently verified
traversal ownership.

## Live gameplay directories

The same directory layout is resolved for the 16 authenticated Japanese
levels. The live gameplay renderer enables relocated mesh projection when the
generated graph matches the actual traversal. The gameplay receipt reports
whether live binding was used. A graph mismatch leaves the source projection
active. Explicit bindings are still validated before rendering.

The cold New Game capture contains 17 graph nodes and a relocated LEV01
directory at `0x060d2288`. The real-data test checks all 16 level directory
addresses, rejects modified level files and compares the 15 retail mesh
projections against the source-entry projector. Run
`ctest -R nexus_live_game_graph` with `FIRESTAFF_NEXUS_DATA_DIR` and
`FIRESTAFF_NEXUS_COLD_GAME_DUMP_DIR` set. Moving scene ownership and
complete pixel parity remain separate verification tasks.

## References outside the scene window

The SH-2 path at `0x06012f7a` follows a Structure1B reference when bit 6
is set and bit 7 is clear. The 12-bit index selects a canonical grid cell.
If that cell is outside the scene window, the routine can emit its placement
once and marks the cell with bit 2. References to cells within the window are
handled by the normal traversal. The referenced path reads the model index
without requiring bit 7 on the canonical cell.

An authentic Ymir capture after moving north from the New Game position has
center `(29,46)` and radius 5. The reference at `(25,41)` resolves to `(24,40)`.
The resulting graph has 18 nodes, and its retail mesh projections match the
relocated live traversal. The capture SHA-256 is
`13af92b1433b8755a2a571fe15d5b4a4f3e0aa94262696faf100655a114db9e0`.
Set `FIRESTAFF_NEXUS_MOVED_GAME_RAM` to the captured `wram-hi.bin` to include
this regression in `nexus_live_game_graph`. The test also checks the two LEV08
references to a cell without bit 7. Other moving positions and pixel parity
still require independent capture verification.
