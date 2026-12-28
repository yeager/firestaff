# Live scene placements

## Structure1F type 0x12

Moving north from the Japanese New Game capture exposes an additional live
scene node at grid cell `(24,40)`. Its source is Structure1F slot 37, whose
type is `0x12`. The node uses a generated mesh header at `0x0606a564`.
The model-only graph currently excludes this family, so live binding still
falls back when these nodes occur.

`nexus_v1_structure1f12_initialize` implements the procedural kinds 0, 1 and 2
of the temporary record initializer at `060161ee..060162ac`. Kind 3 uses a
separate mesh pointer table. The initializer preserves untouched destination
words and rejects a nonzero word at offset 20. Scene draw submission remains
to be connected.
`nexus_v1_structure1f12_from_work_ram` resolves the live resource and texture
offsets from the same authenticated snapshot as the slot. The SH-2 witness
checks the resulting initialization against the captured instructions.

`nexus_v1_structure1f12_list_live` enumerates the third linked slot group
within an inclusive grid rectangle. It retains the live record and both the
group-relative and slot indices. The LEV01 capture contains four entries,
including slot 37 at `(24,40)`. The real-data regression checks the full list
and the single-cell selection. `nexus_v1_structure1f12_mesh_index` resolves
kind-three selectors against the Structure3 directory count. The regression
checks these selectors across all 16 authenticated levels. Selector 255
follows a separate path and is rejected by this helper.

The procedural position helper uses the shared terrain-bound calculation at
`060139f8..06013afa`. The northward 180-frame Ymir capture verifies the
position of the generated node for slot 37. Set
`FIRESTAFF_NEXUS_MOVED_TEXTURE_RAM` to its `wram-hi.bin` when running
`nexus_live_game_graph`. Its SHA-256 is
`81d7aa474e614f01951f4b2acc73d266d152a1777e3c1ad96319166746b989e5`.
The kind-zero cache helper reconstructs the horizontal quad and its normal.
The regression compares its vertices, face and normal with the generated Ymir
mesh. The kind-one helper reconstructs the vertical quad and its descriptor
flag. Its SH-2 witness uses controlled kind-one inputs derived from captured
slot dimensions. The witness executes `0601aec6..0601b004` and checks vertices,
face words, normal and flags. Scene draw ownership and submission remain unbound.
`nexus_v1_structure1f12_project` projects either generated quad through the
shared scene geometry path. The live graph regression checks the vertical
projection against the matching texture quad and checks the horizontal normal.
The procedural node encoder and transform retain the slope rotation and set
the texture marker only for kind two. The SH-2 transform witness checks all
three kinds against the retail marker branch and the shared node traversal.
`nexus_v1_structure1f12_enqueue_live` resolves kind-zero, kind-one and kind-two
slots through the live terrain and transform, then submits the projected face
to the scene queue using the bound Structure2 bank. Selector 255 uses source
image zero. Other selectors include the live texture-group offset. Unsupported
material paths are rejected. The moved-capture regression exercises the
special selector with its actual descriptor. The scene traversal still needs
to submit these records in the verified order.
`nexus_v1_structure1f12_schedule_from_work_ram` now retains the type-0x12
slots in live cell order and locates them between the existing model nodes.
The moved LEV01 capture verifies the insertion point, the surrounding model
positions and the procedural node fields against the retail traversal.
`scripts/verify_nexus_structure1f12_texture_bank.py LEV01.DGN WRAM_HI VDP1_VRAM`
checks the pinned moved capture against all 122 source images and 119 palettes.
The live descriptor base is 332 and the texture-group offset is 9 in that
capture. The special selector resolves to the first descriptor.
Kind-three mesh slots retain the signed offsets and rotation and resolve the
Structure3 directory index. The SH-2 witness checks the captured selector and
the corresponding live mesh pointer. The mesh projection helper reads the
authenticated DGN entry. Its regression moves the captured slot into the
active terrain window before projecting it. Selector 255 follows a separate
retail lookup and remains unsupported for kind three.

The SH-2 witness compares three captured procedural slots and exercises the
alternate selector and all three supported kinds. Run
`python3 scripts/verify_nexus_structure1f12_sh2.py DM.BIN WRAM_HI NATIVE_LIBRARY`
with the moved capture identified in `nexus_relocated_scene_directory.md` and
a shared library exporting the initializer and both cache helpers. The witness checks both input
hashes before executing the retail instructions.

The title renderer uses the verified high work-RAM grid and S1F row links
when `live_grid_required` is set. Flat placements use the live cell flags,
rotation and heights, including the adjacent cell for directional steps.
The supported two-part Structure1E placements also use live cell heights.
Their model records and resource identities still come from the DGN.

