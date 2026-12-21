# Nexus scene face visibility

The SH-2 routine at `0x0608eece` transforms each normal and writes a
sort bucket and a facing flag at `0x0608ef92`. It selects the second
face vertex when the first has zero depth. When both depths are zero,
it writes `0xffff0000`. The bucket calculation increments MACH before
XTRCT. The resulting value is multiplied by 16 and clamped to 31.

The native helpers reproduce these arithmetic operations. Callers must
supply the camera-space vertices and direction from the same scene
instance. The flag alone does not establish clipping, material ownership,
or permission to submit a draw.

## Capture verification

Build `src/nexus/nexus_v1_face_visibility.c` as a shared library and
capture SH-2 read register snapshots at `0x0608ef82` alongside memory
writes covering the transformed vertices, direction, normal stack, and
flag output. Use the same frame interval for both traces. The verifier
uses the master CPU only and checks the first two MAC products against
the register snapshot before accepting a reconstructed input.

```sh
cc -shared -fPIC -O2 -Iinclude src/nexus/nexus_v1_face_visibility.c -o visibility.so
python3 scripts/verify_nexus_ymir_face_visibility.py \
  --dumps /path/to/ymir/dumps --library ./visibility.so --require-matches 150
```

The Japanese retail frame 1605 capture yielded 155 matching flags and
20 skipped inputs whose shared workspace could not be reconstructed
reliably. The current Nexus debug build completed the capture successfully. These
results validate the selected trace records only.

## Retail scene comparison

`scripts/verify_nexus_ymir_scene_visibility.py` combines the verified
scene transforms with retail Structure3 vertices and normals. It compares
the transformed normal and the first two vertex MAC products with the
visibility capture before checking the native flag. Geometry shared by
multiple retail entries does not establish a unique source owner.

The Japanese retail frame 1605 comparison matched 111 flags. Sixty
records lacked a bound retail geometry and normal combination, and four
remained ambiguous. The scene and visibility captures are separate runs.
The comparison does not establish complete scene ownership or rendering.
Run the script with the same scene inputs as
`analyze_nexus_ymir_scene_chain.py`, a visibility dump directory, and a
shared library containing the scene and visibility helpers.

The scene adapter consumes the bounded Structure3 extraction receipt,
source normals and faces, and camera-space vertices from the same
instance. It validates all indices and output capacity before writing
flags. The retail comparison also checks the adapter's full mesh output
against the individual face helper. The comparison library must include
`nexus_v1_scene_face_flags.c` and the scene transform sources.

## Vertex workspace

`nexus_v1_scene_vertex_transform` reproduces the camera-space workspace
writes and their depth and screen-bound branches. Its write mask identifies
coordinates left untouched by the SH-2 routine. Callers must preserve
existing workspace values for those coordinates. Packed screen coordinates
are outside this helper.

The companion `verify_nexus_ymir_scene_vertex.py` compares these writes with
the captured SH-2 trace. For Japanese retail frame 1605 it matched 645
runtime vertices, including 42 with an unwritten Y and zeroed depth.
Of the matches, 181 had a unique retail geometry signature and 464 had
runtime geometry only. Another 86 vertices remained unbound. The scene
and vertex traces are separate runs.

## Packed screen coordinates

`nexus_v1_scene_screen_vertex` reproduces the packed X and Y stores of
SH-2 routine `0x0608ed00`, including its asymmetric clipping branches.
The caller supplies the two divider high words and the camera bounds.
The result includes the workspace write mask and a separate screen write
mask. Unsupported division overflow and zero depth leave the output unchanged.

`scripts/verify_nexus_ymir_scene_screen.py` compares both sets of stores
against Ymir traces using the scene library and the screen helper. The
Japanese retail frame 1605 comparison matched 645 workspace results and
1,206 screen words. Forty-two vertices had no screen stores. Of the
matched vertices, 181 had a unique retail geometry signature and 464
were bound to runtime geometry only. Another 86 remained unbound.
The scene and vertex captures are separate runs.

Include `nexus_v1_scene_screen.c`, `nexus_v1_scene_vertex.c`,
`nexus_v1_face_visibility.c` and the scene transform sources in the shared
library. Supply the scene inputs documented above and the vertex-screen
dump directory through `--vertices`.

## Mesh projection

`nexus_v1_scene_project_mesh` combines the workspace, packed screen and
face flag helpers for a validated Structure3 entry. The caller supplies
the previous workspace values where the original routine may leave words
untouched. Per-vertex masks identify the stores performed. The function
preflights indices and divisions before writing outputs. Material
ownership and VDP1 submission remain separate.

The companion `verify_nexus_ymir_scene_project_mesh.py` compares the
aggregate projection with the Japanese retail frame 1605 trace. It matched
181 vertices with unique retail geometry and normal signatures and 362
screen words. The remaining 550 trace records were unbound to unique
retail mesh geometry. The projection parameters are supplied explicitly
and checked against the captured registers. The verifier uses a zero
direction for the face flag calculation, so this comparison validates
vertex stores only. Face flags have their own trace comparison.

## Face corner gathering

`nexus_v1_scene_face_gather` gathers the four packed screen words in
source face order as the SH-2 routine at `0x0608f0bc` does. It checks
indices before writing output. Clipping, material binding and submission
remain separate operations.

The companion verifier compares screen lookup register snapshots and
stack stores from two Ymir runs. It requires identical store sequences
between runs. On Japanese retail frame 1605, 137 gathers and 548 words
matched. The lookup values are reconstructed from the following
register snapshot, with the final word taken from the second run.
This verifies gathering and packing for those records. It does not
establish the source mesh identity or authorize rendering.

```sh
cc -shared -fPIC -O2 -Iinclude src/nexus/nexus_v1_scene_face_gather.c -o gather.so
python3 scripts/verify_nexus_ymir_scene_face_gather.py \
  --lookups /path/to/lookup/dumps --end /path/to/end/dumps \
  --library ./gather.so --frame 1605 --require-matches 137
```

## Scene node binding

`nexus_v1_scene_project_node` connects a camera-space scene transform to
a uniquely matching Structure3 entry in the supplied level. It checks
the captured node's mesh pointer, compares geometry, extracts the source
entry and compares its normals with the captured mesh. It then projects
the mesh using the caller's workspace and projection parameters.
The supplied level and transform must belong to the same source context.
This operation leaves material and draw admission to the caller.

The retail probe exercises the native binding and projection using a
hash-verified DGN. With the Japanese frame 1605 scene capture and
`LEV01.DGN`, 15 of 18 nodes bound uniquely and projected 310 faces.
The probe uses a zero direction for the face flag calculation, so its
counts establish geometry binding and projection only. The separate
face visibility comparison verifies flags against captured inputs.

Build the `nexus_v1_scene_project_node_retail_probe` target and run
`scripts/verify_nexus_ymir_scene_project_node.py` with the scene capture,
DM.BIN, DGN, repository, scene helper shared library and probe executable.
The script verifies the DGN hash against the repository manifest before
passing the captured scene transforms to the probe.

## Screen-bound tests and corner reordering

`nexus_v1_scene_clip_face` reproduces the screen-bound branches and
corner permutations at SH-2 `0x0608f37e..0x0608f4cc`. It returns
the reordered packed words and the pre-material control value in R13.
The routine includes the original sentinel and signed product branches.
The returned control still needs the subsequent material processing.

The verifier compares identical staging-write sequences across two Ymir
runs, using one run for the bounds and the other for the result control.
All 138 frame-1605 records matched the reordered words and control.
The capture covers 123 zero controls, four `0x4000`, ten `0xc000`
and one `0x8000` across both CPUs. The counts are limited to this frame.

```sh
cc -shared -fPIC -O2 -Iinclude src/nexus/nexus_v1_scene_clip_face.c -o clip.so
python3 scripts/verify_nexus_ymir_scene_clip_face.py \
  --bounds /path/to/bounds/dumps --result /path/to/result/dumps \
  --library ./clip.so --frame 1605 --require-matches 138
```

## Textured face command candidates