The work-RAM graph entry point validates the level, slot, row and grid spans
before building nodes. The first three source table counts determine the
linked slot range and the floor-decoration group within it. Row links can
include other placement types and multiple slots at the same cell.
The source-only entry point remains available for callers
without a live scene. Both use the same fixed-point transform pipeline.
The floor group also permits texture-backed records with type `0x82`.
These remain outside the model graph and are submitted in live placement
order. LEV08 contains two such source records.

The retail title regression checks the captured graph and mutates real
placement cells to verify that heights follow work RAM. The platform handoff
regression exercises the rendered title with authenticated retail assets.
These checks do not establish gameplay or pixel parity for every level.

The gameplay session owns a copy of verified high work RAM when live-grid
rendering is enabled. Accepted capture updates replace that copy after
validation. Actor cell centers and scene placements read from the same
snapshot.

The mixed-slot regression uses Japanese `LEV01.DGN` and the retained
`camera-up-evidence/wram-hi.bin` capture. Set
`FIRESTAFF_NEXUS_LIVE_LEVEL01` and `FIRESTAFF_NEXUS_LIVE_LEVEL01_RAM`
to their paths when running `nexus_live_scene_placements_real`. The test
checks both file hashes, a live angle change and rejection of a row cycle.
Set `FIRESTAFF_NEXUS_SLOT_LEVEL08` to the retail LEV08 file to also verify
the texture-backed record count and rejection of a damaged group tag.
The floor texture upload helper resolves each record's Structure2 image and
CLUT through the existing VDP1 upload path. LEV08 records 4 and 5 both
select image 22. Its 32×32 source image and palette are checked byte for byte
against the uploaded data. The records retain their separate 28×28 fields.
Projection, allocation lifetime and draw submission remain unbound.

The live texture placement decoder reads coordinates, offsets, image selection,
rotation and extents from the S1F slot prefix.
The live upload helper uses that slot's image selector for the Structure2
upload. Its caller owns the verified snapshot and slot association.
An isolated Ymir run redirected the disc's LEV01 directory entry to the
unaltered retail LEV08 extent. The resulting high work-RAM dump has SHA-256
`e395e3eae867b650afd0021563794abbf914902a056bcac1f45c64fc1d78086f`.
Ymir reported heap corruption after writing the dump. The dump confirms slots
23 and 24, including their 28×28 extents. Set
`FIRESTAFF_NEXUS_SLOT_LEVEL08_RAM` to that dump for the pinned regression.
The test also changes the live image selector and checks the corresponding
retail image and palette upload. Projection and draw submission remain
unverified.

To reproduce the diagnostic disc routing, run
`python3 scripts/prepare_nexus_level_replay.py RETAIL.cue NEW_DIRECTORY`.
The script checks the LEV08 identity and copies the first track before
changing the LEV01 directory entry. Other tracks are linked read-only by
convention. The copy is intended for diagnostic Ymir runs only. Its sector
error-correction bytes are unchanged. The original media remains untouched.

The live floor texture list enumerates these slots in row order within an
inclusive grid rectangle. It validates the complete slot links before
publishing results. The captured LEV08 test covers both records, a single-cell
window, insufficient capacity and a cyclic link.

The temporary texture record initializer follows the type-`0x82` path at
SH-2 `060160ac` through `060162b0`. It preserves signed placement offsets,
the wrapped resource index, rotation, extents and command flags. The two
resource offsets come from the live words at `06049b0a` and the address
pointed to by `06064630`. The output is a 24-byte temporary record. It has
yet to be submitted for drawing.
The work-RAM entry point resolves both offsets and validates the slot and
pointer spans against the supplied authenticated snapshot.

The horizontal position helper applies the retail cell-center and signed
offset arithmetic at `060139f8` and `06013ac0`. It returns 16.16 X and Z.
The flat position helper also resolves Y from the selected terrain bound at
offset 4. The builder copies that word when its alternate height flag is clear
and the cell has no slope flag. The bound lookup follows the parent pointer
at offset 24 and the table pointer at offset 8, using a 48-byte cell stride.
The caller supplies the scene parent and cell index from the same verified
snapshot. The alternate height path remains unsupported. Camera projection,
clipping and draw submission remain separate.

Run `python3 scripts/verify_nexus_floor_texture_node_sh2.py DM.BIN WRAM_HI
NATIVE_LIBRARY` with the pinned LEV08 diagnostic dump and a shared library
containing the initializer. The witness executes the retail instructions for
both captured slots and checks signed offsets and wrapping with altered inputs.
It also compares the horizontal coordinates against the corresponding SH-2
instruction sequences. The witness executes the bound selection and flat
height branches with captured bytes and signed boundary heights. Invalid
pointers, out-of-range indices and sloped cells are rejected.

The sloped-cell angle follows the edge selection at `0601393c` and the
integer arctangent at `0608845e`. Cell flag `0x10` selects bound offset 40
instead of 16. The near height is at offset 4 and the horizontal run is
`0x14000`. The helper reads the retail arctangent table from DM.BIN.
It rejects the signed minimum difference, whose negation overflows.
The sloped position helper uses the retail sine and cosine tables and signed
division to obtain the tangent. The selected local coordinate is multiplied
before the grid translation is added. Flag `0x10` selects local Z and the
rotation word at node offset 4. The other branch selects local X and offset 8.
Zero cosine and overflowing division results are rejected.

Run `python3 scripts/verify_nexus_floor_slope_angle_sh2.py DM.BIN WRAM_HI
NATIVE_LIBRARY` to compare the native angle with the retail instructions,
including the SH-2 signed divider. The witness covers both edge selections,
signed boundaries and 500 deterministic differences.

Run `python3 scripts/verify_nexus_floor_slope_position_sh2.py DM.BIN WRAM_HI
NATIVE_LIBRARY` with the floor placement and SH-2 trig sources linked into the
library. The witness executes the retail trigonometry, division and multiply
instructions for both slope axes and compares the final node positions.
This covers the ordinary height path and does not establish draw submission.

The special terrain height lookup at `06019898` follows the live terrain
context and its height table. The camera proximity gate at `060138c4` selects
this height when the wrapped signed difference is below `0x3333`.
When active, the builder skips the ordinary slope height and rotation stores.
The witness `scripts/verify_nexus_floor_special_height_sh2.py` accepts the
same three paths as the slope witness and executes both retail routines.

`nexus_v1_floor_texture_position_from_work_ram` combines the grid address,
scene-window index, bound lookup and height selection. It returns the position
and the rotation word's destination offset. The scene parent and initialized
temporary node must belong to the supplied verified snapshot. Coordinates
outside the active scene window are rejected.
`scripts/verify_nexus_floor_position_live_sh2.py` checks the combined path
against the retail grid and scene-index routines and the node builder using
120 controlled terrain configurations. It covers both slopes and both outcomes
of the special height gate. The position is ready for subsequent scene
projection. Allocation and draw submission still require their own evidence.

`nexus_v1_floor_texture_scene_node_fields` encodes node bytes 4 through 23
from the initialized texture record and resolved position. It preserves the
texture rotation at offset 6 and stores a slope rotation at offset 4 or 8.
The type-two flag at offset 10 follows `06013b2e`.
The allocator owns the header and auxiliary resource binding. The combined
SH-2 witness compares the position and rotation fields with the builder for
all 120 configurations.

`nexus_v1_floor_texture_geometry` reconstructs the four local vertices and
six face words built at `0601aec6..0601afe8`. The width is scaled by 512 and
the height by 1024. The lower edge remains at the local origin. The face
retains the texture flags and resource index from the temporary record.
Run `scripts/verify_nexus_floor_geometry_sh2.py` with the same three paths
as the position witness to compare 260 controlled inputs with the retail code.
The geometry still requires scene transformation and rendering admission.

The type-two cache payload also contains flags `0x0100`, four vertices,
one face and the auxiliary vector `(0, 0, 65536)`. The allocator supplies
its pointer fields. `nexus_v1_floor_texture_cache` reconstructs the payload.
`scripts/verify_nexus_floor_cache_sh2.py` compares it with the retail builder
for 128 controlled inputs.

`nexus_v1_floor_texture_project` passes this payload through the shared scene
projection code using the caller's scene matrix and projection state. It
retains the texture selector and face flags. The projection witness
`scripts/verify_nexus_floor_texture_project.py` takes the authenticated work RAM
and a shared library and checks the captured slots against the individual
projection primitives. Texture residency, palette state and draw submission
remain separate requirements.

`nexus_v1_floor_texture_candidate` checks that the projected geometry and
selector agree with the temporary record and live placement, then resolves
the descriptor through the scene bank. A textured candidate carries the
original Structure2 image index for decoding. Culled faces have no source
face. The caller supplies the matching resource base and loaded bank.
`nexus_floor_texture_candidate_real` exercises both captured LEV08 slots with
a controlled front-facing matrix and a descriptor uploaded from the retail
DGN. It also checks rejection of an inconsistent resource base.

`nexus_v1_floor_texture_transform` assembles the type-two scene node and
composes its matrix with the owning parent. The node's traversal order is
initialized to zero at `060169d4`. The transform witness checks this header
against the retail instructions and compares 96 controlled node compositions
with the shared scene transform.