`nexus_v1_scene_texture_command` assembles the five VDP1 fields written
by the textured-face branch at SH-2 `0x0608f53e..0x0608f570`.
The caller supplies the resolved descriptor, rotation control, PMOD state,
palette mode and texture base. The command link and corner coordinates
remain separate.

The Ymir verifier reconstructs descriptor and state reads from captured
high WRAM and preceding writes. It compares all five fields against the
actual stores. All 138 frame-1605 commands matched.

```sh
cc -shared -fPIC -O2 -Iinclude src/nexus/nexus_v1_scene_texture_command.c -o command.so
python3 scripts/verify_nexus_ymir_scene_texture_command.py \
  --dumps /path/to/command/dumps --library ./command.so \
  --frame 1605 --require-matches 138
```

`nexus_v1_scene_texture_face` combines corner gathering, screen tests,
material control XOR and textured field assembly. It selects a bounded
descriptor using the low eleven control bits. The caller must bind the
descriptor table and state to the same face and source context.
The result is a command candidate. Material ownership, command links,
draw admission and integration into the runtime renderer remain open.

The composed verifier checks the same staging writes across the bounds,
result and command captures. It compares all four reordered corners,
the descriptor index and all five command fields. All 138 candidates
matched at frame 1605. Its compact screen and descriptor views use
captured values. Geometry and descriptor ownership require separate proof.

```sh
cc -shared -fPIC -O2 -Iinclude src/nexus/nexus_v1_scene_{texture_command,texture_face,face_gather,clip_face}.c -o face.so
python3 scripts/verify_nexus_ymir_scene_texture_face.py \
  --bounds /path/to/bounds/dumps --result /path/to/result/dumps \
  --command /path/to/command/dumps --library ./face.so \
  --frame 1605 --require-matches 138
```

## Renderer context and descriptor binding

`nexus_v1_scene_context_initialize` reproduces the context stores at
`060899BC..06089A40` from the live working values. It calculates the
depth shift from the current minimum, maximum and base, then copies the
bucket count, pointers and other context fields. The caller retains
ownership of the preceding projection and allocation steps.

The Ymir title-flags trace records the first context stores at
`060899FA..06089A40`. Its trace CSV has SHA-256
`5cf930dc1dfbbc0a3723cf11684a3b8992fb67f9e9903ebb5733ad2080226155`.
Set `FIRESTAFF_NEXUS_SCENE_CONTEXT_RAM` to the corresponding
`wram-hi.bin` to compare the native context fields with the traced stores
in `nexus_v1_scene_depth_bucket`. The test also checks preservation of
unwritten fields.

The SH-2 routine loads the renderer context at `0x06096880`.
Its word at offset 32 points to the 10-byte descriptor table.
The low eleven rotation-control bits select the descriptor.
The context also supplies PMOD at offset 12 and the colour base at
offset 60. The stack supplies the remaining PMOD and palette values.

`nexus_v1_scene_texture_context` resolves the selected descriptor from
bounded big-endian views and checks the table address against the
context pointer. `nexus_v1_scene_texture_face_context` combines this
resolution with corner gathering and command assembly. It requires the
caller to supply the material control and the matching renderer context.

The context verifier checks the descriptor address and all resolved
fields against the frame-1605 SH-2 capture. All 138 records matched.
Only the selected descriptor is populated in its bounded test view.

```sh
cc -shared -fPIC -O2 -Iinclude src/nexus/nexus_v1_scene_texture_context.c \
  src/nexus/nexus_v1_scene_texture_command.c src/nexus/nexus_v1_scene_face_gather.c \
  src/nexus/nexus_v1_scene_clip_face.c -o context.so
python3 scripts/verify_nexus_ymir_scene_texture_context.py \
  --dumps /path/to/command/dumps --library ./context.so \
  --frame 1605 --require-matches 138
```

## Face material control

`nexus_v1_scene_face_material` reproduces the node override and face
material branches at SH-2 `0x0608f1e4..0x0608f27c`. It returns the
material control, projection mode, PMOD and palette values. The remap
branch reads 16-byte entries from the table at `0x060747a8`.
When the original writes back to the face, the result records the two
replacement words. The caller decides when to apply them.

The frame-1605 command capture matched all 138 material controls and
associated state values. All 138 used the direct face path. Unit tests
cover the override and remap branches using constructed inputs.
Those branches still need authentic capture coverage.

```sh
cc -shared -fPIC -O2 -Iinclude src/nexus/nexus_v1_scene_face_material.c -o material.so
python3 scripts/verify_nexus_ymir_scene_face_material.py \
  --dumps /path/to/command/dumps --library ./material.so \
  --frame 1605 --require-matches 138
```

## Composed face candidates

`nexus_v1_scene_face_candidate` resolves the material path and builds a
textured candidate using the checked renderer context. It reports skipped,
other-path and textured results separately. The caller handles any
recorded write-back and decides whether to submit a command.

The composed verifier checks material inputs, renderer context, four
reordered corners and five command fields against the same captured
sequence. All 138 frame-1605 candidates matched. The test uses captured
screen words in a compact view and the selected descriptor from the
captured table. It does not establish source geometry ownership or
runtime submission. Other-path rendering and authentic remap and override
coverage remain open.

```sh
cc -shared -fPIC -O2 -Iinclude src/nexus/nexus_v1_scene_{face_candidate,face_material,texture_context,texture_command,texture_face,face_gather,clip_face}.c -o candidate.so
python3 scripts/verify_nexus_ymir_scene_face_candidate.py \
  --bounds /path/to/bounds/dumps --result /path/to/result/dumps \
  --command /path/to/command/dumps --library ./candidate.so \
  --frame 1605 --require-matches 138
```

## Material relocation

The loader at SH-2 `0x060184ce..0x060184e6` adds a supplied
material base to the face word when the flag mode is `0x4000` and
the material word has bit `0x0800` clear. The store retains the low
16 bits. `nexus_v1_scene_material_relocate` reproduces this operation.

The mesh binding helper checks corresponding source and runtime rows,
including unchanged indices and flags, and requires a consistent base
for all eligible rows. A base inferred from matching rows remains
evidence of relocation. The caller must establish its loader origin.

For frame 1605, the hash-verified retail geometry bound three meshes
with 118 face rows. All had base `0x14c`. These meshes accounted for
108 command records. Thirty records lacked a unique mesh header in
the snapshot and remain unresolved.

```sh
cc -shared -fPIC -O2 -Iinclude src/nexus/nexus_v1_scene_material_binding.c -o binding.so
python3 scripts/verify_nexus_ymir_scene_material_binding.py \
  --dumps /path/to/command/dumps --retail /path/to/retail \
  --repo . --library ./binding.so --frame 1605 \
  --require-meshes 3 --require-commands 108
```

## Source face candidates

The loader capture at frame 270 supplies the material base in R6.
For the three bound frame-1605 meshes, all 118 face rows match
the relocated source values and the captured loader base.
Use `--loader /path/to/relocation/dumps` with the material binding
verifier to check this additional evidence.

`nexus_v1_scene_source_face` connects a decoded retail face to the
material relocation and candidate assembly stages. The caller supplies
the bound material base and the matching scene context. The source-face
verifier matched all four corners and five command fields for 108
source-bound commands. Thirty commands remained unresolved. The verifier
uses captured screen words and a selected descriptor view. Runtime
projection, material ownership and submission still require integration.

```sh
cc -shared -fPIC -O2 -Iinclude src/nexus/nexus_v1_scene_{source_face,material_binding,face_candidate,face_material,texture_context,texture_command,texture_face,face_gather,clip_face}.c -o source-face.so
python3 scripts/verify_nexus_ymir_scene_source_face.py \
  --bounds /path/to/bounds/dumps --result /path/to/result/dumps \
  --command /path/to/command/dumps --retail /path/to/retail \
  --repo . --library ./source-face.so --frame 1605 --require-matches 108
```

## Projected source face verification

The retail node probe accepts `--vertices` to report projected screen
words and write masks. The projected-face verifier reconstructs scene
transforms, projects hash-verified source geometry and compares the
resulting textured candidates to the captured command fields.