`nexus_v1_floor_texture_queue_append` retains the source image index beside
the global descriptor in the depth queue. The VDP1 queue rasterizer rebases
the descriptor view for this source before checking image and palette bytes.
The retail-data test compares queued rendering with direct bank rendering for
both LEV08 slots and requires visible pixels. The scene traversal still needs
to supply these nodes in their retail submission order.

`nexus_v1_floor_texture_enqueue_live` connects one selected live slot to
the placement, transform, projection and queue operations. The caller supplies
the matching scene parent, projection state and descriptor bank. Selection and
ordering remain the scene traversal's responsibility. The integration test
uses the captured LEV08 slots with a controlled window and flat bounds because
the captured slots lie outside the captured window. It requires the retail
DM.BIN through `FIRESTAFF_NEXUS_DM_BIN`.

`nexus_v1_scene_placement_list_live_with_textures` preserves the live row,
cell and family order while including texture slots. Texture entries retain
the source record index and image ID. Their terrain-dependent position is
resolved by the texture builder. The retail LEV08 test checks both texture
entries and the order of the remaining placements.

`nexus_v1_floor_texture_schedule_from_work_ram` matches that order against
the scene graph for the same window and work-RAM snapshot. It returns each
texture record and the node before which it is submitted. The scene renderer
can accept the resulting order through `floor_textures`. It checks the order
against live placements before submitting textures alongside the other nodes.
The caller can supply a verified owning parent address and world transform,
camera view and retail DM.BIN. The work-RAM gameplay session uses the automatic
binding described below for each frame.

`nexus_v1_floor_texture_default_parent` resolves the index-zero parent used
by the retail builder call at `06013bc0`. It checks the relevant code and
pointer spans against the supplied authenticated snapshot. The SH-2 witness
`scripts/verify_nexus_floor_parent_sh2.py` executes the address calculation
and compares it with the native result. Other callers may supply a different
parent. The parent world matrix requires a separate binding.

`nexus_v1_floor_texture_bind` establishes the supported root world and camera
matrices from the same snapshot. It verifies the linked retail root and checks
the resulting matrices against the graph's first node. Its output owns the
matrices and refers to caller-owned order storage. Keep the binding and storage
at fixed addresses until rendering finishes. The LEV08 test checks a valid
binding and rejects a graph with a modified root matrix. The binding is limited
to the supported index-zero parent and linked root.

The binding also schedules type-0x12 slots in traversal order. Each entry
records the number of preceding floor textures, allowing the renderer to
interleave both families before the corresponding model node. The renderer
reconstructs and checks this order against work RAM before drawing. Kinds zero
through two use the procedural quad path and kind three uses the DGN mesh
projection path. Kind-three selector 255 remains unsupported.

The SH-2 witness exercises both selector-byte branches for kind three.
Selector 255 leaves the temporary mesh pointer at zero. The native mesh
lookup rejects this case until the subsequent traversal behavior is verified.

The authenticated geometry capture configured through
`FIRESTAFF_NEXUS_PROCEDURAL_CAPTURE_DIR` exercises the live kind-zero path
through scene rendering. Its test checks scheduling and successful processing.
The same test relocates the captured kind-three slot into the captured bound
window and updates its linked row entries before rendering. This controlled
case checks mesh integration. Neither case establishes pixel parity for the
procedural slots.

The geometry capture's frame 208 also provides a VDP1 command trace.
The regression compares all 77 submitted source commands with the captured
texture, corners, material and Gouraud bytes in order. Four commands have
four identical clip sentinel corners. The verified gameplay path retains
these commands and resolves their descriptors from the global work-RAM table.
The raster path advances the command index without drawing when the sentinel
is outside the system clip. It rejects the bypass if the sentinel can be visible.
The capture has no queued procedural faces, so this comparison does not
establish procedural pixel parity.

The gameplay session enables `bind_live_floor_textures` for verified work-RAM
scenes. Rendering resolves the binding after building the live graph. A root,
matrix or schedule mismatch rejects the frame. The order workspace supports
up to 256 texture entries. The captured New Game integration test exercises
the automatic path, and the LEV08 test separately checks two ordered textures.
Session installation and work-RAM updates validate the linked root before
publishing state. A rejected update preserves the installed scene and frame.

To locate captures with textures inside the scene window, run
`python3 scripts/find_nexus_floor_texture_frames.py --dgn LEV08.DGN WRAM_HI`.
The tool checks the live slot chains and reports the window, texture records,
procedural kinds and selectors, grid differences and input hashes. The
`procedural_in_window` count identifies candidates for further command and
pixel comparison. Supply the DGN belonging to each capture.
An in-window record is a placement lead that still requires projection and
emulator command evidence for pixel verification.