For frame 1605, 108 commands matched with a unique projected instance.
Thirty commands lacked a unique source mesh binding. The verifier uses
captured corners to distinguish multiple projected instances. Runtime
instance selection and submission remain open. The probe uses a zero
direction for face flags, so this check establishes geometry and command
fields without establishing visibility admission.

Build the `nexus_v1_scene_project_node_retail_probe` target and pass
its executable as `--projection-probe`. The scene library must provide
the native scene transform functions and their verification dependencies.

```sh
python3 scripts/verify_nexus_ymir_scene_projected_face.py \
  --bounds /path/to/bounds/dumps --result /path/to/result/dumps \
  --command /path/to/command/dumps --retail /path/to/retail --repo . \
  --library ./source-face.so --scene /path/to/scene/dumps \
  --dm-bin /path/to/retail/DM.BIN --scene-library ./scene.so \
  --projection-probe ./nexus_v1_scene_project_node_retail_probe \
  --root 0x06049b10 --level 1 --frame 1605 --require-matches 108
```

## Projected visibility and admission

The SH-2 face loop at `0x0608f098..0x0608f0b0` tests the sign of
the visibility word and the two-sided mode at renderer context offset
48 before gathering corners. `nexus_v1_scene_visible_source_face`
applies that gate before material processing. Culled faces have no
material write-back. The caller must bind the visibility word to the
same face and scene instance.

The retail probe accepts `--vertices DX DY DZ` to emit face flags using
the supplied direction as well as projected vertices. The verifier
resolves the direction from the command capture and compares the
native flags against separate SH-2 MAC and flag-store traces. For
Japanese frame 1605, 65 flags had a unique observed value for the
source pointer and direction. Another 43 matched one of several
observed values for that pair. The latter remain ambiguous across
scene instances. Thirty commands lacked a unique source binding.
Captured corners still distinguish projected instances in this
comparison, so runtime instance selection remains open.

Capture the visibility read snapshots at `0x0608ef82` and writes at
`0x0608ef92` for the same frame. The verifier checks the read bundle
completeness and pairs MAC reads with stores by CPU and output address.
It needs the source-face library from the preceding example with
`nexus_v1_scene_source_face.c` included.

```sh
python3 scripts/verify_nexus_ymir_scene_visible_face.py \\
  --bounds /path/to/bounds/dumps --result /path/to/result/dumps \\
  --command /path/to/command/dumps --visibility /path/to/visibility/dumps \\
  --retail /path/to/retail --repo . --library ./source-face.so \\
  --scene /path/to/scene/dumps --dm-bin /path/to/retail/DM.BIN \\
  --scene-library ./scene.so --projection-probe ./nexus_v1_scene_project_node_retail_probe \\
  --root 0x06049b10 --level 1 --frame 1605 --require-matches 108
```

## Scene instance comparison

The probe also accepts `--camera DX DY DZ` and emits transformed normals
and camera-space vertices. The instance verifier reconstructs normal and
vertex inputs from a visibility trace with a wider write range. It checks
the first two MAC products against the read snapshot before using the
record. The write range must include the camera workspace and stack.

For Japanese frame 1605, 27 commands matched a unique scene instance
using the observed normal, selected vertex and flag before comparing
screen corners and command fields. Thirteen remained ambiguous and 68
lacked a matching instance in the available trace. Thirty lacked a unique
source binding. The scene and command traces are separate runs. Runtime
selection still needs a source of instance identity independent of capture.

Use the same arguments as the projected visibility verifier, with the
visibility capture described above, and run
`scripts/verify_nexus_ymir_scene_instance_face.py`. The probe target is
unchanged.

## Projected node candidates

`nexus_v1_scene_projected_candidates` consumes a successful node
projection and its receipt, then produces one candidate per source face
in order. The caller supplies the material base, override, bounds and
renderer context for that node. The function preflights every face
before writing the candidate array. Culled faces retain no write-back.
The caller owns command ordering and submission. A valid projection
receipt alone cannot establish the supplied renderer state.

For the instance verifier, include
`nexus_v1_scene_projected_candidates.c` in the source-face shared library.
The verifier supplies a bounded single-face view to the node candidate
assembler. The separate unit test covers multi-face preflight and output
preservation on failure.

## VDP1 command comparison

Pass `--vdp1 /path/to/command/dumps` to either the projected visibility
or scene instance verifier to compare the five command fields and four
corners with the VDP1 command trace. The link word is excluded because
command ordering and link construction remain unverified. The comparison
requires one matching command in the selected frame and a complete trace.

For Japanese frame 1605, all 108 projected candidates matched unique
VDP1 records. Of these, 27 also passed the independent scene instance
comparison. These are command matches in the capture and do not establish
texture ownership, command-list ordering or full-frame parity.

## VDP1 packet encoding

`nexus_v1_scene_vdp1_packet` encodes a textured candidate into 32
big-endian bytes. The caller supplies the link, Gouraud and reserved words.
It rejects an invalid command type or short output buffer without writing.

Add `--packet-library /path/to/packet.so` alongside `--vdp1` to verify
the encoded bytes. The comparison supplies those three words from the
matched VDP1 record. All 108 projected candidates and all 27 independently
matched instances encoded to the captured words. Link generation and
Gouraud state ownership remain open.

## VDP1 links

`nexus_v1_scene_vdp1_link` converts an aligned VRAM byte offset to
the link word for a jump or call. It rejects offsets outside VDP1 VRAM.
The caller determines the command order and jump mode.

`verify_nexus_ymir_vdp1_links.py` compares the encoded target with
the next executed command address in a complete VDP1 trace. Japanese
frame 1605 matched 146 jump links. Sequential and return commands are
outside this comparison.

```sh
python3 scripts/verify_nexus_ymir_vdp1_links.py \\
  --vdp1 /path/to/command/dumps --library ./packet.so \\
  --frame 1605 --require-matches 146
```

## Static face texture sources

`nexus_v1_scene_face_texture` resolves a texture-flagged Structure3
face's static selector through the owning DGN Structure2 decoder. The
caller must supply canonical hash attestation and bind the face to that
DGN. Animated selectors remain unsupported. The returned palette is the
source palette and does not establish the live command's palette state.

Add `--face-texture-library /path/to/face-texture.so` and `--vdp1` to
the projected visibility or instance verifier. Build the library from
`nexus_v1_scene_face_texture.c` and `nexus_v1_dgn_texture_decode.c`.
The verifier checks dimensions, encoding, image bytes and the indexed
source palette against captured VDP1 VRAM. All 108 source-bound frame-1605
candidates matched the image and palette in this level. The 27 independent
instance matches also passed. This does not resolve other levels or animated
selectors.

## Source placement comparison

The native placement enumerator can be compared with the capture-end scene
tree from the Japanese retail Ymir face-selection run. The comparison
requires an exact position, three rotation words and a Structure3 geometry
signature. It excludes the mutable last four bytes of each face record.

Build the placement helper and its dependencies as a shared library. For
example, on macOS run the following from the repository root.

```sh
cc -O2 -dynamiclib -undefined dynamic_lookup -Iinclude \
  src/nexus/nexus_v1_{scene_placement_list,flat_scene_placement,structure1e_placement,floor_decoration_placement,scene_node,sh2_trig,fixed_projection}.c \
  -o /tmp/nexus-placements.dylib
python3 scripts/verify_nexus_ymir_scene_placements.py \
  --wram /path/to/dumps/wram-hi.bin --retail /path/to/retail-source \
  --library /tmp/nexus-placements.dylib --require-matches 15 --window-radius 5
```

The script pins the WRAM snapshot hash and verifies LEV01.DGN and DM.BIN
against the repository disc manifest. Of 17 non-null type-zero mesh records, 15 uniquely
matched native placements. Two records remained unmatched. The ordered
matched retail list is consistent with ten radius-five window centers.
The unmatched records are excluded from that window comparison. The snapshot
does not identify the active center or establish when the nodes were traversed.

The source placement transform also matches the native transform of each
corresponding captured node for all 15 records, using the same parent
matrix from the reconstructed hierarchy. The root parent is identity.
This comparison verifies equivalence of the two native paths with
authentic node data. It does not compare the matrices with DSP transfers.
